#ifndef SM64IQUEDX_H
#define SM64IQUEDX_H

#include <stdbool.h>
#include "types.h"

#define SM64IQUEDX_NAME "sm64iquedx"
#define SM64IQUEDX_DISPLAY_NAME "iQue Deluxe"

// 各项资源的开关，顺序即设置面板里的行序。
// 三套中文字库互斥：任何时刻只有一套在生效。
enum Sm64IqueDxFeature {
    SM64IQUEDX_FEATURE_FONT = 0,          // 中文字库（神游）
    SM64IQUEDX_FEATURE_DJUI_FONT,         // 中文字库（DJUI）
    SM64IQUEDX_FEATURE_DJUI_MODERN_FONT,  // 文本字库（djui_modern）
    SM64IQUEDX_FEATURE_TEXT,              // 中文文本（神游）
    SM64IQUEDX_FEATURE_TEXTURES,          // 中文纹理（神游）
    SM64IQUEDX_FEATURE_TITLES,            // 彩色中文标题（神游）
    SM64IQUEDX_FEATURE_COUNT
};

// 实际生效的开关，非零表示该组资源正在使用。渲染侧的补丁直接读这几个量。
// 每套字库各一个，FontActive 表示当前有中文字库在生效
// （神游、DJUI 或 djui_modern）。
extern u8 gSm64IqueDxFontActive;
extern u8 gSm64IqueDxDjuiFontActive;
extern u8 gSm64IqueDxDjuiModernFontActive;
extern u8 gSm64IqueDxTextActive;
extern u8 gSm64IqueDxTexturesActive;
extern u8 gSm64IqueDxTitlesActive;

bool sm64iquedx_init(void);
void sm64iquedx_on_rom_assets_loaded(void);
void sm64iquedx_on_level_load(void);

// Applies an iQue ROM that was imported while the game was already running.
// Loads the ROM, restores the ROM-feature defaults if none were usable at
// start-up, and refreshes text tables and textures. Returns true when loaded.
bool sm64iquedx_on_rom_imported(void);

// Handles a file dropped onto the game window when it is the iQue ROM. Returns
// true if the drop is recognised (imported, or rejected while in-game/room),
// false to let the vanilla US-ROM/mod-import handlers run.
bool sm64iquedx_rom_on_drop_file(const char *path);

#if defined(__ANDROID__)
// Opens Android's document picker for the "Import iQue ROM" settings button,
// and pumps its result on the game thread while that button is rendered.
void sm64iquedx_android_rom_pick_start(void);
void sm64iquedx_android_rom_pick_poll(void);
#endif

// 配置文件里记录的开关，返回可写的指针供复选框绑定。
bool *sm64iquedx_feature_flag(enum Sm64IqueDxFeature feature);

// 该开关当前能否打开：神游资源需要神游 ROM，两套 DJUI 字库各自看当前构建
// 有没有对应的字体资源，中文文本还需要有一套中文字库在生效。
bool sm64iquedx_feature_available(enum Sm64IqueDxFeature feature);

// 写入配置文件并让改动立即生效，同时处理中文文本对字库的依赖，
// 以及三套字库的三选一。feature 是刚被改动的开关，三选一时它胜出。
void sm64iquedx_features_commit(enum Sm64IqueDxFeature feature);

// 按配置文件与 ROM 状态重算生效开关。
void sm64iquedx_apply_features(void);

// 把所有对话条目与关卡/任务名指向生效中的文本表。
// 实现在 data/define_text.inc.c。
void sm64iquedx_apply_text_tables(void);

bool sm64iquedx_rom_finder_present(void);
const char *sm64iquedx_rom_finder_path(void);

struct DjuiBase;
void sm64iquedx_settings_refresh(void);
void sm64iquedx_settings_create(struct DjuiBase *caller);
void sm64iquedx_draw_setting_button(struct DjuiBase *body);

#endif // SM64IQUEDX_H
