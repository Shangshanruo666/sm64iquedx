#pragma once

#include <stdbool.h>

struct DjuiBase;

enum IquedxLanguage {
    IQUEDX_LANGUAGE_ENGLISH,
    IQUEDX_LANGUAGE_CHINESE,
};

void iquedx_session_init(void);
void iquedx_on_rom_assets_loaded(void);
void iquedx_on_level_init(void);

bool iquedx_pack_available(void);
bool iquedx_pack_enabled(void);
void iquedx_pack_set_enabled(bool enabled);

enum IquedxLanguage iquedx_language_get(void);
void iquedx_language_set(enum IquedxLanguage language);
const char *iquedx_language_name(enum IquedxLanguage language);
const char *iquedx_language_tag(enum IquedxLanguage language);
const char *iquedx_text(const char *key);

void iquedx_menu_button_create(struct DjuiBase *parent);
void iquedx_menu_create(struct DjuiBase *caller);
