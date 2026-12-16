/* Function overrides for Canon EOS 200D Mark II / 250D (1.0.3). */

#include <dryos.h>

extern int _FIO_GetFileSize64(const char *, void *);
int _FIO_GetFileSize(const char *filename, uint32_t *size)
{
    uint32_t size64[2];
    int code = _FIO_GetFileSize64(filename, &size64);
    if (size)
    {
        *size = size64[0];
    }
    return code;
}

/* On DIGIC 8 (verified @ 0xE075C518 -> 0xE004B16A), GUI_Control dispatches via gui_enqueue_message */
extern void gui_enqueue_message(uint32_t, uint32_t, uint32_t, uint32_t);
void GUI_Control(int bgmt_code, int obj, int arg, int unknown)
{
    (void)unknown;
    gui_enqueue_message(0, (uint32_t)bgmt_code, (uint32_t)obj, (uint32_t)arg);
}

/* Stage 2 minimal redraw hooks (ML_ZEBRA_OBJ=n, ML_AUDIO_OBJ=n) */
#include "gui-common.h"
extern int ml_started;
extern int gui_menu_shown(void);
extern void menu_redraw(void);
extern void clrscr(void);
extern void fake_simple_button(int btn);

void _redraw_do(void)
{
    if (!ml_started)
    {
        return;
    }
    if (gui_menu_shown())
    {
        menu_redraw();
        return;
    }
    clrscr();
}

void redraw(void)
{
    fake_simple_button(MLEV_REDRAW);
}

void draw_histogram_and_waveform(int allow_play) { (void)allow_play; }
int audio_meters_are_drawn(void) { return 0; }

#ifdef CONFIG_STAGE2_LOG
/* Stage 2 diagnostic logger (disabled by default in Stage 3+ for zero SD I/O lag) */
#include <stdarg.h>
#include <string.h>
#include "fio-ml.h"

static char stage2_early_buf[512];
static char stage2_flush_buf[512];
static char stage2_msg_buf[256];
static size_t stage2_early_len = 0;

void stage2_log_early(const char *msg)
{
    if (!msg)
    {
        return;
    }
    size_t mlen = strlen(msg);
    uint32_t old = cli();
    size_t avail = sizeof(stage2_early_buf) - 1 - stage2_early_len;
    if (mlen > avail)
    {
        mlen = avail;
    }
    if (mlen > 0)
    {
        memcpy(stage2_early_buf + stage2_early_len, msg, mlen);
        stage2_early_len += mlen;
        stage2_early_buf[stage2_early_len] = '\0';
    }
    sei(old);
}

void stage2_log(const char *msg)
{
    if (!msg)
    {
        return;
    }
    FILE *f = FIO_OpenFile("B:/STAGE2.LOG", O_RDWR | O_SYNC);
    if (!f)
    {
        f = FIO_OpenFile("B:/STAGE2.LOG", O_RDWR);
    }
    if (f)
    {
        FIO_SeekSkipFile(f, 0, SEEK_END);
    }
    else
    {
        f = FIO_OpenFile("B:/STAGE2.LOG", O_WRONLY | 0x300);
        if (!f)
        {
            f = FIO_CreateFile("B:/STAGE2.LOG");
        }
    }

    if (!f)
    {
        stage2_log_early(msg);
        return;
    }

    size_t flush_len = 0;
    uint32_t old = cli();
    if (stage2_early_len > 0)
    {
        flush_len = stage2_early_len;
        memcpy(stage2_flush_buf, stage2_early_buf, flush_len);
        stage2_early_len = 0;
        stage2_early_buf[0] = '\0';
    }
    size_t mlen = strlen(msg);
    if (mlen >= sizeof(stage2_msg_buf))
    {
        mlen = sizeof(stage2_msg_buf) - 1;
    }
    memcpy(stage2_msg_buf, msg, mlen);
    stage2_msg_buf[mlen] = '\0';
    sei(old);

    if (flush_len > 0)
    {
        FIO_WriteFile(f, stage2_flush_buf, flush_len);
    }
    if (mlen > 0)
    {
        FIO_WriteFile(f, stage2_msg_buf, mlen);
    }
    FIO_CloseFile(f);
}

void stage2_log_hex(const char *prefix, uint32_t val)
{
    static const char hex[] = "0123456789ABCDEF";
    char line[128];
    size_t pos = 0;
    if (prefix)
    {
        while (prefix[pos] && pos < sizeof(line) - 12)
        {
            line[pos] = prefix[pos];
            pos++;
        }
    }
    line[pos++] = '0';
    line[pos++] = 'x';
    for (int shift = 28; shift >= 0; shift -= 4)
    {
        line[pos++] = hex[(val >> shift) & 0xF];
    }
    line[pos++] = '\n';
    line[pos] = '\0';
    stage2_log(line);
}

void stage2_log_fmt(const char *fmt, ...)
{
    char tmp[224];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    tmp[sizeof(tmp) - 1] = '\0';
    stage2_log(tmp);
}
#endif /* CONFIG_STAGE2_LOG */
