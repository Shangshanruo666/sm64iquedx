#ifndef CN_FONT_H
#define CN_FONT_H

#include <ultra64.h>
#include "ingame_menu.h" // DIALOG_CHAR_TERMINATOR / DIALOG_CHAR_SPACE

// In-game Chinese glyph rendering.

// Cell size in pixels.
#define CN_GLYPH_W 16
#define CN_GLYPH_H 16

u8 *cn_font_get_glyph(u16 code);
void render_cn_char(u16 code);
void cn_draw_glyph_rect(s32 x, s32 y, u16 code);

// Draw a glyph scaled into a `cell`-pixel square.
void cn_draw_glyph_rect_scaled(s32 x, s32 y, u16 code, s32 cell);
f32 cn_char_width(u16 code);

// Coloured CJK title font. Codes 0x3A-0xB5 index 124 RGBA16 cells.

// Returns a stable big-endian 16x16 RGBA16 cell, or NULL outside the range.
u8 *cn_font_get_hud_glyph(u8 code);

// Draw one coloured glyph at the top-left corner in HUD space.
void cn_draw_hud_glyph_rect(s32 x, s32 y, u8 code);

// Draw a coloured title. One code per byte; 0xFE starts a new line and 0xFF
// terminates. Returns the drawn width.
s32 cn_draw_hud_title(s32 x, s32 y, const u8 *str);

// Draw a pseudo-glyph assembled from multiple cells. Code 0xB0 uses a 2x2
// block (0x92-0x95). Returns the drawn width.
s32 cn_draw_hud_pseudo(s32 x, s32 y, u8 code);

// True when a code maps directly to the vanilla single-byte font.
bool cn_glyph_is_vanilla(u16 code);
u8 cn_glyph_vanilla_byte(u16 code);

// iQue text uses two-byte tokens:
//
//   0x00 0x00..0xFD  ASCII glyph ('0'-'9', letters, punctuation)
//   0x01..0x05 xx    CJK glyph (every low byte 0x00-0xFF is used)
//   0xFF 0xFE  newline
//   0xFF 0x9E  (full-width) space
//   0xFF 0xFF  end of string
//   0xFF 0x00..0xFD  other control / escaped glyph
//
// The encodings overlap, so callers must identify iQue strings by pointer and
// pass `cn = true` only for those.

typedef enum {
    CN_TOKEN_NONE = 0, // not a CN token; caller should use the vanilla path
    CN_TOKEN_GLYPH,    // renderable CJK glyph, code in `code`
    CN_TOKEN_NEWLINE,  // honour as DIALOG_CHAR_NEWLINE
    CN_TOKEN_SPACE,    // honour as DIALOG_CHAR_SPACE
    CN_TOKEN_END       // 0xFF 0xFF, end of string
} CnTokenKind;

typedef struct {
    CnTokenKind kind;
    u16 code;  // valid when kind == CN_TOKEN_GLYPH
    s32 length;// bytes consumed: 2 for any CN token
} CnToken;

// Decode the token at str[index]. With `cn == false`, returns CN_TOKEN_NONE.
CnToken cn_read_token(const u8 *str, s32 index, bool cn);

// True for strings owned by the iQue pack.
bool cn_is_cn_string(const u8 *str);

// Register a mod-owned UTF-8 buffer. The registry is bounded and replaces the
// oldest entry when full.
void cn_register_utf8_string(const u8 *str);

// Unregister a pointer that will be reused for a vanilla string.
void cn_unregister_utf8_string(const u8 *str);

// Fixed UI labels are stored in text/cn_labels.inc.c and looked up by enum.
typedef enum {
    CN_LABEL_PAUSE,
    CN_LABEL_COURSE,
    CN_LABEL_STAR,
    CN_LABEL_STAR_X,
    CN_LABEL_COIN_X,
    CN_LABEL_MY_SCORE,
    CN_LABEL_EXIT_COURSE,
    CN_LABEL_EXIT_TO_CASTLE,
    CN_LABEL_CLEAR,
    CN_LABEL_CAMERA_ANGLE_R,
    CN_LABEL_SAVE_AND_CONTINUE,
    CN_LABEL_CONTINUE,
    CN_LABEL_CONTINUE_WITHOUT_SAVING,
    CN_LABEL_LAKITU_MARIO,
    CN_LABEL_LAKITU_STOP,
    CN_LABEL_NORMAL_UPCLOSE,
    CN_LABEL_NORMAL_FIXED,
    CN_LABEL_HUD_HI_SCORE,
    CN_LABEL_HUD_CONGRATULATIONS,
    CN_LABEL_UNFILLED_STAR,
    CN_LABEL_CATCH,
    CN_LABEL_MARIO,
    CN_LABEL_COUNT
} CNLabelId;

// Returns the label while the pack is active, otherwise NULL.
const u8 *cn_label_get(CNLabelId id);

// Out-of-range id for sites that must keep their vanilla string.
#define CN_LABEL_NONE CN_LABEL_COUNT

#endif // CN_FONT_H
