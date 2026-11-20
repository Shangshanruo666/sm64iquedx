// cn_rom_assets.c - stream the Chinese text pack out of the player's own
// 神游 (iQue) dump. See cn_rom_assets.h for why this is not compiled in.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "cn_rom_assets.h"
#include "cn_unicode.h"

// Reuse the engine MIO0 decoder from src/pc/rom_assets.c.
extern u8 *rom_assets_decompress(u32 *data, u32 *decompressedSize);

// Read a generous chunk because the MIO0 header does not store the compressed
// block length.
#define CN_ROM_MIO0_MAX 65536

static FILE *sRomFile = NULL;
static u8   *sSeg2 = NULL;
static u8   *sGlyphs = NULL;
static u8   *sTextures = NULL;

// Course and act names are copied because course callers expect the 3-byte
// vanilla number prefix.
static u8 sCourseNames[CN_ROM_COURSE_COUNT][CN_ROM_NAME_BYTES];
static u8 sActNames[CN_ROM_ACT_MAIN_COUNT][CN_ROM_NAME_BYTES];

// Dialog text converted to UTF-8 once at load time.
static u8 *sDialogStrs[CN_ROM_DIALOG_COUNT];

static bool build_dialog_strings(void);

// Consumed by cn_font.c; NULL until the ROM has been read.
const u8 *sCnGlyphs16x16 = NULL;

// Twelve localised textures. `block` is the MIO0 file offset and `off` is the
// offset after expansion.
struct CnRomTexDesc {
    u32 block;
    u32 off;
    u32 size;
};

static const struct CnRomTexDesc sTexDesc[CN_ROM_TEXTURE_COUNT] = {
    { 0x1EC940, 0x233E0, 4096 },  // power_meter_left
    { 0x1EC940, 0x243E0, 4096 },  // power_meter_right
    { 0x293360, 0x0BCE0, 4096 },  // menu_course_upper
    { 0x293360, 0x0CCE0, 4096 },  // menu_course_lower
    { 0x25C280, 0x001C0, 3200 },  // title frame 0
    { 0x25C280, 0x00E40, 3200 },  // title frame 1
    { 0x25C280, 0x01AC0, 3200 },  // title frame 2
    { 0x25C280, 0x02740, 3200 },  // title frame 3
    { 0x25C280, 0x033C0, 3200 },  // title frame 4
    { 0x25C280, 0x04040, 3200 },  // title frame 5
    { 0x25C280, 0x04CC0, 3200 },  // title frame 6
    { 0x25C280, 0x05940, 3200 },  // title frame 7
};

static u32 read_be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static u32 read_be16(const u8 *p) {
    return ((u32)p[0] << 8) | (u32)p[1];
}

// One glyph is two 16-byte IA1 tiles, transposed, mirrored, and joined into a
// 16x16 cell whose row 0 is the top.
static void build_glyph(u8 *dst, const u8 *tiles) {
    int x, y;

    memset(dst, 0, 32);
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            int half = x >> 3;             // 0 = left tile, 1 = right tile
            int tx = x & 7;                // column inside that half
            const u8 *t = tiles + half * 0x10;
            // The tile is 8 rows x 16 columns of bits; the CN vertex maps the
            // tile's columns to the quad's y and its rows (mirrored) to x.
            int row = 7 - tx;
            int col = y;
            int bit = (t[row * 2 + (col >> 3)] >> (7 - (col & 7))) & 1;
            if (bit) {
                int outRow = 15 - y;       // final vertical flip
                int idx = outRow * 16 + x;
                dst[idx >> 3] |= (u8)(1 << (7 - (idx & 7)));
            }
        }
    }
}

// Validate segment bounds and reject an empty glyph area.
static bool validate_segment(const u8 *seg) {
    u32 i;
    u32 glyphBits = 0;

    for (i = 0; i < CN_ROM_DIALOG_COUNT; i++) {
        const u8 *e = seg + CN_ROM_DIALOG_OFF + i * CN_ROM_DIALOG_STRIDE;
        u32 addr = read_be32(e + CN_ROM_DIALOG_STR);
        u32 lines = e[CN_ROM_DIALOG_LINES];

        if (addr < CN_ROM_SEG_BASE) { return false; }
        if (addr - CN_ROM_SEG_BASE >= CN_ROM_SEG2_SIZE) { return false; }
        if (lines == 0 || lines > 16) { return false; }
    }

    for (i = 0; i < CN_ROM_GLYPH_BYTES; i++) {
        glyphBits |= seg[CN_ROM_GLYPH_OFF + i];
    }
    return glyphBits != 0;
}

bool cn_rom_assets_ready(void) {
    return sSeg2 != NULL;
}

// Translate one of the segment's absolute addresses (the 0x02000000 window) to
// an offset we can index sSeg2 with.
static bool seg_offset(u32 addr, u32 *off) {
    if (addr < CN_ROM_SEG_BASE) { return false; }
    if (addr - CN_ROM_SEG_BASE + 2 > CN_ROM_SEG2_SIZE) { return false; }
    *off = addr - CN_ROM_SEG_BASE;
    return true;
}

// Convert one name to UTF-8, optionally with the 3-byte course prefix.
static bool copy_name(u8 *dst, u32 off, int prefixByte) {
    s32 n = 0;
    s32 converted;

    if (off >= CN_ROM_SEG2_SIZE) { return false; }

    if (prefixByte >= 0) {
        dst[n++] = ' ';
        dst[n++] = (prefixByte >= 1 && prefixByte <= 9) ? (u8)('0' + prefixByte) : (u8)' ';
        dst[n++] = ' ';
    }

    converted = cn_ique_to_utf8(sSeg2 + off, dst + n, (s32) CN_ROM_NAME_BYTES - n);
    if (converted < 0) { return false; }
    n += converted;

    // Strip the leading space from act names so their layout matches course
    // names in the pause header and star selector.
    if (prefixByte < 0) {
        s32 skip = 0;
        while (skip < n && dst[skip] == ' ') {
            skip++;
        }
        if (skip > 0) {
            memmove(dst, dst + skip, (size_t) (n - skip));
            n -= skip;
        }
    }

    // Keep a second 0xFF because some walkers read one byte past the
    // terminator.
    if (n + 1 < (s32) CN_ROM_NAME_BYTES) {
        dst[n++] = 0xFF;
    }
    memset(dst + n, 0, (size_t) (CN_ROM_NAME_BYTES - n));
    return true;
}

// Fill course and act names from the ROM pointer tables. Any invalid pointer
// rejects the whole load.
static bool build_names(void) {
    u32 i;

    memset(sCourseNames, 0, sizeof(sCourseNames));
    memset(sActNames, 0, sizeof(sActNames));

    for (i = 0; i < CN_ROM_COURSE_COUNT; i++) {
        u32 off;
        // Stage slots use course numbers; secret/castle slots use the index.
        int const prefix = (i < CN_ROM_STAGE_COUNT) ? (int)i + 1 : (int)i;
        if (!seg_offset(read_be32(sSeg2 + CN_ROM_COURSE_OFF + i * 4), &off)) { return false; }
        if (!copy_name(sCourseNames[i], off, prefix)) { return false; }
    }

    for (i = 0; i < CN_ROM_ACT_MAIN_COUNT; i++) {
        u32 off;
        if (!seg_offset(read_be32(sSeg2 + CN_ROM_ACT_OFF + i * 4), &off)) { return false; }
        if (!copy_name(sActNames[i], off, -1)) { return false; }
    }

    return true;
}

// Integrity fingerprint printed when CN_ROM_ASSETS_DEBUG is set.
static u32 fnv1a(const u8 *p, u32 n) {
    u32 h = 0x811C9DC5u;
    u32 i;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 0x01000193u;
    }
    return h;
}

// Expand one MIO0 block into `dst`, which holds `expect` bytes.
static bool load_block(u32 blockOff, u8 *dst, u32 expect, u8 **scratch) {
    u8  hdr[16];
    u32 uncompressed;
    u32 want;
    u32 got;

    if (fseek(sRomFile, (long)blockOff, SEEK_SET) != 0) { return false; }
    if (fread(hdr, 1, sizeof(hdr), sRomFile) != sizeof(hdr)) { return false; }
    if (memcmp(hdr, "MIO0", 4) != 0) { return false; }

    uncompressed = read_be32(hdr + 4);
    if (uncompressed != expect) { return false; }

    // Double the expanded size for margin.
    want = expect * 2 + 64;
    if (want < sizeof(hdr)) { want = sizeof(hdr); }

    if (*scratch == NULL) {
        *scratch = (u8 *)malloc(want);
        if (*scratch == NULL) { return false; }
    } else {
        u8 *grown = (u8 *)realloc(*scratch, want);
        if (grown == NULL) { return false; }
        *scratch = grown;
    }

    if (fseek(sRomFile, (long)blockOff, SEEK_SET) != 0) { return false; }
    got = (u32)fread(*scratch, 1, want, sRomFile);
    if (got < sizeof(hdr)) { return false; }

    {
        u32 outSize = 0;
        u8 *out = rom_assets_decompress((u32 *)*scratch, &outSize);
        if (out == NULL) { return false; }
        if (outSize != expect) { free(out); return false; }
        memcpy(dst, out, expect);
        free(out);
    }
    return true;
}

// Load the twelve textures into one contiguous buffer in cn_tex.c slot order.
static bool load_textures(void) {
    u8 *scratch = NULL;
    u32 i;
    u32 dstOff = 0;
    u32 cachedBlock = 0;
    u8 *blockBuf = NULL;
    bool ok = false;

    sTextures = (u8 *)malloc(CN_ROM_TEXTURE_BYTES);
    if (sTextures == NULL) { goto done; }

    for (i = 0; i < CN_ROM_TEXTURE_COUNT; i++) {
        const struct CnRomTexDesc *d = &sTexDesc[i];

        if (blockBuf == NULL || d->block != cachedBlock) {
            u32 blockSize;

            // Entries in one block share the expanded size.
            switch (d->block) {
                case 0x1EC940: blockSize = 209680; break;
                case 0x293360: blockSize = 56928;  break;
                case 0x25C280: blockSize = 30208;  break;
                default: goto done;
            }
            if (blockBuf == NULL) {
                blockBuf = (u8 *)malloc(209680);
                if (blockBuf == NULL) { goto done; }
            }
            if (!load_block(d->block, blockBuf, blockSize, &scratch)) { goto done; }
            cachedBlock = d->block;
        }

        memcpy(sTextures + dstOff, blockBuf + d->off, d->size);
        dstOff += d->size;
    }

    ok = (dstOff == CN_ROM_TEXTURE_BYTES);

done:
    free(scratch);
    free(blockBuf);
    if (!ok) {
        free(sTextures);
        sTextures = NULL;
    }
    return ok;
}

bool cn_rom_assets_load(const char *romPath) {
    u8  *scratch = NULL;
    bool ok = false;

    if (sSeg2 != NULL) { return true; }
    if (romPath == NULL) { return false; }

    sRomFile = fopen(romPath, "rb");
    if (sRomFile == NULL) { return false; }

    // --- segment 2: glyphs, HUD cells, dialogs, names ----------------------
    sSeg2 = (u8 *)malloc(CN_ROM_SEG2_SIZE);
    if (sSeg2 == NULL) { goto done; }
    if (!load_block(CN_ROM_SEG2_MIO0_OFF, sSeg2, CN_ROM_SEG2_SIZE, &scratch)) { goto done; }
    free(scratch);
    scratch = NULL;

    if (!validate_segment(sSeg2)) { goto done; }

    // Expand glyphs once into a flat 32-byte table.
    sGlyphs = (u8 *)malloc(CN_ROM_GLYPH_BYTES);
    if (sGlyphs == NULL) { goto done; }
    {
        u32 i;
        for (i = 0; i < CN_ROM_GLYPH_COUNT; i++) {
            build_glyph(sGlyphs + i * 32, sSeg2 + CN_ROM_GLYPH_OFF + i * 0x20);
        }
    }
    sCnGlyphs16x16 = sGlyphs;

    // --- course / act names ------------------------------------------------
    if (!build_names()) { goto done; }

    // --- dialog text (UTF-8) ------------------------------------------------
    if (!build_dialog_strings()) { goto done; }

    // --- the twelve localised textures ------------------------------------
    if (!load_textures()) { goto done; }

    if (getenv("CN_ROM_ASSETS_DEBUG") != NULL) {
        const u8 *d0 = cn_rom_dialog_str(0);
        fprintf(stderr, "cn_rom_assets: glyph FNV %08X, hud0 FNV %08X, "
                        "dialog0 FNV %08X, tex FNV %08X, "
                        "course FNV %08X, act FNV %08X\n",
                fnv1a(sGlyphs, CN_ROM_GLYPH_BYTES),
                fnv1a(cn_rom_hud_cell(0), CN_ROM_HUD_CELL_SIZE),
                (d0 != NULL) ? fnv1a(d0, 256) : 0,
                fnv1a(sTextures, CN_ROM_TEXTURE_BYTES),
                fnv1a(&sCourseNames[0][0], (u32)sizeof(sCourseNames)),
                fnv1a(&sActNames[0][0], (u32)sizeof(sActNames)));
    }

    ok = true;

done:
    free(scratch);
    if (!ok) {
        free(sSeg2);
        free(sGlyphs);
        free(sTextures);
        sSeg2 = NULL;
        sGlyphs = NULL;
        sTextures = NULL;
        sCnGlyphs16x16 = NULL;
        if (sRomFile != NULL) {
            fclose(sRomFile);
            sRomFile = NULL;
        }
    }
    return ok;
}

const u8 *cn_rom_glyphs(void) {
    return sGlyphs;
}

const u8 *cn_rom_hud_cell(u32 index) {
    if (sSeg2 == NULL || index >= CN_ROM_HUD_COUNT) { return NULL; }
    return sSeg2 + CN_ROM_HUD_OFF + index * CN_ROM_HUD_CELL_SIZE;
}

u32 cn_rom_dialog_count(void) {
    return CN_ROM_DIALOG_COUNT;
}

static const u8 *dialog_entry(u32 index) {
    if (sSeg2 == NULL || index >= CN_ROM_DIALOG_COUNT) { return NULL; }
    return sSeg2 + CN_ROM_DIALOG_OFF + index * CN_ROM_DIALOG_STRIDE;
}

u32 cn_rom_dialog_lines(u32 index) {
    const u8 *e = dialog_entry(index);
    return (e != NULL) ? e[CN_ROM_DIALOG_LINES] : 0;
}

u32 cn_rom_dialog_left(u32 index) {
    const u8 *e = dialog_entry(index);
    return (e != NULL) ? read_be16(e + CN_ROM_DIALOG_LEFT) : 0;
}

u32 cn_rom_dialog_width(u32 index) {
    const u8 *e = dialog_entry(index);
    return (e != NULL) ? read_be16(e + CN_ROM_DIALOG_WIDTH) : 0;
}

const u8 *cn_rom_dialog_str(u32 index) {
    if (index >= CN_ROM_DIALOG_COUNT) { return NULL; }
    return sDialogStrs[index];
}

// The raw iQue pointer for one entry, straight out of segment 2.
static const u8 *dialog_raw_str(u32 index) {
    const u8 *e = dialog_entry(index);
    u32 addr;

    if (e == NULL) { return NULL; }
    addr = read_be32(e + CN_ROM_DIALOG_STR);
    if (addr < CN_ROM_SEG_BASE || addr - CN_ROM_SEG_BASE >= CN_ROM_SEG2_SIZE) {
        return NULL;
    }
    return sSeg2 + (addr - CN_ROM_SEG_BASE);
}

// Convert all dialog strings to UTF-8. Missing entries remain NULL so the
// vanilla dialog stays visible.
static bool build_dialog_strings(void) {
    u32 i;

    for (i = 0; i < CN_ROM_DIALOG_COUNT; i++) {
        const u8 *raw = dialog_raw_str(i);
        s32 size;

        if (raw == NULL) {
            sDialogStrs[i] = NULL;
            continue;
        }

        size = cn_ique_to_utf8_size(raw);
        if (size <= 0) { return false; }

        sDialogStrs[i] = (u8 *)malloc((size_t) size);
        if (sDialogStrs[i] == NULL) { return false; }

        if (cn_ique_to_utf8(raw, sDialogStrs[i], size) < 0) { return false; }
    }

    return true;
}

const u8 *cn_rom_course_name(u32 slot) {
    if (sSeg2 == NULL || slot >= CN_ROM_COURSE_COUNT) { return NULL; }
    return sCourseNames[slot];
}

const u8 *cn_rom_act_name(u32 index) {
    if (sSeg2 == NULL || index >= CN_ROM_ACT_MAIN_COUNT) { return NULL; }
    return sActNames[index];
}

bool cn_rom_name_contains(const u8 *str) {
    u32 i;

    if (str == NULL) { return false; }

    for (i = 0; i < CN_ROM_COURSE_COUNT; i++) {
        if (str >= sCourseNames[i] && str < sCourseNames[i] + CN_ROM_NAME_BYTES) { return true; }
    }
    for (i = 0; i < CN_ROM_ACT_MAIN_COUNT; i++) {
        if (str >= sActNames[i] && str < sActNames[i] + CN_ROM_NAME_BYTES) { return true; }
    }

    return false;
}

const u8 *cn_rom_seg(u32 offset) {
    if (sSeg2 == NULL || offset >= CN_ROM_SEG2_SIZE) { return NULL; }
    return sSeg2 + offset;
}

const u8 *cn_rom_texture(u32 index) {
    u32 offset = 0;
    u32 i;

    if (sTextures == NULL || index >= CN_ROM_TEXTURE_COUNT) { return NULL; }
    for (i = 0; i < index; i++) { offset += sTexDesc[i].size; }
    return sTextures + offset;
}

bool cn_rom_read(u32 offset, void *dst, u32 size) {
    if (sRomFile == NULL || dst == NULL) { return false; }
    if (fseek(sRomFile, (long)offset, SEEK_SET) != 0) { return false; }
    return fread(dst, 1, size, sRomFile) == size;
}
