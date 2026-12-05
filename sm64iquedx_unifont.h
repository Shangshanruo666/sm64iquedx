#ifndef SM64IQUEDX_UNIFONT_H
#define SM64IQUEDX_UNIFONT_H

#include <stdbool.h>
#include "types.h"

// 汉化版上游给 DJUI 用的 Unifont 中文字库。
//
// 字形直接取自上游编译进可执行文件的 texture_font_cn 图集，码点与格号的对
// 应关系也由上游的 djui_unicode_get_sprite_index() 给出，模块里不保存任何
// 复制或预生成的字形数据。
//
// 上游一个字占 16x19 的格子，笔画只落在格内前 16 行，模块按 16x16 取用，
// 与神游字库共用同一套 IA8 管线，因此排版不变。

#define SM64IQUEDX_UNIFONT_CODE_BASE 0x1000

// 码点对应的字形码，图集里没有这个字时返回 0。
u16 sm64iquedx_unifont_code_for_cp(u32 cp);

// 字形码对应的码点，未知时返回 0。
u32 sm64iquedx_unifont_cp_for_code(u16 code);

// 字形码对应的 16x16 IA8 图块，地址固定，不在 Unifont 码段时返回 NULL。
u8 *sm64iquedx_unifont_glyph(u16 code);

#endif // SM64IQUEDX_UNIFONT_H
