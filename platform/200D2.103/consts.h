/*
 * EOS 200D Mark II / 250D 1.0.3 (ModelId 0x80000436) constants
 * Stage 2: GUI + Ximr compositor constants verified from gang100.bin and log000.log.
 */

#define ROMBASEADDR                 0xE0000000

/* Verified via LEDCon (0xe0758400) -> LED_ON (0xe0093c50) / LED_OFF (0xe0093c6e)
 * -> GPIO write (0xe063b5e0 -> 0xe03e4904 -> 0xD0130000 + pin 0xD4) */
#define CARD_LED_ADDRESS            0xD01300D4
#define LEDON                       0x4D0002
#define LEDOFF                      0x4C0003

/* Verified in gang100.bin early boot (0xE0040000 .. 0xE00401DC) */
#define BR_DCACHE_CLN_1             0xE0040068  /* bl dcache_clean (0xe0637db0) */
#define BR_ICACHE_INV_1             0xE0040072  /* bl icache_invalidate (0xe0637e84) */
#define BR_DCACHE_CLN_2             0xE004009E  /* bl dcache_clean (0xe0637db0) */
#define BR_ICACHE_INV_2             0xE00400A8  /* bl icache_invalidate (0xe0637e84) */
#define BR_BR_CSTART                0xE00400BE  /* indirect branch to cstart via [0xe00400f8] */
#define BR_BZERO32                  0xE004014A  /* bl bzero32 (0xe05f1b3c) in cstart */
#define BR_CREATE_ITASK             0xE00401AC  /* bl create_init_task (0xe0651388) in cstart */

/* Covers firmware_entry (0xE0040000) through end of cstart literal pool (0xE00401E0) */
#define FIRMWARE_ENTRY_LEN          0x220

/* Verified in init_task / SysMem / DryOS IRQ & SGI dispatch */
#define MALLOC_STRUCT_ADDR          0x5E554
#define DRYOS_ASSERT_HANDLER        0x4000
#define DRYOS_SGI_HANDLERS_PTR      0x402C      /* [0xe038e100] + 4 in 0xe038dde4 */
#define DRYOS_IRQ_HANDLERS_PTR      0x5CD10     /* [0xe038e10c] in 0xe038dcf4 */

/* Verified in GuiMainTask (0xE004B034) */
#define GMT_FUNCTABLE               0xE09D51C8  /* [0xe004b418] */
#define GMT_NFUNCS                  7           /* 0xe004b038: 0x1c bytes; 0xe004b064: cmp r0, #7 */

/* Verified in SetGUIRequestMode (0xE05AD0D6): base 0x7680 + 0x64.
 * Calling SetGUIRequestMode(0x2003) stops LiveView, so leave Canon GUI
 * mode untouched when opening ML menu in LiveView (dedicated RGBA layer). */
#define CURRENT_GUI_MODE            (*(int *)0x76E4)
#define GUIMODE_PLAY                0x2002      /* 0xe05ad0e8 / 0xe05acfb8 */
#define GUIMODE_MENU                0x2003      /* 0xe05ad02e / 0xe05d6fb6 */
#define GUIMODE_ML_MENU             (lv ? 0 : GUIMODE_MENU)

/* Verified in DispOperator_PropertyMasterSetDisplayTurnOffOn (0xE03921D6):
 * 0x9EA4 + 0x80 + 0x30 = 0x9F54 (1 on TurnOn/MuteOnOSDOnly, 0 on MuteOn/TurnOff) */
#define DISPLAY_IS_ON               (*(int *)0x9F54)

/* Verified in XCM_GetContext (0xE0114CA0) and refreshVrmsSurface (0xE028D228):
 * XIMR_CONTEXT = XCM_GetContext(_pXCM, 0) = _pXCM + 0x10 */
#define XIMR_CONTEXT                ((*(uintptr_t *)0xFAB4) ? (void *)(*(uintptr_t *)0xFAB4 + 0x10) : (void *)0)

/* Safe Stage 2 compile-time values for subsystems not yet enabled (LV / MVR / EDMAC) */
extern int stage1_dummy_zero;
extern int winsys_bmp_dirty_bit_neg;
#define WINSYS_BMP_DIRTY_BIT_NEG    MEM(&winsys_bmp_dirty_bit_neg)

#define CANON_SHUTTER_RATING        100000
#define HALFSHUTTER_PRESSED         0
#define NUM_PICSTYLES               11
#define AUDIO_MONITORING_HEADPHONES_CONNECTED 0
#define INFO_BTN_NAME               "INFO"
#define Q_BTN_NAME                  "Q"
#define MIN_MSLEEP                  11
#define PLAY_MODE                   (gui_state == GUISTATE_PLAYMENU && CURRENT_GUI_MODE == GUIMODE_PLAY)
#define MENU_MODE                   (gui_state == GUISTATE_PLAYMENU && CURRENT_GUI_MODE == GUIMODE_MENU)
#define FOCUS_CONFIRMATION          0
#define LV_BOTTOM_BAR_DISPLAYED     0
#define FASTEST_SHUTTER_SPEED_RAW   160
#define MAX_AE_EV                   2
#define FLASH_MAX_EV                3
#define FLASH_MIN_EV                -10
#define COLOR_FG_NONLV              80
#define AF_BTN_HALFSHUTTER          0
#define AF_BTN_STAR                 2

/* Verified in gang100.bin smemShowFix (0xE01B68CC..0xE01B68EE) & log000.log ("0x7f422000")
 * and DISP_GetImageAddress (0xE057898C -> 0xE00EB50C: ptr [0x9E70] + 0xA4/0xAC/0xB4).
 * Panel dimensions verified in DispDeviceCtrlPanel (0xE01457BC): 0x2E0 (736) buffer width,
 * 0x2D0 x 0x1E0 (720x480) visible area. LvInfoToggle index lives at 0x1401C (0xE069C8DC). */
#define YUV422_LV_BUFFER_1          0x7F422000
#define YUV422_LV_BUFFER_2          0x7F816800
#define YUV422_LV_BUFFER_3          0x7FC0B000

#define DISP_VRAM_STRUCT_PTR        (*(unsigned int *)0x9E70)
#define DV_DISP_TYPE                (DISP_VRAM_STRUCT_PTR ? *((unsigned int *)(DISP_VRAM_STRUCT_PTR + 0xC)) : 0)
#define DV_VRAM_LINE                (DISP_VRAM_STRUCT_PTR ? *((unsigned int *)(DISP_VRAM_STRUCT_PTR + 0xA4)) : 0)
#define DV_VRAM_PANEL               (DISP_VRAM_STRUCT_PTR ? *((unsigned int *)(DISP_VRAM_STRUCT_PTR + 0xAC)) : 0)
#define DV_VRAM_EVF                 (DISP_VRAM_STRUCT_PTR ? *((unsigned int *)(DISP_VRAM_STRUCT_PTR + 0xB4)) : 0)

#define YUV422_LV_BUFFER_DISPLAY_ADDR DV_VRAM_PANEL
#define YUV422_LV_PITCH             736
#define YUV422_HD_BUFFER_DMA_ADDR   0
#define IMGPLAY_ZOOM_LEVEL_ADDR     ((uintptr_t)&stage1_dummy_zero)

#define LVAE_STRUCT                 ((uintptr_t)&stage1_dummy_zero)
#define CONTROL_BV                  0
#define CONTROL_BV_TV               0
#define CONTROL_BV_AV               0
#define CONTROL_BV_ISO              0
#define CONTROL_BV_ZERO             0
#define LVAE_DISP_GAIN              0
#define LVAE_MOV_M_CTRL             0

#define MVR_190_STRUCT              (*(void **)0x8304) /* MVR_Initialize 0xe06fc068 */
#define div_maybe(a,b)              ((a)/(b))
#define MVR_BUFFER_USAGE            (MVR_190_STRUCT ? MEM(0x22DC + (uintptr_t)MVR_190_STRUCT) : 0U) /* BufferUsageCBR @ 0xe07c4b68 */
#define MVR_FRAME_NUMBER            (MVR_190_STRUCT ? *(int *)(0x2074 + (uintptr_t)MVR_190_STRUCT) : 0) /* 0xe07c8c28 */
#define MVR_BYTES_WRITTEN           (MVR_190_STRUCT ? MEM(0x2170 + (uintptr_t)MVR_190_STRUCT) : 0)      /* CurrentFileSize @ 0xe06f9d22 */

#define GUIMODE_WB                  5
#define GUIMODE_FOCUS_MODE          9
#define GUIMODE_DRIVE_MODE          8
#define GUIMODE_PICTURE_STYLE       4
#define GUIMODE_Q_UNAVI             0x18
#define GUIMODE_FLASH_AE            0x22
#define GUIMODE_PICQ                6

/* Stage 7: DIGIC 8 EDMAC & LiveView RAW (verified in gang100.bin Engine::Edmac.c & Mem1Path.c) */
#define EDMAC_CHANNEL_TABLE         0xE103D860U /* 77 entries of { uint32_t mmio_base; uint32_t caps_flags; } */
#define NUM_EDMAC_CHANNELS          77
#define RAW_LV_EDMAC_CHANNEL        3           /* Mem1Path LV RAW write channel (0xD0420200, conn 5) */
#define RAW_LV_EDMAC_CHANNEL_ADDR   0xD0420200U /* EDMAC_CHANNEL_TABLE[3].mmio_base */
#define MEM1PATH_STRUCT_ADDR        0x00017CFCU /* LiveViewDrive::Mem1Path.c control block */
#define RAW_LV_BUFFER_ADDR          (*(volatile uint32_t *)(MEM1PATH_STRUCT_ADDR + 0x58U)) /* 0x17D54 */
#define RAW_LV_WIDTH                (*(volatile uint32_t *)(MEM1PATH_STRUCT_ADDR + 0x10U)) /* 0x17D0C */
#define RAW_LV_HEIGHT               (*(volatile uint32_t *)(MEM1PATH_STRUCT_ADDR + 0x14U)) /* 0x17D10 */

/* Verified from captured lv_raw.mmr on 200D2 1.0.3: 14-bit LE packed (7B = 4 Bayer pixels) */
#define RAW_LV_BPP                  14
#define RAW_LV_DEFAULT_WIDTH        2096
#define RAW_LV_DEFAULT_HEIGHT       838
#define RAW_LV_PITCH                ((RAW_LV_DEFAULT_WIDTH * RAW_LV_BPP) / 8) /* 3668 bytes */
#define RAW_LV_FRAME_SIZE           (RAW_LV_PITCH * RAW_LV_DEFAULT_HEIGHT)    /* 3073784 bytes */
#define RAW_LV_SKIP_LEFT            88
#define RAW_LV_SKIP_TOP             34
#define RAW_LV_SKIP_RIGHT           0
#define RAW_LV_SKIP_BOTTOM          0
#define RAW_LV_ACTIVE_X             RAW_LV_SKIP_LEFT
#define RAW_LV_ACTIVE_Y             RAW_LV_SKIP_TOP
#define RAW_LV_ACTIVE_WIDTH         (RAW_LV_DEFAULT_WIDTH - RAW_LV_SKIP_LEFT - RAW_LV_SKIP_RIGHT)   /* 2008 */
#define RAW_LV_ACTIVE_HEIGHT        (RAW_LV_DEFAULT_HEIGHT - RAW_LV_SKIP_TOP - RAW_LV_SKIP_BOTTOM)  /* 804 */
#define RAW_LV_BLACK_LEVEL          2048
#define RAW_LV_WHITE_LEVEL          16383
#define RAW_LV_CFA_PATTERN          0x02010100 /* RGGB */
#define RAW_LV_SAMPLING_X           3          /* 3x5 sensor sampling (5/3 vertical stretch for 3:2) */
#define RAW_LV_SAMPLING_Y           5
