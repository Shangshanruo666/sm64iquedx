// 模块的入口与生效开关的维护。

#include <stdbool.h>

#include "sm64iquedx.h"
#include "sm64iquedx_config.h"
#include "sm64iquedx_rom.h"
#include "sm64iquedx_textures.h"
#include "pc/debuglog.h"
#include "game/segment2.h"

u8 gSm64IqueDxFontActive = 0;
u8 gSm64IqueDxTextActive = 0;
u8 gSm64IqueDxTexturesActive = 0;
u8 gSm64IqueDxTitlesActive = 0;

static bool sm64iquedx_load_rom(void) {
    if (sm64iquedx_rom_ready()) { return true; }
    if (!sm64iquedx_rom_finder_present()) { return false; }
    return sm64iquedx_rom_load(sm64iquedx_rom_finder_path());
}

bool *sm64iquedx_feature_flag(enum Sm64IqueDxFeature feature) {
    return sm64iquedx_config_flag(feature);
}

bool sm64iquedx_feature_available(enum Sm64IqueDxFeature feature) {
    if (!sm64iquedx_load_rom()) { return false; }
    if (feature == SM64IQUEDX_FEATURE_TEXT) {
        return *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_FONT);
    }
    return true;
}

void sm64iquedx_apply_features(void) {
    bool const rom = sm64iquedx_load_rom();

    gSm64IqueDxFontActive     = (rom && *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_FONT)) ? 1 : 0;
    gSm64IqueDxTextActive     = (gSm64IqueDxFontActive
                                 && *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_TEXT)) ? 1 : 0;
    gSm64IqueDxTexturesActive = (rom && *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_TEXTURES)) ? 1 : 0;
    gSm64IqueDxTitlesActive   = (rom && *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_TITLES)) ? 1 : 0;
}

void sm64iquedx_features_commit(void) {
    // 中文文本必须配中文字库，关掉字库时一并关掉文本。
    if (!*sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_FONT)) {
        *sm64iquedx_feature_flag(SM64IQUEDX_FEATURE_TEXT) = false;
    }

    sm64iquedx_config_save();
    sm64iquedx_apply_features();
    sm64iquedx_apply_text_tables();
    sm64iquedx_textures_apply(gSm64IqueDxTexturesActive != 0);
}

void sm64iquedx_on_rom_assets_loaded(void) {
    sm64iquedx_apply_features();
    sm64iquedx_textures_on_rom_loaded(gSm64IqueDxTexturesActive != 0);
}

void sm64iquedx_on_level_load(void) {
    sm64iquedx_apply_features();
    sm64iquedx_apply_text_tables();
}

bool sm64iquedx_init(void) {
    bool const loaded = sm64iquedx_load_rom();
    bool const fromFile = sm64iquedx_config_load();
    bool changed = sm64iquedx_config_sanitize(loaded);

    if (changed) {
        LOG_INFO("%s: config did not match the iQue ROM, restored the defaults", SM64IQUEDX_NAME);
    }
    if (!fromFile || changed) {
        sm64iquedx_config_save();
    }

    sm64iquedx_apply_features();

    LOG_INFO("%s: iQue ROM %s (font %d, text %d, textures %d, titles %d)",
             SM64IQUEDX_NAME,
             loaded ? "loaded" : "not found",
             gSm64IqueDxFontActive,
             gSm64IqueDxTextActive,
             gSm64IqueDxTexturesActive,
             gSm64IqueDxTitlesActive);
    return loaded;
}
