// Overlays textures iQue redrew at the same segment offsets as the US ROM.
// Textures that only iQue inserted are not handled here because they change
// the segment layout.
//
// The power-meter artwork and its four gauge vertices form one unit; both are
// overlaid together.

#include "cn_tex.h"

#include <string.h>
#include <assert.h>

// Vtx is needed for the gauge vertex overlay.
#include <ultra64.h>

#include "segment2.h"
#include "cn_rom_assets.h"
#include "cn_data/cn_tex_overrides.h"

// gfx_pc.h is not valid from this C file; declare the required function.
void gfx_texture_cache_clear(void);

// Texture arrays filled by ROM_ASSET_LOAD_TEXTURE(). Their sizes must match the
// asset declarations exactly.
extern u8 texture_power_meter_left_side[];
extern u8 texture_power_meter_right_side[];
// Act-selector wood sign; both ROMs place it at the same segment offset.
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

// ROM_ASSET_LOAD_VTX(vertex_power_meter_health_segments, ..., 64) in
// actors/common1.c (via power_meter/model.inc.c) declares Vtx[4]. Its ob[1] is
// the only geometry iQue moved in the whole segment.
extern Vtx vertex_power_meter_health_segments[];

// Gauge wedge textures, compared by identity for the HUD Y correction.
extern u8 texture_power_meter_one_segments[];
extern u8 texture_power_meter_two_segments[];
extern u8 texture_power_meter_three_segments[];
extern u8 texture_power_meter_four_segments[];
extern u8 texture_power_meter_five_segments[];
extern u8 texture_power_meter_six_segments[];
extern u8 texture_power_meter_seven_segments[];
extern u8 texture_power_meter_full[];

// Only the wedges move; the socket halves stay at the US position.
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

#define CN_GAUGE_TEXTURE_COUNT ((u32)(sizeof(sGaugeTextures) / sizeof(sGaugeTextures[0])))

struct CnTexSlot {
    u8 *target;          // the vanilla array rom_assets_load() filled
    u32 tex;             // index into the runtime iQue texture set
    u32 size;
};

// Backup offsets are derived at runtime. `tex` indexes the texture set loaded
// from the iQue ROM.
static struct CnTexSlot sSlots[] = {
    { texture_power_meter_left_side,  0, 4096 },
    { texture_power_meter_right_side, 1, 4096 },
    { texture_menu_course_upper,      2, 4096 },
    { texture_menu_course_lower,      3, 4096 },
    { title_texture_0A0001C0,         4, 3200 },
    { title_texture_0A000E40,         5, 3200 },
    { title_texture_0A001AC0,         6, 3200 },
    { title_texture_0A002740,         7, 3200 },
    { title_texture_0A0033C0,         8, 3200 },
    { title_texture_0A004040,         9, 3200 },
    { title_texture_0A004CC0,        10, 3200 },
    { title_texture_0A005940,        11, 3200 },
};

#define CN_TEX_SLOT_COUNT ((u32)(sizeof(sSlots) / sizeof(sSlots[0])))

// 4 * 4096 (power meter + the two act-selector boards) + 8 * 3200 (title
// frames) = 41984.
#define CN_TEX_BACKUP_SIZE 41984

// The original US pixels, so the pack can be switched back off at runtime.
//
// Capture the backup after rom_assets_load() and before the first overlay.
static u8 sUsBackup[CN_TEX_BACKUP_SIZE];
static u32 sBackupOffset[CN_TEX_SLOT_COUNT];
static bool sBackedUp = false;

// Preserve the gauge Y loaded from the active game ROM, which may already be
// the iQue value.
static f32 sGaugeYRom[CN_POW_METER_GAUGE_VTX_COUNT];
static bool sGaugeCaptured = false;

static void cn_tex_capture_backup(void) {
    u32 i, offset = 0;

    for (i = 0; i < CN_TEX_SLOT_COUNT; i++) {
        sBackupOffset[i] = offset;
        offset += sSlots[i].size;
    }
    assert(offset <= CN_TEX_BACKUP_SIZE);

    for (i = 0; i < CN_TEX_SLOT_COUNT; i++) {
        memcpy(&sUsBackup[sBackupOffset[i]], sSlots[i].target, sSlots[i].size);
    }

    // Snapshot the gauge and pixels together; a ROM reload invalidates both.
    for (i = 0; i < CN_POW_METER_GAUGE_VTX_COUNT; i++) {
        sGaugeYRom[i] = vertex_power_meter_health_segments[i].v.ob[1];
    }
    sGaugeCaptured = true;

    sBackedUp = true;
}

// Move the health gauge to where iQue drew it.
//
// The artwork and gauge vertices form one unit and move together.
static void cn_tex_apply_gauge(bool active) {
    u32 i;

    for (i = 0; i < CN_POW_METER_GAUGE_VTX_COUNT; i++) {
        vertex_power_meter_health_segments[i].v.ob[1] =
            active ? (f32) sCnPowMeterGaugeY_cn[i] : sGaugeYRom[i];
    }
}

s32 cn_tex_gauge_dy(void) {
    if (!sGaugeCaptured) { return 0; }
    // Read the offset from the active vertices so the DJUI path and the vanilla
    // display list cannot disagree. Vertex y grows upward.
    return (s32) (sCnPowMeterGaugeY_us[0] - vertex_power_meter_health_segments[0].v.ob[1]);
}

f32 cn_tex_gauge_texture_dy(const void *texture, f32 texelScale) {
    u32 i;

    if (!sGaugeCaptured || texture == NULL) { return 0.0f; }

    for (i = 0; i < CN_GAUGE_TEXTURE_COUNT; i++) {
        if (texture == (const void *) sGaugeTextures[i]) {
            // Convert the texel offset into HUD pixels.
            return (f32) cn_tex_gauge_dy() * texelScale;
        }
    }

    return 0.0f;
}

void cn_tex_apply(bool active) {
    u32 i;

    if (!sBackedUp) {
        cn_tex_capture_backup();
    }

    for (i = 0; i < CN_TEX_SLOT_COUNT; i++) {
        const u8 *localised = active ? cn_rom_texture(sSlots[i].tex) : NULL;
        memcpy(sSlots[i].target,
               (localised != NULL) ? localised : &sUsBackup[sBackupOffset[i]],
               sSlots[i].size);
    }

    cn_tex_apply_gauge(active);

    // The texture cache keys on source address and format, not contents.
    gfx_texture_cache_clear();
}

void cn_tex_on_rom_loaded(bool active) {
    // Refresh the backup after rom_assets_load() replaces the textures.
    sBackedUp = false;
    cn_tex_apply(active);
}

