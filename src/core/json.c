#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#include "json.h"

/* JSON Builder Implementation */

json_builder *json_create(size_t initial_size) {
    json_builder *jb = malloc(sizeof(json_builder));
    if (!jb) return NULL;

    jb->size = initial_size > 0 ? initial_size : 4096;
    jb->buffer = malloc(jb->size);
    if (!jb->buffer) {
        free(jb);
        return NULL;
    }

    jb->position = 0;
    jb->buffer[0] = '\0';
    return jb;
}

void json_free(json_builder *jb) {
    if (!jb) return;
    if (jb->buffer) free(jb->buffer);
    free(jb);
}

/* Internal: ensure buffer has enough space */
static int json_ensure_space(json_builder *jb, size_t needed) {
    if (jb->position + needed >= jb->size) {
        size_t new_size = jb->size * 2;
        while (new_size < jb->position + needed) {
            new_size *= 2;
        }
        char *new_buffer = realloc(jb->buffer, new_size);
        if (!new_buffer) return 0;
        jb->buffer = new_buffer;
        jb->size = new_size;
    }
    return 1;
}

/* Internal: append string to buffer */
static void json_append(json_builder *jb, const char *str) {
    if (!str) return;
    size_t len = strlen(str);
    if (!json_ensure_space(jb, len + 1)) return;
    strcpy(jb->buffer + jb->position, str);
    jb->position += len;
}

/* Internal: add comma if needed */
static void json_add_comma_if_needed(json_builder *jb) {
    if (jb->position > 0) {
        char last = jb->buffer[jb->position - 1];
        if (last != '{' && last != '[' && last != ',') {
            json_append(jb, ",");
        }
    }
}

/* Internal: escape JSON string */
static char *json_escape_string(const char *str) {
    if (!str) return malloc(1);

    size_t len = strlen(str);
    char *escaped = malloc(len * 2 + 3);  /* Worst case: all chars need escaping */
    if (!escaped) return NULL;

    char *dest = escaped;
    *dest++ = '"';

    for (const char *src = str; *src; src++) {
        switch (*src) {
            case '"':  strcpy(dest, "\\\""); dest += 2; break;
            case '\\': strcpy(dest, "\\\\"); dest += 2; break;
            case '\b': strcpy(dest, "\\b");  dest += 2; break;
            case '\f': strcpy(dest, "\\f");  dest += 2; break;
            case '\n': strcpy(dest, "\\n");  dest += 2; break;
            case '\r': strcpy(dest, "\\r");  dest += 2; break;
            case '\t': strcpy(dest, "\\t");  dest += 2; break;
            default:
                if ((unsigned char)*src < 0x20) {
                    sprintf(dest, "\\u%04x", (unsigned char)*src);
                    dest += 6;
                } else {
                    *dest++ = *src;
                }
                break;
        }
    }

    *dest++ = '"';
    *dest = '\0';
    return escaped;
}

void json_start_object(json_builder *jb) {
    json_add_comma_if_needed(jb);
    json_append(jb, "{");
}

void json_end_object(json_builder *jb) {
    json_append(jb, "}");
}

void json_start_array(json_builder *jb) {
    json_add_comma_if_needed(jb);
    json_append(jb, "[");
}

void json_end_array(json_builder *jb) {
    json_append(jb, "]");
}

void json_add_string(json_builder *jb, const char *key, const char *value) {
    json_add_comma_if_needed(jb);
    char *escaped_key = json_escape_string(key);
    char *escaped_value = json_escape_string(value);
    if (!escaped_key || !escaped_value) return;

    char buf[8192];
    snprintf(buf, sizeof(buf), "%s:%s", escaped_key, escaped_value);
    json_append(jb, buf);

    free(escaped_key);
    free(escaped_value);
}

void json_add_number(json_builder *jb, const char *key, double value) {
    json_add_comma_if_needed(jb);
    char *escaped_key = json_escape_string(key);
    if (!escaped_key) return;

    char buf[8192];
    snprintf(buf, sizeof(buf), "%s:%g", escaped_key, value);
    json_append(jb, buf);

    free(escaped_key);
}

void json_add_integer(json_builder *jb, const char *key, long value) {
    json_add_comma_if_needed(jb);
    char *escaped_key = json_escape_string(key);
    if (!escaped_key) return;

    char buf[8192];
    snprintf(buf, sizeof(buf), "%s:%ld", escaped_key, value);
    json_append(jb, buf);

    free(escaped_key);
}

void json_add_bool(json_builder *jb, const char *key, int value) {
    json_add_comma_if_needed(jb);
    char *escaped_key = json_escape_string(key);
    if (!escaped_key) return;

    char buf[8192];
    snprintf(buf, sizeof(buf), "%s:%s", escaped_key, value ? "true" : "false");
    json_append(jb, buf);

    free(escaped_key);
}

void json_add_null(json_builder *jb, const char *key) {
    json_add_comma_if_needed(jb);
    char *escaped_key = json_escape_string(key);
    if (!escaped_key) return;

    char buf[8192];
    snprintf(buf, sizeof(buf), "%s:null", escaped_key);
    json_append(jb, buf);

    free(escaped_key);
}

const char *json_get_string(json_builder *jb) {
    if (!jb || !jb->buffer) return "";
    return jb->buffer;
}

/* JSON Parser Implementation */

json_parser *json_parse_create(const char *data, size_t length) {
    if (!data) return NULL;

    json_parser *jp = malloc(sizeof(json_parser));
    if (!jp) return NULL;

    jp->data = data;
    jp->length = length;
    jp->position = 0;
    return jp;
}

void json_parse_free(json_parser *jp) {
    if (jp) free(jp);
}

/* Internal: skip whitespace */
static void json_skip_whitespace(json_parser *jp) {
    while (jp->position < jp->length && isspace(jp->data[jp->position])) {
        jp->position++;
    }
}

/* Internal: find a key in JSON */
static const char *json_find_key(json_parser *jp, const char *key) {
    char search_key[256];
    snprintf(search_key, sizeof(search_key), "\"%s\"", key);

    const char *pos = strstr(jp->data, search_key);
    if (!pos) return NULL;

    pos += strlen(search_key);
    while (*pos && isspace(*pos)) pos++;
    if (*pos != ':') return NULL;

    pos++;
    while (*pos && isspace(*pos)) pos++;
    return pos;
}

char *json_get_string_value(json_parser *jp, const char *key) {
    const char *pos = json_find_key(jp, key);
    if (!pos || *pos != '"') return NULL;

    pos++;  /* Skip opening quote */
    size_t length = 0;
    const char *end = pos;

    /* Find closing quote, handling escapes properly */
    while (*end) {
        if (*end == '\\' && *(end + 1)) {
            /* Escaped character - skip both */
            end += 2;
            length += 2;
        } else if (*end == '"') {
            /* Found closing quote */
            break;
        } else {
            end++;
            length++;
        }
    }

    if (*end != '"') return NULL;

    char *value = malloc(length + 1);
    if (!value) return NULL;

    /* Copy while processing escapes */
    char *dst = value;
    const char *src = pos;
    while (*src && *src != '"') {
        if (*src == '\\' && *(src + 1)) {
            /* Handle common escapes */
            switch (*(src + 1)) {
                case 'n': *dst++ = '\n'; src += 2; break;
                case 't': *dst++ = '\t'; src += 2; break;
                case 'r': *dst++ = '\r'; src += 2; break;
                case 'b': *dst++ = '\b'; src += 2; break;
                case 'f': *dst++ = '\f'; src += 2; break;
                case '"': *dst++ = '"'; src += 2; break;
                case '\\': *dst++ = '\\'; src += 2; break;
                default: *dst++ = *src++; break;
            }
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
    value[length] = '\0';
    return value;
}

double json_get_number_value(json_parser *jp, const char *key) {
    const char *pos = json_find_key(jp, key);
    if (!pos) return 0.0;

    return strtod(pos, NULL);
}
