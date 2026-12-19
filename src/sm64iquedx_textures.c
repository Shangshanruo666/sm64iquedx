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

// Gauge wedges are matched by identity when adjusting HUD quads.
extern u8 texture_power_meter_one_segments[];
extern u8 texture_power_meter_two_segments[];
extern u8 texture_power_meter_three_segments[];
extern u8 texture_power_meter_four_segments[];
extern u8 texture_power_meter_five_segments[];
extern u8 texture_power_meter_six_segments[];
extern u8 texture_power_meter_seven_segments[];
extern u8 texture_power_meter_full[];

// Socket halves stay fixed; only the wedge inside them moves.
static u8 *const sGaugeTextures[] = {
    texture_power_meter_one_segments,
    texture_power_meter_two_segments,
    texture_power_meter_three_segments,
    texture_power_meter_four_segments,
    texture_power_meter_five_segments,
    texture_power_meter_six_segments,
    texture_power_meter_seven_segments,
    texture_power_meter_full,
};

#define sm64iquedx_GAUGE_TEXTURE_COUNT ((u32)(sizeof(sGaugeTextures) / sizeof(sGaugeTextures[0])))

struct Sm64IqueDxTextureSlot {
    u8 *vanilla;         // the vanilla array rom_assets_load() filled
    u8 *localised;       // the module's iQue copy, used while active
    u32 tex;             // index into the runtime iQue texture set
    u32 size;
};

static struct Sm64IqueDxTextureSlot sSlots[] = {
    { texture_power_meter_left_side,  sSm64IqueDxTexPowerMeterLeftSide,  0, SM64IQUEDX_TEX_POWER_METER_BYTES },
    { texture_power_meter_right_side, sSm64IqueDxTexPowerMeterRightSide, 1, SM64IQUEDX_TEX_POWER_METER_BYTES },
    { texture_menu_course_upper,      sSm64IqueDxTexMenuCourseUpper,     2, SM64IQUEDX_TEX_MENU_COURSE_BYTES },
    { texture_menu_course_lower,      sSm64IqueDxTexMenuCourseLower,     3, SM64IQUEDX_TEX_MENU_COURSE_BYTES },
    { title_texture_0A0001C0,         sSm64IqueDxTexTitle0A0001C0,       4, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A000E40,         sSm64IqueDxTexTitle0A000E40,       5, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A001AC0,         sSm64IqueDxTexTitle0A001AC0,       6, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A002740,         sSm64IqueDxTexTitle0A002740,       7, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A0033C0,         sSm64IqueDxTexTitle0A0033C0,       8, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A004040,         sSm64IqueDxTexTitle0A004040,       9, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A004CC0,         sSm64IqueDxTexTitle0A004CC0,      10, SM64IQUEDX_TEX_TITLE_BYTES },
    { title_texture_0A005940,         sSm64IqueDxTexTitle0A005940,      11, SM64IQUEDX_TEX_TITLE_BYTES },
};

#define sm64iquedx_textures_SLOT_COUNT ((u32)(sizeof(sSlots) / sizeof(sSlots[0])))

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

f32 sm64iquedx_textures_gauge_texture_dy(const void *texture, f32 texelScale) {
    u32 i;

    if (!sGaugeCaptured || texture == NULL) { return 0.0f; }

    for (i = 0; i < sm64iquedx_GAUGE_TEXTURE_COUNT; i++) {
        if (texture == (const void *) sGaugeTextures[i]) {
            // Convert texel offset to HUD pixels.
            return (f32) sm64iquedx_textures_gauge_dy() * texelScale;
        }
    }

    return 0.0f;
}

const u8 *sm64iquedx_textures_select(const u8 *texture) {
    u32 i;

    if (texture == NULL || !gSm64IqueDxTexturesActive) { return texture; }

    for (i = 0; i < sm64iquedx_textures_SLOT_COUNT; i++) {
        if (texture == sSlots[i].vanilla) { return sSlots[i].localised; }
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

    sm64iquedx_textures_apply_gauge(active);

    // Texture cache keys omit pixel contents, so changed arrays must evict it.
    gfx_texture_cache_clear();
}

void sm64iquedx_textures_on_rom_loaded(bool active) {
    // Reloaded vertices invalidate the previous gauge snapshot.
    sGaugeCaptured = false;
    sm64iquedx_textures_apply(active);
}
