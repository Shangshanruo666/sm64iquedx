#!/bin/sh
# scripts/build.sh 参数传递自测（本地工具，CI 不跑）。
#
#   sh scripts/test_build_args.sh
#
# 三组用例，全部离线（用桩替换 git / make / gradle，不克隆、不编译）：
#   A. 解析：用 --print-config 断言每个开关/路径/版本落到哪个变量
#   B. 错误路径：缺值、值像选项、非法值、未知参数都必须非 0 退出
#   C. 传播：参数是否真的传到 apply_patches.sh 与成品目录
#
# 退出码 0 = 全过。流水线不执行离线脚本测试；改动 build.sh 参数表后在本机执行。
set -u

repo=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d 2>/dev/null || echo "${TMPDIR:-/tmp}/iqargs.$$")
trap 'rm -rf "$tmp"' EXIT

pass=0
fail=0
ok()  { pass=$((pass + 1)); printf '  \033[32mok\033[0m   %s\n' "$*"; }
no()  { fail=$((fail + 1)); printf '  \033[31mFAIL\033[0m %s\n' "$*"; }

# macOS 默认没有 timeout(1)，gtimeout 由 coreutils 提供；用例均为本地短命令。
TMO=$(command -v timeout 2>/dev/null || command -v gtimeout 2>/dev/null || true)
tmo() {
    t_secs=$1; shift
    if [ -n "$TMO" ]; then "$TMO" "$t_secs" "$@"; else "$@"; fi
}

# MSYS2 以 noacl 挂载时 chmod 不改变可执行位，Windows 上只断言文件存在。
is_exe() {
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*) [ -f "$1" ] ;;
        *)                    [ -x "$1" ] ;;
    esac
}

# 断言 --print-config 里 KEY=期望值
expect_var() {
    # expect_var <用例名> <参数串> <KEY> <期望>
    e_name=$1
    e_args=$2
    e_key=$3
    e_want=$4
    # shellcheck disable=SC2086
    e_got=$(cd "$repo" && sh scripts/build.sh $e_args -n 2>/dev/null | sed -n "s/^$e_key=//p" | head -n 1)
    if [ "$e_got" = "$e_want" ]; then
        ok "${e_name}：$e_key=$e_got"
    else
        no "${e_name}：$e_key 期望 [$e_want] 实际 [$e_got]"
    fi
}

# 断言某个参数组合必须以非 0 退出，且报错里含指定字样
expect_die() {
    # expect_die <用例名> <期望报错片段> <参数串>
    d_name=$1
    d_msg=$2
    d_args=$3
    # shellcheck disable=SC2086
    d_out=$(cd "$repo" && tmo 20 sh scripts/build.sh $d_args 2>&1)
    d_rc=$?
    d_line=$(printf '%s\n' "$d_out" | head -n 1)
    if [ "$d_rc" -ne 0 ] && printf '%s\n' "$d_out" | grep -qF -e "$d_msg"; then
        ok "${d_name}（rc=${d_rc}）"
    else
        no "${d_name}：rc=$d_rc 首行「${d_line}」"
    fi
}

say_section() { printf '\n== %s\n' "$*"; }

# 上游地址从 upstream.txt 读取。
uv() { sed -n "s/^[[:space:]]*$1[[:space:]]*=[[:space:]]*//p" "$repo/upstream.txt" | head -n 1 | tr -d '\r'; }

say_section "A. 参数解析（--print-config）"
expect_var "无参数默认"        ""                             TARGET       pc
expect_var "无参数默认"        ""                             ASK_PACKAGE  ""
expect_var "无参数默认"        ""                             VERSION      "$(uv version)"
expect_var "PC 原版"           "-f"                           UP_URL       "$(uv repo)"
expect_var "PC 汉化"           "-c"                           UP_URL       "$(uv cn-repo)"
expect_var "PC 汉化 TARGET"    "-c"                           TARGET       pc
expect_var "Android 原版"      "-a"                           TARGET       android
expect_var "Android 原版"      "-a"                           ASK_PACKAGE  no
expect_var "Android 汉化"      "-a -c"                        TARGET       android-cn
expect_var "Android 汉化 URL"  "-a -c"                        UP_URL       "$(uv android-cn-repo)"
expect_var "前端补丁"          "-f -n"                        ASK_FRONTEND yes
expect_var "djui_modern 长选项" "-c --djui-modern"            ASK_DJUI     yes
expect_var "djui_modern 短选项" "-c -d"                       ASK_DJUI     yes
expect_var "打包方式"          "-p rpm"                       ASK_PACKAGE  rpm
expect_var "便携 zip"          "-p zip"                       ASK_PACKAGE  zip
expect_var "版本号覆盖"        "-V 9.9.9"                     VERSION      9.9.9
expect_var "绝对路径"          "--path /tmp/ph-up"            UPSTREAM_DIR /tmp/ph-up
expect_var "成品目录"          "--dist /tmp/ph-dist"          DIST_DIR     /tmp/ph-dist
expect_var "相对路径拼仓库根"  "--path rel/up"                UPSTREAM_DIR "$repo/rel/up"
expect_var "-o 别名"           "-o /tmp/ph-o"                 UPSTREAM_DIR /tmp/ph-o
expect_var "参数顺序无关"      "-p no -f -c -d"               ASK_DJUI     yes
expect_var "Android 忽略打包"  "-p deb -a"                    ASK_PACKAGE  no
expect_var "-p all"            "-p all"                       ASK_PACKAGE  all
expect_var "-po 短选项"        "-po"                          PACKAGE_ONLY yes
expect_var "-po 长选项"        "--package-only"               PACKAGE_ONLY yes

say_section "B. 错误路径"
expect_die "-p 缺值"            "-p 需要一个值"                  "-p"
expect_die "--path 缺值"        "--path 需要一个值"              "--path"
expect_die "--dist 缺值"        "--dist 需要一个值"              "--dist"
expect_die "-V 缺值"            "-V 需要一个值"                  "-V"
expect_die "-p 后跟选项"        "-p 需要一个值"                  "-p -n"
expect_die "-V 后跟选项"        "--version 需要一个值"           "--version -n"
expect_die "--path 后跟选项"    "--path 需要一个值"              "--path --dist x"
expect_die "非法打包方式"       "只接受 auto|all|deb"            "-p war -n"
expect_die "未知参数"           "未知参数"                       "--nope"
expect_die "未知短选项"         "未知参数"                       "-Z"
# djui_modern 的字体图集硬依赖汉化上游自带的 src/pc/djui/cn_glyphs.h，
# 我们不收录替代品 ⇒ 只给 -d 不给 -c 必须在参数解析后立刻退出（不能等编译）。
expect_die "-d 缺 -c"           "djui_modern"                  "-d"
expect_die "-d 缺 -c（长选项）"  "djui_modern"                  "--djui-modern"
expect_die "Android 原版 + -d"   "djui_modern"                  "-a -d"
expect_die "-d 缺 -c（--print-config 也不放行）" "djui_modern"   "-d -n"

say_section "C. 参数是否传到下游（桩环境）"
S="$tmp/stub"
C="$tmp/tree"
mkdir -p "$S/bin"
HEAD_SHA=$(sed -n 's/^commit[[:space:]]*=[[:space:]]*//p' "$repo/upstream.txt")

# 桩 git：checkout 时造出下游需要的目录结构，其余命令空转
cat > "$S/bin/git" <<'STUB'
#!/bin/sh
d=""
while [ $# -gt 0 ]; do
    case "$1" in
        -C) d=$2; shift 2 ;;
        -*) shift ;;
        *)  cmd=$1; shift; break ;;
    esac
done
case "$cmd" in
    checkout)
        mkdir -p "$d/src/game" "$d/src/pc/djui" "$d/text" "$d/lang"
        : > "$d/Makefile"
        : > "$d/Android.mk"
        mkdir -p "$d/platform/app"
        : > "$d/platform/build.gradle"
        : > "$d/platform/app/build.gradle"
        cat > "$d/platform/gradlew" <<'G'
#!/bin/sh
mkdir -p build/outputs/apk/release
: > build/outputs/apk/release/app-release-unsigned.apk
G
        chmod +x "$d/platform/gradlew"
        ;;
    rev-parse)
        sed -n 's/^commit[[:space:]]*=[[:space:]]*//p' "$STUB_ROOT/upstream.txt"
        ;;
esac
exit 0
STUB

# 桩 make 生成运行期文件；mkexe.sh 在 Windows 上需要 sm64coopdx.exe。
cat > "$S/bin/make" <<'STUB'
#!/bin/sh
b=build/us_pc
mkdir -p "$b/lang" "$b/mods" "$b/dynos" "$b/palettes"
printf '#!/bin/sh\necho stub\n' > "$b/sm64coopdx"; chmod +x "$b/sm64coopdx"
printf 'stub\n' > "$b/coopdx_updater"
: > "$b/libdiscord_game_sdk.so"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        printf 'stub\n' > "$b/sm64coopdx.exe"
        printf 'stub\n' > "$b/coopdx_updater.exe"
        ;;
esac
STUB
cp "$S/bin/make" "$S/bin/gmake"
# 桩打包工具让 -p all 在不同宿主机上走同一条路径。
cat > "$S/bin/makepkg" <<'STUB'
#!/bin/sh
echo "[stub makepkg] $*"
exit 0
STUB
cat > "$S/bin/dpkg-deb" <<'STUB'
#!/bin/sh
echo "[stub dpkg-deb] $*"
exit 0
STUB
cat > "$S/bin/rpmbuild" <<'STUB'
#!/bin/sh
echo "[stub rpmbuild] $*"
exit 0
STUB
cat > "$S/bin/zip" <<'STUB'
#!/bin/sh
echo "[stub zip] $*"
exit 0
STUB
chmod +x "$S/bin/git" "$S/bin/make" "$S/bin/gmake" \
         "$S/bin/makepkg" "$S/bin/dpkg-deb" "$S/bin/rpmbuild" "$S/bin/zip"

# 桩仓库包含 scripts/build.sh、upstream.txt、记录型 apply_patches.sh 和打包脚本桩。
mkdir -p "$C/scripts" "$C/patches" "$C/platform/pacman" \
         "$C/platform/DEBIAN" "$C/platform/rpm" "$C/platform/darwin" \
         "$C/platform/portable" "$C/platform/windows"
mkdir -p "$C/scripts"
cp "$repo/scripts/build.sh" "$C/scripts/build.sh"
cp "$repo/upstream.txt" "$C/upstream.txt"
cat > "$C/scripts/apply_patches.sh" <<'STUB'
#!/bin/sh
printf 'ARGS[%s]\n' "$*"
STUB
printf '#!/bin/sh\necho "[stub mkdeb] $*"\n'  > "$C/platform/DEBIAN/mkdeb.sh"
printf '#!/bin/sh\necho "[stub mkrpm] $*"\n'  > "$C/platform/rpm/mkrpm.sh"
printf '#!/bin/sh\necho "[stub mkmac] $*"\n'  > "$C/platform/darwin/mkmac.sh"
# 便携 zip 用真脚本（逻辑就是调用 zip，桩 zip 足够）
cp "$repo/platform/portable/mkzip.sh" "$C/platform/portable/mkzip.sh"
# 安装向导也用真脚本 + 真 .iss：Windows CI 上 `-p all` 要真跑它，
# 其它平台上它只在 `-p setup` 用例里被「平台不对」提前挡住。
cp "$repo/platform/windows/mkexe.sh" "$repo/platform/windows/sm64coopdx-iquedx.iss" \
   "$C/platform/windows/"
chmod +x "$C/platform/DEBIAN/mkdeb.sh" "$C/platform/rpm/mkrpm.sh" \
         "$C/platform/darwin/mkmac.sh"

# 桩 ISCC（Inno Setup 编译器）。ISCC.exe 只有 Windows 上有，而 Windows 上的
# `-p all` 会真的去调它 —— 不注入桩的话自测会编译一遍真安装包（慢、还依赖
# 那台机器的 Inno 版本）。桩记下参数、当时的 MSYS2_ARG_CONV_EXCL，并按
# $FAKE_SETUP_OUT 假装产出 setup.exe。
fiscc=$C/fake-iscc
cat > "$fiscc" <<'FAKE'
#!/bin/sh
printf '%s\n' "$@" > "${ISCC_ARGS_OUT:-/dev/null}"
printf '%s\n' "${MSYS2_ARG_CONV_EXCL:-<unset>}" > "${ISCC_ENV_OUT:-/dev/null}"
[ -n "${FAKE_SETUP_OUT:-}" ] && : > "$FAKE_SETUP_OUT"
exit 0
FAKE
chmod +x "$fiscc"

# 「工具缺失」场景用的 PATH（只在 Linux 分支用到，见 C9b）：把当前 PATH 里
# 除 dpkg-deb/rpmbuild/makepkg 之外的可执行文件全部软链到一个目录，只用它当 PATH。
# 直接把 $S/bin 摘掉没用——宿主机 /usr/bin 里可能本来就有 dpkg-deb。
build_core_path() {
    mkdir -p "$S/core"
    (
        IFS=:
        for c_dir in $PATH; do
            [ -d "$c_dir" ] || continue
            for c_f in "$c_dir"/*; do
                [ -f "$c_f" ] && [ -x "$c_f" ] || continue
                c_n=${c_f##*/}
                case "$c_n" in dpkg-deb|rpmbuild|makepkg) continue ;; esac
                [ -e "$S/core/$c_n" ] || ln -s "$c_f" "$S/core/$c_n" 2>/dev/null || true
            done
        done
    )
}

run_tree() {
    # shellcheck disable=SC2086
    ( cd "$C" && STUB_ROOT="$C" PATH="$S/bin:$PATH" tmo 60 sh ./scripts/build.sh "$@" 2>&1 )
}

# C1: PC + 前端补丁 → apply_patches.sh 应收到 pc <目录> --frontend
out=$(run_tree -c -f -p no --path "$C/up" --dist "$C/dist")
echo "$out" | grep -q "ARGS\[pc $C/up --frontend\]" \
    && ok "PC 前端：apply_patches.sh 收到「pc <目录> --frontend」" \
    || no "PC 前端：apply_patches 参数不对 → $(echo "$out" | grep ARGS)"

# C2: 不带前端 → 不应有 --frontend
out=$(run_tree -p no --path "$C/up" --dist "$C/dist")
echo "$out" | grep -q "ARGS\[pc $C/up\]" \
    && ok "PC 无前端：apply_patches.sh 收到「pc <目录>」" \
    || no "PC 无前端：→ $(echo "$out" | grep ARGS)"

# C3: 成品落在 --dist 指定的目录
is_exe "$C/dist/sm64coopdx" && ok "成品目录：主程序落在 --dist" \
    || no "成品目录：$C/dist 里没有主程序"

# C4: Android 汉化 → TARGET=android-cn 传给 apply_patches.sh，且不出桌面包
out=$(run_tree -a -c --path "$C/up-and" --dist "$C/dist-and")
echo "$out" | grep -q "ARGS\[android-cn $C/up-and\]" \
    && ok "Android 汉化：apply_patches.sh 收到「android-cn <目录>」" \
    || no "Android 汉化：→ $(echo "$out" | grep ARGS)"
ls "$C/dist-and"/*.apk >/dev/null 2>&1 && ok "Android：APK 已收集" \
    || no "Android：dist-and 里没有 APK"

# C5: Android 版不能悄悄去读 PC 的 dist
[ ! -e "$C/dist-and/sm64coopdx" ] && ok "Android：没有误产出桌面主程序" \
    || no "Android：dist-and 里混进了桌面主程序"

# C6: -po 直接拿已有产物打包，不能再打补丁/编译
out=$(run_tree -po -p no --path "$C/up" --dist "$C/dist-po")
po_rc=$?
if [ "$po_rc" -eq 0 ] \
   && ! printf '%s\n' "$out" | grep -q "ARGS\[" \
   && is_exe "$C/dist-po/sm64coopdx"; then
    ok "-po：跳过打补丁/编译，直接用已有产物收集到 dist"
else
    no "-po：rc=${po_rc}，ARGS=[$(printf '%s\n' "$out" | grep ARGS)]，dist=$(ls "$C/dist-po" 2>/dev/null | tr '\n' ' ')"
fi

# C7: 有 --path 但那个树根本没编译过 → 255
mkdir -p "$C/empty"
out=$(run_tree -po -p no --path "$C/empty" --dist "$C/dist-x")
po_rc=$?
[ "$po_rc" -eq 255 ] && ok "-po 无产物：exit 255" || no "-po 无产物：rc=${po_rc}（期望 255）"
printf '%s\n' "$out" | grep -q "还没开始 make" \
    && ok "-po 无产物：提示「还没开始 make」" \
    || no "-po 无产物：提示不对 → $(printf '%s\n' "$out" | tail -n 2 | tr '\n' ' ')"

# C7b: macOS 的 make 把可执行文件放入 .app，-po 必须识别该路径。
mkdir -p "$C/appup/build/us_pc/sm64coopdx.app/Contents/MacOS" \
         "$C/appup/build/us_pc/sm64coopdx.app/Contents/Resources/lang"
printf '#!/bin/sh\necho stub\n' > "$C/appup/build/us_pc/sm64coopdx.app/Contents/MacOS/sm64coopdx"
chmod +x "$C/appup/build/us_pc/sm64coopdx.app/Contents/MacOS/sm64coopdx"
out=$(run_tree -po -p no --path "$C/appup" --dist "$C/dist-app")
po_rc=$?
if [ "$po_rc" -eq 0 ] && is_exe "$C/dist-app/sm64coopdx"; then
    ok "-po 认 .app 里的主程序（macOS 产物形态）"
else
    no "-po .app：rc=${po_rc}，dist=$(ls "$C/dist-app" 2>/dev/null | tr '\n' ' ')"
fi

# C8: -po 没给 --path → 255，并提示路径未指定
out=$(run_tree -po -p no)
po_rc=$?
[ "$po_rc" -eq 255 ] && ok "-po 未指定路径：exit 255" || no "-po 未指定路径：rc=${po_rc}（期望 255）"
printf '%s\n' "$out" | grep -q "路径未指定" \
    && ok "-po 未指定路径：提示「路径未指定」" \
    || no "-po 未指定路径：提示不对 → $(printf '%s\n' "$out" | tail -n 1)"

# C9: -p all 按平台执行对应分支，分别断言。
#     注意不能带 --dist：arch 分支要求成品目录 == <repo>/dist。
os_kind=other
case "$(uname -s)" in
    Darwin) os_kind=mac ;;
    MINGW*|MSYS*|CYGWIN*) os_kind=win ;;
esac

if [ "$os_kind" = win ]; then
    # Windows 上 `-p all` 会真的调 ISCC ⇒ 必须注入桩，否则自测会编译一遍真安装包
    win_ver=$(sed -n 's/^[[:space:]]*version[[:space:]]*=[[:space:]]*//p' "$C/upstream.txt" \
              | head -n 1 | tr -d '\r')
    [ -n "$win_ver" ] || win_ver=1.5.1
    win_setup=$C/sm64iquedx-${win_ver}-windows-$(uname -m)-setup.exe
    out=$( ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc-all.args" FAKE_SETUP_OUT="$win_setup" \
           run_tree -po -p all --path "$C/up" )
    all_rc=$?
else
    out=$(run_tree -po -p all --path "$C/up")
    all_rc=$?
fi
case "$os_kind" in
    win)
        if [ "$all_rc" -eq 0 ] \
           && printf '%s\n' "$out" | grep -q "打包 Windows 安装向导" \
           && [ -f "$win_setup" ] \
           && grep -qF '/DMyAppVersion=' "$C/iscc-all.args" \
           && printf '%s\n' "$out" | grep -q "打包便携 zip" \
           && printf '%s\n' "$out" | grep -q "stub zip"; then
            ok "-p all（Windows）：安装向导 + 便携 zip"
        else
            no "-p all（Windows）：rc=$all_rc → $(printf '%s\n' "$out" | grep -E '打包|stub|\[x\]|ISCC|成品' | tr '\n' ' ')"
        fi
        ;;
    mac)
        if [ "$all_rc" -eq 0 ] \
           && printf '%s\n' "$out" | grep -q "打包 .app / .dmg" \
           && printf '%s\n' "$out" | grep -q "stub mkmac" \
           && printf '%s\n' "$out" | grep -q "stub zip"; then
            ok "-p all（macOS）：mkmac + 便携 zip"
        else
            no "-p all（macOS）：rc=$all_rc → $(printf '%s\n' "$out" | grep -E '打包|stub' | tr '\n' ' ')"
        fi
        ;;
    *)
        if [ "$all_rc" -eq 0 ] \
           && printf '%s\n' "$out" | grep -q "stub mkdeb" \
           && printf '%s\n' "$out" | grep -q "stub mkrpm" \
           && printf '%s\n' "$out" | grep -q "stub makepkg" \
           && printf '%s\n' "$out" | grep -q "stub zip"; then
            ok "-p all（Linux）：deb / rpm / arch / zip 四条分支都跑了"
        else
            no "-p all（Linux）：rc=$all_rc → $(printf '%s\n' "$out" | grep -E '跳过|stub|打包' | tr '\n' ' ')"
        fi
        ;;
esac

# C9b: PATH 移除 dpkg-deb/rpmbuild/makepkg 时三条分支只警告，退出码仍为 0。
if [ "$os_kind" = other ]; then
    build_core_path
    out=$( cd "$C" && STUB_ROOT="$C" PATH="$S/core" tmo 60 sh ./scripts/build.sh -po -p all --path "$C/up" 2>&1 )
    all_rc=$?
    if [ "$all_rc" -eq 0 ] \
       && printf '%s\n' "$out" | grep -q "跳过 .deb" \
       && printf '%s\n' "$out" | grep -q "跳过 .rpm" \
       && printf '%s\n' "$out" | grep -q "跳过 Arch 包"; then
        ok "-p all：缺打包工具只警告，rc=0"
    else
        no "-p all：缺工具时 rc=$all_rc → $(printf '%s\n' "$out" | grep -E '跳过|\\[x\\]' | tr '\n' ' ')"
    fi
fi

# C10: -po -a 只收集 APK，不重新 gradle
out=$(run_tree -po -a --path "$C/up-and" --dist "$C/dist-po-a")
rc_a=$?
if [ "$rc_a" -eq 0 ] && ls "$C/dist-po-a"/*.apk >/dev/null 2>&1 \
   && ! printf '%s\n' "$out" | grep -q "assembleRelease"; then
    ok "-po -a：只收集已有 APK"
else
    no "-po -a：rc=${rc_a}，dist=$(ls "$C/dist-po-a" 2>/dev/null | tr '\n' ' ')"
fi

# C11: 便携 zip 文件名包含架构。
zout=$(PATH="$S/bin:$PATH" sh "$C/platform/portable/mkzip.sh" "$C/dist" 9.9.9 2>&1)
printf '%s\n' "$zout" | grep -q "9.9.9-[a-z]*-$(uname -m)-portable.zip" \
    && ok "便携 zip：文件名带架构（$(uname -m)）" \
    || no "便携 zip：文件名不对 → $(printf '%s\n' "$zout" | tail -n 1)"

# C12: aarch64 上游输出 sm64coopdx.arm，收集成品时改名成 sm64coopdx。
mkdir -p "$C/up-arm/build/us_pc/lang"
printf 'stub\n' > "$C/up-arm/build/us_pc/sm64coopdx.arm"
chmod +x "$C/up-arm/build/us_pc/sm64coopdx.arm"
out=$(run_tree -po -p no --path "$C/up-arm" --dist "$C/dist-arm")
if is_exe "$C/dist-arm/sm64coopdx" && [ ! -e "$C/dist-arm/sm64coopdx.arm" ]; then
    ok "aarch64：sm64coopdx.arm 收集时改名成 sm64coopdx"
else
    no "aarch64：改名失败 → $(ls "$C/dist-arm" 2>/dev/null | tr '\n' ' ')"
fi

# C14: 用 ISCC 桩验证 mkexe.sh；临时树复制仓库的目录形状。
mkroot=$C/fakerepo
mkdir -p "$mkroot/platform/windows" "$mkroot/dist"
cp "$repo/platform/windows/mkexe.sh" "$mkroot/platform/windows/"
cp "$repo/platform/windows/sm64coopdx-iquedx.iss" "$mkroot/platform/windows/"
printf 'version = 9.9.9\n' > "$mkroot/upstream.txt"
printf 'stub\n' > "$mkroot/dist/sm64coopdx.exe"

# .iss 必须带 UTF-8 BOM，Inno Setup 才按 UTF-8 解析中文界面。
if [ "$(head -c 3 "$repo/platform/windows/sm64coopdx-iquedx.iss" | od -An -tx1 | tr -d ' \n')" = "efbbbf" ]; then
    ok "安装脚本是 UTF-8 带 BOM（Inno Setup 才不会把中文当 ANSI）"
else
    no "安装脚本丢了 UTF-8 BOM，装出来的向导中文会乱码"
fi

mk_out=$mkroot/sm64iquedx-9.9.9-windows-$(uname -m)-setup.exe
mk_rc=0
ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc.args" FAKE_SETUP_OUT="$mk_out" \
    sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" >/dev/null 2>&1 || mk_rc=$?
if [ "$mk_rc" -eq 0 ] \
   && [ -f "$mk_out" ] \
   && ! grep -qF '/DMyCnLang=' "$C/iscc.args" \
   && grep -qxF '/DMyAppVersion=9.9.9' "$C/iscc.args" \
   && grep -qF 'MySourceDir=' "$C/iscc.args" \
   && grep -qF 'sm64coopdx-iquedx.iss' "$C/iscc.args"; then
    ok "mkexe：版本从 upstream.txt 读、源目录与 iss 都传给了 ISCC（无语言文件时只出英文）"
else
    no "mkexe 参数不对（rc=${mk_rc}）→ $(tr '\n' '|' < "$C/iscc.args" 2>/dev/null)"
fi

# MSYS2 会把 /D 开头的参数改写成 POSIX 路径；调用 ISCC 时必须设置 MSYS2_ARG_CONV_EXCL=*。
ISCC_ENV_OUT="$C/iscc.env" ISCC="$fiscc" ISCC_ARGS_OUT="$C/isccn.args" \
    FAKE_SETUP_OUT="$mk_out" \
    sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" >/dev/null 2>&1
if [ "$(cat "$C/iscc.env" 2>/dev/null)" = "*" ]; then
    ok "mkexe：调 ISCC 前关掉了 MSYS2 的 /D 路径改写（MSYS2_ARG_CONV_EXCL=*）"
else
    no "mkexe：MSYS2_ARG_CONV_EXCL=$(cat "$C/iscc.env" 2>/dev/null)，/D 参数会被改写成路径"
fi

# 没有 ISCC 必须明确报错，不能打出一个空壳安装包
mk_rc2=0
ISCC=/nonexistent/ISCC.exe sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" \
    >"$C/mkerr" 2>&1 || mk_rc2=$?
if [ "$mk_rc2" -ne 0 ] && grep -qF 'Inno Setup' "$C/mkerr"; then
    ok "mkexe：找不到 ISCC 时非 0 退出并提示装 Inno Setup"
else
    no "mkexe：没有 ISCC 却返回 ${mk_rc2} → $(tr '\n' '|' < "$C/mkerr")"
fi

# 成品目录里没有主程序 → 同样是「前置条件不满足」，不能当成功
mkdir -p "$C/mkempty"
mk_rc3=0
ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc3.args" FAKE_SETUP_OUT=/dev/null \
    sh "$mkroot/platform/windows/mkexe.sh" "$C/mkempty" >/dev/null 2>&1 || mk_rc3=$?
[ "$mk_rc3" -ne 0 ] \
    && ok "mkexe：成品目录没有 sm64coopdx.exe 时非 0 退出" \
    || no "mkexe：没有主程序却返回 0"

# 编译器目录里有简体中文语言文件时（用户自己按需装的），应该用它
mkdir -p "$C/Languages" && : > "$C/Languages/ChineseSimplified.isl"
mk_rc4=0
ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc4.args" FAKE_SETUP_OUT="$mk_out" \
    sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" >/dev/null 2>&1 || mk_rc4=$?
cn_arg4=$(grep -F '/DMyCnLang=' "$C/iscc4.args" 2>/dev/null | head -n 1)
if [ "$mk_rc4" -eq 0 ] && [ -n "$cn_arg4" ] \
   && ! printf '%s' "$cn_arg4" | grep -qF 'fakerepo'; then
    ok "mkexe：编译器目录带 ChineseSimplified.isl 时用它（优先于仓库自带）"
else
    no "mkexe：没用编译器的语言文件（rc=${mk_rc4}）→ $(tr '\n' '|' < "$C/iscc4.args" 2>/dev/null)"
fi

# 官方 Inno Setup 不带简体中文 ⇒ 仓库必须自带一份；编译器目录没有时用它
rm -rf "$C/Languages"
cp "$repo/platform/windows/ChineseSimplified.isl" "$mkroot/platform/windows/"
mk_rc5=0
ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc6.args" FAKE_SETUP_OUT="$mk_out" \
    sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" >/dev/null 2>&1 || mk_rc5=$?
if [ "$mk_rc5" -eq 0 ] && grep -qF '/DMyCnLang=' "$C/iscc6.args" \
   && grep -qF 'fakerepo' "$C/iscc6.args"; then
    ok "mkexe：编译器没带中文时用仓库自带的 ChineseSimplified.isl"
else
    no "mkexe：没退回仓库自带语言文件（rc=${mk_rc5}）→ $(tr '\n' '|' < "$C/iscc6.args" 2>/dev/null)"
fi

# 语言文件比编译器新时 ISCC 会报 Unknown message name；不能因此整个包产不出来，
# 必须丢掉语言文件重试一次（英文界面），并保留第一次的报错原文
fiscc2=$C/fake-iscc-cnfail
cat > "$fiscc2" <<'FAKE'
#!/bin/sh
n=0
[ -f "$ISCC_ENV_OUT" ] && n=$(cat "$ISCC_ENV_OUT")
n=$((n + 1))
printf '%s\n' "$n" > "$ISCC_ENV_OUT"
case " $* " in
    *" /DMyCnLang="*) echo "Error: Unknown message name" >&2; exit 1 ;;
esac
[ -n "${FAKE_SETUP_OUT:-}" ] && : > "$FAKE_SETUP_OUT"
exit 0
FAKE
chmod +x "$fiscc2"
mk_rc6=0
ISCC="$fiscc2" ISCC_ENV_OUT="$C/iscc.calls" FAKE_SETUP_OUT="$mk_out" \
    sh "$mkroot/platform/windows/mkexe.sh" "$mkroot/dist" >"$C/mkretry" 2>&1 || mk_rc6=$?
if [ "$mk_rc6" -eq 0 ] && [ "$(cat "$C/iscc.calls")" = 2 ] \
   && grep -qF 'Unknown message name' "$C/mkretry"; then
    ok "mkexe：中文界面编译失败时退回英文重试（不吞掉第一次的报错）"
else
    no "mkexe：没重试（rc=${mk_rc6}，调用 $(cat "$C/iscc.calls" 2>/dev/null) 次）→ $(tr '\n' '|' < "$C/mkretry")"
fi
rm -f "$mkroot/platform/windows/ChineseSimplified.isl"

# C15: `-p setup` 在非 Windows 上必须明确拒绝，别静默打出一个空壳安装包
su_rc=0
su_out=$( ISCC="$fiscc" ISCC_ARGS_OUT="$C/iscc5.args" \
          run_tree -po -p setup --path "$C/up-arm" --dist "$C/dist-setup" ) || su_rc=$?
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        # 注入桩 ISCC 后，失败点必须落在「成品里没有 sm64coopdx.exe」上，
        # 否则这条用例只是在验「这台机器没装 Inno」，不是验我们的检查。
        if [ "$su_rc" -ne 0 ] && printf '%s' "$su_out" | grep -qF 'sm64coopdx.exe'; then
            ok "setup：Windows 上成品缺 sm64coopdx.exe 时非 0 退出"
        else
            no "setup：rc=${su_rc} → $(printf '%s' "$su_out" | grep -E '\[x\]|sm64coopdx' | tr '\n' '|')"
        fi ;;
    *)
        if [ "$su_rc" -ne 0 ] && printf '%s' "$su_out" | grep -qF '只能在 Windows 上打'; then
            ok "setup：非 Windows 上明确拒绝（提示改用 -p zip）"
        else
            no "setup：非 Windows 上 rc=${su_rc} → $(printf '%s' "$su_out" | tr '\n' '|')"
        fi ;;
esac

say_section "D. 可移植性静态检查"

# D1: $var 紧贴非 ASCII 字符时必须写成 ${var}；macOS 的 bash 3.2 会误读变量名。
bad=$(cd "$repo" && LC_ALL=C awk '
    {
        rest = $0
        while (match(rest, /\$[A-Za-z_][A-Za-z0-9_]*/)) {
            n = RSTART + RLENGTH
            c = substr(rest, n, 1)
            if (c != "" && c !~ /[ -~]/) { printf "%s:%d: %s\n", FILENAME, FNR, $0; break }
            rest = substr(rest, n)
        }
    }' $(find . -name '*.sh' -not -path './.git/*') )
if [ -z "$bad" ]; then
    ok "变量紧贴非 ASCII 均已加花括号"
else
    no "变量紧贴中文未加花括号（bash 3.2 会当变量名的一部分）："
    printf '%s\n' "$bad" | sed 's/^/        /'
fi

# D2: BSD awk 的正则字面量不识别字符类中的斜杠，该写法会截断正则。
slash_class=$(printf '%s%s%s' '[' '/' ']')
awkhit=$(cd "$repo" && grep -lF "$slash_class" scripts/*.sh install.sh 2>/dev/null \
            | grep -v 'test_build_args.sh' || true)
if [ -z "$awkhit" ]; then
    ok "awk 正则里没有「方括号包斜杠」（macOS 的 awk 会截断正则）"
else
    no "awk 正则里出现「方括号包斜杠」（macOS 的 awk 会当正则提前结束）：$awkhit"
fi

# D3: Windows 原生程序参数在 MSYS2 中需要 MSYS2_ARG_CONV_EXCL='*'；
# 带 Inno 静默开关的步骤还需 timeout-minutes 限制挂起时间。
wf="$repo/.github/workflows/build.yml"
if [ ! -f "$wf" ]; then
    no "找不到 ${wf}，无法检查冒烟测试步骤"
else
    # 只看非注释行：注释里为了说明问题会写到 /VERYSILENT
    naming=$(LC_ALL=C awk '
        function close_step() {
            if (name != "" && hit && !excl) printf "%s\n", name
            name = ""
        }
        /^      - (name|uses):/ { close_step()
            name = $0; sub(/^ *- *(name|uses): */, "", name)
            hit = 0; excl = 0; next }
        /^[ \t]*#/ { next }
        /(\/VERYSILENT|\/SUPPRESSMSGBOXES|\/NORESTART|\/DIR=|\/LOG=)/ { hit = 1 }
        /MSYS2_ARG_CONV_EXCL/ { excl = 1 }
        END { close_step() }' "$wf")
    if [ -z "$naming" ]; then
        ok "workflow：调 setup.exe 的步骤都关掉了 MSYS2 的 /VERYSILENT 路径改写"
    else
        no "workflow：这些步骤调了 setup.exe 但没设 MSYS2_ARG_CONV_EXCL（参数会被改写成路径，"
        printf '        installer 会退化成图形向导并永久挂起）：%s\n' "$(printf '%s' "$naming" | tr '\n' ' ')"
    fi

    if grep -q '^      - name: 冒烟测试安装向导' "$wf"; then
        if sed -n '/^      - name: 冒烟测试安装向导/,/^      - name:/p' "$wf" \
                | grep -q '^        timeout-minutes:'; then
            ok "workflow：冒烟测试步骤带 timeout-minutes（挂起时快速失败）"
        else
            no "workflow：冒烟测试步骤没有 timeout-minutes（挂起会吃满 6 小时 job 上限）"
        fi
    else
        no "workflow：找不到冒烟测试步骤（改名了？这条检查要跟着改）"
    fi
fi

say_section "结果"
printf '  通过 %d，失败 %d\n' "$pass" "$fail"
[ "$fail" -eq 0 ] || exit 1
