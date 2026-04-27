#ifndef JSON_H
#define JSON_H

#include <stddef.h>

/* Minimal JSON builder for responses */

typedef struct {
    char *buffer;
    size_t size;
    size_t position;
} json_builder;

/* Create a JSON builder */
json_builder *json_create(size_t initial_size);

/* Free JSON builder */
void json_free(json_builder *jb);

/* Start an object: { */
void json_start_object(json_builder *jb);

/* End an object: } */
void json_end_object(json_builder *jb);

/* Start an array: [ */
void json_start_array(json_builder *jb);

/* End an array: ] */
void json_end_array(json_builder *jb);

/* Add a string key-value pair */
void json_add_string(json_builder *jb, const char *key, const char *value);

/* Add a number key-value pair */
void json_add_number(json_builder *jb, const char *key, double value);

/* Add an integer key-value pair */
void json_add_integer(json_builder *jb, const char *key, long value);

/* Add a boolean key-value pair */
void json_add_bool(json_builder *jb, const char *key, int value);

/* Add a null value */
void json_add_null(json_builder *jb, const char *key);

/* Get the JSON string */
const char *json_get_string(json_builder *jb);

/* Simple JSON parsing */

typedef struct {
    const char *data;
    size_t length;
    size_t position;
} json_parser;

/* Create a JSON parser */
json_parser *json_parse_create(const char *data, size_t length);

/* Free JSON parser */
void json_parse_free(json_parser *jp);

/* Get string value for key (caller must free) */
char *json_get_string_value(json_parser *jp, const char *key);

/* Get number value for key */
double json_get_number_value(json_parser *jp, const char *key);

#endif /* JSON_H */
