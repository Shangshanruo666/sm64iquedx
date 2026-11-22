#include <stdbool.h>
#include "sm64iquedx.h"
#include "sm64iquedx_lang.h"
#include "pc/djui/djui.h"
#include "pc/djui/djui_button.h"
#include "pc/djui/djui_checkbox.h"
#include "pc/djui/djui_panel.h"
#include "pc/djui/djui_panel_menu.h"

static bool sSm64IqueDxTextPackUnavailable;

static void sm64iquedx_settings_text_pack_changed(struct DjuiBase *caller) {
    (void)caller;
    sm64iquedx_text_pack_set_enabled(configSm64IqueDxTextPack);
}

void sm64iquedx_settings_create(struct DjuiBase *caller) {
    struct DjuiThreePanel *panel =
        djui_panel_menu_create((char *)sm64iquedx_lang_get("TITLE"), false);
    struct DjuiBase *body = djui_three_panel_get_body(panel);
    struct DjuiCheckbox *checkbox;

    checkbox = djui_checkbox_create(body,
        sm64iquedx_lang_get("TEXT_PACK"),
        sm64iquedx_text_pack_available()
            ? &configSm64IqueDxTextPack
            : &sSm64IqueDxTextPackUnavailable,
        sm64iquedx_settings_text_pack_changed);
    if (checkbox != NULL) {
        if (!sm64iquedx_text_pack_available()) {
            sSm64IqueDxTextPackUnavailable = false;
            djui_base_set_enabled(&checkbox->base, false);
        }
    }

    djui_button_create(body, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);
    djui_panel_add(caller, panel, NULL);
}
