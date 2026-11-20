#include "types.h"

extern bool gRomIsValid;
extern char gRomFilename[];

void legacy_folder_handler(void);

bool main_rom_handler(void);
void rom_on_drop_file(const char *path);

// 游戏目录或用户目录存在匹配 MD5 的神游 ROM 时返回 true。
bool rom_checker_ique_rom_present(void);

// 返回运行时读取字形数据的 ROM 路径；未找到时返回 NULL。
// 返回的指针在会话期间保持有效。
const char *rom_checker_ique_rom_path(void);
