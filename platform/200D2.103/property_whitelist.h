#ifndef _property_whitelist_h_
#define _property_whitelist_h_

#include "property.h"

/* Stage 6: allow MVR recording state property (PROP_MVR_REC_START) alongside read-only
 * telemetry, with CONFIG_PROP_REQUEST_CHANGE strictly limited to prop_write_allow[]. */
const uint32_t prop_handler_deny[] =
{
    PROP_LV_AFFRAME
};

const uint32_t prop_write_allow[] =
{
    PROP_ISO,               /* 0x80000007 */
    PROP_SHUTTER,           /* 0x80000005 */
    PROP_APERTURE,          /* 0x80000006 */
    PROP_ICU_AUTO_POWEROFF, /* 0x80030024 */
    PROP_WB_MODE_PH,        /* 0x8000000D */
    PROP_WB_KELVIN_PH,      /* 0x8000000E */
    PROP_WB_MODE_LV,        /* 0x80050018 */
    PROP_WB_KELVIN_LV       /* 0x80050019 */
};

#endif
