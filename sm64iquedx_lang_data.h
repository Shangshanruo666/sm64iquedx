// 自动生成，请勿手工编辑。
#pragma once

struct Sm64IqueDxLangEntry { const char *key; const char *value; };

static const struct Sm64IqueDxLangEntry sLang_Chinese[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx 设置" },
    { "FONT", "中文字库（神游）" },
    { "FONT_DESC", "启用来自神游的中文字库，让对话、关卡名等 SM64 原生文本可渲染中文（神游的中文字库仅 1072 字，在游玩汉化版 Rom-Hack 时容易出现缺字现象）" },
    { "TEXT", "中文文本（神游）" },
    { "TEXT_DESC", "启用来自神游的中文文本（如对话文本、暂停菜单文本等），需与任意中文字库搭配使用" },
    { "TEXTURES", "中文纹理（神游）" },
    { "TEXTURES_DESC", "启用来自神游的中文纹理（如“能量”图标）" },
    { "TITLES", "彩色中文标题（神游）" },
    { "TITLES_DESC", "启用来自神游的彩色中文标题（包括 124 字的字库和文本资源，如“暂停”“最高积分”等）" },
};

static const struct Sm64IqueDxLangEntry sLang_English[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx Settings" },
    { "FONT", "Chinese Font (iQue)" },
    { "FONT_DESC", "Enables the Chinese font from the iQue ROM, so native SM64 text such as dialog and course names can be drawn in Chinese. The font has only 1072 glyphs, so Chinese rom hacks often show missing characters." },
    { "TEXT", "Chinese Text (iQue)" },
    { "TEXT_DESC", "Enables the Chinese text from the iQue ROM, such as dialog and pause menu strings. Requires a Chinese font." },
    { "TEXTURES", "Chinese Textures (iQue)" },
    { "TEXTURES_DESC", "Enables the Chinese textures from the iQue ROM, such as the power meter icons." },
    { "TITLES", "Colourful Chinese Titles (iQue)" },
    { "TITLES_DESC", "Enables the colourful Chinese titles from the iQue ROM, which ship with their own 124-glyph set, such as the pause and high score titles." },
};

struct Sm64IqueDxLangTable { const char *name; const struct Sm64IqueDxLangEntry *entries; unsigned int count; };

static const struct Sm64IqueDxLangTable sSm64IqueDxLangTables[] = {
    { "Chinese", sLang_Chinese, 10u },
    { "English", sLang_English, 10u },
};
