[English](LAYOUT.en.md) | **简体中文**

# 仓库布局

## 模块源码

仓库根目录是本模块的源码目录，安装到目标源码树后的位置为：

```text
src/pc/sm64iquedx/
```

模块源码可以单独编辑和生成补丁，仓库里不保存修改后的完整上游文件。

目录职责：

| 路径 | 职责 |
| --- | --- |
| `sm64iquedx.c` | 初始化、ROM 状态、关卡载入和关闭 |
| `sm64iquedx.h` | 模块对外接口 |
| `sm64iquedx_config.c` | `sm64iquedx.cfg` 读写与启动校验 |
| `sm64iquedx_config.h` | 配置接口 |
| `sm64iquedx_font.c` | 中文和彩色 HUD 字形 |
| `sm64iquedx_unifont.c` | DJUI 中文字库，运行时读上游图集 |
| `sm64iquedx_unifont.h` | DJUI 中文字库接口 |
| `sm64iquedx_rom.c` | 神游 ROM 资源解析 |
| `sm64iquedx_rom_finder.cpp` | ROM 查找、MD5 校验和用户目录复制 |
| `sm64iquedx_unicode.c` | UTF-8 与引擎文本转换 |
| `sm64iquedx_textures.c` | 贴图与能量表几何覆盖 |
| `sm64iquedx_text.c` | 课程名装饰剥离 |
| `sm64iquedx_djui.c` | "其他"面板里的设置入口按钮 |
| `sm64iquedx_settings.c` | 双栏设置界面（左列开关、右侧说明） |
| `sm64iquedx_lang.c` | 模块语言表查询 |
| `sm64iquedx_lang_data.h` | 语言表，由 `tools/make_lang_c.py` 从 `lang/*.ini` 生成 |
| `sm64iquedx_intro_data.c` | 标题画面显示列表 |
| `data/` | 编码映射、字库约束、固定标签与对话索引 |
| `lang/` | 界面文本，每个语言一个 ini |
| `tools/` | 补丁生成、语言表生成和补丁校验脚本 |

## 上游补丁

补丁使用与 `djui_modern` 相同的命名：

```text
patches/01-Makefile.patch
patches/02-pc_main.c.patch
patches/25-Android.mk.android.patch
patches/markers.txt
```

文件名中的数字是应用顺序。`markers.txt` 第 4 个字段是平台，取 `any`、
`desktop` 或 `android`：两个分支的原版文件内容一致时只出一份通用补丁并标
`any`；不一致时通用版标 `desktop`，另出 `.android.patch` 标 `android`。

第 5 个字段是模式。`djui_modern` 与本模块都要改 `Makefile` / `Android.mk` 的
`SRC_DIRS` 那一行，两个模块的普通补丁都基于改动前的原文，djui_modern 先装之后
上下文就变了。因此被 djui_modern 改过的目标另出一份 `.djui_modern.patch` 变体，
基线是"上游 + djui_modern 的改动"，内容是"基线再装上本模块"。安装器带
`--djui_modern` 时用它们替代同名普通补丁。

补丁只包含构建接线、生命周期调用、文本渲染入口和 DJUI 入口，不包含模块实现
文件；配置项由模块自己的 `sm64iquedx.cfg` 管理，不写进上游的 `sm64config.txt`。

### 生成补丁

补丁由干净的上游基线与打完补丁的结果树对比生成：

```sh
python3 tools/make_patches.py \
  --upstream /path/to/sm64coopdx-Chinese-Unmodified \
  --upstream-android /path/to/sm64coopdx-Chinese-Android-Unmodified \
  --current /path/to/installed-tree \
  --djui-modern /path/to/djui_modern \
  --out patches
```

桌面补丁来自桌面基线；Android 变体不是重新 diff，而是把桌面补丁**移植**到
Android 基线上再 diff，因此两个平台的改动内容必然一致，只有上下文不同。

每个补丁生成后都自检：把它重新落到原版上，结果必须逐字节等于结果树，否则
生成中止。`markers.txt` 里的已应用标记由生成器从补丁新增行里自动挑选，
取一条原版中不存在的行。

### 生成语言表

改完 `lang/*.ini` 后重新生成表头，结果会提交进仓库：

```sh
python3 tools/make_lang_c.py lang sm64iquedx_lang_data.h
```

段名固定为 `[SM64IQUEDX]`，没有该段的 ini 会被跳过；`English.ini` 必须存在，
它是运行期的回退语言。`lang/` 覆盖与 `djui_modern` 相同的 12 种语言：Chinese、
Czech、Dutch、English、French、German、Italian、Japanese、Polish、Portuguese、
Russian、Spanish。新增语言时补一份 ini 再重跑生成器即可。

带上 `--djui-modern` 时，生成器会额外为 djui_modern 改过的目标产出
`.djui_modern.patch` 变体。

## 安装器

`install.sh` 的参数、源码树定位、子模块挂载、补丁分级应用、回滚和 dry-run
流程与 `djui_modern` 一致：

```text
--android
--root DIR
--url URL
--no-submodule
--djui_modern
--dry-run
--revert
[分支]
```

`--djui_modern` 表示目标源码树里已经装了 djui_modern，这时改用它的专用
补丁（`Makefile` / `Android.mk` 的 `SRC_DIRS` 行两边都要改）。

模块随整个仓库挂载（或手动放置）到目标源码树，补丁由 `install.sh` 从模块目录
读取并应用。界面文本不需要安装步骤：`lang/*.ini` 由 `tools/make_lang_c.py`
编译成 `sm64iquedx_lang_data.h`，随模块一起构建；缺键的语言在运行期回退到
English。

## 上游版本

安装器不检查上游版本，只确认目标目录是 sm64coopdx 源码树（`Makefile`、
`src/pc/djui/`、`src/pc/pc_main.c`、`src/pc/djui/djui.c`）。版本漂移由补丁
应用分级（`git apply` → `patch --fuzz=0` → `patch --fuzz=2`）、`markers.txt`
幂等判定和失败后的人工合并指引兜住。

`upstream.txt` 记录生成当前补丁时所用的基线 commit，供对照参考，不作为安装
时的版本约束。

## 工作流

`.github/workflows/build-total.yml` 的每个平台都按以下顺序执行：

1. 检出 sm64coopdx-Chinese 上游。
2. 从 `djui_modern` 仓库调用其 `install.sh`。
3. 从本仓库调用 `install.sh --root . --no-submodule`。
4. 编译上游。

两个模块各自使用自己的补丁集和 markers，互不复制源码。

## 改动上游 hook

上游 hook 直接在**装好模块的源码树**里改，那棵树就是生成器的 `--current`
输入，不需要额外的目录：

```sh
git clone <上游> work && cd work
mkdir -p src/pc/sm64iquedx
cp -r <本仓库>/. src/pc/sm64iquedx/
sh src/pc/sm64iquedx/install.sh --no-submodule

# 在这里改 src/... 与 text/... 的 hook

python <本仓库>/tools/make_patches.py   --upstream <干净的上游基线>   --upstream-android <干净的 Android 上游基线>   --current .   --out <本仓库>/patches
```

`Android.mk` 只存在于 Android 分支，而补丁要同时覆盖两个平台，所以工作区里
要放一份改好的 `Android.mk`（Android 基线 + 模块源目录），生成器才能据此
产出 `25-Android.mk.android.patch`。

工作区不需要纳入版本控制，放哪都行；补丁发布后删掉即可，上游 hook 的最终
形态以 `patches/` 为准。
