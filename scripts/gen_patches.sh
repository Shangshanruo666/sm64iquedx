#!/bin/sh
# 由 src/ 对上游基线生成补丁。
#
#   scripts/gen_patches.sh <上游根目录> <输出文件> [--only 前缀] [--exclude 前缀] [--allow-new]
#
# 上游根目录 = 与 upstream.txt 声明的 commit 一致的干净 checkout。
# 输出文件必须显式给出（补丁平铺在 patches/ 下，文件名是「四位编号-分组-职责.patch」，
# 没有合理的默认值）。产物可被 `git apply -p1` / `patch -p1` 应用。
# --only / --exclude 按相对路径前缀筛选，可各重复多次（取并集）。
# --allow-new 允许把上游不存在的新文件作为 git apply 可用的新增补丁输出，
# 按职责生成单个补丁；常规更新使用 gen_all_patches.sh。
set -eu

if [ $# -lt 1 ]; then
    sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'
    exit 1
fi

root=$(cd "$(dirname "$0")/.." && pwd)
upstream=$(cd "$1" && pwd)
shift
find_bin=/usr/bin/find
[ -x "$find_bin" ] || find_bin=$(command -v find)
# 输出文件必须显式给出：拆成分组补丁后没有「默认那一个」可写。
if [ $# -lt 1 ] || [ "${1#--}" != "$1" ]; then
    echo "错误: 需要显式的输出文件路径（第二个参数），见脚本头部用法" >&2
    exit 2
fi
out=$1
shift

# 前缀列表用空格分隔（仓库内路径不含空格），可重复给 --only / --exclude。
only=""
exclude=""
allow_new=no
while [ $# -gt 0 ]; do
    case "$1" in
        --only)    [ $# -ge 2 ] || { echo "--only 需要参数" >&2; exit 2; }; only="$only $2";    shift 2;;
        --exclude) [ $# -ge 2 ] || { echo "--exclude 需要参数" >&2; exit 2; }; exclude="$exclude $2"; shift 2;;
        --allow-new) allow_new=yes; shift;;
        *) echo "未知参数：$1" >&2; exit 2;;
    esac
done

[ -d "$root/src" ] || { echo "找不到 $root/src" >&2; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM
: > "$work/out.patch"
"$find_bin" "$root/src" -type f ! -name '.gitkeep' | sort > "$work/list"
if [ ! -s "$work/list" ]; then
    echo "错误: src/ 中没有可生成补丁的源文件" >&2
    exit 1
fi

count=0
while IFS= read -r f; do
    f=${f%$'\r'}
    rel=${f#"$root/src/"}

    if [ -n "$only" ]; then
        match=no
        for pat in $only; do
            case "$rel" in "$pat"*) match=yes ;; esac
        done
        if [ "$match" != yes ]; then continue; fi
    fi
    if [ -n "$exclude" ]; then
        skip=no
        for pat in $exclude; do
            case "$rel" in "$pat"*) skip=yes ;; esac
        done
        if [ "$skip" = yes ]; then continue; fi
    fi

    target="$upstream/$rel"

    if [ ! -e "$target" ]; then
        if [ "$allow_new" != yes ]; then
            continue
        fi
        # 新文件补丁必须带 /dev/null 旧侧，git apply -p1 才会创建它。
        if ! LC_ALL=C tr -d '\000' < "$f" | cmp -s - "$f"; then
            echo "错误: $rel 含 NUL 字节（二进制），不能生成新增补丁" >&2
            exit 1
        fi
        rc=0
        diff -u --label /dev/null --label "b/$rel" /dev/null "$f" >> "$work/out.patch" || rc=$?
        if [ "$rc" -ge 2 ]; then
            echo "错误: $rel 生成新增 diff 失败（rc=${rc}）" >&2
            exit 1
        fi
        echo "  A $rel" >&2
        count=$((count + 1))
        continue
    fi
    diff -q --strip-trailing-cr "$f" "$target" >/dev/null 2>&1 && continue

    # diff 遇到二进制只打印一行「二进制文件不同」并当作普通差异，
    # 必须先自己判定，否则会把那句提示当成补丁内容写进 .patch
    if ! LC_ALL=C tr -d '\000' < "$f" | cmp -s - "$f" ||
       ! LC_ALL=C tr -d '\000' < "$target" | cmp -s - "$target"; then
        echo "错误: $rel 含 NUL 字节（二进制）。请放 patches/cn_extra/" >&2
        exit 1
    fi

    rc=0
    diff -u --label "a/$rel" --label "b/$rel" "$target" "$f" >> "$work/out.patch" || rc=$?
    if [ "$rc" -ge 2 ]; then
        echo "错误: $rel 生成 diff 失败（rc=${rc}）" >&2
        exit 1
    fi
    echo "  M $rel" >&2
    count=$((count + 1))
done < "$work/list"

# 无差异时写空文件，避免残留上一轮的补丁；应用器跳过空补丁。
mkdir -p "$(dirname "$out")"
if [ "$count" -eq 0 ] && [ -n "$only" ]; then
    echo "错误: 指定的分组没有产生差异：$only" >&2
    exit 1
fi
cat "$work/out.patch" > "$out"
if [ "$count" -gt 0 ]; then
    echo "已生成 ${out}（$count 个文件）" >&2
else
    echo "筛出的文件与基线一致，$out 置空" >&2
fi
