/**
 * Stage 1 minimal raw.c override for Canon EOS 200D Mark II / 250D (1.0.3).
 * Avoids touching shared src/raw.c during Stage 1 bring-up while satisfying
 * linker references from core ML object files.
 */

#include "dryos.h"
#include "raw.h"

struct raw_info raw_info = {
    .api_version = 1,
    .bits_per_pixel = 14,
    .black_level = 1024,
    .white_level = 13000,
    .cfa_pattern = 0x02010100,
    .calibration_illuminant1 = 1,
    .dynamic_range = 1100,
};

struct raw_capture_info raw_capture_info = {
    .sensor_crop = 162,
    .binning_x = 1,
    .binning_y = 1,
    .skipping_x = 0,
    .skipping_y = 0,
};

void raw_lv_request(void) {}
void raw_lv_release(void) {}
int raw_update_params(void) { return 0; }
int get_dxo_dynamic_range(int raw_iso) { (void)raw_iso; return 1100; }
int raw_get_pixel(int x, int y) { (void)x; (void)y; return 0; }
