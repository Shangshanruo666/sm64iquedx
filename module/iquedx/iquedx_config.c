#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "pc/debuglog.h"
#include "pc/fs/fs.h"
#include "pc/iquedx/iquedx_config.h"
#include "pc/platform.h"

#define IQUEDX_CONFIG_FILE "iquedx.cfg"
#define IQUEDX_CONFIG_TEXT_MAX 1024

static bool sPackEnabled = true;
static char sLanguage[32] = "English";

void iquedx_config_set_language(const char *language) {
    if (language == NULL || sys_strcasecmp(language, "Chinese") != 0) {
        language = "English";
    }
    snprintf(sLanguage, sizeof(sLanguage), "%s", language);
}

static char *trim(char *text) {
    char *end;

    while (*text != '\0' && isspace((unsigned char)*text)) { text++; }
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) { end--; }
    *end = '\0';
    return text;
}

static void apply_value(const char *key, const char *value) {
    if (strcmp(key, "chinese_text") == 0) {
        sPackEnabled = sys_strcasecmp(value, "true") == 0 || strcmp(value, "1") == 0;
    } else if (strcmp(key, "language") == 0) {
        iquedx_config_set_language(value);
    }
}

static bool read_config(char *text, size_t capacity) {
    const char *path = fs_get_write_path(IQUEDX_CONFIG_FILE);
    FILE *file;
    size_t length;

    if (path == NULL) { return false; }
    file = fopen(path, "r");
    if (file == NULL) { return false; }

    length = fread(text, 1, capacity - 1, file);
    text[length] = '\0';
    fclose(file);
    return true;
}

bool iquedx_config_load(void) {
    char text[IQUEDX_CONFIG_TEXT_MAX];
    char *line;
    char *save = NULL;

    if (!read_config(text, sizeof(text))) {
        iquedx_config_save();
        return false;
    }

    for (line = strtok_r(text, "\r\n", &save); line != NULL; line = strtok_r(NULL, "\r\n", &save)) {
        char *key;
        char *value;
        char *comment;

        comment = strpbrk(line, "#;");
        if (comment != NULL) { *comment = '\0'; }

        key = line;
        value = strchr(line, '=');
        if (value == NULL) { continue; }
        *value++ = '\0';

        key = trim(key);
        value = trim(value);
        if (*key != '\0' && *value != '\0') {
            apply_value(key, value);
        }
    }
    return true;
}

void iquedx_config_save(void) {
    const char *path = fs_get_write_path(IQUEDX_CONFIG_FILE);
    FILE *file;

    if (path == NULL) {
        LOG_ERROR("iquedx: cannot resolve %s", IQUEDX_CONFIG_FILE);
        return;
    }
    file = fopen(path, "w");
    if (file == NULL) {
        LOG_ERROR("iquedx: cannot write %s", IQUEDX_CONFIG_FILE);
        return;
    }

    fprintf(file, "chinese_text = %s\n", sPackEnabled ? "true" : "false");
    fprintf(file, "language = %s\n", sLanguage);
    fclose(file);
}

bool iquedx_config_pack_enabled(void) {
    return sPackEnabled;
}

void iquedx_config_set_pack_enabled(bool enabled) {
    sPackEnabled = enabled;
}

const char *iquedx_config_language(void) {
    return sLanguage;
}
