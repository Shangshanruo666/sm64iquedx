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

add_key() {
    file=$1
    key=$2
    value=$3
    section=$4
    tmp="${file}.tmp"

    [ -f "$file" ] || return 0
    if awk -v section="$section" -v key="$key" '
        $0 == "[" section "]" { inSection = 1; next }
        /^\[/ { inSection = 0 }
        inSection && $0 ~ "^[[:space:]]*" key "[[:space:]]*=" { found = 1 }
        END { exit found ? 0 : 1 }
    ' "$file"; then
        return 0
    fi
    if ! grep -q "^\[$section\][[:space:]]*$" "$file"; then
        printf '\n[%s]\n' "$section" >> "$file"
    fi
    awk -v section="$section" -v key="$key" -v value="$value" '
        BEGIN { line = key " = \"" value "\"" }
        { lines[NR] = $0 }
        $0 == "[" section "]" { inSection = 1 }
        inSection && /^\[/ && $0 != "[" section "]" && !nextSection { nextSection = NR }
        END {
            if (nextSection) {
                for (i = 1; i <= NR; i++) {
                    if (i == nextSection) print line
                    print lines[i]
                }
            } else {
                for (i = 1; i <= NR; i++) print lines[i]
                if (inSection) print line
            }
        }
    ' "$file" > "$tmp"
    mv "$tmp" "$file"
}

add_key "$lang_dir/Chinese.ini" TITLE "iQue 汉化" SM64IQUEDX
add_key "$lang_dir/Chinese.ini" TEXT_PACK "中文字库（神游）" SM64IQUEDX
add_key "$lang_dir/English.ini" TITLE "iQue Deluxe" SM64IQUEDX
add_key "$lang_dir/English.ini" TEXT_PACK "Chinese Glyph Set (iQue)" SM64IQUEDX

# 其余语言不必改：djui_language_get() 找不到键时会回退到 English.ini，
# 再找不到才把键名本身当显示值。
