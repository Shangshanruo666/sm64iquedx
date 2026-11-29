#include "sm64iquedx.h"
#include "sm64iquedx_lang.h"
#include "pc/djui/djui.h"
#include "pc/djui/djui_button.h"

static void sm64iquedx_settings_open(struct DjuiBase *caller) {
    sm64iquedx_settings_create(caller);
}

void sm64iquedx_draw_setting_button(struct DjuiBase *body) {
    djui_button_create(body, sm64iquedx_lang_get("MENU_ENTRY"),
        DJUI_BUTTON_STYLE_NORMAL, sm64iquedx_settings_open);
}
