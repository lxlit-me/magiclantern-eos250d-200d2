/**
 * Camera internals for Canon EOS 200D Mark II / 250D 1.0.3 (ModelId 0x80000436)
 * Stage 2: DIGIC VIII Ximr GUI + GuiMainTask bring-up (LV/EDMAC/properties still disabled).
 */

#ifndef _PLATFORM_INTERNALS_H_
#define _PLATFORM_INTERNALS_H_

/** This camera has a DIGIC VIII chip */
#define CONFIG_DIGIC_VIII

/** DIGIC 8 does not have bitmap font in ROM */
#define CONFIG_NO_BFNT

/** Disable SRM during Stage 1 bring-up */
#define CONFIG_MEMORY_SRM_NOT_WORKING

/** Verified DryOS kernel struct versions (from cstart / task_trampoline / MALLOC_STRUCT) */
#define CONFIG_TASK_STRUCT_V2_SMP
#define CONFIG_TASK_ATTR_STRUCT_V5
#define CONFIG_MALLOC_STRUCT_V2

/** Stage 5: LiveView YUV422 overlays enabled (EDMAC / MVR / RAW remain disabled) */
#define CONFIG_LIVEVIEW

/** Like EOS 200D, the 250D uses the top Movie switch (PROP_LV_MOVIE_SELECT) rather than a dedicated mode-dial Movie position */
#define CONFIG_NO_DEDICATED_MOVIE_MODE

/** DIGIC 8 uses signed Code768 exposure units (768 units/stop) for Tv/Av (2B) and ISO (4B) */
#define CONFIG_EXPO_CODE768

/** Enable StateObject hooks (EVF_STATE at 0x8640) & readout-done sync (input 5, state 5) */
#define CONFIG_STATE_OBJECT_HOOKS
#define CONFIG_EVF_STATE_SYNC

/** Stage 7: DIGIC 8 EDMAC 77-channel table (0xE103D860); raw_lv uses Mem1Path ch3 */
#define CONFIG_EDMAC_NUM_CHANNELS   77

#endif /* _PLATFORM_INTERNALS_H_ */
