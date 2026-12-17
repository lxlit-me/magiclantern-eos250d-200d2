/* Function overrides for Canon EOS 200D Mark II / 250D (1.0.3). */

#include <dryos.h>
#include "edmac.h"
#include "edmac-memcpy.h"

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

/* Audio meters helper audio_meters_are_drawn() is now provided by src/audio-ak.c */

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

/* Stage 7b: DIGIC 8 EDMAC copy / mlv_lite safe adapters (CPU memcpy fallback) */
uint32_t edmac_read_chan = 0xFFFFFFFFU;
uint32_t edmac_write_chan = 0xFFFFFFFFU;

void SetEDmac(unsigned int channel, void *address, struct edmac_info *ptr, int flags)
{
    (void)channel;
    (void)address;
    (void)ptr;
    (void)flags;
}

void edmac_memcpy_res_lock(void)
{
}

void edmac_memcpy_res_unlock(void)
{
}

void edmac_copy_rectangle_adv_cleanup(void)
{
}

void *edmac_copy_rectangle_cbr_start(void *dst, void *src,
                                     int src_width, int src_x, int src_y,
                                     int dst_width, int dst_x, int dst_y,
                                     int w, int h,
                                     void (*cbr_r)(void *), void (*cbr_w)(void *), void *cbr_ctx)
{
    if (!dst || !src || w <= 0 || h <= 0)
    {
        if (cbr_r) cbr_r(cbr_ctx);
        if (cbr_w) cbr_w(cbr_ctx);
        return 0;
    }

    const uint8_t *s = (const uint8_t *)UNCACHEABLE(src) + src_x + (size_t)src_y * (size_t)src_width;
    uint8_t *d = (uint8_t *)UNCACHEABLE(dst) + dst_x + (size_t)dst_y * (size_t)dst_width;

    if (src_x == 0 && dst_x == 0 && src_width == w && dst_width == w)
    {
        memcpy(d, s, (size_t)w * (size_t)h);
    }
    else
    {
        for (int row = 0; row < h; row++)
        {
            memcpy(d, s, (size_t)w);
            s += src_width;
            d += dst_width;
        }
    }

    if (cbr_r) cbr_r(cbr_ctx);
    if (cbr_w) cbr_w(cbr_ctx);
    return dst;
}
