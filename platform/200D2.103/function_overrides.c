/* Function overrides for Canon EOS 200D Mark II / 250D (1.0.3). */

#include <dryos.h>
#include <stdarg.h>
#include "edmac.h"
#include "edmac-memcpy.h"
#include "timer.h"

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

/* Stage 7b: DIGIC 8 EDMAC copy / mlv_lite fast cached word-packed memcpy adapter */
extern void dcache_clean_invalidate(uintptr_t addr, size_t size);

uint32_t edmac_read_chan = 0xFFFFFFFFU;
uint32_t edmac_write_chan = 0xFFFFFFFFU;

#define COPY_STAT_CAP 8
struct d8_copy_stat
{
    uint32_t seq;
    uint32_t inv_src_us;
    uint32_t memcpy_us;
    uint32_t clean_dst_us;
    uint32_t copy_us;
    int w;
    int h;
};

static struct d8_copy_stat d8_copy_stats[COPY_STAT_CAP];
static volatile uint32_t d8_copy_seq = 0;
static volatile uint32_t d8_copy_max_us = 0;

static void d8_log_line(const char *fmt, ...)
{
    char buf[224];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    if (len <= 0)
    {
        return;
    }
    if (len > (int)sizeof(buf) - 2)
    {
        len = (int)sizeof(buf) - 2;
    }
    buf[len++] = '\n';
    buf[len] = '\0';

    FILE *f = FIO_CreateFileOrAppend("ML/LOGS/mlv_timing.txt");
    if (f)
    {
        FIO_WriteFile(f, buf, (uint32_t)len);
        FIO_CloseFile(f);
    }
}

static inline void fast_copy_row(uint8_t *d, const uint8_t *s, size_t n)
{
    if ((((uintptr_t)d ^ (uintptr_t)s) & 3U) == 0U)
    {
        while (n > 0U && (((uintptr_t)d & 3U) != 0U))
        {
            *d++ = *s++;
            n--;
        }
        uint32_t *d32 = (uint32_t *)d;
        const uint32_t *s32 = (const uint32_t *)s;
        while (n >= 32U)
        {
            d32[0] = s32[0];
            d32[1] = s32[1];
            d32[2] = s32[2];
            d32[3] = s32[3];
            d32[4] = s32[4];
            d32[5] = s32[5];
            d32[6] = s32[6];
            d32[7] = s32[7];
            s32 += 8;
            d32 += 8;
            n -= 32U;
        }
        while (n >= 4U)
        {
            *d32++ = *s32++;
            n -= 4U;
        }
        d = (uint8_t *)d32;
        s = (const uint8_t *)s32;
    }
    else if ((((uintptr_t)d ^ (uintptr_t)s) & 3U) == 2U)
    {
        while (n > 0U && (((uintptr_t)d & 3U) != 0U))
        {
            *d++ = *s++;
            n--;
        }
        if (n >= 20U)
        {
            const uint32_t *s32 = (const uint32_t *)(s - 2);
            uint32_t *d32 = (uint32_t *)d;
            uint32_t cur = *s32++;
            while (n >= 20U)
            {
                uint32_t n0 = s32[0];
                uint32_t n1 = s32[1];
                uint32_t n2 = s32[2];
                uint32_t n3 = s32[3];
                d32[0] = (cur >> 16) | (n0 << 16);
                d32[1] = (n0  >> 16) | (n1 << 16);
                d32[2] = (n1  >> 16) | (n2 << 16);
                d32[3] = (n2  >> 16) | (n3 << 16);
                cur = n3;
                s32 += 4;
                d32 += 4;
                s += 16;
                d += 16;
                n -= 16U;
            }
        }
    }

    while (n > 0U)
    {
        *d++ = *s++;
        n--;
    }
}

void SetEDmac(unsigned int channel, void *address, struct edmac_info *ptr, int flags)
{
    (void)channel;
    (void)address;
    (void)ptr;
    (void)flags;
}

void edmac_memcpy_res_lock(void)
{
    d8_copy_seq = 0;
    d8_copy_max_us = 0;
}

void edmac_memcpy_res_unlock(void)
{
    uint32_t cnt = d8_copy_seq;
    if (cnt > COPY_STAT_CAP)
    {
        cnt = COPY_STAT_CAP;
    }
    d8_log_line("[copy] summary: frames=%d max_us=%d", (int)d8_copy_seq, (int)d8_copy_max_us);
    for (uint32_t i = 0; i < cnt; i++)
    {
        const struct d8_copy_stat *st = &d8_copy_stats[i];
        d8_log_line("[copy] #%d %dx%d inv_src=%d memcpy=%d clean_dst=%d total=%d us",
                    (int)st->seq, st->w, st->h,
                    (int)st->inv_src_us, (int)st->memcpy_us,
                    (int)st->clean_dst_us, (int)st->copy_us);
    }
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

    uint64_t t0 = get_us_clock();

    const uint8_t *s = (const uint8_t *)CACHEABLE(src) + src_x + (size_t)src_y * (size_t)src_width;
    uint8_t *d = (uint8_t *)CACHEABLE(dst) + dst_x + (size_t)dst_y * (size_t)dst_width;
    uint8_t *d_start = d;

    size_t src_span = ((size_t)(h - 1) * (size_t)src_width) + (size_t)w;
    size_t dst_span = ((size_t)(h - 1) * (size_t)dst_width) + (size_t)w;

    /* Source buffer was written via EDMAC DMA; invalidate before cached reads */
    dcache_clean_invalidate((uintptr_t)s, src_span);
    uint64_t t1 = get_us_clock();

    if (src_x == 0 && dst_x == 0 && src_width == w && dst_width == w)
    {
        fast_copy_row(d, s, (size_t)w * (size_t)h);
    }
    else
    {
        for (int row = 0; row < h; row++)
        {
            fast_copy_row(d, s, (size_t)w);
            s += src_width;
            d += dst_width;
        }
    }
    uint64_t t2 = get_us_clock();

    /* Flush copied frame to RAM and leave zero dirty/cached lines on dst slots */
    dcache_clean_invalidate((uintptr_t)d_start, dst_span);
    uint64_t t3 = get_us_clock();

    uint32_t seq = d8_copy_seq++;
    uint32_t tot = (uint32_t)(t3 - t0);
    if (tot > d8_copy_max_us)
    {
        d8_copy_max_us = tot;
    }
    if (seq < COPY_STAT_CAP)
    {
        d8_copy_stats[seq].seq = seq;
        d8_copy_stats[seq].inv_src_us = (uint32_t)(t1 - t0);
        d8_copy_stats[seq].memcpy_us = (uint32_t)(t2 - t1);
        d8_copy_stats[seq].clean_dst_us = (uint32_t)(t3 - t2);
        d8_copy_stats[seq].copy_us = tot;
        d8_copy_stats[seq].w = w;
        d8_copy_stats[seq].h = h;
    }

    if (cbr_r) cbr_r(cbr_ctx);
    if (cbr_w) cbr_w(cbr_ctx);
    return dst;
}
