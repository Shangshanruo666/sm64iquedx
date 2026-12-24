// 设置面板：左边是开关，右边是悬停项的说明。

#include <stddef.h>
#include <stdio.h>

#include "sm64iquedx.h"
#include "sm64iquedx_lang.h"
#include "sm64iquedx_rom.h"
#include "pc/configfile.h"
#include "pc/djui/djui.h"
#include "pc/djui/djui_button.h"
#include "pc/djui/djui_checkbox.h"
#include "pc/djui/djui_interactable.h"
#include "pc/djui/djui_panel.h"
#include "pc/djui/djui_panel_menu.h"
#include "pc/djui/djui_text.h"
#include "pc/djui/djui_theme.h"

#define SM64IQUEDX_PANEL_WIDTH (410.0f + 32.0f)

static const char *const kLangKeys[SM64IQUEDX_FEATURE_COUNT] = {
    "FONT", "DJUI_FONT", "DJUI_MODERN_FONT", "TEXT", "TEXTURES", "TITLES",
};

static struct DjuiCheckbox *sRows[SM64IQUEDX_FEATURE_COUNT];
static struct DjuiThreePanel *sDetailPanel = NULL;
static struct DjuiText *sDetailTitle = NULL;
static struct DjuiText *sDetailText = NULL;
static struct DjuiText *sRomWarning = NULL;
static f32 sRomWarningHeight = 0;
static struct DjuiText *sRomImportHint = NULL;
static f32 sRomImportHintHeight = 0;

#if defined(__ANDROID__)
static struct DjuiButton *sAndroidImportButton = NULL;
static f32 sAndroidImportButtonHeight = 0;

static void sm64iquedx_settings_android_import_click(UNUSED struct DjuiBase *caller) {
    sm64iquedx_android_rom_pick_start();
}

// Runs while the button is rendered; the Java picker callback only queues the
// selected path, and this thread does the import and DJUI work.
static void sm64iquedx_settings_android_poll(struct DjuiBase *base, UNUSED bool *skipRender) {
    (void)base;
    sm64iquedx_android_rom_pick_poll();
}
#endif

// djui_text_render() derives maxLines from comp->height; give the temporary
// measurement a tall height and the real panel width so the allocated height
// covers every wrapped line (and never clips the last one).
static s32 sm64iquedx_settings_text_lines(struct DjuiText *text, f32 measureWidth) {
    const f32 lineHeight = (f32)text->font->lineHeight * text->fontScale;
    s32 lines;

    text->base.comp.width = measureWidth;
    text->base.comp.height = 32.0f * lineHeight;
    lines = djui_text_count_lines(text, 32);
    text->base.comp.width = 0;
    text->base.comp.height = 0;
    if (lines < 1) { lines = 1; }
    return lines;
}

static void sm64iquedx_settings_detail_create(void) {
    struct DjuiThreePanel *panel = djui_three_panel_create(&gDjuiRoot->base, 64, 800, 0);
    struct DjuiThreePanelTheme theme = gDjuiThemes[configDjuiTheme]->threePanels;

    sDetailPanel = panel;

    djui_base_set_alignment(&panel->base, DJUI_HALIGN_RIGHT, DJUI_VALIGN_CENTER);
    djui_base_set_size_type(&panel->base, DJUI_SVT_ABSOLUTE, DJUI_SVT_RELATIVE);
    djui_base_set_size(&panel->base, SM64IQUEDX_PANEL_WIDTH, 1.0f);
    djui_base_set_color(&panel->base, theme.rectColor.r, theme.rectColor.g,
                        theme.rectColor.b, theme.rectColor.a);
    djui_base_set_border_color(&panel->base, theme.borderColor.r, theme.borderColor.g,
                               theme.borderColor.b, theme.borderColor.a);
    djui_base_set_border_width(&panel->base, 8);
    djui_base_set_padding(&panel->base, 16, 16, 16, 16);

    sDetailTitle = djui_text_create(&panel->base, "");
    djui_base_set_size_type(&sDetailTitle->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&sDetailTitle->base, 1.0f, 40);
    djui_base_set_color(&sDetailTitle->base, 255, 255, 255, 255);
    djui_text_set_alignment(sDetailTitle, DJUI_HALIGN_LEFT, DJUI_VALIGN_CENTER);

    sDetailText = djui_text_create(&panel->base, "");
    djui_base_set_location_type(&sDetailText->base, DJUI_SVT_ABSOLUTE, DJUI_SVT_ABSOLUTE);
    djui_base_set_location(&sDetailText->base, 0, 48);
    djui_base_set_size_type(&sDetailText->base, DJUI_SVT_RELATIVE, DJUI_SVT_RELATIVE);
    djui_base_set_size(&sDetailText->base, 1.0f, 0.86f);
    djui_base_set_color(&sDetailText->base, 222, 222, 222, 255);
    djui_text_set_alignment(sDetailText, DJUI_HALIGN_LEFT, DJUI_VALIGN_TOP);
    djui_text_set_drop_shadow(sDetailText, 64, 64, 64, 100);
}

static void sm64iquedx_settings_detail_hide(void) {
    if (sDetailTitle != NULL) { djui_text_set_text(sDetailTitle, ""); }
    if (sDetailText != NULL) { djui_text_set_text(sDetailText, ""); }
}

static void sm64iquedx_settings_hover(struct DjuiBase *base) {
    char key[32];
    char title[64];
    char detail[512];
    enum Sm64IqueDxFeature const feature = (enum Sm64IqueDxFeature)base->tag;

    if (sDetailText == NULL || (unsigned int)feature >= SM64IQUEDX_FEATURE_COUNT) { return; }

    sm64iquedx_lang_copy(title, sizeof(title), kLangKeys[feature]);
    snprintf(key, sizeof(key), "%s_DESC", kLangKeys[feature]);
    sm64iquedx_lang_copy(detail, sizeof(detail), key);

    if (sDetailTitle != NULL) { djui_text_set_text(sDetailTitle, title); }
    djui_text_set_text(sDetailText, detail);
}

static void sm64iquedx_settings_hover_end(UNUSED struct DjuiBase *base) {
    sm64iquedx_settings_detail_hide();
}

void sm64iquedx_settings_refresh(void) {
    int i;
    for (i = 0; i < SM64IQUEDX_FEATURE_COUNT; i++) {
        enum Sm64IqueDxFeature const feature = (enum Sm64IqueDxFeature)i;
        if (sRows[i] == NULL) { continue; }
        djui_base_set_enabled(&sRows[i]->base, sm64iquedx_feature_available(feature));
        // 关掉字库会把文本一并关掉，勾选框的显示要跟着变。
        if (sRows[i]->rectValue != NULL) {
            djui_base_set_visible(&sRows[i]->rectValue->base, *sm64iquedx_feature_flag(feature));
        }
    }
    // feature_available() 可能刚刚补读了 ROM，提示要按最新状态显示；
    // 不显示时高度归零，不让隐藏的提示占着页面高度。
    if (sRomWarning != NULL) {
        bool show = !sm64iquedx_rom_ready();
        djui_base_set_visible(&sRomWarning->base, show);
        djui_base_set_size(&sRomWarning->base, 1.0f, show ? sRomWarningHeight : 0.0f);
    }
    if (sRomImportHint != NULL) {
        bool const show = !sm64iquedx_rom_ready();
        djui_base_set_visible(&sRomImportHint->base, show);
        djui_base_set_size(&sRomImportHint->base, 1.0f, show ? sRomImportHintHeight : 0.0f);
    }
#if defined(__ANDROID__)
    if (sAndroidImportButton != NULL) {
        bool const show = !sm64iquedx_rom_ready();
        djui_base_set_visible(&sAndroidImportButton->base, show);
        djui_base_set_size(&sAndroidImportButton->base, 1.0f, show ? sAndroidImportButtonHeight : 0.0f);
    }
#endif
}

static void sm64iquedx_settings_row_changed(struct DjuiBase *caller) {
    if (caller == NULL) { return; }
    if ((unsigned int)caller->tag >= SM64IQUEDX_FEATURE_COUNT) { return; }

    sm64iquedx_features_commit((enum Sm64IqueDxFeature)caller->tag);
    sm64iquedx_settings_refresh();
}

static void sm64iquedx_settings_destroy(UNUSED struct DjuiBase *base) {
    if (sDetailPanel != NULL) {
        djui_base_destroy(&sDetailPanel->base);
        sDetailPanel = NULL;
    }
    sDetailTitle = NULL;
    sDetailText = NULL;
    sRomWarning = NULL;
    sRomWarningHeight = 0;
    sRomImportHint = NULL;
    sRomImportHintHeight = 0;
#if defined(__ANDROID__)
    sAndroidImportButton = NULL;
    sAndroidImportButtonHeight = 0;
#endif

    for (int i = 0; i < SM64IQUEDX_FEATURE_COUNT; i++) { sRows[i] = NULL; }
}

void sm64iquedx_settings_create(struct DjuiBase *caller) {
    struct DjuiThreePanel *panel;
    struct DjuiBase *body;
    struct DjuiPanel *active;
    char title[64];
    char label[64];
    char warning[256];
    char hint[256];
    int i;

    sm64iquedx_settings_detail_create();

    // 右侧有了说明面板，主面板靠左。
    sm64iquedx_lang_copy(title, sizeof(title), "TITLE");
    panel = djui_panel_menu_create(title, true);
    body = djui_three_panel_get_body(panel);

    for (i = 0; i < SM64IQUEDX_FEATURE_COUNT; i++) {
        struct DjuiCheckbox *row;
        sm64iquedx_lang_copy(label, sizeof(label), kLangKeys[i]);
        row = djui_checkbox_create(body,
            label,
            sm64iquedx_feature_flag((enum Sm64IqueDxFeature)i),
            sm64iquedx_settings_row_changed);
        sRows[i] = row;
        if (row != NULL) {
            row->base.tag = (s64)i;
            djui_interactable_hook_hover(&row->base, sm64iquedx_settings_hover,
                                          sm64iquedx_settings_hover_end);
        }
    }
    sm64iquedx_settings_refresh();

    // 没有神游 ROM 时神游那几项都用不了：黄色提示紧挨在返回按钮上方，
    // 高度按当前语言文字自动换行后的行数给，页面只多出这段必要空间。
    // 颜色与 djui_modern 设置页的"重启游戏后生效"提示一致。
    // 高度按实际排版宽度折行后的行数给，避免最后一行被 maxLines 截掉。
    sRomWarning = djui_text_create(body, "");
    if (sRomWarning != NULL) {
        const f32 lineHeight = (f32) sRomWarning->font->lineHeight * sRomWarning->fontScale;
        const f32 measureWidth = DJUI_DEFAULT_PANEL_WIDTH - 40.0f;
        s32 lines;

        sm64iquedx_lang_copy(warning, sizeof(warning), "ROM_MISSING");
        djui_text_set_text(sRomWarning, warning);
        djui_base_set_color(&sRomWarning->base, 255, 220, 100, 255);
        djui_text_set_drop_shadow(sRomWarning, 64, 64, 64, 100);
        djui_text_set_alignment(sRomWarning, DJUI_HALIGN_CENTER, DJUI_VALIGN_CENTER);

        djui_base_set_size_type(&sRomWarning->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&sRomWarning->base, 1.0f, 0.0f);
        lines = sm64iquedx_settings_text_lines(sRomWarning, measureWidth);
        sRomWarningHeight = (f32) lines * lineHeight + 8.0f;
        djui_base_set_size(&sRomWarning->base, 1.0f,
                           sm64iquedx_rom_ready() ? 0.0f : sRomWarningHeight);
        djui_base_set_visible(&sRomWarning->base, !sm64iquedx_rom_ready());
    }

    // 紧接在 ROM 缺失提示下面给出导入方式，同样在 ROM 就绪后消失。
    sRomImportHint = djui_text_create(body, "");
    if (sRomImportHint != NULL) {
        const f32 lineHeight = (f32) sRomImportHint->font->lineHeight * sRomImportHint->fontScale;
        const f32 measureWidth = DJUI_DEFAULT_PANEL_WIDTH - 40.0f;
        s32 lines;

#if defined(__ANDROID__)
        sm64iquedx_lang_copy(hint, sizeof(hint), "ROM_IMPORT_HINT_ANDROID");
#else
        sm64iquedx_lang_copy(hint, sizeof(hint), "ROM_IMPORT_HINT_PC");
#endif
        djui_text_set_text(sRomImportHint, hint);
        djui_base_set_color(&sRomImportHint->base, 222, 222, 222, 255);
        djui_text_set_drop_shadow(sRomImportHint, 64, 64, 64, 100);
        djui_text_set_alignment(sRomImportHint, DJUI_HALIGN_CENTER, DJUI_VALIGN_CENTER);

        djui_base_set_size_type(&sRomImportHint->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&sRomImportHint->base, 1.0f, 0.0f);
        lines = sm64iquedx_settings_text_lines(sRomImportHint, measureWidth);
        sRomImportHintHeight = (f32) lines * lineHeight + 8.0f;
        djui_base_set_size(&sRomImportHint->base, 1.0f,
                           sm64iquedx_rom_ready() ? 0.0f : sRomImportHintHeight);
        djui_base_set_visible(&sRomImportHint->base, !sm64iquedx_rom_ready());
    }

#if defined(__ANDROID__)
    {
        char importLabel[64];
        sm64iquedx_lang_copy(importLabel, sizeof(importLabel), "ROM_IMPORT_BUTTON");
        sAndroidImportButton = djui_button_create(body, importLabel,
            DJUI_BUTTON_STYLE_NORMAL, sm64iquedx_settings_android_import_click);
        if (sAndroidImportButton != NULL) {
            sAndroidImportButtonHeight = configDjuiThemeCenter ? 50.0f : 64.0f;
            sAndroidImportButton->base.on_render_pre = sm64iquedx_settings_android_poll;
        }
    }
#endif

    djui_button_create(body, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);

    active = djui_panel_add(caller, panel, NULL);
    if (active != NULL) {
        active->on_panel_destroy = sm64iquedx_settings_destroy;
    }
}
