#!/bin/sh
# 生成上游文件的分组补丁。改了 src/ 后执行，不要单独修改 patches/*.patch。
#
#   scripts/gen_all_patches.sh <上游基线根目录>
#
# 上游根目录必须与 upstream.txt 声明的基线一致。
#
# 补丁平铺在 patches/ 下，四位编号决定应用顺序：
#
#   0001-build-and-config.patch  Makefile 的模块源码目录
#   0002-rom-assets.patch        神游 ROM 探测、资源分段读取、启动时装配
#   0003-text-core.patch         编码/字形核心、HUD 与标题文本、课程/动作名查表
#   0004-dialog.patch            对话框表与渲染、Lua 侧对话框替换
#   0005-menus.patch             文件选择、选星盘、标题过场
#   0006-asset-overlay.patch     iQue 贴图/几何覆盖（能量表轮盘偏移）
#   0007-djui-frontend.patch     可选：主菜单里的 iquedx 入口（不应用也能编译）
#   0008-android.patch           Android 平台增量（由 gen_platform_patches.py 生成）
#
# 模块源码保存在 module/iquedx/，安装器复制到目标源码树，不生成补丁。
#
# 各上游的 lang/*.ini 行号和自带条目不同，Chinese 条目由
# scripts/add_lang_strings.sh 在应用阶段按键插入，不生成补丁。
set -eu

if [ $# -lt 1 ]; then
    echo "用法: scripts/gen_all_patches.sh <上游基线根目录>" >&2
    exit 1
fi

root=$(cd "$(dirname "$0")/.." && pwd)
upstream=$(cd "$1" && pwd)
gen="$root/scripts/gen_patches.sh"
P="$root/patches"

LANG_PREFIX=lang/

# 旧单文件补丁与分组补丁内容重叠，保留会导致重复应用。
LEGACY="$P/0001-src-overlay.patch $P/0002-djui-frontend.patch $P/0005-android.patch"
STALE="$P/0008-module.patch $P/0009-android.patch"

# 分组 = 输出文件名 + 文件清单。清单里的路径必须是 src/ 下的完整相对路径：
# gen_patches.sh 用 --only 前缀筛选，写全路径即一次只命中一个文件。
gen_group() {
    out=$1
    shift
    args=""
    for f in "$@"; do
        args="$args --only $f"
    done
    # 仓库内路径不含空格，args 依赖词分割展开为多个参数。
    # shellcheck disable=SC2086
    sh "$gen" "$upstream" "$P/$out" --exclude "$LANG_PREFIX" $args
}

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM

echo "— 0001-build-and-config —" >&2
gen_group 0001-build-and-config.patch \
    Makefile \
    src/pc/configfile.c \
    src/pc/configfile.h

echo "— 0002-rom-assets —" >&2
gen_group 0002-rom-assets.patch \
    src/pc/rom_checker.h \
    src/pc/rom_assets.c \
    src/pc/pc_main.c \
    src/pc/mods/mods.c

echo "— 0003-text-core —" >&2
gen_group 0003-text-core.patch \
    src/game/print.c \
    src/game/segment2.h \
    src/game/level_info.c \
    src/game/level_info.h \
    src/game/level_update.c \
    src/game/area.c \
    text/define_text.inc.c \
    text/define_courses.inc.c

echo "— 0004-dialog —" >&2
gen_group 0004-dialog.patch \
    src/game/ingame_menu.c \
    src/game/ingame_menu.h \
    src/pc/dialog_table.c \
    src/pc/dialog_table.h \
    src/pc/lua/utils/smlua_text_utils.c

echo "— 0005-menus —" >&2
gen_group 0005-menus.patch \
    src/menu/file_select.c \
    src/menu/ingame_text.h \
    src/menu/star_select.c \
    src/menu/intro_geo.c \
    src/menu/intro_geo.h

echo "— 0006-asset-overlay —" >&2
gen_group 0006-asset-overlay.patch \
    src/pc/djui/djui_hud_utils.c \
    src/pc/lua/utils/smlua_misc_utils.c

echo "— 0007-djui-frontend —" >&2
gen_group 0007-djui-frontend.patch \
    src/pc/djui/djui_panel_menu_options.c

# markers.txt 给模块安装器提供确定性状态判据，标记选择补丁中的稳定符号或调用。
markers="$P/markers.txt"
cat > "$markers" <<'MARKERS'
# 自动生成，请勿手工编辑。
# 格式: <补丁文件>|<目标文件>|<已应用标记>|<适用平台 desktop|android|any>
0001-build-and-config.patch|Makefile|src/pc/iquedx|desktop
0002-rom-assets.patch|src/pc/rom_assets.c|iquedx_on_rom_assets_loaded();|any
0003-text-core.patch|src/game/segment2.h|void apply_cn_text_pack(void);|any
0004-dialog.patch|src/pc/dialog_table.c|dialog_table_apply_cn(bool on)|any
0005-menus.patch|src/menu/intro_geo.h|extern const Gfx cn_dl_logo[];|any
0006-asset-overlay.patch|src/pc/djui/djui_hud_utils.c|cn_tex_gauge_texture_dy(texture, scaleH)|any
0007-djui-frontend.patch|src/pc/djui/djui_panel_menu_options.c|iquedx_menu_button_create(body);|any
0008-android.patch|Android.mk|src/pc/iquedx|android
MARKERS

# 完整性断言：分组必须无遗漏、无重复地覆盖 src/ 的现有文件差异。
sh "$gen" "$upstream" "$work/all.patch" --exclude "$LANG_PREFIX"
full=$(grep '^--- a/' "$work/all.patch" | sed 's|^--- a/||' | tr -d '\r' | LC_ALL=C sort || true)

# 本仓库的 src/ 是补丁输入树；上游基线目录不保证是 git 仓库，
# 所以这里按文件内容而不是 git 状态判定是否仍与基线相同。
full=$(printf '%s\n' "$full" | while IFS= read -r rel; do
    rel=${rel%$'\r'}
    [ -n "$rel" ] || continue
    if [ -e "$upstream/$rel" ] &&
       diff -q --strip-trailing-cr -- "$upstream/$rel" "$root/src/$rel" >/dev/null 2>&1; then
        continue
    fi
    printf '%s\n' "$rel"
done | LC_ALL=C sort)

grouped=$(grep -h '^--- a/' "$P"/000[1-7]-*.patch 2>/dev/null | sed 's|^--- a/||' | tr -d '\r' | LC_ALL=C sort || true)

if [ "$full" != "$grouped" ]; then
    echo "错误: 0001~0007 分组没有恰好覆盖 src/ 的全部差异" >&2
    printf '%s\n' "$full" > "$work/full.txt"
    printf '%s\n' "$grouped" > "$work/grouped.txt"
    echo "--- 只在全量里（漏分组）:" >&2
    comm -23 "$work/full.txt" "$work/grouped.txt" >&2 || true
    echo "--- 只在分组里（多发）:" >&2
    comm -13 "$work/full.txt" "$work/grouped.txt" >&2 || true
    exit 1
fi

dups=$(printf '%s\n' "$grouped" | LC_ALL=C sort | uniq -d || true)
if [ -n "$dups" ]; then
    echo "错误: 同一个文件出现在多个分组里:" >&2
    printf '%s\n' "$dups" >&2
    exit 1
fi

# 0001~0007 里不允许出现 lang/*.ini（语言字符串由脚本插入）。
if grep -l '^--- a/lang/' "$P"/000[1-7]-*.patch 2>/dev/null | grep -q .; then
    echo "错误: 分组补丁里含 lang/*.ini，语言字符串应交给 add_lang_strings.sh" >&2
    exit 1
fi

for f in $LEGACY; do
    if [ -e "$f" ]; then
        echo "错误: 旧的 ${f#"$P"/} 还在，拆分后应删除" >&2
        exit 1
    fi
done
for f in $STALE; do
    if [ -e "$f" ]; then
        echo "错误: ${f#"$P"/} 仍存在，模块源码已移出补丁且 Android 补丁编号为 0008" >&2
        exit 1
    fi
done

# 残留的旧分组目录会让同一改动被应用两次。
olddirs=$(ls -d "$P"/0[1-9]-*/ 2>/dev/null || true)
if [ -n "$olddirs" ]; then
    echo "错误: patches/ 下还有旧的按目录分组，补丁已改成平铺（编号-分组-职责.patch）：" >&2
    printf '%s\n' "$olddirs" | sed 's/^/  /' >&2
    exit 1
fi

n=$(printf '%s\n' "$grouped" | grep -c . || true)
if [ -x /usr/bin/find ]; then
    find_bin=/usr/bin/find
else
    find_bin=find
fi
module_files=$("$find_bin" "$root/module/iquedx" -type f \( -name '*.c' -o -name '*.h' \) | wc -l || true)
echo "✅ $n 个现有文件已分成 7 个补丁（0001-build-and-config … 0007-djui-frontend），无遗漏无重复；" >&2
echo "   ${module_files} 个 iquedx 模块文件由 install.sh 复制到目标源码树；" >&2
echo "   语言字符串由 add_lang_strings.sh 插入，Android 平台增量由 gen_platform_patches.py 生成。" >&2
