#ifndef _property_whitelist_h_
#define _property_whitelist_h_

#include "property.h"

/* Stage 1: deny/block property hooks on unknown properties; CONFIG_PROP_REQUEST_CHANGE is #undef. */
const uint32_t prop_handler_deny[] =
{
    PROP_ISO,
    PROP_MVR_REC_START,
    PROP_LV_AFFRAME
};

const uint32_t prop_write_allow[] =
{
};

#endif
