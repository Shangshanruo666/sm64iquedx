#ifndef SM64IQUEDX_H
#define SM64IQUEDX_H

#include <stdbool.h>

#define SM64IQUEDX_NAME "sm64iquedx"
#define SM64IQUEDX_DISPLAY_NAME "iQue Deluxe"

// Live state of the text pack: non-zero when the iQue strings and textures are
// in use. Owned by the module.
extern unsigned char gSm64IqueDxTextPackActive;

// The player's choice, as stored in the config file. It is the checkbox
// position, not the live state: the pack cannot run without the iQue ROM.
extern bool configSm64IqueDxTextPack;

bool sm64iquedx_init(void);
void sm64iquedx_on_rom_assets_loaded(void);
void sm64iquedx_on_level_load(void);

// Whether the iQue ROM is available, which is what makes the pack usable.
bool sm64iquedx_text_pack_available(void);

// Records the choice and swaps the text tables and textures.
void sm64iquedx_text_pack_set_enabled(bool enabled);

// The player's stored choice.
bool sm64iquedx_text_pack_wants(void);
void sm64iquedx_text_pack_set_wants(bool wanted);

// Repoints every dialog entry and course/act name slot at the active pack.
// Implemented in text/define_text.inc.c.
void sm64iquedx_apply_text_tables(void);

bool sm64iquedx_rom_finder_present(void);
const char *sm64iquedx_rom_finder_path(void);

struct DjuiBase;
void sm64iquedx_settings_create(struct DjuiBase *caller);
void sm64iquedx_draw_setting_button(struct DjuiBase *body);

#endif
