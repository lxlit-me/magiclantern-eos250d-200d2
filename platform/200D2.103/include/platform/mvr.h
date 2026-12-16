#ifndef __PLATFORM_MVR_H__
#define __PLATFORM_MVR_H__

/* Stage 1 placeholder layout matching DIGIC 8 reference */
struct mvr_config
{
    uint16_t        debug_flag;
    uint16_t        qscale_mode;
    uint16_t        db_filter_a;
    uint16_t        db_filter_b;
    int16_t         def_q_scale;
    int16_t         qscale_limit;
    int32_t         time_const;
    uint32_t        fullhd_30fps_opt_size_I;
    uint32_t        fullhd_30fps_opt_size_P;
    uint32_t        vga_30fps_opt_size_I;
    uint32_t        vga_30fps_opt_size_P;
    uint32_t        unkCompressionP1;
    uint32_t        unkCompressionP2;
    uint32_t        unkCompressionP3;
    int16_t         actual_qscale_maybe;
} __attribute__((aligned, packed));

SIZE_CHECK_STRUCT(mvr_config, 0x30);

#endif /* __PLATFORM_MVR_H__ */
