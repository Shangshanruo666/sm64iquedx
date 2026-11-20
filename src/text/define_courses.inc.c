// Course-name tables use the vanilla ROM buffers plus iQue names loaded by
// src/game/cn_rom_assets.c:
//
//   seg2_course_name_table   active table, overlaid by apply_cn_text_pack()
//   cn_course_name_vanilla   pointers restored when the pack is off
//   COURSE_TABLE_original    untouched pointers for Lua and restore paths
//
// Initialising the active table with vanilla pointers keeps missing or
// unavailable iQue resources on the English text.

// Every table below re-defines the same three macros; undef them first so the
// preprocessor does not warn about a non-identical redefinition.
#undef COURSE_ACTS
#undef SECRET_STAR
#undef CASTLE_SECRET_STARS

// Vanilla ROM-backed course-name buffers. The course source used here is
// always the vanilla (numeric-size) one, even in CN builds, so [name] is the
// correct bound.
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    static u8 GLUE2(COURSE_TABLE, _ ## id)[name] = { 0xFF };

#define SECRET_STAR(id, name) \
    static u8 GLUE2(COURSE_TABLE, _ ## id)[name] = { 0xFF };

#define CASTLE_SECRET_STARS(str) \
    static u8 GLUE2(COURSE_TABLE, _castle_secret_stars)[str] = { 0xFF };

#define EXTRA_TEXT(id, str)

#include "courses.h"

#undef COURSE_ACTS
#undef SECRET_STAR
#undef CASTLE_SECRET_STARS

// Non-const so apply_cn_text_pack() can repoint each course slot.
#define COURSE_ACTS(id, name, a,b,c,d,e,f) (u8 *)(void *)GLUE2(COURSE_TABLE, _ ## id),
#define SECRET_STAR(id, name) (u8 *)(void *)GLUE2(COURSE_TABLE, _ ## id),
#define CASTLE_SECRET_STARS(str) (u8 *)(void *)GLUE2(COURSE_TABLE, _castle_secret_stars),

u8* COURSE_TABLE[] = {
#include "courses.h"
    NULL
};

// Vanilla mirror restored when the pack is off.
#undef COURSE_ACTS
#undef SECRET_STAR
#undef CASTLE_SECRET_STARS
const u8 *const cn_course_name_vanilla[] = {
#define COURSE_ACTS(id, name, a,b,c,d,e,f) \
    (const u8 *)(void *)GLUE2(COURSE_TABLE, _ ## id),
#define SECRET_STAR(id, name) \
    (const u8 *)(void *)GLUE2(COURSE_TABLE, _ ## id),
#define CASTLE_SECRET_STARS(str) \
    (const u8 *)(void *)GLUE2(COURSE_TABLE, _castle_secret_stars),

#include "courses.h"
    NULL
};

#undef COURSE_ACTS
#undef SECRET_STAR
#undef CASTLE_SECRET_STARS

// "original" table keeps unmodified vanilla names for Lua / restore paths.
#define COURSE_ACTS(id, name, a,b,c,d,e,f) GLUE2(COURSE_TABLE, _ ## id),
#define SECRET_STAR(id, name) GLUE2(COURSE_TABLE, _ ## id),
#define CASTLE_SECRET_STARS(str) GLUE2(COURSE_TABLE, _castle_secret_stars),

const u8* GLUE2(COURSE_TABLE, _original)[] = {
#include "courses.h"
    NULL
};

#undef COURSE_ACTS
#undef SECRET_STAR
#undef CASTLE_SECRET_STARS
