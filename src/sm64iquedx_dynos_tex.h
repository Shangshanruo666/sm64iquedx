// Glyph tiles exposed to DynOS built-in texture overrides.
//
// data/dynos_mgr_builtin_tex.cpp lists one sDynosBuiltinTexs entry per tile so
// a DynOS pack can replace it with an HD PNG. Each entry stores the address of
// a tile inside these arrays; that address must be the same pointer the font
// renderer passes to gDPSetTextureImage().

#ifndef SM64IQUEDX_DYNOS_TEX_H
#define SM64IQUEDX_DYNOS_TEX_H

#include "types.h"
#include "macros.h"
#include "data/glyphs.h"
#include "data/hud_glyphs.h"

// CJK glyphs: 16x16 IA8 tiles, one byte per texel.
#define SM64IQUEDX_GLYPH_IA8_BYTES (16 * 16)

// Coloured HUD cells: 16x16 RGBA16, big-endian texels.
#define SM64IQUEDX_HUD_TILE_BYTES SM64IQUEDX_HUD_CELL_BYTES

// Filled lazily from the iQue ROM; stable storage for the process lifetime.
extern ALIGNED8 u8 sSm64IqueDxGlyphIA8[SM64IQUEDX_GLYPH_COUNT][SM64IQUEDX_GLYPH_IA8_BYTES];
extern ALIGNED8 u8 sSm64IqueDxHudDense[SM64IQUEDX_HUD_COUNT][SM64IQUEDX_HUD_TILE_BYTES];

// Localised textures extracted from the iQue ROM.
//
// These keep their own buffers instead of overwriting the vanilla arrays:
// DynOS keys overrides by texture address, so the localised version needs its
// own slot (and its own paths, textures/sm64iquedx/...). While "Chinese
// textures" is on, the renderer swaps the vanilla pointers for these
// (sm64iquedx_textures_select); when it is off the vanilla buffers stay in use
// and their DynOS entries (the English icons) apply as usual.
#define SM64IQUEDX_TEX_POWER_METER_BYTES 4096
#define SM64IQUEDX_TEX_MENU_COURSE_BYTES 4096
#define SM64IQUEDX_TEX_TITLE_BYTES 3200

extern ALIGNED8 u8 sSm64IqueDxTexPowerMeterLeftSide[SM64IQUEDX_TEX_POWER_METER_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexPowerMeterRightSide[SM64IQUEDX_TEX_POWER_METER_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexMenuCourseUpper[SM64IQUEDX_TEX_MENU_COURSE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexMenuCourseLower[SM64IQUEDX_TEX_MENU_COURSE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A0001C0[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A000E40[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A001AC0[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A002740[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A0033C0[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A004040[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A004CC0[SM64IQUEDX_TEX_TITLE_BYTES];
extern ALIGNED8 u8 sSm64IqueDxTexTitle0A005940[SM64IQUEDX_TEX_TITLE_BYTES];

#endif // SM64IQUEDX_DYNOS_TEX_H
