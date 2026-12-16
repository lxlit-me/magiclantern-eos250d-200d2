/** \file
 * VRAM Compositor interface
 */

/**
 * There's a hardware accelerated compositor running on Digic 6+ cameras.
 * It has couple of variants (pure Ximr, XCM) - see further comments.
 *
 * For more detailed explanation on how this was discovered, look at forums:
 * https://www.magiclantern.fm/forum/index.php?topic=26024
 */

/**
 * Terminology:
 * Zico core    - Xtensa core, running DryOS, used for graphics acceeleration,
 *                GUI rendering and compositing. Connected with GPU (Takumi
 *                GV550 IP core)
 * mzrm         - Marius - Zico remote messaging (?). RPC used to talk between
 *                main ARM core (named Marius on D6) and Zico.
 * Ximr         - Render MIXer (?). Low level compositor on D6 and up.
 * Ximr Context - Data structure representing Ximr configuration, sent via mzrm
 *                using XimrExe() to Zico for render.
 * Input layer  - Layer (described by MARV struct) to be included in mix.
 * XOC          - Ximr Output Chunk. Buffer where final image is rendered.
 * XCM          - Ximr Context Maker. "Userspace" tool to deal with Ximr setup.
 *                Exists on D8 and up, from EOS R (M50 uses pure Ximr)
 */

#include "dryos.h"
#include "bmp.h"
#include "compositor.h"

#ifdef CONFIG_COMPOSITOR_DEDICATED_LAYER
/**
 * refreshVrmsSurface (renamed to VMIX_TransferRectangleToVram somewhere around 850D)
 * is used by Canon code to render Input layers into XOC.
 *
 * On pure XIMR cameras it uses XIMR functions to setup Ximr Context
 */
extern void      refreshVrmsSurface();
extern uint32_t  display_refresh_needed;

/**
 * Stores our layer ID. Defaults to Canon GUI layer, so in case
 * alocation failed - everything falls back to non-compositing behaviour.
 */
int _rgb_vram_layer_id = CANON_GUI_LAYER_ID;
struct MARV * pNewLayer;

/**
 * Not sure if sync_caches() call is needed. It was when I was drawing
 * over Canon buffers, but now when we have our own may be unnecessary.
 */
void _compositor_force_redraw()
{
    display_refresh_needed = 1;
    ml_refresh_display_needed = 1;
    sync_caches();
    //refreshVrmsSurface(); // not needed as we do XimrExe() in bmp.c
}

struct MARV *_compositor_create_layer(uint32_t bmp_w, uint32_t bmp_h)
{
#ifdef CONFIG_200D2
    extern void stage2_log_fmt(const char *fmt, ...);
    extern int GetFreeMemForMalloc();
    extern int GetFreeMemForAllocateMemory();
    extern int GetSizeOfMaxRegion(int *max_region);
    stage2_log_fmt("[CP3-XCM] create_layer enter w=%u h=%u\n",
        (unsigned)bmp_w, (unsigned)bmp_h);
#endif
    // buffer for MARV structure
    struct MARV* pNewLayer = malloc(sizeof(struct MARV));
#ifdef CONFIG_200D2
    int sys_max = 0;
    if (GetSizeOfMaxRegion(&sys_max) != 0) sys_max = 0;
    stage2_log_fmt("[CP3-XCM] marv=0x%x malloc_free=%d sys_free=%d sys_max=%d\n",
        (unsigned)pNewLayer, GetFreeMemForMalloc(), GetFreeMemForAllocateMemory(), sys_max);
#endif
    if(pNewLayer == NULL) return NULL;
    
    // buffer for layer data, +0x100 for alignment
    size_t buf_sz = (BMP_VRAM_SIZE * 4) + 0x100;
#ifdef CONFIG_200D2
    /* _AllocateMemory asserts/halts inside ROM while mem_sem is held if a >max_region alloc fails */
    if (sys_max < (int)(buf_sz + 0x40000))
    {
        stage2_log_fmt("[CP3-XCM] skip buf_sz=%u (sys_max=%d) -> fallback layer 0\n",
            (unsigned)buf_sz, sys_max);
        free(pNewLayer);
        return NULL;
    }
#endif
    uint8_t* pBitmapData = malloc(buf_sz);
#ifdef CONFIG_200D2
    stage2_log_fmt("[CP3-XCM] pBitmapData=0x%x\n", (unsigned)pBitmapData);
#endif
    if(pBitmapData == NULL) {
        free(pNewLayer); // cleanup
        return NULL;
    }
    
    // Align to 0x100 and use uncacheable region.
    // This is expected by some Zico functions.
    pBitmapData = UNCACHEABLE((uint8_t*)((((uintptr_t)pBitmapData + 0x100) >> 8) << 8));

    // fill MARV data
    pNewLayer->signature    = 0x5652414D;  // MARV
    pNewLayer->bitmap_data  = pBitmapData;
    pNewLayer->opacity_data = 0x0;
    pNewLayer->flags        = XIMR_FLAGS_LAYER_RGBA; // see compositor.h
#ifdef CONFIG_DIGIC_X
    extern uint64_t MemifWindow_GetIBusAddress(uint8_t* buf);
    pNewLayer->memif_1      = 0xFFFFFFFF;   // no idea
    pNewLayer->ibus_addr    = MemifWindow_GetIBusAddress(CACHEABLE(pBitmapData));
#endif
    pNewLayer->width        = (uint32_t)bmp_w;
    pNewLayer->height       = (uint32_t)bmp_h;
    // Probably pmem is not needed. No issues observed so far.
    pNewLayer->pmem         = 0x0;

    DryosDebugMsg(0, 15, "MARV 0x%08x, bitmap_data 0x%08x", pNewLayer, pBitmapData);

    return pNewLayer;
}

#ifdef CONFIG_COMPOSITOR_XCM
/**
 * Implementation specific to models with Ximr Context Maker (XCM)
 */

#if !defined(CONFIG_COMPOSITOR_XCM_V1) && !defined(CONFIG_COMPOSITOR_XCM_V2)
#error "CONFIG_COMPOSITOR_XCM enabled, but no XCM type was defined!"
#endif

#ifdef CONFIG_DIGIC_X
#error XCM is not yet implemented for DIGIC_X, see compositor.c for details!
/*
 * Digic X uses the new "IBus" stuff for some kind of memory banking
 * We don't know how to use it yet, and Ximr now requires buffers to be
 * "on specific ibus". Otherwise camera aserts.
 *
 * I left in my best guess on Digic X implementation, but it requires malloc
 * replacment that will satisfy Ximr IBus requirements.
 */
#endif

#ifdef CONFIG_COMPOSITOR_XCM_V1
/*
 * Structures specific to EOS R / PowerShot SX740
 * XCM_SetSourceSurface(), XCM_SetSourceArea(), XOC_SetLayerEnable() calls are
 * done on each redraw (in refreshVrmsSurface() ) based on structures below.
 *
 * VMIX_Layers        List of *MARV for all existing layers
 * VMIX_LayersEnable  Controls if layer with given ID is displayed or not.
 */
extern struct MARV *VMIX_Layers[XIMR_MAX_LAYERS];
#ifdef CONFIG_R
extern uint32_t VMIX_LayersEnable[XIMR_MAX_LAYERS]; // R only, DNE on SX740
#endif // CONFIG_R
#endif // CONFIG_COMPOSITOR_XCM_V1

#ifdef CONFIG_COMPOSITOR_XCM_V2
/*
 * Pure XCM API is used
 */
extern uint32_t XCM_SetSourceSurface(void * pXCM, uint layer, struct MARV * pMARV);
extern uint32_t XCM_SetSourceArea(void * pXCM, uint layer, uint16_t srcX, uint16_t srcY, uint16_t srcW, uint16_t srcH);
extern uint32_t XOC_SetLayerEnable(int p1, int p2, uint layer, int p4);
#endif // CONFIG_COMPOSITOR_XCM_V2

/*
 * CONFIG_COMPOSITOR_XCM_V2 models use a single array of structures, and won't
 * override settings of the layers that we've created.
 * Left for reference only:
 *
 * struct RENDERER_LayerMedatata
 * {
 *   struct MARV* pMARV;  // pointer to layer MARV
 *    uint32_t w;   // layer width
 *    uint32_t h;   // layer height
 * };
 * extern struct RENDERER_LayerMedatata RENDERER_LayersMetadata[XIMR_MAX_LAYERS];
 *
 * ======
 *
 * On models since 850D(?), XCM_SetColorMatrixType() was added to XCM API.
 * extern uint32_t XCM_SetColorMatrixType(void * pXCM, uint layer, uint matrixType);
 * As tested on 850D: matrixType 0, 1, 2
 * 0: RGB->BT709FULL
 * 1: RGB->BT709VIDEO
 * 2: RGB->BT709FULL (?!) WINSYS_getMixColorMatrixIndex supports only 0-1
 *
 * Since XCM defaults to 0 on a new layer, we ommit this call.
 */

/*
 * Create a new VRAM (MARV) structure, alloc buffer for VRAM.
 * Call compositor to enable newly created layer.
 */
int compositor_layer_setup()
{
#ifdef CONFIG_200D2
    extern void stage2_log(const char *msg);
    extern void stage2_log_hex(const char *prefix, uint32_t val);
    stage2_log("[CP3] compositor_layer_setup entry\n");
    stage2_log_hex("[CP3] _pXCM=", (uint32_t)_pXCM);
#endif
#ifdef CONFIG_COMPOSITOR_XCM
    if (_pXCM == NULL || !DISPLAY_IS_ON)
    {
        return 1;
    }
    if (XCM_GetSourceSurface(_pXCM, CANON_GUI_LAYER_ID) == NULL)
    {
        return 1;
    }
#endif
    // So far it seems that default GUI layer is always 0
    int newLayerID = 0;

    // Find first available, non used layer slot
    while( newLayerID < XIMR_MAX_LAYERS 
      && XCM_GetSourceSurface(_pXCM, newLayerID) != NULL)
    {
        newLayerID++;
    }

    DryosDebugMsg(0, 15, "Found %d layers", newLayerID);
#ifdef CONFIG_200D2
    stage2_log_hex("[CP3] compositor newLayerID=", (uint32_t)newLayerID);
#endif
    if(newLayerID >= XIMR_MAX_LAYERS)
    {
        DryosDebugMsg(0, 15, "Too many layers: %d/%d, aborting!",
                newLayerID, XIMR_MAX_LAYERS);
        return 1;
    }

    // compute our layer size
    uint32_t bmp_w = BMP_W_PLUS - BMP_W_MINUS;
    uint32_t bmp_h = BMP_H_PLUS - BMP_H_MINUS;

    // create layer
    pNewLayer = _compositor_create_layer(bmp_w, bmp_h);
#ifdef CONFIG_200D2
    extern void stage2_log_fmt(const char *fmt, ...);
    stage2_log_fmt("[CP3-XCM] create_layer(%u,%u)=0x%x\n",
        (unsigned)bmp_w, (unsigned)bmp_h, (unsigned)pNewLayer);
#endif
    if(pNewLayer == NULL){
#ifdef CONFIG_200D2
        extern int GetFreeMemForMalloc();
        extern int GetFreeMemForAllocateMemory();
        stage2_log_fmt("[CP3-XCM] layer alloc failed malloc_free=%d sysmem_free=%d\n",
            GetFreeMemForMalloc(), GetFreeMemForAllocateMemory());
#endif
        DryosDebugMsg(0, 15, "Failed to create a new layer. Falling back to _rgb_vram_info");
        return 1;
    }
    /*
     * The code below seems to be R specific. RP/R6 seems to use single struct
     * for that.
     */

#ifdef CONFIG_COMPOSITOR_XCM_V1
    VMIX_Layers[newLayerID] = pNewLayer;
#ifdef CONFIG_R
    VMIX_LayersEnable[newLayerID] = 1;
#endif // CONFIG_R
#endif // CONFIG_COMPOSITOR_XCM_V1

#ifdef CONFIG_COMPOSITOR_XCM_V2
    XCM_SetSourceSurface(_pXCM, newLayerID, pNewLayer);
    XCM_SetSourceArea(_pXCM, newLayerID, -BMP_W_MINUS, -BMP_H_MINUS, BMP_W_PLUS + BMP_W_MINUS, BMP_H_PLUS + BMP_H_MINUS);
    XOC_SetLayerEnable(0, 0, newLayerID, 1); // seems layer is enabled by default
#ifdef CONFIG_200D2
    extern uint32_t XCM_MakeContext(void *pXCM);
    extern struct semaphore *winsys_sem;
    uint32_t xoc_ptr = *(volatile uint32_t *)0xA0B5C;
    uint32_t xoc_mask_before = xoc_ptr ? *(volatile uint32_t *)(xoc_ptr + 4) : 0;
    int sem_rc = winsys_sem ? take_semaphore(winsys_sem, 500) : 0;
    stage2_log_fmt("[CP3-XCM] pre MakeContext winsys_sem=0x%x sem_rc=%d\n",
        (unsigned)winsys_sem, sem_rc);
    XOC_SetLayerEnable(0, 0, newLayerID, 1);
    uint32_t mk_rc = XCM_MakeContext(_pXCM);
    if (winsys_sem && sem_rc == 0) give_semaphore(winsys_sem);
    uint32_t xoc_mask_after = xoc_ptr ? *(volatile uint32_t *)(xoc_ptr + 4) : 0;
    stage2_log_fmt("[CP3-XCM] MakeContext rc=%u xoc=0x%x mask=0x%x->0x%x layer=%d\n",
        mk_rc, xoc_ptr, xoc_mask_before, xoc_mask_after, newLayerID);
#endif
#endif // CONFIG_COMPOSITOR_XCM_V2

    // save rgb_vram_info as last step, in case something above fails.
    rgb_vram_info   = pNewLayer;
    _rgb_vram_layer_id = newLayerID;

    // erase buffer and force redraw
    rgba_buffer_clear();
    return 0;
}

/*
// TODO: Write implementationf for pure Ximr, if we ever want it.
#elif defined(CONFIG_COMPOSITOR_XIMR)
*/
#endif // CONFIG_COMPOSITOR_XCM

#endif // CONFIG_COMPOSITOR_DEDICATED_LAYER
