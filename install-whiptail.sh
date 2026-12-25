#!/bin/sh
#  sm64iquedx 一键安装器的 whiptail TUI 前端
#
#  只负责用 whiptail 收集选项、拼出 install.sh 的命令行并交给它执行；
#  依赖检测、克隆上游、放模块、打补丁、编译、打包全在 install.sh 里，
#  这里不重复实现任何安装逻辑。
#
#  用法：sh install-whiptail.sh [install.sh 的参数]
#  已通过命令行给出的选项不会在 TUI 中重复询问。

set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
INSTALL="$HERE/install.sh"

die() { printf '  [错误] %s\n' "$*" >&2; exit 1; }

[ -f "$INSTALL" ] || die "找不到同目录下的 install.sh：$INSTALL"

usage() {
    cat <<'EOF'
用法:
  sh install-whiptail.sh [install.sh 的参数]

whiptail TUI 前端，收集选项后调用 install.sh 执行真正的安装。
支持 install.sh 的全部参数（-a/-c/-o/-d/-b/--no-build/-p/--dir/--repo/
--ref/--no-deps/-y/--dry-run/-h），命令行已给出的选项在 TUI 中不再询问。

示例:
  sh install-whiptail.sh
  sh install-whiptail.sh --dir ~/sm64coopdx --no-build
  sh install-whiptail.sh -y
EOF
}

for arg in "$@"; do
    case "$arg" in
        -h|--help) usage; exit 0 ;;
    esac
done

# ── 解析 install.sh 的参数，已知选项原样透传，同时记住用户已指定哪些 ──────────
ARGS=""
GIVEN_PLAT=0
GIVEN_UP=0
GIVEN_DJUI=0
GIVEN_BUILD=0
GIVEN_PKG=0
GIVEN_DEPS=0
GIVEN_YES=0
DRY_RUN=0

while [ $# -gt 0 ]; do
    case "$1" in
        -a|--android)      ARGS="$ARGS $1"; TARGET="android"; GIVEN_PLAT=1; shift ;;
        -c|--chinese)      ARGS="$ARGS $1"; UPSTREAM="cn";     GIVEN_UP=1; shift ;;
        -o|--orig)         ARGS="$ARGS $1"; UPSTREAM="orig";   GIVEN_UP=1; shift ;;
        -d|--djui_modern)  ARGS="$ARGS $1"; DJUI=1; GIVEN_DJUI=1; shift ;;
        -b|--build)        ARGS="$ARGS $1"; BUILD=1; GIVEN_BUILD=1; shift ;;
        --no-build)        ARGS="$ARGS $1"; BUILD=0; GIVEN_BUILD=1; shift ;;
        -p|--package)
            [ $# -ge 2 ] || die "$1 需要格式参数"
            ARGS="$ARGS $1 $2"; PKG="$2"; GIVEN_PKG=1; shift 2 ;;
        --dir|--repo|--ref)
            [ $# -ge 2 ] || die "$1 需要参数"
            ARGS="$ARGS $1 $2"; shift 2 ;;
        --no-deps)         ARGS="$ARGS $1"; GIVEN_DEPS=1; shift ;;
        -y|--yes)          ARGS="$ARGS $1"; GIVEN_YES=1; shift ;;
        --dry-run)         ARGS="$ARGS $1"; DRY_RUN=1; shift ;;
        *)                 die "未知参数: $1（用 --help 看用法）" ;;
    esac
done

# 非交互透传（-y / --dry-run 已给出）：不需要 whiptail，直接交给 install.sh
if [ "$GIVEN_YES" = "1" ] || [ "$DRY_RUN" = "1" ]; then
    exec sh "$INSTALL" $ARGS
fi

command -v whiptail >/dev/null 2>&1 || die "需要 whiptail（本脚本只是 TUI 前端）；请安装 whiptail 或直接用 sh install.sh"
[ -t 0 ] && [ -t 1 ] || die "whiptail 需要交互式终端；非交互安装请直接用 sh install.sh -y"

# ── whiptail 帮助函数 ───────────────────────────────────────────────────────
wt_cancel() {
    rc=$?
    if [ "$rc" = "1" ] || [ "$rc" = "255" ]; then
        printf '\n已取消。\n' >&2
        exit 130
    fi
    die "whiptail 失败（退出码 ${rc}）"
}

wt_list() {
    # $1=标题 $2=提示 $3=默认项；其余为 tag/item/on|off 三元组
    title=$1; prompt=$2; default=$3
    shift 3
    whiptail --title "$title" --radiolist "$prompt" 0 0 0 \
        --default-item "$default" "$@" 3>&1 1>&2 2>&3 || wt_cancel
}

wt_yesno() {
    # 0=是，1=否，其它=取消/出错
    whiptail --title "$1" --yesno "$2" 0 0 3>&1 1>&2 2>&3
    rc=$?
    [ "$rc" = "0" ] && return 0
    [ "$rc" = "1" ] && return 1
    wt_cancel
}

# ── 收集 install.sh 的选项 ──────────────────────────────────────────────────
TARGET="${TARGET:-desktop}"
UPSTREAM="${UPSTREAM:-cn}"
BUILD="${BUILD:-1}"

if [ "$GIVEN_PLAT" = "0" ]; then
    TARGET=$(wt_list "sm64iquedx 安装器" "选择目标平台：" "desktop" \
        "desktop" "桌面（Windows / macOS / Linux）" on \
        "android" "Android" off)
    # install.sh 默认就是桌面；只有 Android 需要 -a，避免和 -o 冲突
    [ "$TARGET" = "android" ] && ARGS="$ARGS -a"
fi

if [ "$GIVEN_UP" = "0" ]; then
    UPSTREAM=$(wt_list "sm64iquedx 安装器" "选择上游源码树（补丁以汉化版为基线）：" "cn" \
        "cn" "汉化上游（推荐）" on \
        "orig" "原版 coop-deluxe（多半装不上）" off)
    if [ "$UPSTREAM" = "orig" ]; then
        ARGS="$ARGS -o"
    else
        case " $ARGS " in *" -c "*|*" --chinese "*) ;; *) ARGS="$ARGS -c" ;; esac
    fi
fi

if [ "$GIVEN_DJUI" = "0" ] && [ "$UPSTREAM" = "cn" ]; then
    if wt_yesno "sm64iquedx 安装器" "目标源码树是否同时安装 djui_modern？\n（仅汉化上游支持）"; then
        ARGS="$ARGS -d"
    fi
fi

if [ "$GIVEN_BUILD" = "0" ]; then
    if wt_yesno "sm64iquedx 安装器" "安装完成后是否编译？\n选“否”则只装模块与补丁。"; then
        BUILD=1
        ARGS="$ARGS -b"
    else
        BUILD=0
        ARGS="$ARGS --no-build"
    fi
fi

if [ "$GIVEN_PKG" = "0" ] && [ "$BUILD" = "1" ]; then
    PKG=$(wt_list "sm64iquedx 安装器" "是否打包？选择打包格式：" "no" \
        "no" "不打包" on \
        "auto" "按本机自动选择" off \
        "all" "全部格式" off \
        "deb" "DEB" off \
        "rpm" "RPM" off \
        "arch" "Arch Linux" off \
        "mac" "macOS .app" off \
        "setup" "Windows 安装器" off \
        "zip" "ZIP" off)
    [ "$PKG" = "no" ] || ARGS="$ARGS -p $PKG"
fi

# 依赖安装策略：install.sh 默认会再问一次纯文本确认，这里提前用它的 -y / --no-deps 接管
if [ "$GIVEN_DEPS" = "0" ] && [ "$GIVEN_YES" = "0" ]; then
    DEPS=$(wt_list "sm64iquedx 安装器" "缺少构建依赖时怎么处理？" "ask" \
        "ask" "让 install.sh 询问（默认）" on \
        "auto" "直接自动安装（等价 -y）" off \
        "no" "只报告，不代装（等价 --no-deps）" off)
    case "$DEPS" in
        auto) ARGS="$ARGS -y" ;;
        no)   ARGS="$ARGS --no-deps" ;;
    esac
fi

# 统一用一行文本展示即将执行的命令；whiptail 负责显示，install.sh 负责全部实际工作
CMD="sh install.sh$ARGS"
whiptail --title "sm64iquedx 安装器" --yesno \
    "即将执行：\n\n$CMD\n\n继续？" 0 0 3>&1 1>&2 2>&3 || wt_cancel

printf '执行：%s\n' "$CMD"
# install.sh 参数解析依赖词分割，这里按空白拆分后原样传给它
# shellcheck disable=SC2086
exec sh "$INSTALL" $ARGS
