// CJK glyph table, loaded at runtime from segment 2 offset 0x16880.
//
// Layout: 16x16, 1bpp, row-major MSb-first, 32 bytes per glyph, indexed by
// code - 0x0100.

#ifndef CN_GLYPHS_16X16_H
#define CN_GLYPHS_16X16_H

#define CN_GLYPH_FIRST 0x0100
#define CN_GLYPH_LAST  0x052F
#define CN_GLYPH_COUNT 1072
#define CN_GLYPH_BYTES 34304

// NULL until cn_rom_assets_load() has succeeded. Callers cannot reach it
// before then: the pack is only marked active after a successful load.
extern const u8 *sCnGlyphs16x16;

#endif // CN_GLYPHS_16X16_H
