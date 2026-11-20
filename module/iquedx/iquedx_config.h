#pragma once

#include <stdbool.h>

bool iquedx_config_load(void);
void iquedx_config_save(void);

bool iquedx_config_pack_enabled(void);
void iquedx_config_set_pack_enabled(bool enabled);

const char *iquedx_config_language(void);
void iquedx_config_set_language(const char *language);
