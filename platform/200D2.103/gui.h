#ifndef _cameraspecific_gui_h_
#define _cameraspecific_gui_h_

/**
 * Verified button event codes for Canon EOS 200D Mark II / 250D (1.0.3).
 * Every physical switch callback in gang100.bin (0xE00459E0 .. 0xE00468BC)
 * tail-calls 0xE075C4C8 -> 0xE075C518 -> gui_enqueue_message(0, event_id, 0, arg),
 * putting event_id directly into event->param in GuiMainTask.
 */

/* D-Pad (Cross keys) */
#define BGMT_PRESS_UP               0x3B    /* SwCrossUp_Button[1]    @ 0xe0046676 */
#define BGMT_UNPRESS_UP             0x3C    /* SwCrossUp_Button[0]    @ 0xe0046664 */
#define BGMT_PRESS_DOWN             0x3D    /* SwCrossDown_Button[1]  @ 0xe0046644 */
#define BGMT_UNPRESS_DOWN           0x3E    /* SwCrossDown_Button[0]  @ 0xe0046420 */
#define BGMT_PRESS_LEFT             0x39    /* SwCrossLeft_Button[1]  @ 0xe00463ce */
#define BGMT_UNPRESS_LEFT           0x3A    /* SwCrossLeft_Button[0]  @ 0xe00463bc */
#define BGMT_PRESS_RIGHT            0x37    /* SwCrossRight_Button[1] @ 0xe0046400 */
#define BGMT_UNPRESS_RIGHT          0x38    /* SwCrossRight_Button[0] @ 0xe00463ee */

/* Navigation / Action buttons */
#define BGMT_PRESS_SET              0x06    /* SwSET_Button[1]   @ 0xe004639c */
#define BGMT_UNPRESS_SET            0x07    /* SwSET_Button[0]   @ 0xe004638a */
#define BGMT_MENU                   0x08    /* SwMENU_Button[1]  @ 0xe0046338 */
#define BGMT_UNPRESS_MENU           0x09    /* SwMENU_Button[0]  @ 0xe0046326 */
#define BGMT_INFO                   0x0A    /* SwINFO_Button[1]  @ 0xe00466a8 */
#define BGMT_UNPRESS_INFO           0x0B    /* SwINFO_Button[0]  @ 0xe0046696 */
#define BGMT_PRESS_DISP             0x0C    /* SwDisp_Button[1]  @ 0xe0045cd2 */
#define BGMT_UNPRESS_DISP           0x0D    /* SwDisp_Button[0]  @ 0xe0045cc6 */
#define BGMT_PLAY                   0x0E    /* SwPlay_Button[1]  @ 0xe004636a (log000: 0x1000000f) */
#define BGMT_UNPRESS_PLAY           0x0F    /* SwPlay_Button[0]  @ 0xe0046358 */
#define BGMT_TRASH                  0x10    /* SwErase_Button[1] @ 0xe00462ce */

#define BGMT_PRESS_ZOOM_OUT         0x15    /* SwZoomLeverWide[1] @ 0xe0046212 */
#define BGMT_UNPRESS_ZOOM_OUT       0x16    /* SwZoomLeverWide[0] @ 0xe0046200 */
#define BGMT_PRESS_ZOOM_IN          0x13    /* SwZoomLeverTele[1] @ 0xe0046244 */
#define BGMT_UNPRESS_ZOOM_IN        0x14    /* SwZoomLeverTele[0] @ 0xe0046232 */

#define BGMT_Q                      0x26    /* SwUNAVI_Button[1] @ 0xe0045c22 */
#define BGMT_UNPRESS_Q              0x27    /* SwUNAVI_Button[0] @ 0xe0045c16 */
#define BGMT_LV                     0x28    /* SwLvMovieStart[1] @ 0xe0046278 */
#define BGMT_UNPRESS_LV             0x29    /* SwLvMovieStart[0] @ 0xe0046266 */

/* Dials */
#define BGMT_WHEEL_UP               0x00    /* SwSub_Dial (< 0)  @ 0xe004675a */
#define BGMT_WHEEL_DOWN             0x01    /* SwSub_Dial (> 0)  @ 0xe0046764 */
#define BGMT_WHEEL_LEFT             0x04    /* SwMain_Dial (< 0) @ 0xe004678a */
#define BGMT_WHEEL_RIGHT            0x05    /* SwMain_Dial (> 0) @ 0xe0046794 */

/* Unassigned / non-present movie buttons */
#define BGMT_PRESS_HALFSHUTTER      0x2C    /* pReplyResultSw1CBR @ 0xe004b3ae */
#define BGMT_FLASH_MOVIE            0x77
#define BGMT_PRESS_FLASH_MOVIE      0x77
#define BGMT_UNPRESS_FLASH_MOVIE    0x77
#define BGMT_ISO_MOVIE              0x77
#define BGMT_PRESS_ISO_MOVIE        0x77
#define BGMT_UNPRESS_ISO_MOVIE      0x77

/* GMT commands verified in gui_massive_event_loop (0xE040FE44) / GMT_FUNCTABLE */
#define GMT_OLC_INFO_CHANGED        0x62
#define GMT_GUICMD_OPEN_SLOT_COVER  0xAA    /* SwCardCoverSw[0] @ 0xe0046858 */
#define GMT_GUICMD_LOCK_OFF         0xA8    /* GUICMD_LOCK_OFF  @ 0xe0411454 / SwLockSw[0] */
#define GMT_GUICMD_START_AS_CHECK   0xB0    /* GUICMD_START_AS_CHECK @ 0xe04114a8 */

#define BTN_ZEBRAS_FOR_PLAYBACK     BGMT_PLAY
#define BTN_ZEBRAS_FOR_PLAYBACK_NAME "PLAY"

#endif
