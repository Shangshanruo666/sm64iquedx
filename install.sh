#!/bin/sh
# sm64iquedx 模块安装脚本。
#
#   sh install.sh [--android] [选项] [分支]
#
# 把 module/iquedx 放到目标源码树的 src/pc/iquedx，并应用登记过的上游补丁。
# 完整构建与平台打包由 scripts/build.sh 提供。

set -u

DEFAULT_URL="https://github.com/toad114514/sm64iquedx.git"
MODULE_DIR_NAME="src/pc/iquedx"

ROOT=""
URL=""
MODULE_REF=""
USE_SUBMODULE=1
DRY_RUN=0
REVERT=0
TARGET="desktop"
FRONTEND=1

usage() {
    cat <<'EOF'
用法:
  sh install.sh [--android] [选项] [分支]

参数:
  --android             使用 Android 检查和平台补丁
  --root <目录>         指定 sm64coopdx 源码树
  --url <地址>          指定本地源码不可用时的模块仓库地址
  --no-submodule        跳过子模块注册，从本地仓库放置模块
  --no-frontend         不安装可选的二级菜单入口
  --dry-run             只检查补丁兼容性，不写入目标源码树
  --revert              反向应用补丁
  -h, --help            显示帮助

位置参数:
  <分支>                挂载或克隆模块时使用的分支

构建与打包:
  sh scripts/build.sh -h
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --android)      TARGET="android"; shift ;;
        --root)         [ $# -ge 2 ] || { echo "--root 需要一个值" >&2; exit 2; }; ROOT="$2"; shift 2 ;;
        --url)          [ $# -ge 2 ] || { echo "--url 需要一个值" >&2; exit 2; }; URL="$2"; shift 2 ;;
        --no-submodule) USE_SUBMODULE=0; shift ;;
        --no-frontend)  FRONTEND=0; shift ;;
        --dry-run)      DRY_RUN=1; shift ;;
        --revert)       REVERT=1; shift ;;
        -h|--help)      usage; exit 0 ;;
        -*)
            echo "未知参数: $1（用 --help 查看用法）" >&2
            exit 2
            ;;
        *)
            [ -z "$MODULE_REF" ] || { echo "未知参数: $1" >&2; exit 2; }
            MODULE_REF="$1"
            shift
            ;;
    esac
done

say()  { printf '%s\n' "$*"; }
info() { printf '  %s\n' "$*"; }
ok()   { printf '  [OK]   %s\n' "$*"; }
warn() { printf '  [警告] %s\n' "$*"; }
err()  { printf '  [错误] %s\n' "$*" >&2; }
die()  { err "$*"; exit 1; }

module_payload_dir() {
    if [ -f "$1/iquedx.h" ]; then
        printf '%s\n' "$1"
    elif [ -d "$1/module/iquedx" ]; then
        printf '%s\n' "$1/module/iquedx"
    fi
}

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SOURCE_ROOT=""
if [ -f "$SCRIPT_DIR/install.sh" ] && [ -d "$SCRIPT_DIR/patches" ] &&
   { [ -d "$SCRIPT_DIR/module/iquedx" ] || [ -f "$SCRIPT_DIR/iquedx.h" ]; }; then
    SOURCE_ROOT="$SCRIPT_DIR"
fi

looks_like_sm64coopdx() {
    d="$1"
    [ -f "$d/Makefile" ] &&
    [ -d "$d/src/pc/djui" ] &&
    [ -f "$d/src/pc/pc_main.c" ] &&
    [ -d "$d/text" ]
}

if [ -z "$ROOT" ]; then
    if looks_like_sm64coopdx "$PWD"; then
        ROOT="$PWD"
    elif looks_like_sm64coopdx "$SCRIPT_DIR/../../.."; then
        ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../../.." && pwd)
    fi
fi

say "== sm64iquedx 安装脚本 =="
say ""

[ -n "$ROOT" ] || die "当前目录不是 sm64coopdx 源码树。请进入源码树根目录，或用 --root 指定。"
ROOT=$(CDPATH= cd -- "$ROOT" && pwd) || die "无法进入目录: $ROOT"

say "目标源码树: $ROOT"
looks_like_sm64coopdx "$ROOT" || die "目标源码树缺少 Makefile / src/pc/djui/ / src/pc/pc_main.c / text/。"
ok "确认是 sm64coopdx 源码树"

if [ "$TARGET" = "android" ]; then
    [ -f "$ROOT/Android.mk" ] && ok "确认存在 Android.mk" || warn "目标源码树没有 Android.mk；请确认目标是 Android 分支"
    IS_ANDROID=1
    say "分支类型: Android"
    if [ -f "$ROOT/src/pc/platform.h" ]; then
        APPNAME=$(sed -n 's/^#define[[:space:]]\+ANDROID_APPNAME[[:space:]]\+"\(.*\)".*/\1/p' \
                  "$ROOT/src/pc/platform.h" | head -n 1)
        if [ -n "$APPNAME" ]; then
            info "Android 应用包名: $APPNAME"
            info "配置路径: /storage/emulated/0/Android/data/$APPNAME/files/iquedx.cfg"
            info "存储权限已授予时: /storage/emulated/0/$APPNAME/iquedx.cfg"
        fi
    fi
else
    IS_ANDROID=0
    say "分支类型: 桌面（Windows / macOS / Linux）"
    [ ! -f "$ROOT/Android.mk" ] || warn "检测到 Android.mk；安装 Android 版本请使用 --android"
fi

MODULE_DIR="$ROOT/$MODULE_DIR_NAME"

HAVE_GIT=0;   git --version >/dev/null 2>&1 && HAVE_GIT=1
HAVE_PATCH=0; patch --version >/dev/null 2>&1 && HAVE_PATCH=1
[ "$HAVE_GIT" = 1 ] || [ "$HAVE_PATCH" = 1 ] || die "系统里既没有可用的 git 也没有 patch，无法应用补丁。"

WORK=$(mktemp -d "${TMPDIR:-/tmp}/iquedx-install.XXXXXX") || die "无法创建临时目录"
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
FILTERED="$WORK/filtered.patch"

if [ -z "$URL" ]; then
    if [ "$HAVE_GIT" = 1 ] && [ -n "$SOURCE_ROOT" ] &&
       git -C "$SOURCE_ROOT" rev-parse --git-dir >/dev/null 2>&1; then
        URL=$(git -C "$SOURCE_ROOT" remote get-url origin 2>/dev/null || true)
    fi
fi
[ -n "$URL" ] || URL="$DEFAULT_URL"

copy_module_payload() {
    c_src=$1
    c_dst=$2
    c_src_abs=$(CDPATH= cd -- "$c_src" && pwd) || return 1
    if [ -d "$c_dst" ]; then
        c_dst_abs=$(CDPATH= cd -- "$c_dst" && pwd) || return 1
        [ "$c_src_abs" = "$c_dst_abs" ] && return 0
    fi

    mkdir -p "$c_dst/patches" "$c_dst/scripts" || return 1
    cp -R "$c_src/patches/." "$c_dst/patches/" || return 1
    if [ -d "$c_src/module/iquedx" ]; then
        for c_file in "$c_src/module/iquedx"/*.c "$c_src/module/iquedx"/*.h; do
            [ -f "$c_file" ] || continue
            cp "$c_file" "$c_dst/" || return 1
        done
    elif [ -f "$c_src/iquedx.h" ]; then
        for c_file in "$c_src"/*.c "$c_src"/*.h; do
            [ -f "$c_file" ] || continue
            cp "$c_file" "$c_dst/" || return 1
        done
    fi
    [ -f "$c_src/install.sh" ] && { cp "$c_src/install.sh" "$c_dst/install.sh" || return 1; }
    [ -f "$c_src/upstream.txt" ] && { cp "$c_src/upstream.txt" "$c_dst/upstream.txt" || return 1; }
    [ -f "$c_src/scripts/add_lang_strings.sh" ] &&
        { cp "$c_src/scripts/add_lang_strings.sh" "$c_dst/scripts/add_lang_strings.sh" || return 1; }
    return 0
}

clone_module() {
    c_dst="$WORK/module-clone"
    if [ -n "$MODULE_REF" ]; then
        ( git clone --depth 1 -b "$MODULE_REF" "$URL" "$c_dst" ) >/dev/null 2>&1 || return 1
    else
        ( git clone --depth 1 "$URL" "$c_dst" ) >/dev/null 2>&1 || return 1
    fi
    SOURCE_ROOT="$c_dst"
    return 0
}

sync_module_sources() {
    s_payload=$1
    s_dst=$2
    [ -d "$s_dst" ] || die "模块目录不存在: $s_dst"
    for f in "$s_payload"/*.c "$s_payload"/*.h; do
        [ -f "$f" ] || continue
        s_name=${f##*/}
        if [ -f "$s_dst/$s_name" ] && cmp -s "$f" "$s_dst/$s_name"; then
            continue
        fi
        cp -f "$f" "$s_dst/$s_name" || die "无法写入 $MODULE_DIR_NAME/$s_name"
        info "同步 $MODULE_DIR_NAME/$s_name"
    done
}

say ""
say "-- 步骤 1/3: 放置模块 --"

MODULE_ROOT=""
MODULE_DIR_READY=0
if [ -d "$MODULE_DIR/patches" ] &&
   { [ -d "$MODULE_DIR/module/iquedx" ] || [ -f "$MODULE_DIR/iquedx.h" ]; }; then
    MODULE_DIR_READY=1
fi

if [ "$REVERT" = 1 ]; then
    info "--revert：跳过模块挂载和源码同步"
    if [ "$MODULE_DIR_READY" = 1 ]; then
        MODULE_ROOT=$(CDPATH= cd -- "$MODULE_DIR" && pwd)
    else
        [ -n "$SOURCE_ROOT" ] || clone_module || die "模块补丁仓库不可用，无法撤销补丁"
        MODULE_ROOT="$SOURCE_ROOT"
    fi
elif [ "$DRY_RUN" = 1 ]; then
    info "--dry-run：跳过模块挂载和源码同步"
    if [ -d "$MODULE_DIR/patches" ]; then
        MODULE_ROOT=$(CDPATH= cd -- "$MODULE_DIR" && pwd)
    else
        [ -n "$SOURCE_ROOT" ] || clone_module || die "模块补丁仓库不可用，无法执行检查"
        MODULE_ROOT="$SOURCE_ROOT"
    fi
elif [ "$MODULE_DIR_READY" = 1 ]; then
    info "模块目录已存在: $MODULE_DIR_NAME"
    if [ -n "$SOURCE_ROOT" ] && copy_module_payload "$SOURCE_ROOT" "$MODULE_DIR"; then
        info "已同步补丁与语言脚本"
    fi
    MODULE_ROOT=$(CDPATH= cd -- "$MODULE_DIR" && pwd)
elif [ "$USE_SUBMODULE" = 1 ] && [ -z "$SOURCE_ROOT" ] && [ "$HAVE_GIT" = 1 ] &&
     git -C "$ROOT" rev-parse --git-dir >/dev/null 2>&1 && [ ! -e "$MODULE_DIR" ]; then
    if [ -n "$MODULE_REF" ]; then
        info "git submodule add -b $MODULE_REF $URL $MODULE_DIR_NAME"
        ( cd "$ROOT" && git submodule add -b "$MODULE_REF" "$URL" "$MODULE_DIR_NAME" ) >/dev/null 2>&1 ||
            die "子模块挂载失败，请检查仓库地址和分支"
    else
        info "git submodule add $URL $MODULE_DIR_NAME"
        ( cd "$ROOT" && git submodule add "$URL" "$MODULE_DIR_NAME" ) >/dev/null 2>&1 ||
            die "子模块挂载失败，请检查仓库地址或用 --url 指定"
    fi
    SOURCE_ROOT="$MODULE_DIR"
    MODULE_ROOT=$(CDPATH= cd -- "$MODULE_DIR" && pwd)
    ok "子模块已挂载到 $MODULE_DIR_NAME"
else
    if [ "$USE_SUBMODULE" = 1 ] && [ -n "$SOURCE_ROOT" ]; then
        info "使用本地模块源码，跳过子模块注册"
    elif [ "$USE_SUBMODULE" = 1 ] && [ "$HAVE_GIT" = 1 ]; then
        warn "目标不是 git 仓库或模块目录非空，跳过子模块注册"
    fi
    [ -n "$SOURCE_ROOT" ] || [ "$HAVE_GIT" = 1 ] ||
        die "找不到本地模块源码，且没有可用的 git 来克隆模块"
    [ -n "$SOURCE_ROOT" ] || clone_module || die "模块克隆失败，请检查仓库地址和分支"
    copy_module_payload "$SOURCE_ROOT" "$MODULE_DIR" || die "无法放置模块文件: $MODULE_DIR"
    MODULE_ROOT=$(CDPATH= cd -- "$MODULE_DIR" && pwd)
    ok "模块已放置到 $MODULE_DIR_NAME"
fi

[ -n "$MODULE_ROOT" ] && [ -d "$MODULE_ROOT/patches" ] ||
    die "找不到模块补丁目录，请用本地 install.sh 安装，或先挂载模块"

PAYLOAD_DIR=$(module_payload_dir "$MODULE_ROOT")
if [ -z "$PAYLOAD_DIR" ] && [ -n "$SOURCE_ROOT" ]; then
    PAYLOAD_DIR=$(module_payload_dir "$SOURCE_ROOT")
fi
[ -n "$PAYLOAD_DIR" ] || die "找不到 module/iquedx/ 模块源码"

for f in iquedx.h iquedx_config.c iquedx_config.h iquedx_lang.c iquedx_lang.h iquedx_menu.c iquedx_session.c; do
    [ -f "$PAYLOAD_DIR/$f" ] || die "模块源码缺少 $f"
done

if [ "$REVERT" = 0 ] && [ "$DRY_RUN" = 0 ]; then
    sync_module_sources "$PAYLOAD_DIR" "$MODULE_ROOT"
fi

PATCH_DIR="$MODULE_ROOT/patches"
MARKERS="$PATCH_DIR/markers.txt"
[ -f "$MARKERS" ] || die "找不到补丁状态表: $MARKERS"
[ -d "$PATCH_DIR/cn_extra" ] || die "找不到新增资源目录: $PATCH_DIR/cn_extra"

LANG_SCRIPT="$MODULE_ROOT/scripts/add_lang_strings.sh"
if [ ! -f "$LANG_SCRIPT" ] && [ -n "$SOURCE_ROOT" ]; then
    LANG_SCRIPT="$SOURCE_ROOT/scripts/add_lang_strings.sh"
fi
[ -f "$LANG_SCRIPT" ] || die "找不到语言字符串脚本: scripts/add_lang_strings.sh"

say ""
say "-- 步骤 2/3: 应用上游补丁 --"

filter_patch() {
    f_src=$1
    f_dst=$2
    f_excludes=$3
    awk -v excludes="$f_excludes" '
        function excluded(path, parts, n, i) {
            sub(/^a\//, "", path)
            sub(/\t.*$/, "", path)
            n = split(excludes, parts, " ")
            for (i = 1; i <= n; i++) {
                if (path == parts[i]) { return 1 }
            }
            return 0
        }
        /^--- / { keep = !excluded($2) }
        keep { print }
    ' "$f_src" > "$f_dst"
}

apply_one() {
    a_patch=$1
    a_rev=$2

    if [ "$HAVE_GIT" = 1 ]; then
        if [ "$a_rev" = 0 ]; then
            if git -C "$ROOT" apply -p1 --check "$a_patch" >/dev/null 2>&1; then
                [ "$DRY_RUN" = 1 ] && return 0
                git -C "$ROOT" apply -p1 "$a_patch" >/dev/null 2>&1 && return 0
            fi
        else
            if git -C "$ROOT" apply -p1 -R --check "$a_patch" >/dev/null 2>&1; then
                [ "$DRY_RUN" = 1 ] && return 0
                git -C "$ROOT" apply -p1 -R "$a_patch" >/dev/null 2>&1 && return 0
            fi
        fi
    fi

    if [ "$HAVE_PATCH" = 1 ]; then
        for fz in 0 2; do
            if [ "$a_rev" = 0 ]; then
                patch -p1 -d "$ROOT" --dry-run --silent --fuzz="$fz" -f -r /dev/null -i "$a_patch" </dev/null >/dev/null 2>&1 || continue
                [ "$DRY_RUN" = 1 ] && return 0
                patch -p1 -d "$ROOT" --silent --fuzz="$fz" -f -r /dev/null --no-backup-if-mismatch -i "$a_patch" </dev/null >/dev/null 2>&1 && return 0
            else
                patch -p1 -d "$ROOT" --dry-run --silent --fuzz="$fz" -f -R -r /dev/null -i "$a_patch" </dev/null >/dev/null 2>&1 || continue
                [ "$DRY_RUN" = 1 ] && return 0
                patch -p1 -d "$ROOT" --silent --fuzz="$fz" -f -R -r /dev/null --no-backup-if-mismatch -i "$a_patch" </dev/null >/dev/null 2>&1 && return 0
            fi
        done
    fi
    return 1
}

marker_field() {
    awk -F'|' -v n="$1" -v f="$2" '$1 == n { print $f; exit }' "$MARKERS"
}

CHANGED=0; SKIPPED=0; FAILED=0; FAILED_LIST=""

for p in "$PATCH_DIR"/0*.patch; do
    [ -f "$p" ] || continue
    name=${p##*/}
    tgt=$(marker_field "$name" 2)
    mk=$(marker_field "$name" 3)
    plat=$(marker_field "$name" 4)

    [ -n "$tgt" ] || { info "${name}：状态表未登记，跳过"; continue; }
    if [ "$plat" = "desktop" ] && [ "$IS_ANDROID" = 1 ]; then
        info "${name}：桌面专用，跳过"; continue
    fi
    if [ "$plat" = "android" ] && [ "$IS_ANDROID" = 0 ]; then
        info "${name}：Android 专用，跳过"; continue
    fi
    if [ "$name" = "0007-djui-frontend.patch" ] && [ "$FRONTEND" = 0 ] && [ "$REVERT" = 0 ]; then
        info "${name}：可选入口，跳过"; continue
    fi

    excludes=""
    if [ "$IS_ANDROID" = 1 ]; then
        case "$name" in
            000[1-6]-*.patch) excludes="Makefile src/pc/pc_main.c" ;;
        esac
    fi
    filter_patch "$p" "$FILTERED" "$excludes" || die "无法处理补丁: $name"
    if ! grep -q '^--- ' "$FILTERED"; then
        SKIPPED=$((SKIPPED + 1)); info "${name}：平台补丁接管，跳过"; continue
    fi

    state="unknown"
    if [ -f "$ROOT/$tgt" ]; then
        if grep -F -q -- "$mk" "$ROOT/$tgt" 2>/dev/null; then state="applied"; else state="clean"; fi
    fi

    if [ "$REVERT" = 0 ] && [ "$state" = "applied" ]; then
        SKIPPED=$((SKIPPED + 1)); info "${name}：已应用，跳过"; continue
    fi
    if [ "$REVERT" = 1 ] && [ "$state" = "clean" ]; then
        SKIPPED=$((SKIPPED + 1)); info "${name}：未应用，无需撤销"; continue
    fi

    if apply_one "$FILTERED" "$REVERT"; then
        if [ "$DRY_RUN" = 0 ] && [ -f "$ROOT/$tgt" ]; then
            if [ "$REVERT" = 0 ]; then
                if ! grep -F -q -- "$mk" "$ROOT/$tgt" 2>/dev/null; then
                    apply_one "$FILTERED" 1 >/dev/null 2>&1 || true
                    FAILED=$((FAILED + 1)); FAILED_LIST="$FAILED_LIST $name"
                    err "${name}：应用后校验失败（标记未出现），已回滚"
                    continue
                fi
            else
                if grep -F -q -- "$mk" "$ROOT/$tgt" 2>/dev/null; then
                    apply_one "$FILTERED" 0 >/dev/null 2>&1 || true
                    FAILED=$((FAILED + 1)); FAILED_LIST="$FAILED_LIST $name"
                    err "${name}：撤销后标记仍在，已重新应用"
                    continue
                fi
            fi
        fi
        CHANGED=$((CHANGED + 1))
        if [ "$REVERT" = 1 ]; then ok "$name （已撤销）"; else ok "$name （已校验）"; fi
    else
        FAILED=$((FAILED + 1)); FAILED_LIST="$FAILED_LIST $name"; err "${name}：应用失败"
    fi
done

if [ "$DRY_RUN" = 0 ] && [ "$REVERT" = 0 ]; then
    if [ -x /usr/bin/find ]; then
        find_bin=/usr/bin/find
    else
        find_bin=find
    fi
    ( cd "$PATCH_DIR/cn_extra" && "$find_bin" . -type f -print ) | sed 's|^\./||' | while IFS= read -r rel; do
        [ -e "$ROOT/$rel" ] && continue
        mkdir -p "$ROOT/$(dirname "$rel")" || exit 1
        cp "$PATCH_DIR/cn_extra/$rel" "$ROOT/$rel" || exit 1
        info "新增 $rel"
    done || die "新增资源复制失败"
fi

if [ "$DRY_RUN" = 1 ]; then
    say "语言字符串:"
    sh "$LANG_SCRIPT" "$ROOT" --check || die "语言字符串检查失败"
elif [ "$REVERT" = 0 ]; then
    say "语言字符串:"
    sh "$LANG_SCRIPT" "$ROOT" || die "语言字符串插入失败"
fi

say ""
say "-- 步骤 3/3: 结果 --"
info "已改动: $CHANGED   跳过: $SKIPPED   失败: $FAILED"

if [ "$FAILED" != 0 ]; then
    err "以下补丁没能应用：$FAILED_LIST"
    err "请确认目标源码树与 upstream.txt 声明的基线一致，或先使用 --revert 撤销已应用的部分。"
    exit 1
fi

if [ "$DRY_RUN" = 1 ]; then
    ok "检查完毕（--dry-run，未写入目标源码树）"
    exit 0
fi

say ""
say "-- 配置文件（首次启动时自动生成）--"
if [ "$IS_ANDROID" = 1 ]; then
    say "  Android: <游戏数据目录>/iquedx.cfg"
else
    case "$(uname -s 2>/dev/null)" in
        Darwin) say "  macOS  : 与 sm64coopdx 可执行文件同级（.app 在 Contents/MacOS/ 旁）" ;;
        Linux)  say "  Linux  : 与 sm64coopdx 可执行文件同级" ;;
        *)      say "  Windows: 与 sm64coopdx.exe 同级（游戏根目录）" ;;
    esac
fi

say ""
ok "安装完成。下一步："
say "     cd \"$ROOT\" && make"
if [ -n "$SOURCE_ROOT" ] && [ -f "$SOURCE_ROOT/scripts/build.sh" ]; then
    say "     构建与打包: sh \"${SOURCE_ROOT}/scripts/build.sh\" -h"
fi

if [ "$REVERT" = 1 ]; then
    say ""
    say "（--revert 已恢复补丁覆盖的上游文件；模块目录、新增资源与语言条目保留。）"
fi
