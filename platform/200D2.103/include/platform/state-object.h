#ifndef __platform_state_object_h
#define __platform_state_object_h

/* Stage 1: CONFIG_STATE_OBJECT_HOOKS is disabled; safe non-null dummy pointer */
extern int stage1_dummy_zero;
#define EVF_STATE ((struct state_object *)&stage1_dummy_zero)

#endif /* __platform_state_object_h */
