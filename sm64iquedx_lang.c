#include <stdbool.h>

#include "sm64iquedx_lang.h"
#include "pc/djui/djui_language.h"

const char *sm64iquedx_lang_get(const char *key) {
    return djui_language_get("SM64IQUEDX", key);
}
