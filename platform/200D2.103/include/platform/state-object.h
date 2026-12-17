#ifndef __platform_state_object_h
#define __platform_state_object_h

/* DIGIC 8 (EOS 200D Mark II / 250D FW 1.0.3) state objects (verified in gang100.bin) */
#define EVF_STATE (*(struct state_object **)0x8640)
#define MVR_STATE (*(struct state_object **)(*(uintptr_t *)0x8304 + 4))

#endif /* __platform_state_object_h */
