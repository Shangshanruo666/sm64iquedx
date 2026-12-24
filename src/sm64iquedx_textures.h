#ifndef SM64IQUEDX_TEXTURES_H
#define SM64IQUEDX_TEXTURES_H

#include "types.h"

// Applies or restores the iQue texture and gauge overlay.
void sm64iquedx_textures_apply(bool active);

// Maps a built-in texture pointer to its localised iQue copy while the
// "Chinese textures" option is active; returns the input unchanged otherwise.
// Called from gfx_pc.c whenever a texture is loaded.
const u8 *sm64iquedx_textures_select(const u8 *texture);

// Returns the gauge offset in texels; positive values move downward.
s32 sm64iquedx_textures_gauge_dy(void);

// Returns the HUD-space Y offset for a gauge texture. Recognises the vanilla
// arrays and the decoded pixel buffers of DynOS pack (HD) overrides and mod
// `.tex` files, and applies the iQue layout offset whenever the shell on
// screen is the iQue artwork (localised ROM textures, a DynOS or mod `.tex`
// shell). No-op otherwise.
f32 sm64iquedx_textures_gauge_texture_dy(const void *texture, f32 texelScale);

// Refreshes the vanilla backup after ROM assets load.
void sm64iquedx_textures_on_rom_loaded(bool active);

// Re-evaluates the power-meter geometry from the shell that will be shown
// (localised buffer, DynOS pack, or mod `.tex`) after mods load or a level
// is entered.
void sm64iquedx_textures_refresh_gauge(void);

#endif // SM64IQUEDX_TEXTURES_H
