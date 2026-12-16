#include <dryos.h>
#include <property.h>
#include <cfn-generic.h>

/* Stage 1 minimal CFn stubs */
GENERIC_GET_ALO
GENERIC_GET_HTP

int get_mlu() { return 0; }
void set_mlu(int value) { (void)value; }

int cfn_get_af_button_assignment() { return 0; }
void cfn_set_af_button(int value) { (void)value; }
