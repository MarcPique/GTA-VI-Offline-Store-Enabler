/* SPDX-License-Identifier: MIT
 * Bounded recursive JSON parser. Tokens reference the input; no allocations.
 * Duplicate keys, embedded NULs, invalid UTF-8 and unpaired surrogates fail.
 */
#include "store.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct { Json *j; size_t p; } Parser;
static void whitespace(Parser *p) {
    while (p->p < p->j->length && strchr(" \t\r\n", p->j->text[p->p])) p->p++;
}
static int hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static int unicode4(const char *s, unsigned *u) {
    *u = 0;
    for (int k = 0; k < 4; k++) { int n = hex(s[k]); if (n < 0) return -1; *u = (*u << 4) | (unsigned)n; }
    return 0;
}
static int string_end(Parser *p) {
    const unsigned char *s = (const unsigned char *)p->j->text;
    p->p++;
    while (p->p < p->j->length) {
        unsigned c = s[p->p++];
        if (c == '"') return 0;
        if (c < 32) return -1;
        if (c == '\\') {
            if (p->p >= p->j->length) return -1;
            c = s[p->p++];
            if (c == 'u') {
                unsigned u;
                if (p->j->length - p->p < 4 || unicode4((const char *)s + p->p, &u)) return -1;
                p->p += 4;
                if (!u) return -1;
                if (u >= 0xd800 && u <= 0xdbff) {
                    unsigned low;
                    if (p->j->length - p->p < 6 || s[p->p] != '\\' || s[p->p+1] != 'u' ||
                        unicode4((const char *)s + p->p + 2, &low) || low < 0xdc00 || low > 0xdfff) return -1;
                    p->p += 6;
                } else if (u >= 0xdc00 && u <= 0xdfff) return -1;
            } else if (!strchr("\"\\/bfnrt", (int)c)) return -1;
        } else if (c >= 128) {
            unsigned u = c; int n;
            if (c >= 0xc2 && c <= 0xdf) { n = 1; u &= 31; }
            else if (c >= 0xe0 && c <= 0xef) { n = 2; u &= 15; }
            else if (c >= 0xf0 && c <= 0xf4) { n = 3; u &= 7; }
            else return -1;
            if (p->j->length - p->p < (size_t)n) return -1;
            for (int k = 0; k < n; k++) { c = s[p->p++]; if ((c & 0xc0) != 0x80) return -1; u = (u << 6) | (c & 63); }
            if ((n == 1 && u < 128) || (n == 2 && u < 2048) || (n == 3 && u < 65536) ||
                u > 0x10ffff || (u >= 0xd800 && u <= 0xdfff)) return -1;
        }
    }
    return -1;
}
static int value(Parser *p, int depth) {
    if (depth > 24 || p->j->count >= 12000) return -1;
    whitespace(p);
    if (p->p >= p->j->length) return -1;
    int id = p->j->count++;
    JToken *t = &p->j->tokens[id]; t->start = p->p; t->children = 0;
    char c = p->j->text[p->p];
    if (c == '{' || c == '[') {
        char close = c == '{' ? '}' : ']'; t->type = c == '{' ? J_OBJECT : J_ARRAY;
        p->p++; whitespace(p);
        if (p->p < p->j->length && p->j->text[p->p] == close) p->p++;
        else for (;;) {
            if (t->type == J_OBJECT) {
                if (p->p >= p->j->length || p->j->text[p->p] != '"') return -1;
                int key = value(p, depth + 1); char name[256], prev[256];
                if (key < 0 || json_string(p->j, key, name, sizeof name)) return -1;
                for (int k = id + 1; k < key; k = p->j->tokens[k+1].next)
                    if (json_string(p->j, k, prev, sizeof prev) || !strcmp(name, prev)) return -1;
                whitespace(p);
                if (p->p >= p->j->length || p->j->text[p->p++] != ':') return -1;
            }
            if (value(p, depth + 1) < 0) return -1;
            t->children++; whitespace(p);
            if (p->p >= p->j->length) return -1;
            c = p->j->text[p->p++];
            if (c == close) break;
            if (c != ',') return -1;
            whitespace(p);
        }
    } else if (c == '"') { t->type = J_STRING; if (string_end(p)) return -1; }
    else if (c == '-' || (c >= '0' && c <= '9')) {
        t->type = J_NUMBER;
        if (c == '-') p->p++;
        if (p->p >= p->j->length) return -1;
        c = p->j->text[p->p++];
        if (c != '0') {
            if (c < '1' || c > '9') return -1;
            while (p->p < p->j->length && p->j->text[p->p] >= '0' && p->j->text[p->p] <= '9') p->p++;
        }
        if (p->p < p->j->length && p->j->text[p->p] == '.') {
            size_t begin = ++p->p;
            while (p->p < p->j->length && p->j->text[p->p] >= '0' && p->j->text[p->p] <= '9') p->p++;
            if (begin == p->p) return -1;
        }
        if (p->p < p->j->length && strchr("eE", p->j->text[p->p])) {
            p->p++;
            if (p->p < p->j->length && strchr("+-", p->j->text[p->p])) p->p++;
            size_t begin = p->p;
            while (p->p < p->j->length && p->j->text[p->p] >= '0' && p->j->text[p->p] <= '9') p->p++;
            if (begin == p->p) return -1;
        }
    } else {
        const char *literal = c == 't' ? "true" : c == 'f' ? "false" : c == 'n' ? "null" : "";
        size_t n = strlen(literal);
        if (!n || p->j->length - p->p < n || memcmp(p->j->text + p->p, literal, n)) return -1;
        p->p += n; t->type = c == 'n' ? J_NULL : J_BOOL;
    }
    t->end = p->p; t->next = p->j->count; return id;
}
int json_parse(Json *j, const char *text, size_t length) {
    memset(j, 0, sizeof *j); j->text = text; j->length = length;
    if (!text || !length || length > FILE_LIMIT || memchr(text, 0, length)) return -1;
    Parser p = {j, 0};
    if (value(&p, 0) != 0) return -1;
    whitespace(&p); return p.p == length ? 0 : -1;
}
int json_string(const Json *j, int token, char *out, size_t capacity) {
    if (token < 0 || token >= j->count || j->tokens[token].type != J_STRING || !capacity) return -1;
    JToken t = j->tokens[token]; size_t n = 0;
    for (size_t p = t.start + 1; p + 1 < t.end; p++) {
        unsigned c = (unsigned char)j->text[p];
        if (c == '\\') {
            c = (unsigned char)j->text[++p];
            if (c == 'u') {
                unsigned u; if (unicode4(j->text + p + 1, &u)) return -1; p += 4;
                if (u >= 0xd800 && u <= 0xdbff) { unsigned low; if (unicode4(j->text + p + 3, &low)) return -1; p += 6; u = 0x10000 + ((u - 0xd800) << 10) + low - 0xdc00; }
                unsigned char b[4]; int count;
                if (u < 128) { b[0] = (unsigned char)u; count = 1; }
                else if (u < 2048) { b[0] = (unsigned char)(0xc0 | (u >> 6)); b[1] = (unsigned char)(0x80 | (u & 63)); count = 2; }
                else if (u < 65536) { b[0] = (unsigned char)(0xe0 | (u >> 12)); b[1] = (unsigned char)(0x80 | ((u >> 6) & 63)); b[2] = (unsigned char)(0x80 | (u & 63)); count = 3; }
                else { b[0] = (unsigned char)(0xf0 | (u >> 18)); b[1] = (unsigned char)(0x80 | ((u >> 12) & 63)); b[2] = (unsigned char)(0x80 | ((u >> 6) & 63)); b[3] = (unsigned char)(0x80 | (u & 63)); count = 4; }
                if (n + (size_t)count >= capacity) return -1;
                memcpy(out+n, b, (size_t)count); n += (size_t)count; continue;
            }
            if (c == 'b') c = '\b'; else if (c == 'f') c = '\f'; else if (c == 'n') c = '\n'; else if (c == 'r') c = '\r'; else if (c == 't') c = '\t';
        }
        if (n + 1 >= capacity) return -1;
        out[n++] = (char)c;
    }
    out[n] = 0; return 0;
}
int json_equal(const Json *j, int token, const char *value_) {
    char buf[512]; return !json_string(j, token, buf, sizeof buf) && !strcmp(buf, value_);
}
int json_key(const Json *j, int object, const char *key) {
    if (object < 0 || object >= j->count || j->tokens[object].type != J_OBJECT) return -1;
    for (int i = object + 1; i < j->tokens[object].next; i = j->tokens[i+1].next)
        if (json_equal(j, i, key)) return i + 1;
    return -1;
}
