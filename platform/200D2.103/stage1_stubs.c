/**
 * Non-ROM Stage 2 safe no-op placeholders for EOS 200D Mark II / 250D (1.0.3).
 *
 * Stage 2 enables real GuiMainTask button interception and Ximr RGBA menu output
 * via verified ROM stubs in stubs.S while keeping SRM, LiveView, EDMAC, and
 * property writes safely disabled/no-op until Stage 3.
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

int stage1_dummy_zero = 0;
int winsys_bmp_dirty_bit_neg = 0;

/* Missing-from-Stage-2 data objects (unused in FEATURE_VRAM_RGBA / LV-disabled build) */
uint8_t bmp_vram_info[64] = {0};
void *PlayMovieGuideApp_dialog = 0;
char additional_version[] = "1.0.3";

/* Task / timer / RTC non-critical placeholders (until Stage 3 verification) */
int _get_task_info_by_id(int a, void *b) { (void)a; (void)b; return -1; }
int SetHPTimerNextTick(int a, int b, void *c, void *d, int e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
int SetHPTimerAfterNow(int a, void *b, void *c, int d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int SetTimerAfter(int a, void *b, void *c, int d) { (void)a; (void)b; (void)c; (void)d; return 0; }
void CancelTimer(int a) { (void)a; }
int StartDateTimer(void) { return 0; }
void CancelDateTimer(void) {}
void _LoadCalendarFromRTC(void *tm, int a, int b, int c)
{
    if (tm) memset(tm, 0, 36);
    (void)a; (void)b; (void)c;
}
void dump_file(const char *name, uint32_t addr, uint32_t size) { (void)name; (void)addr; (void)size; }

/* SRM / MemorySuite placeholders (Stage 2 keeps CONFIG_MEMORY_SRM_NOT_WORKING) */
void *AllocateMemoryResource(size_t s, void (*cb)(void*, void*), void *arg, int d) { (void)s; (void)cb; (void)arg; (void)d; return 0; }
void *AllocateContinuousMemoryResource(size_t s, void (*cb)(void*, void*), void *arg, int d) { (void)s; (void)cb; (void)arg; (void)d; return 0; }
void FreeMemoryResource(void *p, int a, int b) { (void)p; (void)a; (void)b; }
void *CreateMemorySuite(uint32_t a, size_t b, uint32_t c) { (void)a; (void)b; (void)c; return 0; }
void DeleteMemorySuite(void *s) { (void)s; }
void *CreateMemoryChunk(uint32_t a, size_t b, uint32_t c, uint32_t d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int AddMemoryChunk(void *s, void *c) { (void)s; (void)c; return -1; }
void *GetFirstChunkFromSuite(void *s) { (void)s; return 0; }
void *GetNextMemoryChunk(void *s, void *c) { (void)s; (void)c; return 0; }
uint32_t GetMemoryAddressOfMemoryChunk(void *c) { (void)c; return 0; }
int ConcatMemorySuite(void *dst, void *src) { (void)dst; (void)src; return -1; }

/* Safe read-only / denied property & Stage 3+ dialog stubs */
void dialog_set_property_str(void *d, int p, const char *s) { (void)d; (void)p; (void)s; }
void _prop_cleanup(void *a, void *b) { (void)a; (void)b; }
void prop_register_slave(unsigned *props, int count, void *h1, void *h2, void *h3) { (void)props; (void)count; (void)h1; (void)h2; (void)h3; }
int _prop_request_change(unsigned p, const void *d, size_t len) { (void)p; (void)d; (void)len; return 0; }
void PlayMovieGuideApp_handler(void) {}
void GUI_SetImgComposition(int a) { (void)a; }

/* Safe Stage 2 data helper for disabled subsystems */
int disp_profiles_0 = 0;

int get_task_info_by_id(int unknown_flag, int task_id, void *task_attr)
{
    (void)unknown_flag; (void)task_id; (void)task_attr;
    return -1;
}
void LoadCalendarFromRTC(void *tm)
{
    if (tm) memset(tm, 0, 36);
}

/* Stage 2 no-ops for disabled zebra / audio / engio / lvinfo subsystems */
void bvram_mirror_init(void) {}
uint8_t *get_bvram_mirror(void) { return 0; }
void crop_set_dirty(int a) { (void)a; }
int digic_zoom_overlay_enabled(void) { return 0; }
int get_disp_mode(void) { return 0; }
int get_global_draw(void) { return 0; }
int get_global_draw_setting(void) { return 0; }
int histogram_or_small_waveform_enabled(void) { return 0; }
void lens_display_set_dirty(void) {}
int liveview_display_idle(void) { return 0; }
int lv_luma_is_accurate(void) { return 0; }
int should_draw_bottom_graphs(void) { return 0; }
int should_draw_zoom_overlay(void) { return 0; }
void update_disp_mode_bits_from_params(void) {}
int zebra_should_run(void) { return 0; }
int sound_recording_enabled(void) { return 0; }
void _EngDrvOut(uint32_t reg, uint32_t val) { (void)reg; (void)val; }
void _engio_write(uint32_t *reg_list) { (void)reg_list; }
uint32_t shamem_read(uint32_t addr) { (void)addr; return 0; }
