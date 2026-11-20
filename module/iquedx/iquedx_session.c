#include <string.h>

#include "pc/debuglog.h"
#include "pc/rom_checker.h"
#include "pc/iquedx/iquedx_config.h"
#include "pc/iquedx/iquedx_lang.h"
#include "pc/iquedx/iquedx.h"
#include "game/cn_rom_assets.h"
#include "game/cn_tex.h"
#include "game/segment2.h"

static bool sAssetsReady = false;
static bool sPackEnabled = false;
static enum IquedxLanguage sLanguage = IQUEDX_LANGUAGE_ENGLISH;

static void detect_language(void) {
    sLanguage = strcmp(iquedx_config_language(), "Chinese") == 0
        ? IQUEDX_LANGUAGE_CHINESE
        : IQUEDX_LANGUAGE_ENGLISH;
}

static bool load_assets(void) {
    if (sAssetsReady) { return true; }
    if (!rom_checker_ique_rom_present()) { return false; }
    sAssetsReady = cn_rom_assets_load(rom_checker_ique_rom_path());
    return sAssetsReady;
}

void iquedx_session_init(void) {
    iquedx_config_load();
    detect_language();
    load_assets();
    sPackEnabled = sAssetsReady && iquedx_config_pack_enabled();
    gCnTextPackActive = sPackEnabled ? 1 : 0;
    cn_tex_apply(sPackEnabled);

    LOG_INFO("iquedx: rom %s, pack %s, language %s",
             sAssetsReady ? "ready" : "missing",
             sPackEnabled ? "enabled" : "disabled",
             iquedx_language_tag(sLanguage));
}

void iquedx_on_rom_assets_loaded(void) {
    load_assets();
    cn_tex_on_rom_loaded(sAssetsReady && iquedx_config_pack_enabled());
}

void iquedx_on_level_init(void) {
    sPackEnabled = sAssetsReady && iquedx_config_pack_enabled();
    gCnTextPackActive = sPackEnabled ? 1 : 0;
    apply_cn_text_pack();
}

bool iquedx_pack_available(void) {
    return sAssetsReady;
}

bool iquedx_pack_enabled(void) {
    return sPackEnabled;
}

void iquedx_pack_set_enabled(bool enabled) {
    if (enabled && !sAssetsReady) { return; }

    iquedx_config_set_pack_enabled(enabled);
    sPackEnabled = enabled;
    cn_tex_apply(enabled);
    iquedx_config_save();
}

enum IquedxLanguage iquedx_language_get(void) {
    return sLanguage;
}

void iquedx_language_set(enum IquedxLanguage language) {
    if (language != IQUEDX_LANGUAGE_CHINESE) {
        language = IQUEDX_LANGUAGE_ENGLISH;
    }
    sLanguage = language;
    iquedx_config_set_language(iquedx_language_tag(language));
    iquedx_config_save();
}

const char *iquedx_language_name(enum IquedxLanguage language) {
    return language == IQUEDX_LANGUAGE_CHINESE ? "中文" : "English";
}

const char *iquedx_language_tag(enum IquedxLanguage language) {
    return language == IQUEDX_LANGUAGE_CHINESE ? "Chinese" : "English";
}

const char *iquedx_text(const char *key) {
    return iquedx_lang_text(sLanguage, key);
}
