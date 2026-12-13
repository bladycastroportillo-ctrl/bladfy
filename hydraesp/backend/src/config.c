#include "pch.h"

#define CFG_MAX_ENTRIES 160

typedef struct {
    char key[96];
    char value[192];
} cfg_entry;

static cfg_entry g_cfg[CFG_MAX_ENTRIES];
static int g_cfg_count = 0;

static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
        s++;
    char *end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n'))
        *--end = '\0';
    return s;
}

void cfg_load(const char *path)
{
    g_cfg_count = 0;

    if (!path)
        return;

    FILE *f = fopen(path, "r");
    if (!f)
        return;

    char section[48] = "";
    char line[320];

    while (fgets(line, sizeof(line), f) && g_cfg_count < CFG_MAX_ENTRIES) {
        char *s = trim(line);
        if (!*s || *s == '#' || *s == ';')
            continue;

        if (*s == '[') {
            char *end = strchr(s, ']');
            if (end) {
                *end = '\0';
                snprintf(section, sizeof(section), "%s", trim(s + 1));
            }
            continue;
        }

        char *eq = strchr(s, '=');
        if (!eq)
            continue;

        *eq = '\0';
        char *key = trim(s);
        char *val = trim(eq + 1);

        if (!*key)
            continue;

        cfg_entry *e = &g_cfg[g_cfg_count++];
        if (*section)
            snprintf(e->key, sizeof(e->key), "%s.%s", section, key);
        else
            snprintf(e->key, sizeof(e->key), "%s", key);
        snprintf(e->value, sizeof(e->value), "%s", val);
    }

    fclose(f);
}

const char *cfg_get(const char *key, const char *fallback)
{
    for (int i = 0; i < g_cfg_count; i++) {
        if (strcmp(g_cfg[i].key, key) == 0)
            return g_cfg[i].value;
    }
    return fallback;
}

int cfg_int(const char *key, int fallback)
{
    const char *v = cfg_get(key, NULL);
    if (!v)
        return fallback;
    return (int)strtol(v, NULL, 0);
}

uint32_t cfg_u32(const char *key, uint32_t fallback)
{
    const char *v = cfg_get(key, NULL);
    if (!v)
        return fallback;
    return (uint32_t)strtoul(v, NULL, 0);
}

uint32_t cfg_hex(const char *key, uint32_t fallback)
{
    const char *v = cfg_get(key, NULL);
    if (!v)
        return fallback;
    return (uint32_t)strtoul(v, NULL, 16);
}

float cfg_float(const char *key, float fallback)
{
    const char *v = cfg_get(key, NULL);
    if (!v)
        return fallback;
    return strtof(v, NULL);
}

void cfg_dump(void)
{
    for (int i = 0; i < g_cfg_count; i++)
        printf("[cfg] %s = %s\n", g_cfg[i].key, g_cfg[i].value);
}
