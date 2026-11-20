[English](LAYOUT.en.md) | **简体中文**

# 仓库布局

本仓库只存放源码改动、补丁、模块源码和平台差异，不存放上游 sm64coopdx 全量源码，也不存放 ROM。

## 模块边界

`module/iquedx/` 是模块源码，安装到目标源码树的 `src/pc/iquedx/`：

| 文件 | 职责 |
| --- | --- |
| `iquedx_session.c` | 初始化、ROM 资源装载、关卡切换和公开接口 |
| `iquedx_config.c` / `.h` | 读写 `iquedx.cfg` |
| `iquedx_menu.c` | 主菜单入口和二级设置面板 |
| `iquedx_lang.c` / `.h` | 模块英文/中文界面文案 |
| `iquedx.h` | 模块公共接口 |

原版源码只保留生命周期钩子：启动、资源装载完成、关卡初始化和可选主菜单入口。其余行为在模块内实现。模块源码不生成补丁，由根 `install.sh` 和 `scripts/apply_patches.sh` 复制到目标树。

```
src/                        被改过的上游文件完整副本，路径与上游逐级一致（补丁输入树）
module/iquedx/              模块源码，安装到上游 src/pc/iquedx/
patches/0001~0007*.patch    桌面与 Android 共用、可选前端的分组补丁
patches/0008-android.patch   Android 平台增量
patches/markers.txt         模块安装器的补丁状态判据
patches/cn_extra/           上游不存在的新增文件完整副本
install.sh                  模块安装器
scripts/build.sh            克隆上游、应用补丁、编译、打包
platform/                   特定平台和发行包的构建脚本
docs/                       设计说明
upstream.txt                补丁基线（上游仓库与 commit）
```

## 安装与构建入口

| 入口 | 职责 |
| --- | --- |
| `install.sh` | 把模块源码、补丁、新增资源和语言条目安装到已有 sm64coopdx 源码树；支持 `--android`、`--root`、`--no-submodule`、`--no-frontend`、`--dry-run`、`--revert` |
| `scripts/build.sh` | 从 `upstream.txt` 拉取上游、应用补丁与模块源码、编译并调用 `platform/` 打包 |
| `scripts/apply_patches.sh` | 构建流程使用的补丁与模块应用器，重复执行安全 |

模块安装器仿照 `djui_modern`：定位源码树、放置模块、按 `markers.txt` 判断补丁状态、先尝试 `git apply` 再尝试 `patch --fuzz=0/2`，并在应用后用标记复核。完整构建与打包不再由根 `install.sh` 承担。

## 判据：改动、模块与新增

一个文件属于哪一类，按上游基线判定：

| 类型 | 位置 | 应用方式 |
| --- | --- | --- |
| 改动上游已有文件 | `src/` | `scripts/gen_all_patches.sh` 生成 `0001`~`0007` |
| 模块新增源码 | `module/iquedx/` | 安装器复制到 `src/pc/iquedx/` |
| 上游不存在的资源与渲染源码 | `patches/cn_extra/` | 逐文件补缺复制 |
| Android 平台差异 | `scripts/gen_platform_patches.py` 三方合并 | 生成 `0008-android.patch` |
| 特定发行包差异 | `platform/<name>/` | `scripts/build.sh` 按需调用 |

本地 `git status` 不能作为判据；`upstream.txt` 声明了 PC、PC 汉化版、Android 和 Android 汉化版四套基线。

## src/

镜像上游目录结构，只放**被改过的文件**：

```
sm64iquedx/src/src/game/print.c     ← 上游 src/game/print.c
sm64iquedx/src/src/pc/pc_main.c     ← 上游 src/pc/pc_main.c
sm64iquedx/src/Makefile             ← 上游根目录 Makefile
```

规则：

1. `src/` 下的相对路径直接对应上游根目录路径。
2. 保存改完之后的完整文件，不保存片段。
3. 与基线相同的文件不入库。
4. 改代码先改 `src/`，`patches/0001`~`0007` 由生成器输出，不手工修改。
5. 模块源码放 `module/iquedx/`，新增资源与渲染文件放 `patches/cn_extra/`。

## patches/

- 命名：`NNNN-分组-职责.patch`，平铺，四位编号决定应用顺序。
- 8 个补丁：`0001`~`0006` 核心改动、`0007` 可选入口、`0008-android.patch` Android 增量。
- `0001` 是桌面专用；`0008-android.patch` 只应用于 Android；其余按 `markers.txt` 的平台字段处理。
- `0001`~`0007` 由 `scripts/gen_all_patches.sh` 从 `src/` 生成；`0008-android.patch` 由 `scripts/gen_platform_patches.py` 生成。
- `markers.txt` 记录补丁名、目标文件、已应用标记和适用平台，由生成器固定输出。
- `cn_extra/` 收录大体积字形表、生成产物和新增渲染源码，按文件补缺，不覆盖目标已有文件。

应用前先检查补丁；目标基线与 `upstream.txt` 漂移时，生成器会报错或校验树会失败。Android 的 `Makefile` 与 `src/pc/pc_main.c` 由平台补丁给出终态，共用补丁应用时跳过这两个文件。

## 语言字符串

`lang/*.ini` 只需加入 `Chinese`，但各上游的行号与自带条目不同。生成器排除整个 `lang/` 前缀，字符串由 `scripts/add_lang_strings.sh` 按键插入，重复执行无改动：

```bash
scripts/add_lang_strings.sh <上游根目录> [--check]
```

脚本只处理 `lang/English.ini` 与 `lang/Chinese.ini`；键已存在时跳过，锚点 `Spanish` 存在时插在其后，锚点缺失时报错退出。

## 平台增量补丁

`0008-android.patch` 覆盖 `Android.mk`、`Makefile`、`src/pc/pc_main.c`：

1. 两个 Android 基线上下文漂移文件由三方合并提供终态。
2. `Android.mk` 的 `SRC_DIRS` 加入 `src/pc/iquedx`，使 ndk-build 编译模块。

`gen_platform_patches.py` 逐文件比对两个 Android 上游算出的增量，不同则报错。排除列表同时存在于 `EXCLUDED` 和 `scripts/apply_patches.sh`，生成脚本断言两者一致。

## 可选补丁：0007-djui-frontend.patch

只修改 `src/pc/djui/djui_panel_menu_options.c`，加入「神游豪华版」入口。二级面板包含「中文字库（神游）」开关和模块语言选择。不应用该补丁时，功能仍可通过 `iquedx.cfg` 配置。

`--no-frontend` 跳过此补丁。构建器用 `--frontend` 启用它；不启用时保持 `djui_panel_menu_options.c` 为上游原版。

## scripts/

| 脚本 | 作用 |
| --- | --- |
| `apply_patches.sh <目标> <上游根目录> [--frontend]` | 按顺序应用补丁、复制模块源码、补缺 `cn_extra/`、插入语言字符串 |
| `add_lang_strings.sh <上游根目录> [--check]` | 往 `lang/*.ini` 按键插入中文条目 |
| `gen_all_patches.sh <上游基线>` | 生成 `0001`~`0007` 与 `markers.txt`，断言现有文件分组无遗漏无重复 |
| `gen_platform_patches.py` | 重新生成 `0008-android.patch` 并校验两个 Android 上游 |
| `gen_patches.sh` | 单个补丁生成器，按相对路径前缀筛选 |
| `test_build_args.sh` | `scripts/build.sh` 参数自测，桩掉 git / make / gradle，离线运行 |
| `check_patch_integrity.py` | 离线校验 hunk 计数、补丁引用的 `cn_*.h` 和 `cn_extra/` 重叠 |
| `preflight_android.sh` | 按真实 Android 基线检查补丁应用 |

## platform/

按平台 / 发行包分目录，放与具体构建环境相关的脚本。`scripts/build.sh` 按 `--package` 调用 `DEBIAN/mkdeb.sh`、`rpm/mkrpm.sh`、`pacman/` 的 `makepkg`、`darwin/mkmac.sh`、`windows/mkexe.sh`、`portable/mkzip.sh`，或提示 `freedesktop/install.sh`。

打包脚本读取已收集到 `dist/` 的主程序、资源、语言文件与动态库，不负责克隆上游或应用补丁。Arch 的 `PKGBUILD` 不自带源码，RPM 的 spec 也没有 `%prep` / `%build`；Windows 安装向导由 Inno Setup 生成。

## GitHub Actions

一条 `build.yml` 覆盖 Linux x86_64/aarch64、Windows、macOS 双架构和 Android。编译和打包命令统一调用 `scripts/build.sh`；离线脚本检查在本机执行，不插入流水线。

`workflow_dispatch` 可选择上游、前端入口和 `djui_modern`。`djui_modern` 依赖汉化上游提供的 `src/pc/djui/cn_glyphs.h`，因此「原版上游 + `-d`」在参数检查阶段被拒绝。

## 维护约束

- 能在模块内实现的行为，不增加上游源码改动。
- 模块源码、新增资源和上游补丁分别维护，不互相生成重复副本。
- 修改 `src/` 后重新生成 `0001`~`0007` 与 `markers.txt`。
- 修改 Android 平台文件后重新生成 `0008-android.patch` 并运行平台校验。
- 修改安装器或构建入口后运行 `sh -n`、参数自测和干净源码树安装/撤销测试。
- 发布 tag 的说明写明对应上游 commit 与启用的可选项。
