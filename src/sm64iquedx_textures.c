// Applies localised textures and gauge geometry in place.

#include <stdbool.h>
#include "sm64iquedx_textures.h"

#include <string.h>

// Vtx is required for the gauge overlay.
#include <ultra64.h>

#include "types.h"
#include "macros.h"
#include "game/segment2.h"
#include "sm64iquedx.h"
#include "sm64iquedx_dynos_tex.h"
#include "sm64iquedx_rom.h"
#include "data/texture_overrides.h"

// gfx_pc.h is C++-only; declare the one used entry point locally.
void gfx_texture_cache_clear(void);

// Texture arrays created by ROM_ASSET_LOAD_TEXTURE(). These stay untouched:
// they are the vanilla (English) icons and keep their own DynOS slots. While
// "Chinese textures" is on, sm64iquedx_textures_select() hands the renderer
// the localised copies below instead, which are separate DynOS slots too.
extern u8 texture_power_meter_left_side[];
extern u8 texture_power_meter_right_side[];
// Vanilla gauge wedge arrays. Mod `.tex` files and DynOS packs can replace
// their pixels, but built-in Lua HUD calls still pass these array pointers.
extern u8 texture_power_meter_one_segments[];
extern u8 texture_power_meter_two_segments[];
extern u8 texture_power_meter_three_segments[];
extern u8 texture_power_meter_four_segments[];
extern u8 texture_power_meter_five_segments[];
extern u8 texture_power_meter_six_segments[];
extern u8 texture_power_meter_seven_segments[];
extern u8 texture_power_meter_full[];
// Act-selector board textures.
extern u8 texture_menu_course_upper[];
extern u8 texture_menu_course_lower[];
extern u8 title_texture_0A0001C0[];
extern u8 title_texture_0A000E40[];
extern u8 title_texture_0A001AC0[];
extern u8 title_texture_0A002740[];
extern u8 title_texture_0A0033C0[];
extern u8 title_texture_0A004040[];
extern u8 title_texture_0A004CC0[];
extern u8 title_texture_0A005940[];

// Localised copies filled from the iQue ROM.
ALIGNED8 u8 sSm64IqueDxTexPowerMeterLeftSide[SM64IQUEDX_TEX_POWER_METER_BYTES];
ALIGNED8 u8 sSm64IqueDxTexPowerMeterRightSide[SM64IQUEDX_TEX_POWER_METER_BYTES];
ALIGNED8 u8 sSm64IqueDxTexMenuCourseUpper[SM64IQUEDX_TEX_MENU_COURSE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexMenuCourseLower[SM64IQUEDX_TEX_MENU_COURSE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A0001C0[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A000E40[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A001AC0[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A002740[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A0033C0[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A004040[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A004CC0[SM64IQUEDX_TEX_TITLE_BYTES];
ALIGNED8 u8 sSm64IqueDxTexTitle0A005940[SM64IQUEDX_TEX_TITLE_BYTES];

// Gauge vertices moved by iQue.
extern Vtx vertex_power_meter_health_segments[];

// Socket halves stay fixed; only the wedge inside them moves.
// The eight gauge wedges, by DynOS name and vanilla array pointer. Lua mods
// obtain the textures through get_texture_info(), which hands out DynOS nodes
// instead of the vanilla arrays, so identity alone is not enough to recognise
// them.
static const char *const sGaugeTextureNames[] = {
    "texture_power_meter_one_segments",
    "texture_power_meter_two_segments",
    "texture_power_meter_three_segments",
    "texture_power_meter_four_segments",
    "texture_power_meter_five_segments",
    "texture_power_meter_six_segments",
    "texture_power_meter_seven_segments",
    "texture_power_meter_full",
};

static u8 *const sGaugeVanillaTextures[] = {
    texture_power_meter_one_segments,
    texture_power_meter_two_segments,
    texture_power_meter_three_segments,
    texture_power_meter_four_segments,
    texture_power_meter_five_segments,
    texture_power_meter_six_segments,
    texture_power_meter_seven_segments,
    texture_power_meter_full,
};

#define sm64iquedx_GAUGE_TEXTURE_COUNT ((u32)(sizeof(sGaugeTextureNames) / sizeof(sGaugeTextureNames[0])))

// DynOS lookups used to recognise HD pack textures and their sizes.
bool dynos_texture_get(const char* textureName, struct TextureInfo* outTextureInfo);
bool dynos_texture_get_from_data(const Texture *tex, struct TextureInfo* outTextureInfo);

struct Sm64IqueDxTextureSlot {
    const char *name;    // builtin DynOS texture name
    u8 *vanilla;         // the vanilla array rom_assets_load() filled
    u8 *localised;       // the module's iQue copy, used while active
    u32 tex;             // index into the runtime iQue texture set
    u32 size;
};

static struct Sm64IqueDxTextureSlot sSlots[] = {
    { "texture_power_meter_left_side",  texture_power_meter_left_side,  sSm64IqueDxTexPowerMeterLeftSide,  0, SM64IQUEDX_TEX_POWER_METER_BYTES },
    { "texture_power_meter_right_side", texture_power_meter_right_side, sSm64IqueDxTexPowerMeterRightSide, 1, SM64IQUEDX_TEX_POWER_METER_BYTES },
    { "texture_menu_course_upper",      texture_menu_course_upper,      sSm64IqueDxTexMenuCourseUpper,     2, SM64IQUEDX_TEX_MENU_COURSE_BYTES },
    { "texture_menu_course_lower",      texture_menu_course_lower,      sSm64IqueDxTexMenuCourseLower,     3, SM64IQUEDX_TEX_MENU_COURSE_BYTES },
    { "title_texture_0A0001C0",         title_texture_0A0001C0,         sSm64IqueDxTexTitle0A0001C0,       4, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A000E40",         title_texture_0A000E40,         sSm64IqueDxTexTitle0A000E40,       5, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A001AC0",         title_texture_0A001AC0,         sSm64IqueDxTexTitle0A001AC0,       6, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A002740",         title_texture_0A002740,         sSm64IqueDxTexTitle0A002740,       7, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A0033C0",         title_texture_0A0033C0,         sSm64IqueDxTexTitle0A0033C0,       8, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A004040",         title_texture_0A004040,         sSm64IqueDxTexTitle0A004040,       9, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A004CC0",         title_texture_0A004CC0,         sSm64IqueDxTexTitle0A004CC0,      10, SM64IQUEDX_TEX_TITLE_BYTES },
    { "title_texture_0A005940",         title_texture_0A005940,         sSm64IqueDxTexTitle0A005940,      11, SM64IQUEDX_TEX_TITLE_BYTES },
};

#define sm64iquedx_textures_SLOT_COUNT ((u32)(sizeof(sSlots) / sizeof(sSlots[0])))

// True when a mod `.tex` file overrides this vanilla texture. DynOS returns
// the custom texture's raw pixels for a mod `.tex`, while a HD pack override
// keeps the builtin pointer, so the pointer reveals which layer supplied it.
static bool sm64iquedx_textures_slot_mod_override(u32 index) {
    struct TextureInfo info;

    if (!dynos_texture_get(sSlots[index].name, &info)) { return false; }
    return info.texture != NULL && (const u8 *) info.texture != sSlots[index].vanilla;
}

// Restores the gauge height loaded from the active game ROM.
static f32 sGaugeYRom[SM64IQUEDX_POW_METER_GAUGE_VTX_COUNT];
static bool sGaugeCaptured = false;

static void sm64iquedx_textures_capture_gauge(void) {
    u32 i;
    for (i = 0; i < SM64IQUEDX_POW_METER_GAUGE_VTX_COUNT; i++) {
        sGaugeYRom[i] = vertex_power_meter_health_segments[i].v.ob[1];
    }
    sGaugeCaptured = true;
}

// The gauge artwork and vertices move together.
static void sm64iquedx_textures_apply_gauge(bool active) {
    u32 i;

    for (i = 0; i < SM64IQUEDX_POW_METER_GAUGE_VTX_COUNT; i++) {
        vertex_power_meter_health_segments[i].v.ob[1] =
            active ? (f32) sSm64IqueDxPowMeterGaugeY_cn[i] : sGaugeYRom[i];
    }
}

s32 sm64iquedx_textures_gauge_dy(void) {
    if (!sGaugeCaptured) { return 0; }
    // Vertex Y grows upward; a smaller value is lower on screen.
    return (s32) (sSm64IqueDxPowMeterGaugeY_us[0] - vertex_power_meter_health_segments[0].v.ob[1]);
}

// Returns the width, in texels, of the grid `texelScale` was measured against
// when `texture` is one of the gauge wedges.
//
// Callers reach the wedges through two kinds of pointers:
//   * the vanilla 32x32 array -- native C HUD code, and built-in Lua
//     `hud_render_power_meter*` bindings, which keep the vanilla pointer even
//     when a mod `.tex` file or a DynOS pack overrides the pixels. Measured in
//     vanilla texels.
//   * a decoded pixel buffer -- what smlua_to_texture_info hands to the
//     renderer for a DynOS pack or a mod `.tex` override (the Reloaded upscale
//     is 512x512; mod `.tex` files are usually 32x32). Measured in that
//     image's own texels.
// Both must match, and each needs a different texel-to-pixel factor.
static bool sm64iquedx_textures_gauge_wedge_width(const void *texture, f32 *texelWidth) {
    u32 i;

    for (i = 0; i < sm64iquedx_GAUGE_TEXTURE_COUNT; i++) {
        if (texture == (const void *) sGaugeVanillaTextures[i]) {
            *texelWidth = 32.0f;
            return true;
        }
    }

    for (i = 0; i < sm64iquedx_GAUGE_TEXTURE_COUNT; i++) {
        struct TextureInfo info, resolved;

        if (!dynos_texture_get(sGaugeTextureNames[i], &info)) { continue; }
        if (info.texture == NULL) { continue; }
        if (texture == (const void *) info.texture) {
            *texelWidth = (f32) info.width;
            return true;
        }
        if (!dynos_texture_get_from_data(info.texture, &resolved)) { continue; }
        if (texture == (const void *) resolved.texture) {
            *texelWidth = (f32) resolved.width;
            return true;
        }
    }

    return false;
}

// True when the power-meter shell on screen uses the iQue artwork, whose
// gauge socket sits four texels lower than the US one:
//   * the ROM-localised textures are applied (gauge vertex offset non-zero), or
//   * a DynOS pack or mod `.tex` replaced the 32x64 shell halves with the iQue
//     artwork.
//
// The second case cannot be told from the size alone: the US Render96 redraw
// is also 256x512 and its socket sits at the US height, and mod `.tex` files
// keep the low-resolution 32x64 grid. What does differ is where the shell sits
// in its cell (iQue keeps its bottom edge around 85% of the height, US redraws
// around 79%), so measure that once per pixel buffer. A transparent shell has
// no opaque row, so it measures false.
static bool sHdShellChecked = false;
static const void *sHdShellPixels = NULL;
static bool sHdShellIsIque = false;

static bool sm64iquedx_textures_hd_shell_is_ique(void) {
    struct TextureInfo info, resolved;
    const u8 *pixels;
    u32 width, height, bottom, y, x;

    if (!dynos_texture_get("texture_power_meter_left_side", &info)) { return false; }
    if (info.texture == NULL) { return false; }
    if (!dynos_texture_get_from_data(info.texture, &resolved)) { return false; }
    if (resolved.format != G_IM_FMT_RGBA || resolved.size != G_IM_SIZ_32b) { return false; }
    pixels = (const u8 *) resolved.texture;
    if (pixels == NULL || resolved.width == 0 || resolved.height == 0) { return false; }

    if (!sHdShellChecked || sHdShellPixels != (const void *) pixels) {
        width = resolved.width;
        height = resolved.height;
        bottom = 0;
        for (y = height; y > 0 && bottom == 0; y--) {
            for (x = 0; x < width; x++) {
                if (pixels[((y - 1) * width + x) * 4 + 3] > 128) {
                    bottom = y;
                    break;
                }
            }
        }
        sHdShellIsIque = bottom * 100 >= height * 82;
        sHdShellPixels = (const void *) pixels;
        sHdShellChecked = true;
    }

    return sHdShellIsIque;
}

// True when the shell that will actually be shown is the iQue layout: either
// the localised module buffer is selected (Chinese textures on and no mod
// `.tex` override on the shell), or the visible shell pixels are iQue art.
static bool sm64iquedx_textures_shell_is_ique(bool texturesActive) {
    if (texturesActive && !sm64iquedx_textures_slot_mod_override(0)) {
        return true;
    }
    return sm64iquedx_textures_hd_shell_is_ique();
}

// Refresh the gauge geometry after mods have loaded or a level is entered,
// when a mod `.tex` can override the power-meter shell.
void sm64iquedx_textures_refresh_gauge(void) {
    if (!sGaugeCaptured) {
        sm64iquedx_textures_capture_gauge();
    }
    sm64iquedx_textures_apply_gauge(
        sm64iquedx_textures_shell_is_ique(gSm64IqueDxTexturesActive != 0));
}

static bool sm64iquedx_textures_gauge_shell_is_ique(void) {
    if (sGaugeCaptured && sm64iquedx_textures_gauge_dy() != 0) { return true; }
    return sm64iquedx_textures_hd_shell_is_ique();
}

f32 sm64iquedx_textures_gauge_texture_dy(const void *texture, f32 texelScale) {
    f32 texelWidth;
    s32 dy;

    if (!sGaugeCaptured || texture == NULL) { return 0.0f; }
    if (!sm64iquedx_textures_gauge_shell_is_ique()) { return 0.0f; }
    if (!sm64iquedx_textures_gauge_wedge_width(texture, &texelWidth)) { return 0.0f; }

    // Four vanilla texels, in the caller's texel grid, then in HUD pixels.
    dy = (s32) sSm64IqueDxPowMeterGaugeY_us[0] - (s32) sSm64IqueDxPowMeterGaugeY_cn[0];
    return (f32) dy * (texelWidth / 32.0f) * texelScale;
}

const u8 *sm64iquedx_textures_select(const u8 *texture) {
    u32 i;

    if (texture == NULL || !gSm64IqueDxTexturesActive) { return texture; }

    for (i = 0; i < sm64iquedx_textures_SLOT_COUNT; i++) {
        if (texture == sSlots[i].vanilla) {
            // A mod `.tex` overriding the same builtin texture wins over the
            // localised copy; otherwise a mod shell would mix with iQue wedges.
            if (sm64iquedx_textures_slot_mod_override(i)) { return texture; }
            return sSlots[i].localised;
        }
    }
    return texture;
}

void sm64iquedx_textures_apply(bool active) {
    u32 i;

    if (!sGaugeCaptured) {
        sm64iquedx_textures_capture_gauge();
    }

    if (active) {
        for (i = 0; i < sm64iquedx_textures_SLOT_COUNT; i++) {
            const u8 *localised = sm64iquedx_rom_texture(sSlots[i].tex);
            if (localised != NULL) {
                memcpy(sSlots[i].localised, localised, sSlots[i].size);
            }
        }
    }

    sm64iquedx_textures_apply_gauge(sm64iquedx_textures_shell_is_ique(active));

    // Texture cache keys omit pixel contents, so changed arrays must evict it.
    gfx_texture_cache_clear();
}

void sm64iquedx_textures_on_rom_loaded(bool active) {
    // Reloaded vertices invalidate the previous gauge snapshot.
    sGaugeCaptured = false;
    sm64iquedx_textures_apply(active);
}
