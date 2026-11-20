#include <string.h>

#include "pc/iquedx/iquedx_lang.h"

struct IquedxText {
    const char *key;
    const char *english;
    const char *chinese;
};

static const struct IquedxText sText[] = {
    { "MENU_ENTRY", "IQue Deluxe", "神游豪华版" },
    { "TITLE", "IQUE DELUXE", "神游豪华版" },
    { "CHINESE_FONT", "Chinese Font (iQue)", "中文字库（神游）" },
    { "CHINESE_FONT_DESC", "Use text and graphics from the iQue version.", "使用神游版文本与图像。" },
    { "LANGUAGE", "Module Language", "模块语言" },
    { "LANGUAGE_DESC", "Language used by the IQue Deluxe menu.", "神游豪华版菜单使用的语言。" },
    { "ROM_REQUIRED", "Place a verified iQue ROM in the game or user folder.", "请在游戏目录或用户目录放置已验证的神游 ROM。" },
    { "APPLY_ON_LOAD", "Text changes when the next level loads.", "进入下一关后应用文本更改。" },
};

static const char *lookup(enum IquedxLanguage language, const char *key) {
    for (unsigned int i = 0; i < sizeof(sText) / sizeof(sText[0]); i++) {
        if (strcmp(sText[i].key, key) == 0) {
            return language == IQUEDX_LANGUAGE_CHINESE ? sText[i].chinese : sText[i].english;
        }
    }
    return key;
}

const char *iquedx_lang_text(enum IquedxLanguage language, const char *key) {
    const char *text = lookup(language, key);
    if (language != IQUEDX_LANGUAGE_ENGLISH && strcmp(text, key) == 0) {
        return lookup(IQUEDX_LANGUAGE_ENGLISH, key);
    }
    return text;
}
