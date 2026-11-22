#ifndef SM64IQUEDX_STATE_H
#define SM64IQUEDX_STATE_H

#include <stdbool.h>

// A dump must be loaded and the user setting must be enabled.
static inline bool sm64iquedx_text_pack_target(bool detected, bool wanted) {
    return detected && wanted;
}

#endif
