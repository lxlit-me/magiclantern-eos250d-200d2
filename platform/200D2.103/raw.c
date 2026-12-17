/**
 * Minimal DIGIC 8 LiveView RAW adapter for Canon EOS 200D Mark II / 250D (1.0.3).
 *
 * Uses verified Mem ID 15 contiguous RscMgr suite allocation (0xE055E3C0, msg=4)
 * and Mem1Path EDMAC channel 3 (0xD0420200) + SIO triggers (0xD0414134 / 0xD041C0B0).
 * Verified 14-bit LE packed format: 2096x838 (pitch 3668), active 88,34,2008,804, RGGB.
 */

#include "dryos.h"
#include "raw.h"
#include "edmac.h"
#include "property.h"
#include "bmp.h"
#include "vram.h"
#include <stdarg.h>

static void raw_d8_debug_log(const char *fmt, ...)
{
    static int log_count = 0;
    if (log_count >= 128)
    {
        return;
    }
    log_count++;

    char buf[224];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    if (len < 0)
    {
        return;
    }
    if (len > (int)sizeof(buf) - 2)
    {
        len = (int)sizeof(buf) - 2;
    }
    buf[len++] = '\n';
    buf[len] = '\0';

    FILE *f = FIO_CreateFileOrAppend("ML/LOGS/mlv_debug.txt");
    if (f)
    {
        FIO_WriteFile(f, buf, (uint32_t)len);
        FIO_CloseFile(f);
    }
}

extern int RscMgr_AllocMemSuite15_d8(uint32_t size, void (*cbr)(void **dst_ptr, struct memSuite *suite), struct memSuite **dst_ptr, uint32_t msg_id);
extern void RscMgr_FreeMemSuiteUnlock_d8(struct memSuite *suite, void (*cbr)(void *), void *ctx);
extern void RscMgr_FreeMemSuite15_d8(struct memSuite *suite, void (*cbr)(void *), void *ctx);
extern void dcache_clean_invalidate(uintptr_t addr, size_t size);

extern void edmac_set_addr(uint32_t channel, uint32_t addr);
extern void edmac_set_size_d8(uint32_t channel, const void *d8_info_0x3c);
extern void _StartEDmac(uint32_t channel, uint32_t flags);
extern void edmac_set_pack_d8(uint32_t channel, const void *cfg_5bytes);
extern void _RegisterEDmacCompleteCBR(uint32_t channel, void (*cbr)(void *), void *ctx);

extern void Mem1Path_SIO1_Reset_d8(void);
extern void Mem1Path_SIO1_Start_d8(uint32_t arg);
extern void Mem1Path_SIO2_Reset_d8(void);
extern void Mem1Path_SIO2_Start_d8(uint32_t arg);

struct raw_info raw_info = {
    .api_version = 1,
    .width = RAW_LV_DEFAULT_WIDTH,
    .height = RAW_LV_DEFAULT_HEIGHT,
    .pitch = RAW_LV_PITCH,
    .frame_size = RAW_LV_FRAME_SIZE,
    .bits_per_pixel = RAW_LV_BPP,
    .black_level = RAW_LV_BLACK_LEVEL,
    .white_level = RAW_LV_WHITE_LEVEL,
    .jpeg = {
        .x = 0,
        .y = 0,
        .width = RAW_LV_ACTIVE_WIDTH,
        .height = RAW_LV_ACTIVE_HEIGHT,
    },
    .active_area = {
        .y1 = RAW_LV_ACTIVE_Y,
        .x1 = RAW_LV_ACTIVE_X,
        .y2 = RAW_LV_ACTIVE_Y + RAW_LV_ACTIVE_HEIGHT,
        .x2 = RAW_LV_ACTIVE_X + RAW_LV_ACTIVE_WIDTH,
    },
    .cfa_pattern = RAW_LV_CFA_PATTERN,
    .calibration_illuminant1 = 1,
    .color_matrix1 = {
         8532, 10000,    -701, 10000,  -1167, 10000,
        -4095, 10000,   11879, 10000,   2508, 10000,
         -797, 10000,    2424, 10000,   7010, 10000
    },
    .dynamic_range = 1255,
};

struct raw_capture_info raw_capture_info = {
    .sensor_crop = 162,
    .sensor_res_x = 6000,
    .sensor_res_y = 4000,
    .binning_x = RAW_LV_SAMPLING_X,
    .binning_y = 1,
    .skipping_x = 0,
    .skipping_y = RAW_LV_SAMPLING_Y - 1,
    .offset_x = SHRT_MIN,
    .offset_y = SHRT_MIN,
};

/* DxO dynamic range lookup placeholder from 24.1MP DIGIC 8 sibling M50 */
static const int raw_dynamic_ranges[] = { 1255, 1237, 1188, 1120, 1045, 964, 883, 785, 685, 599 };

static struct semaphore *raw_lv_sem = 0;
static struct semaphore *raw_lv_rsc_sem = 0;
static struct memSuite *raw_lv_suite = 0;
static uint32_t raw_lv_dma_addr = 0;
static void * volatile raw_lv_redirect_buf = 0;
static volatile uint32_t raw_lv_pending_dma = 0;
static volatile int raw_lv_active = 0;
static volatile int raw_lv_in_capture = 0;
static volatile int raw_lv_hw_armed = 0;
static volatile uint32_t raw_lv_active_dma = 0;
static volatile int raw_lv_diag_busy = 0;
static volatile uint32_t raw_lv_vsync_count = 0;
static volatile uint32_t raw_lv_captured_seq = 0;
static volatile uint32_t raw_lv_movie_enter_ms = 0;
static volatile uint32_t raw_lv_action_enter_ms = 0;
static volatile int raw_lv_defer_logged = 0;
static int raw_lv_task_started = 0;
static int raw_lv_req_count = 0;

static int preview_rect_x = RAW_LV_ACTIVE_X;
static int preview_rect_y = RAW_LV_ACTIVE_Y;
static int preview_rect_w = RAW_LV_ACTIVE_WIDTH;
static int preview_rect_h = RAW_LV_ACTIVE_HEIGHT;

static void raw_lv_ensure_sems(void)
{
    if (!raw_lv_sem)
    {
        raw_lv_sem = create_named_semaphore("raw_lv_sem", SEM_CREATE_UNLOCKED);
    }
    if (!raw_lv_rsc_sem)
    {
        raw_lv_rsc_sem = create_named_semaphore("raw_lv_rsc", SEM_CREATE_LOCKED);
    }
}

uint32_t raw_lv_get_vsync_count(void)
{
    return raw_lv_vsync_count;
}

uint32_t raw_lv_get_captured_seq(void)
{
    return raw_lv_captured_seq;
}

void raw_lv_set_diag_busy(int busy)
{
    raw_lv_diag_busy = busy;
    if (busy)
    {
        for (int i = 0; i < 100 && raw_lv_in_capture; i++)
        {
            msleep(1);
        }
    }
}

void raw_lv_arm_frame(uint32_t dma_addr);
void raw_lv_disarm_frame(void);

struct raw_lv_rsc_req
{
    struct memSuite * volatile suite;
    struct semaphore *sem;
    volatile int timed_out;
};

static void raw_lv_rsc_cbr(void **dst_ptr, struct memSuite *suite)
{
    struct raw_lv_rsc_req *req = (struct raw_lv_rsc_req *)dst_ptr;
    if (!req)
    {
        return;
    }

    uint32_t old = cli();
    int late = req->timed_out;
    req->suite = suite;
    sei(old);

    if (late)
    {
        if (suite)
        {
            RscMgr_FreeMemSuiteUnlock_d8(suite, 0, 0);
            RscMgr_FreeMemSuite15_d8(suite, 0, 0);
        }
        free(req);
        return;
    }

    if (req->sem)
    {
        give_semaphore(req->sem);
    }
}

static void raw_lv_get_dims(uint32_t *out_w, uint32_t *out_h)
{
    const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
    uint32_t mode = m[0];
    uint32_t w = 0, h = 0;
    if (mode < 20U)
    {
        if (m[0x28 / 4] != 0U && (mode == 9U || mode == 11U || mode == 15U))
        {
            w = m[0x20 / 4];
            h = m[0x24 / 4];
        }
        else
        {
            w = m[0x18 / 4];
            h = m[0x1C / 4];
        }
    }
    else if (mode >= 27U && m[0x3C / 4] != 0U)
    {
        w = m[0x34 / 4];
        h = m[0x38 / 4];
    }
    else
    {
        w = m[0x2C / 4];
        h = m[0x30 / 4];
    }

    if (w < 320U || h < 160U)
    {
        w = RAW_LV_DEFAULT_WIDTH;
        h = RAW_LV_DEFAULT_HEIGHT;
    }
    *out_w = w;
    *out_h = h;
}

static void raw_lv_stop_hw(void)
{
    if (!raw_lv_hw_armed)
    {
        return;
    }
    const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
    if (lv && is_movie_mode() && m[0x50 / 4] == 1U)
    {
        Mem1Path_SIO1_Reset_d8();
        Mem1Path_SIO2_Reset_d8();
        AbortEDmac(RAW_LV_EDMAC_CHANNEL);
        *(volatile uint32_t *)(MEM1PATH_STRUCT_ADDR + 0x40U) = 0U;
        RAW_LV_BUFFER_ADDR = 0U;
    }
    raw_lv_hw_armed = 0;
    raw_lv_active_dma = 0U;
}

static void raw_lv_trigger_frame(uint32_t dma_addr)
{
    const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
    if (!raw_lv_active || !lv || !is_movie_mode() || !dma_addr ||
        m[0x50 / 4] != 1U || m[0x4C / 4] != 1U || m[0x54 / 4] == 0U)
    {
        return;
    }

    uint32_t w = 0, h = 0;
    raw_lv_get_dims(&w, &h);

    uint32_t d8_desc[15];
    memset(d8_desc, 0, sizeof(d8_desc));
    d8_desc[0x24 / 4] = (w * 7U) >> 2;
    d8_desc[0x30 / 4] = h - 1U;

    uint32_t m04 = m[0x04 / 4];
    uint32_t m08 = m[0x08 / 4];
    uint32_t m0c = m[0x0C / 4];

    if (!raw_lv_active || !lv || !is_movie_mode() || m[0x50 / 4] != 1U)
    {
        return;
    }

    raw_lv_hw_armed = 1;
    raw_lv_active_dma = dma_addr;
    *(volatile uint32_t *)(MEM1PATH_STRUCT_ADDR + 0x40U) = 1U;
    RAW_LV_BUFFER_ADDR = dma_addr;
    edmac_set_pack_d8(RAW_LV_EDMAC_CHANNEL, (const void *)(MEM1PATH_STRUCT_ADDR + 0x64U));
    edmac_set_size_d8(RAW_LV_EDMAC_CHANNEL, d8_desc);
    edmac_set_addr(RAW_LV_EDMAC_CHANNEL, dma_addr);
    AbortEDmac(RAW_LV_EDMAC_CHANNEL);
    _StartEDmac(RAW_LV_EDMAC_CHANNEL, m0c);
    Mem1Path_SIO1_Reset_d8();
    Mem1Path_SIO1_Start_d8(m04);
    Mem1Path_SIO2_Reset_d8();
    Mem1Path_SIO2_Start_d8(m08);
}

void raw_lv_arm_frame(uint32_t dma_addr)
{
    raw_lv_trigger_frame(dma_addr);
}

void raw_lv_disarm_frame(void)
{
    raw_lv_stop_hw();
}

static void raw_lv_free_suite(void)
{
    if (raw_lv_suite)
    {
        RscMgr_FreeMemSuiteUnlock_d8(raw_lv_suite, 0, 0);
        RscMgr_FreeMemSuite15_d8(raw_lv_suite, 0, 0);
        raw_lv_suite = 0;
    }
    raw_lv_dma_addr = 0U;
    raw_info.buffer = 0;
}

static int raw_lv_alloc_suite(uint32_t req_bytes)
{
    raw_lv_free_suite();
    raw_lv_ensure_sems();
    if (!raw_lv_rsc_sem)
    {
        return 0;
    }

    struct raw_lv_rsc_req *req = malloc(sizeof(struct raw_lv_rsc_req));
    if (!req)
    {
        return 0;
    }
    req->suite = 0;
    req->sem = raw_lv_rsc_sem;
    req->timed_out = 0;

    while (take_semaphore_now(raw_lv_rsc_sem) == 0) {}

    RscMgr_AllocMemSuite15_d8(req_bytes + 64U, raw_lv_rsc_cbr, (struct memSuite **)req, 4U);

    int err = take_semaphore(raw_lv_rsc_sem, 1000);
    uint32_t old = cli();
    struct memSuite *suite = req->suite;
    if (err || !suite)
    {
        req->timed_out = 1;
        sei(old);
        return 0;
    }
    sei(old);
    free(req);

    int chunks = GetNumberOfChunks(suite);
    struct memChunk *chunk = GetFirstChunkFromSuite(suite);
    int chunk_sz = chunk ? GetSizeOfMemoryChunk(chunk) : 0;
    void *chunk_addr = chunk ? GetMemoryAddressOfMemoryChunk(chunk) : 0;

    if (chunks != 1 || !chunk_addr || chunk_sz < (int)(req_bytes + 64U))
    {
        RscMgr_FreeMemSuiteUnlock_d8(suite, 0, 0);
        RscMgr_FreeMemSuite15_d8(suite, 0, 0);
        return 0;
    }

    raw_lv_suite = suite;
    raw_lv_dma_addr = (uint32_t)(uintptr_t)UNCACHEABLE((((uintptr_t)chunk_addr) + 63U) & ~((uintptr_t)63U));
    raw_info.buffer = (void *)CACHEABLE((uintptr_t)raw_lv_dma_addr);
    return 1;
}

void raw_set_preview_rect(int x, int y, int w, int h, int obey_info_bars)
{
    preview_rect_x = x;
    preview_rect_y = y;
    preview_rect_w = w;
    preview_rect_h = h;

    int top_margin = obey_info_bars ? 38 : 0;
    int bottom_margin = obey_info_bars ? 38 : 0;
    int lv_dx = BM2LV_DX(os.x_ex);
    int lv_dy = BM2LV_DY(os.y_ex - top_margin - bottom_margin);
    if (lv_dx > 0 && lv_dy > 0)
    {
        lv2raw.sx = (1024 * w) / lv_dx;
        lv2raw.sy = (1024 * h) / lv_dy;
        int x0_lv = BM2LV_X(os.x0);
        int y0_lv = BM2LV_Y(os.y0 + top_margin);
        lv2raw.tx = x - LV2RAW_DX(x0_lv);
        lv2raw.ty = y - LV2RAW_DY(y0_lv);
    }
}

void raw_force_aspect_ratio(int rx, int ry)
{
    if (rx == 0) rx = raw_capture_info.binning_x + raw_capture_info.skipping_x;
    if (ry == 0) ry = raw_capture_info.binning_y + raw_capture_info.skipping_y;
    if (rx <= 0 || ry <= 0 || lv2raw.sx <= 0 || lv2raw.sy <= 0)
    {
        return;
    }

    if (lv2raw.sy * ry < lv2raw.sx * rx)
    {
        lv2raw.sy = lv2raw.sx * rx / ry;
        int height = RAW2LV_DY(preview_rect_h);
        int offset = (BM2LV_DY(os.y_ex) - height) / 2;
        lv2raw.ty = preview_rect_y - LV2RAW_DY(os.y0) - LV2RAW_DY(offset);
    }
    else if (lv2raw.sx * rx < lv2raw.sy * ry)
    {
        lv2raw.sx = lv2raw.sy * ry / rx;
        int width = RAW2LV_DX(preview_rect_w);
        int offset = (vram_lv.width - width) / 2;
        lv2raw.tx = preview_rect_x - LV2RAW_DX(os.x0) - LV2RAW_DX(offset);
    }
}

void FAST raw_preview_fast_ex(void *raw_buffer, void *lv_buffer, int y1, int y2, int quality)
{
    (void)raw_buffer;
    (void)lv_buffer;
    (void)y1;
    (void)y2;
    (void)quality;
}

void raw_set_geometry(int width, int height, int skip_left, int skip_right, int skip_top, int skip_bottom)
{
    skip_left &= ~1;
    skip_right &= ~1;
    skip_top &= ~1;

    raw_info.width = width;
    raw_info.height = height;
    raw_info.bits_per_pixel = RAW_LV_BPP;
    raw_info.pitch = (width * RAW_LV_BPP) / 8;
    raw_info.frame_size = height * raw_info.pitch;
    raw_info.active_area.x1 = skip_left;
    raw_info.active_area.y1 = skip_top;
    raw_info.active_area.x2 = width - skip_right;
    raw_info.active_area.y2 = height - skip_bottom;
    raw_info.jpeg.x = 0;
    raw_info.jpeg.y = 0;
    raw_info.jpeg.width = width - skip_left - skip_right;
    raw_info.jpeg.height = height - skip_top - skip_bottom;

    /* Movie 2096x1164 (active 2008x1130) is native 16:9 square-pixel (1:1);
     * Stills LiveView 2096x838 (active 2008x804) is 3x5 vertically skipped (5/3). */
    if (height >= 1000)
    {
        raw_capture_info.binning_x = RAW_LV_SAMPLING_X;
        raw_capture_info.skipping_x = 0;
        raw_capture_info.binning_y = 1;
        raw_capture_info.skipping_y = RAW_LV_SAMPLING_X - 1;
    }
    else
    {
        raw_capture_info.binning_x = RAW_LV_SAMPLING_X;
        raw_capture_info.skipping_x = 0;
        raw_capture_info.binning_y = 1;
        raw_capture_info.skipping_y = RAW_LV_SAMPLING_Y - 1;
    }

    raw_set_preview_rect(skip_left, skip_top, raw_info.jpeg.width, raw_info.jpeg.height, 0);
}

int raw_update_params(void)
{
    if (!lv)
    {
        return 0;
    }

    /* If raw_lv_request() was already called and failed to allocate, report error */
    if (raw_lv_req_count > 0 && (!raw_lv_active || !raw_info.buffer))
    {
        return 0;
    }

    uint32_t w = 0, h = 0;
    raw_lv_get_dims(&w, &h);
    raw_set_geometry((int)w, (int)h, RAW_LV_SKIP_LEFT, RAW_LV_SKIP_RIGHT, RAW_LV_SKIP_TOP, RAW_LV_SKIP_BOTTOM);
    raw_info.black_level = RAW_LV_BLACK_LEVEL;
    raw_info.white_level = RAW_LV_WHITE_LEVEL;
    return 1;
}

static int raw_lv_is_movie_settled(uint32_t *out_w, uint32_t *out_h)
{
    if (!lv || !is_movie_mode())
    {
        return 0;
    }

    uint32_t now = (uint32_t)get_ms_clock();
    if (raw_lv_movie_enter_ms != 0U && (now - raw_lv_movie_enter_ms) < 700U)
    {
        return 0;
    }
    if (raw_lv_action_enter_ms != 0U && (now - raw_lv_action_enter_ms) < 400U)
    {
        return 0;
    }

    const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
    if (m[0x50 / 4] != 1U || m[0x4C / 4] != 1U || m[0x54 / 4] == 0U)
    {
        return 0;
    }

    uint32_t w = 0, h = 0;
    raw_lv_get_dims(&w, &h);
    if (h < 1000U)
    {
        return 0;
    }

    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    return 1;
}

void raw_lv_request(void)
{
    raw_lv_ensure_sems();
    if (raw_lv_sem)
    {
        take_semaphore(raw_lv_sem, 0);
    }

    if (raw_lv_active)
    {
        raw_lv_req_count++;
        if (raw_lv_sem)
        {
            give_semaphore(raw_lv_sem);
        }
        return;
    }

    uint32_t w = 0, h = 0;
    if (!raw_lv_is_movie_settled(&w, &h))
    {
        if (!raw_lv_defer_logged)
        {
            const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
            raw_lv_get_dims(&w, &h);
            raw_lv_defer_logged = 1;
            raw_d8_debug_log("[raw] raw_lv_request defer: t=%d mov_t=%d lv_t=%d w=%d h=%d m50=%d m4c=%d m54=%08x lv=%d mov=%d",
                             (int)get_ms_clock(), (int)raw_lv_movie_enter_ms, (int)raw_lv_action_enter_ms,
                             (int)w, (int)h, (int)m[0x50 / 4], (int)m[0x4C / 4], (uint32_t)m[0x54 / 4],
                             lv, is_movie_mode());
        }
        if (raw_lv_sem)
        {
            give_semaphore(raw_lv_sem);
        }
        return;
    }

    raw_lv_req_count++;
    uint32_t req_bytes = (w * h * 7U) / 4U;
    if (raw_lv_alloc_suite(req_bytes))
    {
        raw_set_geometry((int)w, (int)h, RAW_LV_SKIP_LEFT, RAW_LV_SKIP_RIGHT, RAW_LV_SKIP_TOP, RAW_LV_SKIP_BOTTOM);
        raw_info.black_level = RAW_LV_BLACK_LEVEL;
        raw_info.white_level = RAW_LV_WHITE_LEVEL;
        raw_lv_active = 1;
        raw_lv_defer_logged = 0;
    }
    const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
    raw_d8_debug_log("[raw] raw_lv_request: w=%d h=%d req=%d active=%d dma=%08x buf=%08x",
                     (int)w, (int)h, (int)req_bytes, raw_lv_active,
                     raw_lv_dma_addr, (uint32_t)(uintptr_t)raw_info.buffer);
    raw_d8_debug_log("[raw] m0=%d m10=%dx%d m18=%dx%d m20=%dx%d m28=%d",
                     (int)m[0], (int)m[0x10 / 4], (int)m[0x14 / 4],
                     (int)m[0x18 / 4], (int)m[0x1C / 4],
                     (int)m[0x20 / 4], (int)m[0x24 / 4], (int)m[0x28 / 4]);

    if (raw_lv_sem)
    {
        give_semaphore(raw_lv_sem);
    }
}

void raw_lv_release(void)
{
    raw_lv_ensure_sems();
    if (raw_lv_sem)
    {
        take_semaphore(raw_lv_sem, 0);
    }

    if (raw_lv_req_count > 0)
    {
        raw_lv_req_count--;
    }
    if (raw_lv_req_count == 0)
    {
        int had_suite = (raw_lv_suite != 0);
        raw_lv_active = 0;
        raw_lv_redirect_buf = 0;
        raw_lv_pending_dma = 0;
        for (int i = 0; i < 100 && raw_lv_in_capture; i++)
        {
            msleep(1);
        }
        raw_lv_stop_hw();
        raw_lv_free_suite();
        raw_d8_debug_log("[raw] raw_lv_release: had=%d lv=%d mov=%d t=%d",
                         had_suite, lv, is_movie_mode(), get_ms_clock());
    }

    if (raw_lv_sem)
    {
        give_semaphore(raw_lv_sem);
    }
}

void raw_lv_request_bpp(int bpp)
{
    (void)bpp;
}

void raw_lv_request_digital_gain(int gain)
{
    (void)gain;
}

int raw_lv_enabled(void)
{
    return raw_lv_active;
}

#ifdef CONFIG_RAW_LIVEVIEW
int raw_lv_is_enabled(void)
{
    return raw_lv_active;
}
#endif

void raw_lv_redirect_edmac(void *ptr)
{
    raw_lv_redirect_buf = ptr ? (void *)UNCACHEABLE(ptr) : 0;
}

int raw_lv_settings_still_valid(void)
{
    if (!lv || !raw_lv_active)
    {
        return 0;
    }
    uint32_t w = 0, h = 0;
    raw_lv_get_dims(&w, &h);
    return ((int)w == raw_info.width && (int)h == raw_info.height);
}

int raw_lv_dma_busy_for(void *ptr)
{
    if (!raw_lv_in_capture || !ptr)
    {
        return 0;
    }
    return raw_lv_active_dma == (uint32_t)(uintptr_t)UNCACHEABLE(ptr);
}

PROP_HANDLER(PROP_LV_MOVIE_SELECT)
{
    if (buf[0] != LVMS_ENABLE_MOVIE)
    {
        /* Halt new Mem1Path/EDMAC ch3 triggers before Canon tears down Movie LV */
        raw_lv_active = 0;
        raw_lv_redirect_buf = 0;
        raw_lv_pending_dma = 0;
        raw_lv_movie_enter_ms = 0U;
        raw_lv_defer_logged = 0;
    }
    else
    {
        raw_lv_movie_enter_ms = (uint32_t)get_ms_clock();
        raw_lv_defer_logged = 0;
    }
}

PROP_HANDLER(PROP_LV_ACTION)
{
    if (buf[0] != 0)
    {
        raw_lv_active = 0;
        raw_lv_redirect_buf = 0;
        raw_lv_pending_dma = 0;
        raw_lv_action_enter_ms = 0U;
        raw_lv_defer_logged = 0;
    }
    else
    {
        raw_lv_action_enter_ms = (uint32_t)get_ms_clock();
        raw_lv_defer_logged = 0;
    }
}

void FAST raw_lv_vsync(void)
{
    /* Strictly lightweight in EvfCapState / vsync_func() context:
     * latch next DMA buffer pointer and tick counter only;
     * raw_lv_capture_task executes EDMAC/SIO programming in task context. */
    if (!raw_lv_active || !lv || !is_movie_mode())
    {
        raw_lv_redirect_buf = 0;
        raw_lv_pending_dma = 0;
        return;
    }
    raw_lv_pending_dma = raw_lv_redirect_buf
                         ? (uint32_t)(uintptr_t)raw_lv_redirect_buf
                         : raw_lv_dma_addr;
    raw_lv_redirect_buf = 0;
    raw_lv_vsync_count++;
}

static void raw_lv_capture_task(void *unused)
{
    (void)unused;
    uint32_t last_vsync = raw_lv_vsync_count;

    TASK_LOOP
    {
        const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
        if (!raw_lv_active || !lv || !is_movie_mode() || raw_lv_diag_busy ||
            m[0x50 / 4] != 1U || m[0x4C / 4] != 1U || m[0x54 / 4] == 0U)
        {
            msleep(20);
            last_vsync = raw_lv_vsync_count;
            continue;
        }

        uint32_t cur_vsync = raw_lv_vsync_count;
        if (cur_vsync == last_vsync)
        {
            msleep(2);
            continue;
        }
        last_vsync = cur_vsync;

        uint32_t target = raw_lv_pending_dma ? raw_lv_pending_dma : raw_lv_dma_addr;
        if (!target || !raw_lv_active || !lv || !is_movie_mode() ||
            m[0x50 / 4] != 1U || m[0x4C / 4] != 1U || m[0x54 / 4] == 0U)
        {
            continue;
        }

        raw_lv_in_capture = 1;
        raw_lv_trigger_frame(target);

        if (raw_lv_hw_armed)
        {
            const volatile uint32_t *m = (const volatile uint32_t *)MEM1PATH_STRUCT_ADDR;
            uint32_t t0 = (uint32_t)get_ms_clock();
            while (raw_lv_active && lv && is_movie_mode() && !raw_lv_diag_busy && m[0x50 / 4] == 1U)
            {
                msleep(2);
                uint32_t c4_cur = *(volatile uint32_t *)(RAW_LV_EDMAC_CHANNEL_ADDR + 0xC4U);
                uint32_t ptr_cur = edmac_get_pointer(RAW_LV_EDMAC_CHANNEL);
                if (ptr_cur != target && (c4_cur & 0xC0U) == 0U)
                {
                    break;
                }
                if (raw_lv_vsync_count != last_vsync)
                {
                    break;
                }
                if (((uint32_t)get_ms_clock() - t0) >= 40U)
                {
                    break;
                }
            }

            raw_lv_stop_hw();
            raw_lv_captured_seq++;
        }
        raw_lv_in_capture = 0;
    }
}

void raw_set_dirty(void)
{
}

int get_dxo_dynamic_range(int raw_iso)
{
    int iso_rounded = COERCE((raw_iso + 3) / 8 * 8, 72, 72 + ((int)COUNT(raw_dynamic_ranges) - 1) * 8);
    int idx = COERCE((iso_rounded - 72) / 8, 0, (int)COUNT(raw_dynamic_ranges) - 1);
    return raw_dynamic_ranges[idx];
}

int FAST raw_get_pixel_ex(void *raw_buffer, int x, int y)
{
    if (!raw_buffer || x < 0 || y < 0 || x >= raw_info.width || y >= raw_info.height)
    {
        return 0;
    }

    const uint8_t *p = (const uint8_t *)raw_buffer + (y * raw_info.pitch) + ((x >> 2) * 7);
    int shift = (x & 3) * 14;
    uint64_t pack =
        ((uint64_t)p[0])       |
        ((uint64_t)p[1] << 8)  |
        ((uint64_t)p[2] << 16) |
        ((uint64_t)p[3] << 24) |
        ((uint64_t)p[4] << 32) |
        ((uint64_t)p[5] << 40) |
        ((uint64_t)p[6] << 48);

    return (int)((pack >> shift) & 0x3FFFULL);
}

int FAST raw_get_pixel(int x, int y)
{
    return raw_get_pixel_ex(raw_info.buffer, x, y);
}

#define SRM_D8_MAX_CHUNKS 8

struct srm_d8_req
{
    struct memSuite * volatile suite;
    struct semaphore *sem;
    volatile int timed_out;
};

static struct semaphore *srm_d8_lock = 0;
static struct semaphore *srm_d8_sem = 0;
static struct memSuite *srm_d8_outer_suite = 0;
static struct memSuite *srm_d8_rsc_suites[SRM_D8_MAX_CHUNKS];
static int srm_d8_rsc_count = 0;

static void srm_d8_ensure_sems(void)
{
    if (!srm_d8_lock)
    {
        srm_d8_lock = create_named_semaphore("srm_d8_lock", SEM_CREATE_UNLOCKED);
    }
    if (!srm_d8_sem)
    {
        srm_d8_sem = create_named_semaphore("srm_d8_sem", SEM_CREATE_LOCKED);
    }
}

static void srm_d8_cbr(void **dst_ptr, struct memSuite *suite)
{
    struct srm_d8_req *req = (struct srm_d8_req *)dst_ptr;
    if (!req)
    {
        return;
    }

    uint32_t old = cli();
    int expired = req->timed_out;
    if (!expired)
    {
        req->suite = suite;
    }
    sei(old);

    if (expired)
    {
        if (suite)
        {
            RscMgr_FreeMemSuiteUnlock_d8(suite, 0, 0);
            RscMgr_FreeMemSuite15_d8(suite, 0, 0);
        }
        free(req);
        return;
    }

    if (req->sem)
    {
        give_semaphore(req->sem);
    }
}

static struct memSuite *srm_d8_alloc_chunk(uint32_t bytes, void **out_addr, int *out_size)
{
    struct srm_d8_req *req = malloc(sizeof(struct srm_d8_req));
    if (!req)
    {
        return 0;
    }
    req->suite = 0;
    req->sem = srm_d8_sem;
    req->timed_out = 0;

    while (take_semaphore_now(srm_d8_sem) == 0) {}

    RscMgr_AllocMemSuite15_d8(bytes, srm_d8_cbr, (struct memSuite **)req, 4U);

    int err = take_semaphore(srm_d8_sem, 250);
    uint32_t old = cli();
    struct memSuite *rsc_suite = req->suite;
    if (err || !rsc_suite)
    {
        req->timed_out = 1;
        sei(old);
        /* req will be freed in srm_d8_cbr if it completes late */
        return 0;
    }
    sei(old);
    free(req);

    int chunks = GetNumberOfChunks(rsc_suite);
    struct memChunk *chunk = GetFirstChunkFromSuite(rsc_suite);
    int chunk_sz = chunk ? GetSizeOfMemoryChunk(chunk) : 0;
    void *chunk_addr = chunk ? GetMemoryAddressOfMemoryChunk(chunk) : 0;

    if (chunks != 1 || !chunk_addr || chunk_sz < (int)bytes)
    {
        RscMgr_FreeMemSuiteUnlock_d8(rsc_suite, 0, 0);
        RscMgr_FreeMemSuite15_d8(rsc_suite, 0, 0);
        return 0;
    }

    uintptr_t aligned = (((uintptr_t)chunk_addr) + 63U) & ~((uintptr_t)63U);
    int adj = (int)(aligned - (uintptr_t)chunk_addr);
    int usable = (chunk_sz - adj) & ~63;
    if (usable <= 0)
    {
        RscMgr_FreeMemSuiteUnlock_d8(rsc_suite, 0, 0);
        RscMgr_FreeMemSuite15_d8(rsc_suite, 0, 0);
        return 0;
    }

    /* Leave zero dirty/stale cached lines over newly claimed SRM chunk */
    dcache_clean_invalidate((uintptr_t)CACHEABLE(aligned), (size_t)usable);

    *out_addr = (void *)UNCACHEABLE(aligned);
    *out_size = usable;
    return rsc_suite;
}

struct memSuite *srm_malloc_suite(int num_requested_buffers)
{
    srm_d8_ensure_sems();
    if (!srm_d8_lock || !srm_d8_sem)
    {
        return 0;
    }

    take_semaphore(srm_d8_lock, 0);

    if (srm_d8_outer_suite)
    {
        struct memSuite *existing = srm_d8_outer_suite;
        give_semaphore(srm_d8_lock);
        return existing;
    }

    int target = (num_requested_buffers > 0 && num_requested_buffers < SRM_D8_MAX_CHUNKS)
                 ? num_requested_buffers
                 : SRM_D8_MAX_CHUNKS;

    uint32_t try_size = 8U * 1024U * 1024U;
    int dropped_to_4m = 0;

    for (int i = 0; i < target && srm_d8_rsc_count < SRM_D8_MAX_CHUNKS; i++)
    {
        void *caddr = 0;
        int csz = 0;
        struct memSuite *rsc = srm_d8_alloc_chunk(try_size, &caddr, &csz);
        if (!rsc && !dropped_to_4m)
        {
            dropped_to_4m = 1;
            try_size = 4U * 1024U * 1024U;
            rsc = srm_d8_alloc_chunk(try_size, &caddr, &csz);
        }
        if (!rsc)
        {
            break;
        }

        if (!srm_d8_outer_suite)
        {
            srm_d8_outer_suite = CreateMemorySuite(caddr, (size_t)csz, 0);
            if (!srm_d8_outer_suite)
            {
                RscMgr_FreeMemSuiteUnlock_d8(rsc, 0, 0);
                RscMgr_FreeMemSuite15_d8(rsc, 0, 0);
                break;
            }
        }
        else
        {
            struct memChunk *mc = CreateMemoryChunk(caddr, (size_t)csz, 0);
            if (!mc)
            {
                RscMgr_FreeMemSuiteUnlock_d8(rsc, 0, 0);
                RscMgr_FreeMemSuite15_d8(rsc, 0, 0);
                break;
            }
            AddMemoryChunk(srm_d8_outer_suite, mc);
        }

        srm_d8_rsc_suites[srm_d8_rsc_count++] = rsc;
    }

    struct memSuite *ret = srm_d8_outer_suite;
    raw_d8_debug_log("[raw] srm_malloc_suite(%d): chunks=%d total=%d suite=%08x",
                     num_requested_buffers, srm_d8_rsc_count,
                     ret ? (int)ret->size : 0, (uint32_t)(uintptr_t)ret);
    give_semaphore(srm_d8_lock);
    return ret;
}

void srm_free_suite(struct memSuite *suite)
{
    srm_d8_ensure_sems();
    if (!suite || !srm_d8_lock)
    {
        return;
    }

    take_semaphore(srm_d8_lock, 0);

    if (suite != srm_d8_outer_suite)
    {
        give_semaphore(srm_d8_lock);
        return;
    }

    /* Ensure raw_lv_capture_task is not still DMAing into any chunk of this suite */
    raw_lv_redirect_buf = 0;
    raw_lv_pending_dma = raw_lv_dma_addr;
    for (int i = 0; i < 100 && raw_lv_in_capture; i++)
    {
        msleep(1);
    }

    DeleteMemorySuite(srm_d8_outer_suite);
    srm_d8_outer_suite = 0;

    for (int i = 0; i < srm_d8_rsc_count; i++)
    {
        if (srm_d8_rsc_suites[i])
        {
            RscMgr_FreeMemSuiteUnlock_d8(srm_d8_rsc_suites[i], 0, 0);
            RscMgr_FreeMemSuite15_d8(srm_d8_rsc_suites[i], 0, 0);
            srm_d8_rsc_suites[i] = 0;
        }
    }
    raw_d8_debug_log("[raw] srm_free_suite: freed=%d lv=%d mov=%d t=%d",
                     srm_d8_rsc_count, lv, is_movie_mode(), get_ms_clock());
    srm_d8_rsc_count = 0;

    give_semaphore(srm_d8_lock);
}

static void raw_init(void *unused)
{
    (void)unused;
    raw_lv_ensure_sems();
    srm_d8_ensure_sems();
    if (!raw_lv_task_started)
    {
        raw_lv_task_started = 1;
        task_create("raw_lv_task", 0x16, 0x2000, raw_lv_capture_task, 0);
    }
}

INIT_FUNC("raw", raw_init);
