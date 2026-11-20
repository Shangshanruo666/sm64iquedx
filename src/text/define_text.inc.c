// == dialog ==
// (defines en_dialog_table etc.)

// iQue dialog strings are loaded by src/game/cn_rom_assets.c and exposed
// through cn_dialog_<id> / cn_dialog_lines_<id> accessors. These are runtime
// expressions, so they cannot be used in static initialisers.
//
// This file is textconv'd and included from segment2.c. Declare the two
// accessors locally because including cn_rom_assets.h here breaks header order.
extern const u8 *cn_rom_dialog_str(u32 index);
extern u32 cn_rom_dialog_lines(u32 index);
#include "text/cn_dialogs_cn.inc.c"

// Vanilla ROM-backed text buffers (filled by dialog_assets.inc.c below).
#define DEFINE_DIALOG(id, _1, _2, _3, _4, _len) \
    static u8 dialog_text_ ## id[_len] = { 0xFF };
#include "dialogs.h"

#undef DEFINE_DIALOG

#undef DEFINE_DIALOG

// Keep the original entries on ROM-backed buffers so reads before
// apply_cn_text_pack() remain valid.
#define DEFINE_DIALOG(id, unused, linesPerBox, leftOffset, width, _) \
    static const struct DialogEntry dialog_entry_orig_ ## id = { \
        unused, linesPerBox, leftOffset, width, dialog_text_ ## id, NULL, false \
    };

#include "dialogs.h"

#undef DEFINE_DIALOG

// Non-zero while the Chinese (iQue) pack supplies the dialog / course / act
// text. iquedx_session_init() sets it before the tables are first used.
u8 gCnTextPackActive = 1;
#define DEFINE_DIALOG(id, _1, _2, _3, _4, _5) &dialog_entry_orig_ ## id,

const struct DialogEntry *const seg2_dialog_original[] = {
#include "dialogs.h"
    NULL
};

#undef DEFINE_DIALOG

// == courses ==
// (defines en_course_name_table etc.)
// The game duplicates this in levels/menu/leveldata.c in EU, so we split
// it out into a separate include file.

#define COURSE_TABLE seg2_course_name_table
#include "define_courses.inc.c"

// == acts ==
// (defines en_act_name_table etc.)

// Emit ROM-backed vanilla buffers so apply_cn_text_pack() can switch the
// act-name table at runtime.
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    static u8 act_name_ ## id ## _1[a] = { 0xFF }; \
    static u8 act_name_ ## id ## _2[b] = { 0xFF }; \
    static u8 act_name_ ## id ## _3[c] = { 0xFF }; \
    static u8 act_name_ ## id ## _4[d] = { 0xFF }; \
    static u8 act_name_ ## id ## _5[e] = { 0xFF }; \
    static u8 act_name_ ## id ## _6[f] = { 0xFF };

#define SECRET_STAR(id, name)
#define CASTLE_SECRET_STARS(str)

#undef EXTRA_TEXT
#define EXTRA_TEXT(id, str) \
    static u8 extra_text_ ## id[str] = { 0xFF };

#include "courses.h"

#undef COURSE_ACTS
#undef EXTRA_TEXT

// The active table starts with vanilla names and is overlaid by
// apply_cn_text_pack().
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    (u8 *)(void *)act_name_ ## id ## _1, (u8 *)(void *)act_name_ ## id ## _2, (u8 *)(void *)act_name_ ## id ## _3, \
    (u8 *)(void *)act_name_ ## id ## _4, (u8 *)(void *)act_name_ ## id ## _5, (u8 *)(void *)act_name_ ## id ## _6,
#define EXTRA_TEXT(id, str) (u8 *)(void *)extra_text_ ## id,

// Active table. Non-const so apply_cn_text_pack() can swap each slot between
// the loader's CN name and the vanilla ROM-backed buffer.
u8* seg2_act_name_table[] = {
#include "courses.h"
    NULL
};

// Independent vanilla pointer list used when the pack is off.
#undef COURSE_ACTS
#undef EXTRA_TEXT
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    (u8 *)(void *)act_name_ ## id ## _1, (u8 *)(void *)act_name_ ## id ## _2, (u8 *)(void *)act_name_ ## id ## _3, \
    (u8 *)(void *)act_name_ ## id ## _4, (u8 *)(void *)act_name_ ## id ## _5, (u8 *)(void *)act_name_ ## id ## _6,
#define EXTRA_TEXT(id, str) (const u8 *)(void *)extra_text_ ## id,

const u8 *const cn_act_name_vanilla[] = {
#include "courses.h"
    NULL
};

#undef COURSE_ACTS
#undef EXTRA_TEXT

// The "original" table keeps the vanilla pointers in every build so Lua and
// the dialog restore path always see unmodified text.
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    act_name_ ## id ## _1, act_name_ ## id ## _2, act_name_ ## id ## _3, \
    act_name_ ## id ## _4, act_name_ ## id ## _5, act_name_ ## id ## _6,
#define EXTRA_TEXT(id, str) extra_text_ ## id,

const u8* seg2_act_name_table_original[] = {
#include "courses.h"
    NULL
};

#undef COURSE_ACTS
#undef EXTRA_TEXT

// ROM assets fill the vanilla buffers declared above.
#include "dialog_assets.inc.c"
#include "courses_assets.inc.c"

// Repoint the active dialog entries and course/act name slots at the pack
// selected by gCnTextPackActive. Safe to call repeatedly.
//
// IMPORTANT invariant for seg2_course_name_table[] / seg2_act_name_table[]:
// the pointers installed here are *static* arrays (.rodata / .data), NOT heap
// allocations. The Lua text layer (smlua_text_utils.c) frees a table slot when
// it differs from the original before replacing it, so it must only free
// pointers it allocated itself. It keeps an explicit ownership set for exactly
// this reason: free() on one of these static pointers aborts immediately with
// "free(): invalid size", which is what happened whenever a mod was activated
// (hosting or joining a room calls smlua_init() -> smlua_text_utils_reset_all()).
// If you ever make these pointers heap-allocated, update that ownership set too.
void apply_cn_text_pack(void) {
    // course + act name tables
    {
        extern u8 *seg2_course_name_table[];
        extern u8 *seg2_act_name_table[];
        extern const u8 *const cn_course_name_vanilla[];
        extern const u8 *const cn_act_name_vanilla[];
        // Read out of the player's rom by src/game/cn_rom_assets.c. Declared
        // rather than included for the same reason as the dialog accessors
        // above: this file is textconv'd and pulled into segment2.c, where
        // dragging in game/cn_rom_assets.h breaks the include order.
        extern const u8 *cn_rom_course_name(u32 slot);
        extern const u8 *cn_rom_act_name(u32 index);
        u32 i;

        // Hard upper bounds: die loudly instead of walking off the end of the
        // live table if a NULL sentinel is ever missing. A missing sentinel
        // here silently writes pointers over adjacent .data and shows up much
        // later as "free(): invalid size", which is very hard to trace back.
        #define CN_COURSE_SLOTS 26
        #define CN_ACT_SLOTS    200

        // Which slots does this function own?
        //
        // The two tables are shared with the Lua text layer: a mod (and every
        // romhack -- they all go through smlua_text_utils_course_name_replace()
        // / act_name_replace) can install its own English name in any slot, and
        // that pointer is a heap buffer it owns. Repointing such a slot at the
        // pack's arrays does not just lose the mod's name, it also loses the
        // only reference to its buffer (reset_course_or_act_name() will later
        // see a pointer it does not own and skip the free).
        //
        // A slot is ours to rewrite only when it currently holds something this
        // function itself installed: the vanilla buffer, the rom's CN name, or
        // NULL. Anything else was put there at runtime and must stay -- the same
        // policy as `DialogEntry.replaced` for dialogs, for the same reason: a
        // mod's text is not translatable.
        //
        // `cn_rom_*` is consulted regardless of gCnTextPackActive because it is
        // just the loader's pointer; that keeps the test symmetric, so turning
        // the pack *off* still recognises (and replaces) the CN names it
        // installed the last time it ran.
        //
        // No keep[] array: the test runs inline in the vanilla pass, and the CN
        // overlay below recognises the slots it may touch by "still holds the
        // vanilla pointer". A slot a mod owns never reaches that state here.
        #define CN_IS_OURS(p, vanilla, cn) \
            ((p) == NULL || (p) == (const u8 *)(vanilla) || (p) == (cn))

        // The vanilla buffers first: this is what the pack shows when it is
        // off, and it is the starting point every toggle returns to.
        for (i = 0; i < CN_COURSE_SLOTS && cn_course_name_vanilla[i] != NULL; i++) {
            if (!CN_IS_OURS(seg2_course_name_table[i], cn_course_name_vanilla[i],
                            cn_rom_course_name(i))) { continue; }
            seg2_course_name_table[i] = (u8 *)cn_course_name_vanilla[i];
        }
        for (i = 0; i < CN_ACT_SLOTS && cn_act_name_vanilla[i] != NULL; i++) {
            if (!CN_IS_OURS(seg2_act_name_table[i], cn_act_name_vanilla[i],
                            cn_rom_act_name(i))) { continue; }
            seg2_act_name_table[i] = (u8 *)cn_act_name_vanilla[i];
        }

        if (gCnTextPackActive) {
            // Overlay the rom's names. Without a rom every call returns NULL and
            // the vanilla pointers stay -- which is exactly the intended
            // behaviour: no cartridge, no Chinese text.
            //
            // The act overlay stops at 90 (15 stages x 6 acts). Slots 90..96 are
            // the port's extra texts, which the Lua text layer addresses by
            // index and expects to be the vanilla buffers.
            for (i = 0; i < CN_COURSE_SLOTS && cn_course_name_vanilla[i] != NULL; i++) {
                const u8 *p = cn_rom_course_name(i);
                if (seg2_course_name_table[i] != cn_course_name_vanilla[i]) { continue; }
                if (p != NULL) { seg2_course_name_table[i] = (u8 *)p; }
            }
            for (i = 0; i < 90 && cn_act_name_vanilla[i] != NULL; i++) {
                const u8 *p = cn_rom_act_name(i);
                if (seg2_act_name_table[i] != cn_act_name_vanilla[i]) { continue; }
                if (p != NULL) { seg2_act_name_table[i] = (u8 *)p; }
            }
        }

        #undef CN_IS_OURS
        #undef CN_COURSE_SLOTS
        #undef CN_ACT_SLOTS
    }

    // Dialogs: point the untouched entries at the cartridge's UTF-8 strings
    // (or back at the ROM when the pack is off). One table, no registry --
    // cn_is_cn_string() asks the loader for the string pointers directly.
    //
    // Declared rather than included: this file is textconv'd and included from
    // segment2.c, which has no reason to pull in the PC dialog table.
    {
        extern void dialog_table_apply_cn(bool on);
        extern bool cn_rom_assets_ready(void);
        dialog_table_apply_cn(gCnTextPackActive && cn_rom_assets_ready());
    }
}
