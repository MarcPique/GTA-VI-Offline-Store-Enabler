/* SPDX-License-Identifier: MIT */
#include "store.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
char *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    if (fseek(f, 0, SEEK_END)) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0 || n > FILE_LIMIT || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    char *data = malloc((size_t)n + 1); if (!data) { fclose(f); return NULL; }
    size_t got = fread(data, 1, (size_t)n, f); int bad = ferror(f); fclose(f);
    if (got != (size_t)n || bad) { free(data); return NULL; }
    data[got] = 0; *size = got; return data;
}
int version_allowed(const char *title, const char *version) {
    return title && version && !strcmp(title, TARGET_TITLE) && !strcmp(version, TARGET_VERSION);
}
int metadata_parse(const char *data, size_t size, Diagnostic *d) {
    Json *j = malloc(sizeof *j); if (!j) return -1;
    int rc = json_parse(j, data, size);
    if (!rc) rc = json_string(j, json_key(j, 0, "titleId"), d->title, sizeof d->title);
    if (!rc) rc = json_string(j, json_key(j, 0, "contentVersion"), d->version, sizeof d->version);
    free(j); d->metadata_ok = !rc;
    d->target_match = !rc && version_allowed(d->title, d->version); return rc;
}
static int fail(char *out, size_t cap, const char *text) { snprintf(out, cap, "%s", text); return -1; }
static int string_field(Json *j, int item, const char *key, char *out, size_t cap) {
    return json_string(j, json_key(j, item, key), out, cap) || !out[0];
}
int catalog_validate(const char *data, size_t size, char *error, size_t capacity) {
    Json *j = malloc(sizeof *j); if (!j) return fail(error, capacity, "out of memory");
    int rc = -1, items;
    char id[81], name[200], origin[32], category[40], source[300], previous[81];
    if (json_parse(j, data, size)) { fail(error, capacity, "invalid JSON"); goto done; }
    int schema = json_key(j, 0, "schema_version");
    if (schema < 0 || j->tokens[schema].type != J_NUMBER || j->tokens[schema].end - j->tokens[schema].start != 1 || data[j->tokens[schema].start] != '1') { fail(error, capacity, "schema_version must be 1"); goto done; }
    if (!json_equal(j, json_key(j, 0, "title_id"), TARGET_TITLE) || !json_equal(j, json_key(j, 0, "game_version"), TARGET_VERSION)) { fail(error, capacity, "catalog target mismatch"); goto done; }
    items = json_key(j, 0, "items");
    if (items < 0 || j->tokens[items].type != J_ARRAY || j->tokens[items].children > ITEM_LIMIT) { fail(error, capacity, "items must be an array of at most 256 entries"); goto done; }
    for (int i = items + 1; i < j->tokens[items].next; i = j->tokens[i].next) {
        if (string_field(j,i,"id",id,sizeof id) || string_field(j,i,"name",name,sizeof name) ||
            string_field(j,i,"origin",origin,sizeof origin) || string_field(j,i,"category",category,sizeof category) ||
            string_field(j,i,"source",source,sizeof source)) { fail(error, capacity, "missing or oversized item field"); goto done; }
        for (size_t k = 0; id[k]; k++) if (!(isalnum((unsigned char)id[k]) || id[k] == '-' || id[k] == '_')) { fail(error, capacity, "invalid item id"); goto done; }
        if (strcmp(origin,"official") && strcmp(origin,"community")) { fail(error, capacity, "invalid origin"); goto done; }
        if (strcmp(category,"pack") && strcmp(category,"vehicle") && strcmp(category,"weapon") && strcmp(category,"clothing") && strcmp(category,"garage") && strcmp(category,"benefit") && strcmp(category,"other")) { fail(error, capacity, "invalid category"); goto done; }
        if (!json_equal(j,json_key(j,i,"access"),"reference_only")) { fail(error, capacity, "only reference_only access is supported"); goto done; }
        if (!strcmp(origin,"community") && !json_equal(j,json_key(j,i,"license"),"MIT") && !json_equal(j,json_key(j,i,"license"),"CC0-1.0")) { fail(error, capacity, "community entry must declare MIT or CC0-1.0"); goto done; }
        for (int k = items + 1; k < i; k = j->tokens[k].next) {
            if (!json_string(j,json_key(j,k,"id"),previous,sizeof previous) && !strcmp(id,previous)) { fail(error, capacity, "duplicate item id"); goto done; }
        }
    }
    error[0] = 0; rc = 0;
done: free(j); return rc;
}
int config_parse(const char *text, Config *config) {
    Config c = {1,1,1,47996}; unsigned seen = 0;
    if (strlen(text) > 4096) return -1;
    char copy[4097]; strcpy(copy, text);
    for (char *line = copy; line && *line;) {
        char *next = strchr(line,'\n'); if (next) *next++ = 0;
        while (isspace((unsigned char)*line)) line++;
        char *end = line + strlen(line); while (end > line && isspace((unsigned char)end[-1])) *--end = 0;
        if (*line && *line != '#' && *line != ';') {
            char *eq = strchr(line,'='); if (!eq) return -1; *eq++ = 0;
            char *keyend = line + strlen(line); while (keyend > line && isspace((unsigned char)keyend[-1])) *--keyend = 0;
            while (isspace((unsigned char)*eq)) eq++;
            int *field = NULL; unsigned bit;
            if (!strcmp(line,"enabled")) { field=&c.enabled; bit=1; }
            else if (!strcmp(line,"demo")) { field=&c.demo; bit=2; }
            else if (!strcmp(line,"allow_lan")) { field=&c.allow_lan; bit=4; }
            else if (!strcmp(line,"port")) { field=&c.port; bit=8; }
            else return -1;
            if (seen & bit || !*eq) return -1;
            for (char *p=eq; *p; p++) if (!isdigit((unsigned char)*p)) return -1;
            char *tail; long n = strtol(eq,&tail,10);
            if (*tail || n < 0 || n > 65535 || (bit != 8 && n > 1) || (bit == 8 && n < 1024)) return -1;
            *field=(int)n; seen |= bit;
        }
        line=next;
    }
    if (seen != 15) return -1;
    *config=c; return 0;
}
int config_save(const char *path, const Config *config) {
    char temp[1100]; if (snprintf(temp,sizeof temp,"%s.tmp",path) >= (int)sizeof temp) return -1;
    FILE *f=fopen(temp,"wb"); if (!f) return -1;
    int rc=fprintf(f,"# GTA VI Offline Store - original code MIT; demo catalogue only\nenabled=%d\ndemo=%d\nallow_lan=%d\nport=%d\n",config->enabled,config->demo,config->allow_lan,config->port) < 0;
    if (fclose(f)) rc=1;
    if (rc) { remove(temp); return -1; }
#ifdef _WIN32
    /* MoveFileEx provides replacement without unlinking the old config first. */
    extern int store_replace(const char *, const char *);
    return store_replace(temp,path);
#else
    return rename(temp,path);
#endif
}
