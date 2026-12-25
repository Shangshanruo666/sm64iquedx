#!/usr/bin/env python3
"""生成 sm64iquedx 的 GitHub Release 正文。

用法:
    python3 tools/release_notes.py --tag TAG --manifest MANIFEST [--from-tag BASE] [--out FILE]

MANIFEST 每行 "<artifact_name>\\t<filename>"，由 workflow 扫描
actions/download-artifact 的目录生成。输出结构：

    ## Changelog
    feat: xxx (abc1234)
    fix: xxx (def5678)

    ## 安装
    | 文件名 | 适用系统 |
    | --- | --- |
    | sm64coopdx-iquedx_1.5.1_amd64.deb | Linux x86_64 (Debian / Ubuntu) |

    Full Changelog: https://github.com/OWNER/REPO/compare/BASE...TAG
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

PREFIX = re.compile(r"^(feat|fix)(?::\s*|\s+)", re.IGNORECASE)

OS_BY_ARTIFACT = {
    "sm64iquedx-linux-x86_64-deb": "Debian / Ubuntu 等 Debian 系 Linux",
    "sm64iquedx-linux-x86_64-rpm": "Fedora / RHEL / openSUSE 等红帽系 Linux",
    "sm64iquedx-linux-x86_64-arch": "Arch / Manjaro / CachyOS 等 Arch 系 Linux",
    "sm64iquedx-linux-x86_64-portable": "Linux ZIP",
    "sm64iquedx-linux-aarch64-deb": "Raspbian OS Linux",
    "sm64iquedx-linux-aarch64-arch": "Arch Linux ARM64",
    "sm64iquedx-linux-aarch64-portable": "Linux ARM64 便携",
    "sm64iquedx-windows-x86_64-setup": "PC Windows 安装向导",
    "sm64iquedx-windows-x86_64-portable": "PC Windows x86_64 便携版",
    "sm64iquedx-macos-aarch64-dmg": "macOS Apple Silicon (DMG)",
    "sm64iquedx-macos-aarch64-app": "macOS Apple Silicon (.app)",
    "sm64iquedx-macos-x86_64-dmg": "macOS Intel (DMG)",
    "sm64iquedx-macos-x86_64-app": "macOS Intel (.app)",
    "sm64iquedx-android-apk": "Android",
}


def git(*args: str) -> str:
    return subprocess.check_output(["git", *args], text=True).strip()


def resolve_commit(rev: str) -> str | None:
    p = subprocess.run(
        ["git", "rev-parse", "--verify", "--quiet", rev + "^{commit}"],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
    )
    return p.stdout.strip() or None


def resolve_base(tag: str, from_tag: str) -> str:
    if from_tag:
        base = resolve_commit(from_tag)
        if base:
            return base
        # 常见于本地有这个 tag 但没推到远端、Action 的 checkout 里自然找不到它：
        # 别让整条发布流程崩在这里，退回自动起点并明确打出警告。
        print(
            f"[警告] 起点 {from_tag!r} 在当前 checkout 中不存在，改用自动起点",
            file=sys.stderr,
        )
    tags = git("tag", "--list", "--sort=-creatordate").splitlines()
    for candidate in tags:
        if candidate == tag:
            continue
        rc = subprocess.call(
            ["git", "merge-base", "--is-ancestor", candidate, "HEAD"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        if rc == 0:
            return candidate
    roots = git("rev-list", "--max-parents=0", "HEAD").splitlines()
    return roots[-1] if roots else git("rev-parse", "HEAD")


def changelog(base: str) -> list[str]:
    lines = git("log", "--format=%h%x09%s", f"{base}..HEAD").splitlines()
    entries = []
    for line in lines:
        short, _, subject = line.partition("\t")
        m = PREFIX.match(subject)
        if m:
            kind = m.group(1).lower()
            title = subject[m.end():].strip()
            entries.append(f"{kind}: {title} ({short})")
    return entries


def os_for(artifact: str) -> str:
    if artifact in OS_BY_ARTIFACT:
        return OS_BY_ARTIFACT[artifact]
    # 未登记的新 artifact：按名称里能识别到的段兜底，不静默丢行
    parts = artifact.removeprefix("sm64iquedx-").split("-")
    known = {"linux", "windows", "macos", "android", "x86_64", "aarch64", "arm64"}
    return " / ".join(p for p in parts if p not in known) or "未分类"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--manifest", required=True)
    ap.add_argument("--from-tag", default="")
    ap.add_argument("--out", default="")
    args = ap.parse_args()

    base = resolve_base(args.tag, args.from_tag)
    entries = changelog(base)

    rows = []
    with open(args.manifest, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            artifact, sep, filename = line.partition("\t")
            if not sep:
                print(f"manifest 行缺少制表符: {line!r}", file=sys.stderr)
                return 1
            rows.append((artifact, filename.replace("|", "\\|"), os_for(artifact)))
    rows.sort()

    server = os.environ.get("GITHUB_SERVER_URL", "https://github.com").rstrip("/")
    repo = os.environ.get("GITHUB_REPOSITORY", "Toad114514/sm64iquedx")
    compare = f"{server}/{repo}/compare/{base}...{args.tag}"

    body = ["## Changelog", ""]
    body.extend(entries if entries else ["- 本次范围没有 feat / fix 提交"])
    body.extend(["", "## 安装", "", "| 文件名 | 系统 / 设备 |", "| --- | --- |"])
    body.extend(f"| {filename} | {os_name} |" for _, filename, os_name in rows)
    body.extend(["", f"Full Changelog: {compare}", ""])
    text = "\n".join(body)

    if args.out:
        Path(args.out).write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
