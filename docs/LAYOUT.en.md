[English](LAYOUT.en.md) | **简体中文**

# Repository layout

## Module source

The repository root is the module source directory. Installation places it at:

```text
src/pc/sm64iquedx/
```

Module files can be edited and patched independently. The repository does not
store complete modified upstream files.

| Path | Responsibility |
| --- | --- |
| `sm64iquedx.c` | lifecycle, ROM state, and level hooks |
| `sm64iquedx.h` | module interface |
| `sm64iquedx_config.c` | `sm64iquedx.cfg` read/write and startup checks |
| `sm64iquedx_config.h` | config interface |
| `sm64iquedx_font.c` | Chinese and coloured HUD glyph rendering |
| `sm64iquedx_rom.c` | iQue ROM resource parsing |
| `sm64iquedx_rom_finder.cpp` | ROM lookup and MD5 validation |
| `sm64iquedx_unicode.c` | UTF-8 and engine text conversion |
| `sm64iquedx_textures.c` | localised textures and gauge geometry |
| `sm64iquedx_text.c` | course-name decoration stripping |
| `sm64iquedx_djui.c` | settings button in the Misc panel |
| `sm64iquedx_settings.c` | two-column settings panel |
| `sm64iquedx_lang.c` | module language lookup |
| `sm64iquedx_intro_data.c` | title-screen display lists |
| `data/` | encoding tables and generated data |
| `text/` | fixed labels and dialog index |

## Patches

Patch names follow `djui_modern`:

```text
patches/01-Makefile.patch
patches/02-pc_main.c.patch
patches/25-Android.mk.android.patch
patches/markers.txt
```

The number defines application order. The fourth field of `markers.txt` is the
platform and takes `any`, `desktop` or `android`: when the original file is
identical on both branches, one generic patch is produced and marked `any`;
when it differs, the generic patch is marked `desktop` and an
`.android.patch` variant is added with `android`.

The fifth field is the mode. `djui_modern` and this module both change the
`SRC_DIRS` line of `Makefile` / `Android.mk`, and both generic patches are
based on the line before either change, so once djui_modern is installed the
context no longer matches. Every target djui_modern also touches therefore
gets a `.djui_modern.patch` variant, whose baseline is "upstream plus djui_modern's
change" and whose content is "that baseline plus this module". The installer
uses them in place of the generic patches when `--djui_modern` is given.

Patches contain build wiring, lifecycle hooks, text rendering entry points,
config entries, and the DJUI entry. Module implementation files ship with the
repository and are not embedded in patches.

### Generating patches

Patches are produced by diffing a clean upstream baseline against a patched
result tree:

```sh
python3 scripts/make_patches.py \
  --upstream /path/to/sm64coopdx-Chinese-Unmodified \
  --upstream-android /path/to/sm64coopdx-Chinese-Android-Unmodified \
  --current /path/to/installed-tree \
  --djui-modern /path/to/djui_modern \
  --out patches
```

The desktop patch comes from the desktop baseline. The Android variant is not
diffed from scratch: the desktop patch is *ported* onto the Android baseline
and diffed there, so both platforms carry the same change and differ only in
context.

Every patch is self-checked after generation: it is applied back onto the
original file and the result must match the result tree byte for byte, or the
generation aborts. `markers.txt` is written at the same time; its marker is
picked automatically from the lines the patch adds, choosing one that does not
occur in the original file.

With `--djui-modern`, the generator additionally produces the `.djui_modern.patch`
variants for every target djui_modern also changes.
a stable marker. The installer uses that to decide whether a patch is already
applied, which is more reliable than asking whether the patch can be reversed.

## Installer

`install.sh` uses the same options and patch flow as `djui_modern`:

```text
--android
--root DIR
--url URL
--no-submodule
--djui_modern
--dry-run
--revert
[branch]
```

`--djui_modern` states that the target tree already has djui_modern installed;
the dedicated patches are used then, because both modules change the same
`SRC_DIRS` line of `Makefile` / `Android.mk`.

The module is mounted (or placed) into the target tree as a whole; `install.sh`
reads the patches from the module directory and applies them. Afterwards
`scripts/add_iquedx_lang.sh` writes the module's language keys into the target
tree's `lang/Chinese.ini` and `lang/English.ini`. Other languages are covered
by the `djui_language_get()` fallback to English.ini and need no changes.

## Workflow

`.github/workflows/build-total.yml` performs the same sequence for each target:

1. Check out the Chinese upstream.
2. Run the `djui_modern` installer.
3. Run this module's installer.
4. Build the game.

Each module keeps its own patches and markers.

## Editing upstream hooks

Upstream hooks are edited directly in the **source tree that already has the
module installed**. That tree is the generator's `--current` input, so no
extra directory is needed:

```sh
git clone <upstream> work && cd work
mkdir -p src/pc/sm64iquedx
cp -r <this repository>/. src/pc/sm64iquedx/
sh src/pc/sm64iquedx/install.sh --no-submodule

# edit the hooks in src/... and text/... here

python <this repository>/scripts/make_patches.py   --upstream <clean upstream baseline>   --upstream-android <clean Android upstream baseline>   --current .   --out <this repository>/patches
```

`Android.mk` only exists on the Android branch, while the patch set has to
cover both platforms, so the workspace also holds an edited `Android.mk` (the
Android baseline plus the module source directory). That is what lets the
generator produce `25-Android.mk.android.patch`.

The workspace does not need to be version controlled and can live anywhere.
Delete it once the patches are published; the shipped form of the upstream
hooks is `patches/`.
