**English** | [简体中文](README.md)

# Patch index

Patches sit flat in `patches/`; the four-digit number in each filename determines application order.
`markers.txt` gives the module installer its applied-state markers and platform scope. Module sources live in the
repository's `module/iquedx/` directory and are not turned into a patch.

| Patch file | Files | Targets | Purpose |
| --- | --- | --- | --- |
| `0001-build-and-config.patch` | 1 | desktop | Adds `src/pc/iquedx` to the Makefile source directories |
| `0002-rom-assets.patch` | 3 | desktop, Android | iQue ROM detection, startup wiring, and segmented asset reading |
| `0003-text-core.patch` | 8 | desktop, Android | Two-byte encoding, glyph core, HUD/title text, course and act name tables |
| `0004-dialog.patch` | 5 | desktop, Android | Dialog tables, rendering, paging, and Lua replacement |
| `0005-menus.patch` | 5 | desktop, Android | File select, star select, and title cutscene |
| `0006-asset-overlay.patch` | 2 | desktop, Android | iQue textures and power-meter wheel offset |
| `0007-djui-frontend.patch` | 1 | optional | "IQue Deluxe" second-level entry in the main menu |
| `0008-android.patch` | 3 | `android` / `android-cn` shared | Android platform delta (`Android.mk` / `Makefile` / `pc_main.c`) |
| `cn_extra/` | 18 | all targets | New rendering and resource files; fill gaps only |
| `module/iquedx/` | 7 | all targets | Module sources copied to `src/pc/iquedx/` by the installer |

`0001`~`0006` are shared; `0007` is applied only when the frontend entry is enabled; both Android targets share
`0008-android.patch`. The `Chinese` language-list entry is inserted by `scripts/add_lang_strings.sh` and is not a
patch. Module settings live in `iquedx.cfg`.

Each `scripts/gen_all_patches.sh` run asserts that `0001`~`0007` cover all 25 changed existing files under `src/`
without overlap.

## Module installation

The root `install.sh` follows the `djui_modern` installation model:

```bash
sh install.sh --root <sm64coopdx source tree> --no-submodule
sh install.sh --root <sm64coopdx source tree> --no-submodule --dry-run
sh install.sh --root <sm64coopdx source tree> --no-submodule --revert
```

It copies `module/iquedx/` into `src/pc/iquedx/`, uses `markers.txt` to detect applied patches, tries `git apply`
before `patch --fuzz=0/2`, and verifies markers after applying or reverting. Android targets skip `Makefile` and
`src/pc/pc_main.c` in the shared groups; `0008-android.patch` supplies their final state.

## Language strings

Upstream `lang/*.ini` files differ in line numbers and shipped entries. One script serves all four upstreams:

```bash
scripts/add_lang_strings.sh <upstream root> [--check]
```

It handles `lang/English.ini` and `lang/Chinese.ini` only. Existing keys are skipped, the `Spanish` anchor determines
the insertion point, and a missing anchor is an error. `--check` reports pending insertions without writing files.

## Platform delta patch

`0008-android.patch` is one shared file covering three files:

| File | Why |
| --- | --- |
| `Android.mk` | Adds `src/pc/iquedx` to `SRC_DIRS`; ndk-build does not compile the module otherwise |
| `Makefile` | Three-way-merged PC change kept for parity |
| `src/pc/pc_main.c` | Android switches the `SDL_main` / `TARGET_ANDROID` signature branch at the same location |

`Makefile` and `src/pc/pc_main.c` are excluded while applying `0001`~`0006`; the platform patch supplies their
three-way-merged final state. The known `pc_main.c` insertion conflict is resolved by a fixed rule; any other conflict
aborts generation.

`Android.mk` collects sources with a wildcard over `SRC_DIRS`, so `.c` / `.cpp` files from `cn_extra/` are picked
up automatically. Palettes, glyph headers, and font textures shipped by the localised Android upstream are left
untouched.

## cn_extra/

`cn_extra/` holds files absent upstream. The PC upstream lacks `lang/Chinese.ini`, while the localised Android
upstream ships its own. Application fills gaps file by file, so the Android version's touch-control entries are
not overwritten.

## djui_modern compatibility

[djui_modern](https://github.com/Shangshanruo666/djui_modern) has no file-level overlap with this project's
patches. Both modules edit the `SRC_DIRS` line in `Makefile` / `Android.mk`, so install this project first, then
`djui_modern`.

`djui_modern`'s font atlas uses `src/pc/djui/cn_glyphs.h` from the localised upstream, so `scripts/build.sh`
rejects "stock upstream + `-d`". This repository does not vendor that glyph table.

## Applying and regenerating

Full builds use `scripts/apply_patches.sh`; repeated runs are safe:

| Target | Order |
| --- | --- |
| `pc` | `0001`~`0006` → [`0007`] → `module/iquedx/` → `cn_extra/` → `add_lang_strings.sh` |
| `android` | `0001`~`0006` (2 drift files skipped) → `0008-android.patch` → [`0007`] → `module/iquedx/` → `cn_extra/` → `add_lang_strings.sh` |
| `android-cn` | same as `android` |

`[]` means applied only with `--frontend`. To regenerate:

```bash
sh scripts/gen_all_patches.sh <PC baseline directory>
python3 scripts/gen_platform_patches.py \
    --pc-base    <PC baseline directory> \
    --android    <Android upstream directory> \
    --android-cn <localised Android upstream directory>
```

Step 1 generates `0001`~`0007` and `markers.txt`. Step 2 generates `0008-android.patch` and verifies both Android
upstreams reach the final state byte for byte. After editing platform patches, run
`python3 scripts/check_patch_integrity.py`; with network access, `scripts/preflight_android.sh` can check patch
application against the real upstream baseline.
