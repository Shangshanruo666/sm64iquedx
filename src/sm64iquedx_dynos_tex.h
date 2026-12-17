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

#endif // SM64IQUEDX_DYNOS_TEX_H
