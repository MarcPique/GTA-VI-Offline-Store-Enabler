/* SPDX-License-Identifier: MIT */
#ifndef STORE_H
#define STORE_H
#include <stddef.h>
#define STORE_VERSION "0.1.0-alpha"
#define TARGET_TITLE "PPSA38500"
#define TARGET_VERSION "01.002.001"
#define FILE_LIMIT (256 * 1024)
#define ITEM_LIMIT 256
typedef enum { J_OBJECT, J_ARRAY, J_STRING, J_NUMBER, J_BOOL, J_NULL } JType;
typedef struct { JType type; size_t start, end; int next, children; } JToken;
typedef struct { const char *text; size_t length; JToken tokens[12000]; int count; } Json;
typedef struct { int enabled, demo, allow_lan, port; } Config;
typedef struct { int pid, process_scan_ok, metadata_ok, target_match; unsigned firmware;
    char title[32], version[32], reason[160]; } Diagnostic;
int json_parse(Json *j, const char *text, size_t length);
int json_key(const Json *j, int object, const char *key);
int json_string(const Json *j, int token, char *out, size_t capacity);
int json_equal(const Json *j, int token, const char *value);
int catalog_validate(const char *data, size_t size, char *error, size_t capacity);
int metadata_parse(const char *data, size_t size, Diagnostic *d);
int version_allowed(const char *title, const char *version);
int config_parse(const char *text, Config *config);
int config_save(const char *path, const Config *config);
char *read_file(const char *path, size_t *size);
void platform_probe(Diagnostic *d);
#endif
