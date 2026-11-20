[English](README.en.md) | **简体中文**

# 补丁索引

补丁平铺在 `patches/` 下，文件名中的四位编号决定应用顺序。`markers.txt` 给模块安装器提供补丁状态判据和平台归属。模块源码位于仓库根的 `module/iquedx/`，不生成补丁。

| 补丁文件 | 文件数 | 适用目标 | 作用 |
| --- | --- | --- | --- |
| `0001-build-and-config.patch` | 1 | 桌面 | `Makefile` 的 `src/pc/iquedx` 源码目录 |
| `0002-rom-assets.patch` | 3 | 桌面、Android | 神游 ROM 探测、启动装配、分段资源读取 |
| `0003-text-core.patch` | 8 | 桌面、Android | 两字节编码、字形核心、HUD 与标题文本、课程与动作名查表 |
| `0004-dialog.patch` | 5 | 桌面、Android | 对话框表、渲染、分页与 Lua 替换 |
| `0005-menus.patch` | 5 | 桌面、Android | 文件选择、选星盘、标题过场 |
| `0006-asset-overlay.patch` | 2 | 桌面、Android | iQue 贴图与能量表轮盘偏移 |
| `0007-djui-frontend.patch` | 1 | 可选 | 主菜单里的「神游豪华版」二级入口 |
| `0008-android.patch` | 3 | `android` / `android-cn` 共用 | Android 平台增量（`Android.mk` / `Makefile` / `pc_main.c`） |
| `cn_extra/` | 18 | 全部目标 | 上游不存在的新增资源与渲染文件，逐文件补缺 |
| `module/iquedx/` | 7 | 全部目标 | 安装器复制到 `src/pc/iquedx/` 的模块源码 |

`0001`~`0006` 是共用补丁；`0007` 只在启用前端入口时应用；两个 Android 目标共用同一份 `0008-android.patch`。语言列表中的 `Chinese` 条目由 `scripts/add_lang_strings.sh` 按键插入，不生成补丁；模块配置保存在 `iquedx.cfg`。

`scripts/gen_all_patches.sh` 每次生成都断言 `0001`~`0007` 恰好覆盖 `src/` 中 25 个现有文件的全部差异，且无重复。

## 模块安装

根 `install.sh` 按 `djui_modern` 的方式安装模块：

```bash
sh install.sh --root <sm64coopdx 源码树> --no-submodule
sh install.sh --root <sm64coopdx 源码树> --no-submodule --dry-run
sh install.sh --root <sm64coopdx 源码树> --no-submodule --revert
```

安装器把 `module/iquedx/` 中的源码复制到目标树 `src/pc/iquedx/`，按 `markers.txt` 判断补丁是否已应用，先尝试 `git apply`，再尝试 `patch --fuzz=0/2`，并在应用或撤销后用标记复核。Android 目标跳过 `Makefile` 和 `src/pc/pc_main.c` 的共用补丁，由 `0008-android.patch` 给出终态。

## 语言字符串

各上游的 `lang/*.ini` 行号与自带条目不同，一份脚本服务四套上游：

```bash
scripts/add_lang_strings.sh <上游根目录> [--check]
```

脚本只处理 `lang/English.ini` 与 `lang/Chinese.ini`；键已存在时跳过，锚点 `Spanish` 存在时插在锚点行之后，锚点缺失时报错退出。`--check` 只报告待插入条目，不写盘。

## 平台增量补丁

`0008-android.patch` 只有一份，两个 Android 目标共用，含 3 个文件：

| 文件 | 原因 |
| --- | --- |
| `Android.mk` | 将 `src/pc/iquedx` 加入 `SRC_DIRS`，否则 ndk-build 不编译模块 |
| `Makefile` | 三方合并后的 PC 改动，保持与 PC 一致 |
| `src/pc/pc_main.c` | Android 在相同位置切 `SDL_main` / `TARGET_ANDROID` 签名分支 |

`Makefile` 与 `src/pc/pc_main.c` 在应用 `0001`~`0006` 时按 `--exclude` 跳过，由平台补丁给出三方合并终态。`pc_main.c` 的插入冲突按固定规则消解，其它冲突使生成脚本报错退出。

`Android.mk` 的 `SRC_DIRS` 使用 wildcard 收集源码，`cn_extra/` 中的 `.c` / `.cpp` 会进入构建。汉化版 Android 自带的调色板、字形头文件和字体贴图由上游提供，补丁不改动、也不收录。

## cn_extra/

`cn_extra/` 收录上游不存在的文件，其中 `lang/Chinese.ini` 在 PC 上游没有，汉化版 Android 则已有自己的一份。应用时逐文件判断，目标已存在就跳过，只补缺。这样汉化版 Android 的触屏相关条目不会被 PC 文件覆盖。

## djui_modern 兼容

[djui_modern](https://github.com/Shangshanruo666/djui_modern) 与本项目的补丁没有文件级重叠；两个模块都修改 `Makefile` / `Android.mk` 的 `SRC_DIRS` 行，安装顺序会影响上下文匹配，先安装本项目再安装 `djui_modern`。

`djui_modern` 的字体图集使用汉化上游提供的 `src/pc/djui/cn_glyphs.h`，因此 `scripts/build.sh` 拒绝「原版上游 + `-d`」组合。本项目不收录该字表。

## 应用与重新生成

完整构建使用 `scripts/apply_patches.sh`，重复执行安全：

| 目标 | 顺序 |
| --- | --- |
| `pc` | `0001`~`0006` → [`0007`] → `module/iquedx/` → `cn_extra/` → `add_lang_strings.sh` |
| `android` | `0001`~`0006`（跳过 2 个漂移文件）→ `0008-android.patch` → [`0007`] → `module/iquedx/` → `cn_extra/` → `add_lang_strings.sh` |
| `android-cn` | 同 `android` |

`[]` 表示仅 `--frontend` 时应用。重新生成：

```bash
sh scripts/gen_all_patches.sh <PC 基线目录>
python3 scripts/gen_platform_patches.py \
    --pc-base    <PC 基线目录> \
    --android    <Android 上游目录> \
    --android-cn <汉化版 Android 上游目录>
```

第 1 步生成 `0001`~`0007` 和 `markers.txt`；第 2 步生成 `0008-android.patch`，并校验两个 Android 上游叠加后的终态逐字节一致。修改平台补丁后运行 `python3 scripts/check_patch_integrity.py`；有网络时可用 `scripts/preflight_android.sh` 按真实基线检查补丁应用。
