#pragma once

#include <stdint.h>
#include <stdbool.h>

/*
 * Tiny INI reader.
 *
 *   [general]
 *   port = 8080
 *
 * becomes key "general.port".
 */

void cfg_load(const char *path);
const char *cfg_get(const char *key, const char *fallback);
int cfg_int(const char *key, int fallback);
uint32_t cfg_u32(const char *key, uint32_t fallback);
float cfg_float(const char *key, float fallback);
void cfg_dump(void);

/* Helper: cfg_u32 but accepts "0x..." */
uint32_t cfg_hex(const char *key, uint32_t fallback);
