#include <stdbool.h>
#include "sm64iquedx.h"
#include "sm64iquedx_rom.h"
#include "sm64iquedx_state.h"
#include "sm64iquedx_textures.h"
#include "pc/configfile.h"
#include "pc/debuglog.h"
#include "game/segment2.h"

u8 gSm64IqueDxTextPackActive = 0;

static bool sm64iquedx_load_rom(void) {
    if (sm64iquedx_rom_ready()) { return true; }
    if (!sm64iquedx_rom_finder_present()) { return false; }
    return sm64iquedx_rom_load(sm64iquedx_rom_finder_path());
}

bool sm64iquedx_text_pack_available(void) {
    return sm64iquedx_load_rom();
}

static bool sm64iquedx_text_pack_enabled(void) {
    return gSm64IqueDxTextPackActive != 0;
}

static void sm64iquedx_text_pack_refresh(void) {
    gSm64IqueDxTextPackActive =
        sm64iquedx_text_pack_target(sm64iquedx_text_pack_available(),
                                    sm64iquedx_text_pack_wants());
}

static void sm64iquedx_config_load(void) {
    sm64iquedx_text_pack_set_wants(configSm64IqueDxTextPack);
}

static void sm64iquedx_config_save(void) {
    configSm64IqueDxTextPack = sm64iquedx_text_pack_wants();
}

void sm64iquedx_text_pack_set_enabled(bool enabled) {
    if (enabled && !sm64iquedx_text_pack_available()) { return; }

    sm64iquedx_text_pack_set_wants(enabled);
    sm64iquedx_text_pack_refresh();
    sm64iquedx_apply_text_tables();
    sm64iquedx_textures_apply(sm64iquedx_text_pack_enabled());
    sm64iquedx_config_save();
    configfile_save(configfile_name());
}

void sm64iquedx_on_rom_assets_loaded(void) {
    bool const loaded = sm64iquedx_load_rom();
    bool const active = sm64iquedx_text_pack_target(loaded, sm64iquedx_text_pack_wants());

    sm64iquedx_textures_on_rom_loaded(active);
}

void sm64iquedx_on_level_load(void) {
    sm64iquedx_text_pack_refresh();
    sm64iquedx_apply_text_tables();
}

bool sm64iquedx_init(void) {
    bool const loaded = sm64iquedx_load_rom();

    sm64iquedx_config_load();
    sm64iquedx_text_pack_refresh();

    LOG_INFO("%s: iQue ROM %s, text pack %s",
             SM64IQUEDX_NAME,
             loaded ? "loaded" : "not found",
             sm64iquedx_text_pack_enabled() ? "enabled" : "disabled");
    return loaded;
}
