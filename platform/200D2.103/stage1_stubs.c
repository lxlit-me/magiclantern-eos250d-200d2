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
/* SRM placeholders (CONFIG_MEMORY_SRM_NOT_WORKING stays enabled; PackMem/ResLock resolved via ROM stubs.S) */
void *AllocateMemoryResource(size_t s, void (*cb)(void*, void*), void *arg, int d) { (void)s; (void)cb; (void)arg; (void)d; return 0; }
void *AllocateContinuousMemoryResource(size_t s, void (*cb)(void*, void*), void *arg, int d) { (void)s; (void)cb; (void)arg; (void)d; return 0; }
void FreeMemoryResource(void *p, int a, int b) { (void)p; (void)a; (void)b; }

/* Safe Stage 3+ dialog placeholders (property write stub now resolved via ROM stubs.S) */
void dialog_set_property_str(void *d, int p, const char *s) { (void)d; (void)p; (void)s; }
void PlayMovieGuideApp_handler(void) {}
void GUI_SetImgComposition(int a) { (void)a; }

/* Safe Stage 2 data helper for disabled FEATURE_EXPO_OVERRIDE */
int bv_auto = 0;

int get_task_info_by_id(int unknown_flag, int task_id, void *task_attr)
{
    (void)unknown_flag; (void)task_id; (void)task_attr;
    return -1;
}
void LoadCalendarFromRTC(void *tm)
{
    if (tm) memset(tm, 0, 36);
}

/* Stage 6: remaining no-ops for screenshot & low-level engio (audio & bitrate are now linked) */
int take_screenshot(char *filename, uint32_t mode) { (void)filename; (void)mode; return 0; }
void _EngDrvOut(uint32_t reg, uint32_t val) { (void)reg; (void)val; }
void _engio_write(uint32_t *reg_list) { (void)reg_list; }
uint32_t shamem_read(uint32_t addr) { (void)addr; return 0; }

/* Stage 7b: safe minimal picstyle & memory-patch stubs for mlv_lite.mo linking */
const char *picstyle_get_current_name(void) { return "Standard"; }
int picstyle_get_current_sharpness(void) { return 3; }
int picstyle_get_current_contrast(void) { return 0; }
int picstyle_get_current_saturation(void) { return 0; }
int picstyle_get_current_color_tone(void) { return 0; }

struct patch;
int apply_patches(struct patch *patches, uint32_t count) { (void)patches; (void)count; return 0; }
int unpatch_memory(uintptr_t addr) { (void)addr; return 0; }
