[简体中文](README.md) | **English**

# sm64-iquedx

An iQue Chinese localization module for Super Mario 64 Co-op Deluxe.

The project follows the module layout used by `djui_modern`: all new code lives
at the repository root, is mounted at `src/pc/sm64iquedx/` in the target source
tree, and touches upstream files only through small hook patches.

## Features

- Enables the iQue glyph set from Settings -> Misc -> iQue Deluxe -> Chinese
  Glyph Set (iQue).
- Reads glyphs, dialogs, course names, act names, and textures from the player's
  own iQue ROM.
- Supports desktop and Android builds and can be installed alongside
  `djui_modern`.
- The upstream tree still builds on its own without the module: every call
  site in the original files carries a `weak` empty definition.
- Uses the existing language system: the installer writes the module's keys
  into `lang/Chinese.ini` and `lang/English.ini`, and every other language
  falls back to English.

## ROM

The supported ROM is:

```text
Super Mario 64 (Ch) (iQue) [!]
MD5  29047fba820695bd14c5bd7aa1aa4400
```

Place it in the game directory, one of its immediate subdirectories, or the user
directory. The repository contains no ROM or iQue assets.

## Install

```sh
sh install.sh --root /path/to/sm64coopdx
sh install.sh --android --root /path/to/sm64coopdx
sh install.sh --root /path/to/sm64coopdx --no-submodule --dry-run
sh install.sh --root /path/to/sm64coopdx --revert
```

When the target tree already has djui_modern installed, add `--djui_modern`.
Both modules change the `SRC_DIRS` line of `Makefile` / `Android.mk`, so the
generic patches no longer match once djui_modern has been applied; the
dedicated djui_modern patches are used instead.

```sh
sh install.sh --root /path/to/sm64coopdx --djui_modern
```

The target must be an sm64coopdx source tree containing at least `Makefile`,
`src/pc/djui/`, `src/pc/djui/djui.c` and `src/pc/pc_main.c`.

By default the module is mounted as a git submodule at `src/pc/sm64iquedx/`, and
the patches are read from the module directory. Existing module directories are
reused.

`--no-submodule` does not touch git, so the module directory has to exist
already: copy this whole repository to `src/pc/sm64iquedx/` in the target tree
and run the installer from there:

```sh
sh src/pc/sm64iquedx/install.sh --no-submodule
```

The script can also be piped to bash, with the module branch as positional
argument:

```sh
curl -LSs https://raw.githubusercontent.com/Toad114514/sm64iquedx/main/install.sh   | bash -s main --root /path/to/sm64coopdx
```

## Layout

Module source files are at the repository root. `data/` and `text/` contain
generated data and fixed labels. Upstream hooks are stored as
`patches/NN-file.patch`; idempotence is tracked in `patches/markers.txt`.

See [patches/README.md](patches/README.md) and
[docs/LAYOUT.en.md](docs/LAYOUT.en.md) for details.

## License

The repository is licensed under MIT. Game and iQue assets remain the property
of their respective rights holders.
