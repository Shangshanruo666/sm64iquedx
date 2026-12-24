// Locates the iQue ROM used as the module's read-only asset source.

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <sstream>
#if defined(__ANDROID__)
#include <atomic>
#endif

extern "C" {
#include "pc/platform.h"
#include "pc/cliopts.h"
#include "pc/mods/mods_utils.h" // for path_ends_with
#include "pc/mods/mod_cache.h"  // for md5 hashing
#include "pc/fs/fs.h"
#include "sm64iquedx.h"
#include "sm64iquedx_rom.h"
#include "sm64iquedx_lang.h"

extern enum NetworkType gNetworkType;
extern bool gGameInited;
extern bool gDjuiInMainMenu;
void djui_popup_create(const char *message, int lines);
}

namespace fs = std::filesystem;

// Supported iQue dump size and MD5.
#define IQUE_ROM_MD5  "29047fba820695bd14c5bd7aa1aa4400"
#define IQUE_ROM_SIZE 8060928

static bool is_ique_rom(const std::string &romPath) {
    std::error_code ec;
    auto size = fs::file_size(romPath, ec);
    // Reject on size before hashing: an 8 MB MD5 per candidate .z64 in the
    // game folder would be a visible startup cost, and this check rules out
    // the US rom and every partial dump for free.
    if (ec || size != IQUE_ROM_SIZE) { return false; }

    u8 dataHash[16] = { 0 };
    mod_cache_md5(romPath.c_str(), dataHash);

    std::stringstream ss;
    for (int i = 0; i < 16; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(dataHash[i]);
    }
    return ss.str() == IQUE_ROM_MD5;
}

// Stable user-folder copy used on later launches.
#define IQUE_ROM_COPY_NAME "baserom.cn.z64"

static bool is_direct_child_of(const std::string &path, const char *dir) {
    std::error_code ec;
    fs::path const child = fs::weakly_canonical(path, ec);
    if (ec) { return false; }
    fs::path const parent = fs::weakly_canonical(dir, ec);
    if (ec) { return false; }
    return child.parent_path() == parent;
}

// Returns false when the copy cannot be written; the source remains usable.
static bool copy_into_user_folder(const std::string &src, const char *dst, std::string *out) {
    if (dst == NULL) { return false; }

    std::error_code ec;
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) { return false; }

    // Hash the copy rather than trusting the write: a half-flushed file would
    // be picked up as "the dump" next launch and then fail every anchor check.
    if (!is_ique_rom(dst)) { return false; }

    *out = dst;
    return true;
}

static bool sm64iquedx_rom_looks_like(const std::string &path) {
    static const char *const kExts[] = { ".z64", ".n64", ".v64" };
    for (size_t i = 0; i < sizeof(kExts) / sizeof(kExts[0]); i++) {
        size_t const n = strlen(kExts[i]);
        if (path.size() >= n && sys_strcasecmp(path.c_str() + path.size() - n, kExts[i]) == 0) {
            return true;
        }
    }
    return false;
}

// `depth` is how many levels of subdirectories to descend into. The game folder
// is scanned with depth 1 because a dumped release usually arrives as its own
// folder (iQue_Mario_CHN_iQP-SUXXORS/0010cd30.z64) rather than loose at the
// root, while mod folders one level deeper are not worth walking.
static bool scan_dir_for_ique_rom(const std::string &dir, int depth, std::string *out) {
    std::error_code ec;
    fs::directory_iterator it(dir, ec), itEnd;
    if (ec) { return false; }

    for (; it != itEnd; it.increment(ec)) {
        if (ec) { break; }

        const fs::path &entryPath = it->path();
        std::error_code typeEc;
        if (it->is_directory(typeEc)) {
            if (depth > 0 && !typeEc && scan_dir_for_ique_rom(entryPath.generic_string(), depth - 1, out)) {
                return true;
            }
            continue;
        }

        std::string path = entryPath.generic_string();
        if (path_ends_with(path.c_str(), ".z64") && is_ique_rom(path)) {
            if (out != NULL) { *out = path; }
            return true;
        }
    }
    return false;
}

// Is a genuine 神游 rom available next to the game or in the user folder, and
// if so, where is it?
//
// Cached for the process lifetime.
static std::string sIqueRomPath;
static bool        sIqueRomScanned = false;
static bool        sIqueRomPresent = false;

#if defined(__ANDROID__)
// Android's file picker delivers the chosen file on the UI thread. Keep the
// path here and do the ROM load, DJUI and popup work on the game thread.
static std::atomic<bool> sAndroidPickPending(false);
static std::atomic<bool> sAndroidPickedReady(false);
static char sAndroidPickedPath[SYS_MAX_PATH];
#endif

// The executable directory and the user directory are the only search roots.
static void find_ique_rom(void) {
    if (sIqueRomScanned) { return; }
    sIqueRomScanned = true;

    // fs_get_write_path() returns a pointer into one static buffer, so the
    // folder has to be copied out before it is called a second time for the
    // destination path below.
    const char *writeRaw = fs_get_write_path("");
    std::string const writePath = (writeRaw != NULL) ? writeRaw : "";
    const char *exePath = sys_exe_path_dir();

    std::string found;

    // Prefer the persistent user-folder copy.
    if (!writePath.empty() && scan_dir_for_ique_rom(writePath, 1, &found)) {
        sIqueRomPath = found;
        sIqueRomPresent = true;
        return;
    }

    if (exePath == NULL || !scan_dir_for_ique_rom(exePath, 1, &found)) { return; }

    // The source remains usable when copying fails.
    sIqueRomPath = found;
    sIqueRomPresent = true;

    if (writePath.empty() || is_direct_child_of(found, writePath.c_str())) { return; }

    // Join the user folder and the fixed copy name.
    std::string copy;
    if (copy_into_user_folder(found, fs_get_write_path(IQUE_ROM_COPY_NAME), &copy)) {
        sIqueRomPath = copy;
    }
}

bool sm64iquedx_rom_finder_present(void) {
    find_ique_rom();
    return sIqueRomPresent;
}

const char *sm64iquedx_rom_finder_path(void) {
    find_ique_rom();
    return sIqueRomPresent ? sIqueRomPath.c_str() : NULL;
}

static void sm64iquedx_drop_popup(const char *key) {
    char message[512];

    // The ROM setup screen runs before DJUI exists; its drop path only needs
    // the import itself, while the in-game menus/settings can show a popup.
    if (!gGameInited) { return; }
    sm64iquedx_lang_copy(message, sizeof(message), key);
    djui_popup_create(message, 2);
}

static bool sm64iquedx_rom_drop_blocked(void) {
    // A network room can already exist while its lobby/menu is still open;
    // once left the main menu the player is in a level (including paused
    // play), so do not swap the module's asset source underneath them.
    return gNetworkType != NT_NONE || (gGameInited && !gDjuiInMainMenu);
}

static bool sm64iquedx_rom_import_valid(const char *path) {
    const char *writeRaw = fs_get_write_path(IQUE_ROM_COPY_NAME);
    if (writeRaw == NULL || writeRaw[0] == '\0') {
        printf("%s: cannot resolve the user folder for the dropped iQue ROM\n", SM64IQUEDX_NAME);
        sm64iquedx_drop_popup("ROM_IMPORT_FAILED");
        return true;
    }
    std::string const dstPath = writeRaw;

    std::error_code srcEc;
    fs::path const srcCanon = fs::weakly_canonical(fs::path(path), srcEc);
    std::error_code dstEc;
    fs::path const dstCanon = fs::weakly_canonical(fs::path(dstPath), dstEc);
    if (srcEc || dstEc || srcCanon != dstCanon) {
        std::string imported;
        if (!copy_into_user_folder(std::string(path), dstPath.c_str(), &imported)) {
            printf("%s: failed to import iQue ROM '%s' into '%s'\n", SM64IQUEDX_NAME, path, dstPath.c_str());
            sm64iquedx_drop_popup("ROM_IMPORT_FAILED");
            return true;
        }
    }

    // The ROM may have been selected after a start-up scan found nothing, so
    // update the finder cache before loading it and let the module hot-apply
    // the newly available resources.
    sIqueRomScanned = true;
    sIqueRomPresent = true;
    sIqueRomPath = dstPath;

    if (!sm64iquedx_on_rom_imported()) {
        sm64iquedx_drop_popup("ROM_IMPORT_FAILED");
        return true;
    }

    printf("%s: imported iQue ROM '%s' -> '%s'\n", SM64IQUEDX_NAME, path, dstPath.c_str());
    sm64iquedx_settings_refresh();
    sm64iquedx_drop_popup("ROM_IMPORTED");
    return true;
}

static bool sm64iquedx_rom_handle_file(const char *path, bool fromAndroidPicker) {
    if (path == NULL || path[0] == '\0') { return false; }

    if (!is_ique_rom(std::string(path))) {
        // A wrong pick from the Android button always reports the iQue error;
        // on desktop, a dropped ROM-like file in-game gets the same popup.
        // Leave US ROM setup drops and mod/pack files to the vanilla handlers.
        if (fromAndroidPicker || (gGameInited && sm64iquedx_rom_looks_like(std::string(path)))) {
            sm64iquedx_drop_popup("ROM_INVALID");
            return true;
        }
        return false;
    }

    if (sm64iquedx_rom_drop_blocked()) {
        printf("%s: iQue ROM drop ignored while in a room or in-game: %s\n", SM64IQUEDX_NAME, path);
        return true;
    }
    return sm64iquedx_rom_import_valid(path);
}

#if defined(__ANDROID__)
void sm64iquedx_android_rom_pick_start(void) {
    if (sm64iquedx_rom_ready() || is_file_picker_open() || sm64iquedx_rom_drop_blocked()) { return; }

    sAndroidPickedReady.store(false, std::memory_order_relaxed);
    sAndroidPickPending.store(true, std::memory_order_release);
    open_file_picker();
}

void sm64iquedx_android_rom_pick_poll(void) {
    if (!sAndroidPickPending.load(std::memory_order_acquire)) { return; }

    if (sAndroidPickedReady.exchange(false, std::memory_order_acq_rel)) {
        char path[SYS_MAX_PATH];
        snprintf(path, sizeof(path), "%s", sAndroidPickedPath);
        sAndroidPickPending.store(false, std::memory_order_release);
        (void) sm64iquedx_rom_handle_file(path, true);
        return;
    }

    // The picker was dismissed without a file; clear the pending state so the
    // next button press starts cleanly and no stale path is ever handled.
    if (!is_file_picker_open()) {
        sAndroidPickPending.store(false, std::memory_order_release);
    }
}
#endif

bool sm64iquedx_rom_on_drop_file(const char *path) {
#if defined(__ANDROID__)
    if (path != NULL && sAndroidPickPending.load(std::memory_order_acquire)) {
        snprintf(sAndroidPickedPath, sizeof(sAndroidPickedPath), "%s", path);
        sAndroidPickedReady.store(true, std::memory_order_release);
        return true;
    }
#endif
    return sm64iquedx_rom_handle_file(path, false);
}
