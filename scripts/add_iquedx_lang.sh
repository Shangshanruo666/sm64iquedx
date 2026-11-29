#!/bin/sh

set -eu

usage() {
    echo "用法: scripts/add_iquedx_lang.sh <sm64coopdx 源码树>" >&2
    exit 1
}

[ $# -eq 1 ] || usage

root=$(CDPATH= cd -- "$1" && pwd)
lang_dir="$root/lang"
[ -d "$lang_dir" ] || { echo "缺少语言目录: $lang_dir" >&2; exit 1; }

# 同名的键以本脚本给出的值为准，升级后旧值也会被替换。
add_key() {
    file=$1
    key=$2
    value=$3
    section=$4
    tmp="${file}.tmp"

    [ -f "$file" ] || return 0

    if grep -q "^\[$section\][[:space:]]*$" "$file"; then
        :
    else
        printf '\n[%s]\n' "$section" >> "$file"
    fi

    awk -v section="$section" -v key="$key" -v value="$value" '
        BEGIN { line = key " = \"" value "\""; open = 0; done = 0 }
        $0 == "[" section "]" { open = 1; print; next }
        /^\[/ {
            if (open && !done) { print line; done = 1 }
            open = 0
            print
            next
        }
        open && !done && $0 ~ "^[[:space:]]*" key "[[:space:]]*=" { print line; done = 1; next }
        { print }
        END { if (open && !done) print line }
    ' "$file" > "$tmp"
    mv "$tmp" "$file"
}

# 去掉不再使用的键，避免旧值留在语言文件里。
remove_key() {
    file=$1
    key=$2
    section=$3
    tmp="${file}.tmp"

    [ -f "$file" ] || return 0
    awk -v section="$section" -v key="$key" '
        $0 == "[" section "]" { open = 1; print; next }
        /^\[/ { open = 0 }
        open && $0 ~ "^[[:space:]]*" key "[[:space:]]*=" { next }
        { print }
    ' "$file" > "$tmp"
    mv "$tmp" "$file"
}

# TITLE 在各语言里都是大写英文名，作为设置界面的标题。
add_key "$lang_dir/Chinese.ini" TITLE "SM64IQUEDX SETTINGS" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" MENU_ENTRY "sm64iquedx设置" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" FONT "中文字库（神游）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" FONT_DESC "启用来自神游的中文字库，让对话、关卡名等 SM64 原生文本可渲染中文（神游的中文字库仅 1072 字，在游玩汉化版 Rom-Hack 时容易出现缺字现象）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TEXT "中文文本（神游）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TEXT_DESC "启用来自神游的中文文本（如对话文本、暂停菜单文本等），需与任意中文字库搭配使用" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TEXTURES "中文纹理（神游）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TEXTURES_DESC "启用来自神游的中文纹理（如“能量”图标）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TITLES "彩色中文标题（神游）" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TITLES_DESC "启用来自神游的彩色中文标题（包括 124 字的字库和文本资源，如“暂停”“最高积分”等）" SM64IQUEDX
remove_key "$lang_dir/Chinese.ini" TEXT_PACK SM64IQUEDX

add_key "$lang_dir/English.ini" TITLE "SM64IQUEDX SETTINGS" SM64IQUEDX
add_key "$lang_dir/English.ini" MENU_ENTRY "sm64iquedx Settings" SM64IQUEDX
add_key "$lang_dir/English.ini" FONT "Chinese Font (iQue)" SM64IQUEDX
add_key "$lang_dir/English.ini" FONT_DESC "Enables the Chinese font from the iQue ROM, so native SM64 text such as dialog and course names can be drawn in Chinese. The font has only 1072 glyphs, so Chinese rom hacks often show missing characters." SM64IQUEDX
add_key "$lang_dir/English.ini" TEXT "Chinese Text (iQue)" SM64IQUEDX
add_key "$lang_dir/English.ini" TEXT_DESC "Enables the Chinese text from the iQue ROM, such as dialog and pause menu strings. Requires a Chinese font." SM64IQUEDX
add_key "$lang_dir/English.ini" TEXTURES "Chinese Textures (iQue)" SM64IQUEDX
add_key "$lang_dir/English.ini" TEXTURES_DESC "Enables the Chinese textures from the iQue ROM, such as the power meter icons." SM64IQUEDX
add_key "$lang_dir/English.ini" TITLES "Colourful Chinese Titles (iQue)" SM64IQUEDX
add_key "$lang_dir/English.ini" TITLES_DESC "Enables the colourful Chinese titles from the iQue ROM, which ship with their own 124-glyph set, such as the pause and high score titles." SM64IQUEDX
remove_key "$lang_dir/English.ini" TEXT_PACK SM64IQUEDX

# 其余语言不必改：djui_language_get() 找不到键时会回退到 English.ini，
# 再找不到才把键名本身当显示值。
