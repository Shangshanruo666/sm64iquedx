#ifndef DIALOG_TABLE_H
#define DIALOG_TABLE_H

#include "PR/ultratypes.h"
#include "game/ingame_menu.h"

#define MAX_ALLOCATED_DIALOGS 0x8000

typedef struct GrowingArray DialogTable;

void dialog_table_init(void);
struct DialogEntry* dialog_table_alloc(s32 *dialogId);

// Lua 和渲染器共用同一张对话框表。
struct DialogEntry* dialog_table_get(s32 dialogId);

// 关卡加载时切换未覆写条目的中文字符串；重复调用无改动，replaced 条目保持模组内容。
void dialog_table_apply_cn(bool on);

void dialog_table_reset(void);
void dialog_table_shutdown(void);

extern DialogTable *gDialogTable;

#define IS_CUSTOM_DIALOG(dialogId) ((dialogId) >= DIALOG_COUNT)
#define IS_VALID_DIALOG(dialogId) ((dialogId) >= 0 && (u32)(dialogId) < gDialogTable->count)
#define IS_VALID_VANILLA_DIALOG(dialogId) ((dialogId) >= 0 && (dialogId) < DIALOG_COUNT)

#endif
