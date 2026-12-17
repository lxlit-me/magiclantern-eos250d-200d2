/**
 * Magic Lantern stubs for Canon EOS 200D Mark II / 250D, Firmware 1.0.3
 * ModelId: 0x80000436 | FIR: CCF20103.FIR | ROMBASEADDR: 0xE0000000
 *
 * STRICT VERIFICATION POLICY (Stage 1):
 * Every single address in this file has been verified directly against
 * D:\Code\ML\dumps\gang100.bin (disassembly, callers, DryOS strings, EventProcs)
 * and D:\Code\ML\dumps\log000.log. No guessed or unverified addresses.
 * All Thumb functions use THUMB_FN(...) which enforces bit 0 (+1).
 */

#include <stub.h>

/** Early boot & cache control (0xE0040000 .. 0xE0040260) **/
NSTUB(MAIN_FIRMWARE_ADDR, firmware_entry)     /* 0xE0040000; vector [0xe0835ce0]=0xe0040001 */
THUMB_FN(0xE00400FC, cstart)                  /* indirect jump from 0xE00400BE via [0xe00400f8]=0xe0040035 -> b.w 0xe00400fc */
THUMB_FN(0xE05F1B3C, bzero32)                 /* 0xE004014A: bl 0xe05f1b3c */
THUMB_FN(0xE0651388, create_init_task)        /* 0xE00401AC: bl 0xe0651388 */
THUMB_FN(0xE0040224, init_task)               /* [0xe00401dc]=0xe0040225; "/_term", "USER_MEM size checking", "dmSetup" */
THUMB_FN(0xE0637DB0, dcache_clean)            /* 0xE0040068 & 0xE004009E: bl 0xe0637db0 (mcr p15 c7,c10,1) */
THUMB_FN(0xE0637E14, dcache_clean_invalidate) /* System::Cache: mcr p15 c7,c14,1 + L2 sync */
THUMB_FN(0xE0637E84, icache_invalidate)       /* 0xE0040072 & 0xE00400A8: bl 0xe0637e84 (mcr p15 c7,c5,1) */

/** Tasks, scheduling & interrupts **/
DATA_PTR(    0x1010, current_interrupt)       /* 0xE038DD2C: str r5, [0x1000, #0x10] in IRQ dispatcher 0xe038dcf4 */
DATA_PTR(    0x1028, current_task)            /* 0xE00E3B96: ldr r4, [0x1000, #0x28] in task_trampoline */
DATA_PTR(    0x40CC, task_max)                /* [0xe0048498] task_max */
DATA_PTR(    0x410C, task_dispatch_hook)      /* [0xe03e1e24]; CONFIG_NEW_DRYOS_TASK_HOOKS signature */
THUMB_FN(0xE00E3B90, task_trampoline)         /* [0xe00e3e8c]=0xe00e3b91 */
THUMB_FN(0xE065379E, task_create)             /* "SystemIF::KerTask.c" */
THUMB_FN(0xE06539B6, task_create_ex)          /* "SystemIF::KerTask.c" */
THUMB_FN(0xE05DB67E, msleep)                  /* "SleepTask" in SystemIF::KerSys.c (verified via Retry FIO_RemoveFile) */
THUMB_FN(0xE02035D4, cli_spin_lock)           /* CPSID I + ldrex/strex spinlock */

/** File I/O (Storage::Storage.c, verified against strings & log000.log line numbers) **/
THUMB_FN(0xE05CBE3C, _FIO_OpenFile)           /* "Open", L:281 (0x119) -> calls 0xe00e5954 */
THUMB_FN(0xE05CBEEE, _FIO_CreateFile)         /* "Create", L:316 (0x13c) -> calls 0xe00e5a94 w/ mode 0x301 */
THUMB_FN(0xE05CC22E, _FIO_RemoveFile)         /* "Remove" */
THUMB_FN(0xE05CC2C6, _FIO_ReadFile)           /* "Read" */
THUMB_FN(0xE05CC3A0, FIO_SeekSkipFile)        /* "Search" */
THUMB_FN(0xE05CC45E, _FIO_WriteFile)          /* "Write", L:500 (0x1f4) */
THUMB_FN(0xE05CC672, FIO_CloseFile)           /* "Close", L:589 (0x24d) */
THUMB_FN(0xE05CC80C, _FIO_GetFileSize64)      /* "AcqSize", L:674 (0x2a2) */
THUMB_FN(0xE05CD26E, _FIO_RenameFile)         /* "Rename" */
THUMB_FN(0xE05CD6E2, _FIO_CreateDirectory)    /* "CreateDir" */
THUMB_FN(0xE05CD8C6, FIO_Flush)               /* "Flush" */
THUMB_FN(0xE05CDB50, _FIO_FindFirstEx)        /* "FirstEnt", L:1376 (0x560) */
THUMB_FN(0xE05CDC46, FIO_FindNextEx)          /* "NextEnt" */
THUMB_FN(0xE05CDD08, FIO_FindClose)           /* "CloseEnt", L:1465 (0x5b9) */

/** Memory allocation (note: symbols_200D2_103.json ep_AllocateMemory/ep_FreeMemory are shifted; verified via callers) **/
THUMB_FN(0xE05DBDB4, _AllocateMemory)         /* callers 0xe05ec1bc/0xe05d828a, +0x1b8 before _FreeMemory */
THUMB_FN(0xE05DBF6C, _FreeMemory)             /* callers 0xe05ec1c2/0xe05d82aa */
THUMB_FN(0xE05DBC12, GetSizeOfMaxRegion)      /* SysMem max region */
THUMB_FN(0xE05DBC3E, GetMemoryInformation)    /* SysMem info */
THUMB_FN(0xE05DB814, _alloc_dma_memory)       /* DMA pool alloc */
THUMB_FN(0xE05DB848, _free_dma_memory)        /* DMA pool free */
THUMB_FN(0xE06517E2, _malloc)                 /* Kernel malloc */
THUMB_FN(0xE065181A, _free)                   /* Kernel free */
THUMB_FN(0xE0837598, malloc_info)             /* malloc stats */
THUMB_FN(0xE0837630, sysmem_info)             /* sysmem stats */
THUMB_FN(0xE080CCD4, memmap_info)             /* memmap stats */
THUMB_FN(0xE01B67D0, smemShowFix)             /* EventProc ptr [0xe154d4a0]=0xe01b67d1 */

/** Semaphores & recursive locks **/
THUMB_FN(0xE05F08A8, create_named_semaphore)  /* "SystemIF::KerSem.c" */
THUMB_FN(0xE05F0974, take_semaphore_now)      /* "SystemIF::KerSem.c" */
THUMB_FN(0xE05F09A4, take_semaphore)          /* "SystemIF::KerSem.c" */
THUMB_FN(0xE05F0A1E, give_semaphore)          /* "SystemIF::KerSem.c" */
THUMB_FN(0xE05C43E4, AcquireRecursiveLock)    /* "KerRLock.c" */
THUMB_FN(0xE05C44AE, ReleaseRecursiveLock)    /* "KerRLock.c" */
THUMB_FN(0xE05C450E, CreateRecursiveLock)     /* "KerRLock.c" (wrapped at 0xE05ECA92) */

/** Debug, UART, EventProcs, vsnprintf **/
THUMB_FN(0xE05F0C40, DryosDebugMsg)           /* DryOS debug message logger */
DATA_PTR(    0x4F24, dm_names)                /* DebugMsg module names table */
THUMB_FN(0xE05F0D78, dm_set_print_level)      /* DebugMsg print level */
THUMB_FN(0xE05F0DA0, dm_set_store_level)      /* DebugMsg store level */
THUMB_FN(0xE05D9E38, uart_printf)             /* UART printf */
THUMB_FN(0xE066B8B4, debug_assert)            /* DryOS assert handler (reads 0x4000) */
THUMB_FN(0xE006C828, vsnprintf)               /* LogFile_printf -> 0xe006d35e -> bl 0xe006c828 */
THUMB_FN(0xE05EC344, call)                    /* ExecuteEventProcedure ([0xe00526c4..]=0xe05ec345) */

/** Message queues & storage device (SystemIF::KerQueue.c / Get StgDev) **/
THUMB_FN(0xE05D08E8, msg_queue_create)        /* SystemIF::KerQueue.c; wrapped by 0xe05eca10 */
THUMB_FN(0xE05D09AC, msg_queue_receive)       /* SystemIF::KerQueue.c; called by LEDCon 0xe0758230 */
THUMB_FN(0xE05D0B0A, msg_queue_post)          /* SystemIF::KerQueue.c TryPostMessageQueue */
THUMB_FN(0xE05D0B40, msg_queue_count)         /* SystemIF::KerQueue.c GetQueueInfo -> count */
DATA_PTR(    0x5EE8, sd_device)               /* 0x5EB0 + 0x38 from 0xE00952E2 ("Get StgDev:%d") */

/** GUI & WindowSystem / CtrlMan (verified against gang100.bin & log000.log) **/
THUMB_FN(0xE004B034, gui_main_task)           /* [0xe004b474]=0xe004b035; "GuiMainTask" */
DATA_PTR(    0x51F4, gui_main_struct)         /* [0xe004b41c]; +0x04=counter, +0x1c=msg_queue */
DATA_PTR(    0xF950, gui_task_list)           /* [0xe077d890] in WindowSystem::CtrlMan.c */
THUMB_FN(0xE059DC10, gui_init_end)            /* "EndGuiInit: Not Init GuiLock", called at 0xe004b040 */
THUMB_FN(0xE004B16A, gui_enqueue_message)     /* "GUI::GUI.c", "warning! QueueLength=%d" */
THUMB_FN(0xE040FE44, gui_massive_event_loop)  /* GMT_FUNCTABLE[0] tail call @ 0xe004b906 */
THUMB_FN(0xE0411C70, gui_change_mode)         /* GMT_FUNCTABLE[1] tail call @ 0xe004b97c */
THUMB_FN(0xE077D7AC, ctrlman_dispatch_event)  /* WindowSystem::CtrlMan.c */
THUMB_FN(0xE05AD0D6, SetGUIRequestMode)       /* "SetGUIRequestMode(0x%08x)" */

/** Dialogs & App Handlers (verified via WindowSystem::Dialog.c & Start* callers) **/
THUMB_FN(0xE05D2358, dialog_redraw)           /* WindowSystem::Dialog.c L:0x2e0 -> 0xe05d04b0 */
THUMB_FN(0xE05D22DA, WINSYS_CreateDialogBox)  /* thin wrapper calling 0xe05d20aa */
THUMB_FN(0xE05D20AA, WINSYS_CreateDialogBox_wrapper) /* WindowSystem::Dialog.c alloc 0x128 */
DATA_PTR(    0xE120, PlayMain_dialog)         /* 0xe0594110 + 0x10 in StartPlayMainForQuickReview */
THUMB_FN(0xE0592036, PlayMain_handler)        /* [0xe05941ec]=0xe0592037 */
DATA_PTR(   0x1D4A8, ShootOlcApp_dialog)      /* (0x1d4ac - 8) + 4 in StartShootOlcAppPrivate */
THUMB_FN(0xE07FBC30, ShootOlcApp_handler)     /* [0xe07fc3f0]=0xe07fbc31 */
DATA_PTR(   0x13B68, LiveViewApp_dialog)      /* 0x13b64 + 4 in StartLiveViewApp */
THUMB_FN(0xE0448050, LiveViewApp_handler)     /* [0xe0449d30]=0xe0448051 */
DATA_PTR(   0x1BF5C, LiveViewShutterApp_dialog) /* [0xe074b1d4] in StartLiveViewShutterApp */
THUMB_FN(0xE074B070, LiveViewShutterApp_handler) /* [0xe074b258]=0xe074b071 */
THUMB_FN(0xE0895312, ErrForCamera_handler)    /* DlgErrForCamera.c */

/** Ximr / XCM / XOC / RGBA Compositor (verified via VideoMixer.c & Renderer.c) **/
THUMB_FN(0xE0111738, XimrExe)                 /* refreshVrmsSurface @ 0xe028d232 before "XimrExe" */
DATA_PTR(    0xFA9C, winsys_sem)              /* [0xfa98 + 4] "Winsys_Wait_v" */
DATA_PTR(    0xFAB0, display_refresh_needed)  /* [0xfa98 + 0x18] in refreshVrmsSurface */
DATA_PTR(    0xFAB4, _pXCM)                   /* [0xfa98 + 0x1c] XCM handle array */
THUMB_FN(0xE0114D84, XCM_GetSourceSurface)    /* "XCM_GetSourceSurface Illegal handle" */
THUMB_FN(0xE0114D4A, XCM_SetSourceSurface)    /* "XCM_SetSourceSurface Illegal handle" */
THUMB_FN(0xE0114DB4, XCM_SetSourceArea)       /* "XCM_SetSourceArea Illegal handle" */
THUMB_FN(0xE0114B4C, XCM_MakeContext)         /* refreshVrmsSurface @ 0xe028d218 */
THUMB_FN(0xE028D4D0, XOC_SetLayerEnable)      /* 4-arg wrapper (out, xoc, layer, en) -> 0xe0150326 */
THUMB_FN(0xE028D150, refreshVrmsSurface)      /* "refreshVrmsSurface %d %d" */
THUMB_FN(0xE03133DA, RENDERER_InitializeScreen) /* "RENDERER_InitializeScreen %#x, %d, %#x" */
DATA_PTR(    0xFA6C, _rgb_vram_info)          /* [0xfa5c + 0x10] set in RENDERER_InitializeScreen */
DATA_PTR(       0x0, LCD_Palette)             /* Unused on DIGIC 8 FEATURE_VRAM_RGBA */

/** Properties (Property::PropertyMgr.c, verified via GUI_RegisterPropertySlave & ROM callers) **/
THUMB_FN(0xE05DC66A, prop_register_slave)     /* called at 0xe075c4c2 ("GUI_RegisterPropertySlave"); 5 args */
THUMB_FN(0xE05DCBFC, _prop_cleanup)           /* tail-called at 0xe075c4a4 & 0xE00AB866; (token, prop) */
THUMB_FN(0xE05DC738, _prop_request_change)    /* +0xCE from prop_register_slave; msg=6; verified via ROM bl callers */

/** State Objects & MVR Dialogs (verified via CreateStateObject & ErrCardApp in gang100.bin) **/
THUMB_FN(0xE05D8406, StateTransition)         /* stored at stateobj+0x0C in CreateStateObject @ 0xe05d846e */
THUMB_FN(0xE0894840, ErrCardForLVApp_handler) /* 'ErrCardApp' dialog handler @ 0xe0894841 */

/** Stage 7: PackMem (System::PackMem.c) & Engine Resource Locks (Engine::Ersc.c) **/
THUMB_FN(0xE00DC7C6, dump_file)               /* LiveViewDrive::EvfCommand.c lv_raw_dump (name, addr, size) */
THUMB_FN(0xE05DB042, CreateResLockEntry)      /* Engine::Ersc.c (resIds, count); verified via Mem1Path/SantaPath */
THUMB_FN(0xE05DB126, DeleteResLockEntry)      /* Engine::Ersc.c (lockEntry) */
THUMB_FN(0xE05DB22A, LockEngineResources)     /* Engine::Ersc.c (lockEntry) */
THUMB_FN(0xE05DB2C4, UnLockEngineResources)   /* Engine::Ersc.c (lockEntry) */

THUMB_FN(0xE05D95DC, CreateMemorySuite)       /* System::PackMem.c (first_chunk_addr, size, flags) */
THUMB_FN(0xE05D9350, DeleteMemorySuite)       /* System::PackMem.c "DeleteMemorySuite 0x%x" */
THUMB_FN(0xE05D8C22, CreateMemoryChunk)       /* System::PackMem.c (addr, size, flags); malloc(0x28) */
THUMB_FN(0xE05D9100, AddMemoryChunk)          /* System::PackMem.c (suite, chunk) */
THUMB_FN(0xE05D9184, GetFirstChunkFromSuite)  /* System::PackMem.c (suite): [suite+16] tail->prev matches GetNextMemoryChunk (0xE05D99A4) */
THUMB_FN(0xE05D99A4, GetNextMemoryChunk)      /* System::PackMem.c (suite, chunk) */
THUMB_FN(0xE05D8F46, GetMemoryAddressOfMemoryChunk) /* System::PackMem.c (chunk) */
THUMB_FN(0xE05D91CC, ConcatMemorySuite)       /* System::PackMem.c (dst_suite, src_suite) */
THUMB_FN(0xE055CA3E, SRM_AllocateMemoryResourceFor1stJob) /* RscMgr.c; verified @ 0xE008BF14 ("SRM_AllocateMemoryResourceFor1stJob failed") */
THUMB_FN(0xE055F734, SRM_FreeMemoryResourceFor1stJob)     /* RscMgr.c; verified @ 0xE008BE3C & 0xE0985580 (buf, 0, 0) */
THUMB_FN(0xE055C8BE, RscMgr_AllocMemSuite_d8)             /* RscMgr.c Mem ID 14 (32 KB); verified @ 0xE05E7F24 & 0xE05DFC96 */
THUMB_FN(0xE055F81E, RscMgr_FreeMemSuite_d8)              /* RscMgr.c Mem ID 14 free; verified @ 0xE05E0858 (suite, 0, 0) */
THUMB_FN(0xE055E3C0, RscMgr_AllocMemSuite15_d8)           /* RscMgr.c Mem ID 15 (multi-MB); verified @ 0xE0056406 & 0xE07B37DE (sz, cbr, &suite, msg) */
THUMB_FN(0xE055F8F4, RscMgr_FreeMemSuiteUnlock_d8)        /* RscMgr.c Mem ID 15 unlock; verified @ 0xE0056332 & 0xE07B3816 (suite, 0, 0) */
THUMB_FN(0xE055F7BA, RscMgr_FreeMemSuite15_d8)            /* RscMgr.c Mem ID 15 free; verified @ 0xE005633C & 0xE07B3820 (suite, 0, 0) */

/** Stage 7: DIGIC 8 EDMAC Controller (Engine::Edmac.c, 77-ch table @ 0xE103D860, MMIO 0xD04xxxxx) **/
THUMB_FN(0xE05C72B0, ConnectWriteEDmac)       /* (ch, conn) — asserts caps bit 0; calls 0xe05c3e2c */
THUMB_FN(0xE05C72F8, ConnectReadEDmac)        /* (ch, conn) — asserts caps bit 1; calls 0xe05c3e2c */
THUMB_FN(0xE05C71AA, AbortEDmac)              /* (ch) — writes 0 to [mmio + 0xB4] */
THUMB_FN(0xE05C7576, edmac_set_addr)          /* (ch, addr) — writes addr to [mmio + 0xA0] */
THUMB_FN(0xE05C7582, edmac_set_size_d8)       /* (ch, const struct d8_info_0x3c *) — DIGIC 8 size struct (differs from legacy SetEDmac) */
THUMB_FN(0xE05C7116, _StartEDmac)             /* (ch, flags) — writes 2 to [mmio + 0xB4] */
THUMB_FN(0xE05C84AC, edmac_set_pack_d8)       /* (ch, cfg_5bytes) — Mem1Path @ 0xe03aa450 */
THUMB_FN(0xE05C6D30, _RegisterEDmacCompleteCBR) /* (ch, cbr, ctx) — Mem1Path entry; stores [0xA56A4 + ch*8], enables [mmio+0x3C]=1 */
THUMB_FN(0xE05C7050, UnregisterEDmacCompleteCBR) /* (ch) — disables IRQ and clears [mmio+0x3C]=0 */
THUMB_FN(0xE07A1AE0, Mem1Path_SIO1_Reset_d8)    /* () — clears [*(0xE07A1B98)+0x134] (0xD0414134) */
THUMB_FN(0xE07A1AC0, Mem1Path_SIO1_Start_d8)    /* (arg) — writes [0x17CFC+0x04] to 0xD0414134 */
THUMB_FN(0xE03C926E, Mem1Path_SIO2_Reset_d8)    /* () — clears 0xD041C0B0 (Engine::SantaOut.c) */
THUMB_FN(0xE03C9250, Mem1Path_SIO2_Start_d8)    /* (arg) — writes [0x17CFC+0x08] to 0xD041C0B0 */
