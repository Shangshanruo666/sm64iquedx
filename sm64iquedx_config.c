#include <stdbool.h>
#include "sm64iquedx.h"

static bool sTextPackWanted = true;

bool sm64iquedx_text_pack_wants(void) {
    return sTextPackWanted;
}

void sm64iquedx_text_pack_set_wants(bool wanted) {
    sTextPackWanted = wanted;
}

