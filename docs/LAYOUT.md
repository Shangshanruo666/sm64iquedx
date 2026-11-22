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
| `sm64iquedx_state.h` | 文本包启用条件的纯函数 |
| `sm64iquedx_config.c` | 配置项读写 |
| `sm64iquedx_font.c` | 中文和彩色 HUD 字形 |
| `sm64iquedx_rom.c` | 神游 ROM 资源解析 |
| `sm64iquedx_rom_finder.cpp` | ROM 查找、MD5 校验和用户目录复制 |
| `sm64iquedx_unicode.c` | UTF-8 与引擎文本转换 |
| `sm64iquedx_textures.c` | 贴图与能量表几何覆盖 |
| `sm64iquedx_text.c` | 课程名装饰剥离 |
| `sm64iquedx_djui.c` | 设置页入口 |
| `sm64iquedx_settings.c` | 二级菜单 |
| `sm64iquedx_lang.c` | 模块语言键查询 |
| `sm64iquedx_intro_data.c` | 标题画面显示列表 |
| `data/` | 编码映射、字库约束和界面数据 |
| `text/` | 固定标签与对话索引 |

## 上游补丁

补丁使用与 `djui_modern` 相同的命名：

```text
patches/01-Makefile.patch
patches/02-pc_main.c.patch
patches/27-Android.mk.android.patch
patches/markers.txt
```

文件名中的数字是应用顺序。桌面与 Android 内容不同的原版文件才生成
`.android.patch` 变体；内容相同的文件只有一份通用补丁，Android 安装时按
"有变体用变体、否则用通用版"的规则取用。

补丁只包含构建接线、生命周期调用、文本渲染入口、配置项和 DJUI 入口，
不包含模块实现文件。

### 生成补丁

补丁由两个树对比生成：一个是干净的上游基线，一个是打完补丁后的结果树。
桌面和 Android 各用各自的上游基线，避免用一个平台的基线去比另一个平台的
结果。

```sh
python3 scripts/make_patches.py \
  --desktop-upstream /path/to/sm64coopdx-Chinese-Unmodified \
  --desktop-current  /path/to/desktop-result \
  --android-upstream  /path/to/sm64coopdx-Chinese-Android-Unmodified \
  --android-current   /path/to/android-result \
  --out patches
```

生成器同时写出 `markers.txt`：每个补丁对应目标文件和一个稳定的已应用标记。
安装器据此判断补丁是否已经应用过，不依赖"反向能否应用"这种不可靠的判据。

## 安装器

`install.sh` 的参数、源码树定位、子模块挂载、补丁分级应用、回滚和 dry-run
流程与 `djui_modern` 一致：

```text
--android
--root DIR
--url URL
--no-submodule
--dry-run
--revert
[分支]
```

模块随整个仓库挂载（或手动放置）到目标源码树，补丁由 `install.sh` 从模块目录
读取并应用。安装结束后 `scripts/add_iquedx_lang.sh` 会把模块的语言键写进目标树的
`lang/Chinese.ini` 和 `lang/English.ini`；其余语言由 `djui_language_get()`
回退到 English.ini，不需要改动。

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

python <本仓库>/scripts/make_patches.py   --upstream <干净的上游基线>   --upstream-android <干净的 Android 上游基线>   --current .   --out <本仓库>/patches
```

`Android.mk` 只存在于 Android 分支，而补丁要同时覆盖两个平台，所以工作区里
要放一份改好的 `Android.mk`（Android 基线 + 模块源目录），生成器才能据此
产出 `27-Android.mk.android.patch`。

工作区不需要纳入版本控制，放哪都行；补丁发布后删掉即可，上游 hook 的最终
形态以 `patches/` 为准。
