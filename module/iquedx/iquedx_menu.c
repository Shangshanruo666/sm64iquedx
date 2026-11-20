#include "pc/djui/djui.h"
#include "pc/djui/djui_panel.h"
#include "pc/djui/djui_panel_menu.h"
#include "pc/djui/djui_three_panel.h"
#include "pc/iquedx/iquedx.h"

static bool sPackChoice = false;
static unsigned int sLanguageChoice = 0;
static struct DjuiText *sDescriptionText = NULL;

static void show_description(const char *descriptionKey, bool applyOnLoad) {
    static char sDescription[256];

    if (sDescriptionText == NULL) { return; }
    if (applyOnLoad) {
        snprintf(sDescription, sizeof(sDescription), "%s\n\n%s", iquedx_text(descriptionKey), iquedx_text("APPLY_ON_LOAD"));
    } else {
        snprintf(sDescription, sizeof(sDescription), "%s", iquedx_text(descriptionKey));
    }
    djui_text_set_text(sDescriptionText, sDescription);
}

static void pack_hover(UNUSED struct DjuiBase *base) {
    show_description("CHINESE_FONT_DESC", true);
}

static void language_hover(UNUSED struct DjuiBase *base) {
    show_description("LANGUAGE_DESC", false);
}

static void menu_destroy(UNUSED struct DjuiBase *base) {
    sDescriptionText = NULL;
}

static void back_clicked(struct DjuiBase *base) {
    menu_destroy(base);
    djui_panel_menu_back(base);
}

static void pack_changed(UNUSED struct DjuiBase *base) {
    iquedx_pack_set_enabled(sPackChoice);
}

static void language_changed(UNUSED struct DjuiBase *base) {
    iquedx_language_set(sLanguageChoice == 0 ? IQUEDX_LANGUAGE_ENGLISH : IQUEDX_LANGUAGE_CHINESE);
}

void iquedx_menu_button_create(struct DjuiBase *parent) {
    djui_button_create(parent, iquedx_text("MENU_ENTRY"), DJUI_BUTTON_STYLE_NORMAL, iquedx_menu_create);
}

void iquedx_menu_create(struct DjuiBase *caller) {
    struct DjuiThreePanel *panel = djui_panel_menu_create((char *)iquedx_text("TITLE"), false);
    struct DjuiBase *body = djui_three_panel_get_body(panel);

    sPackChoice = iquedx_pack_enabled();
    struct DjuiCheckbox *pack = djui_checkbox_create(
        body,
        iquedx_text("CHINESE_FONT"),
        &sPackChoice,
        pack_changed);
    if (pack != NULL && !iquedx_pack_available()) {
        djui_base_set_enabled(&pack->base, false);
    }
    if (pack != NULL) {
        djui_interactable_hook_hover(&pack->base, pack_hover, NULL);
    }

    sLanguageChoice = iquedx_language_get() == IQUEDX_LANGUAGE_CHINESE ? 1 : 0;
    char *choices[] = {
        (char *)iquedx_language_name(IQUEDX_LANGUAGE_ENGLISH),
        (char *)iquedx_language_name(IQUEDX_LANGUAGE_CHINESE),
    };
    struct DjuiSelectionbox *language = djui_selectionbox_create(
        body,
        iquedx_text("LANGUAGE"),
        choices,
        2,
        &sLanguageChoice,
        language_changed);
    if (language != NULL) {
        djui_interactable_hook_hover(&language->base, language_hover, NULL);
    }

    sDescriptionText = djui_text_create(body, "");
    if (sDescriptionText != NULL) {
        djui_base_set_size_type(&sDescriptionText->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&sDescriptionText->base, 1.0f, 64);
        djui_base_set_color(&sDescriptionText->base, 180, 180, 180, 255);
        djui_text_set_alignment(sDescriptionText, DJUI_HALIGN_CENTER, DJUI_VALIGN_TOP);
    }

    if (!iquedx_pack_available()) {
        struct DjuiText *hint = djui_text_create(body, iquedx_text("ROM_REQUIRED"));
        if (hint != NULL) {
            djui_base_set_size_type(&hint->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
            djui_base_set_size(&hint->base, 1.0f, 32);
            djui_base_set_color(&hint->base, 180, 180, 180, 255);
            djui_text_set_alignment(hint, DJUI_HALIGN_CENTER, DJUI_VALIGN_CENTER);
        }
    }

    djui_button_create(body, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, back_clicked);
    struct DjuiPanel *active = djui_panel_add(caller, panel, NULL);
    if (active != NULL) {
        active->on_panel_destroy = menu_destroy;
    }
}
