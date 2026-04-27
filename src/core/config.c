#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

config_context *config_load(const char *path) {
    if (!path) {
        fprintf(stderr, "Error: Configuration path is NULL\n");
        return NULL;
    }

    config_context *ctx = malloc(sizeof(config_context));
    if (!ctx) {
        fprintf(stderr, "Error: Failed to allocate memory for config_context\n");
        return NULL;
    }

    ctx->lua_state = NULL;

    /* TODO: Initialize Lua and load configuration in Hito 3 */
    fprintf(stderr, "Note: Lua configuration not yet implemented (Hito 3)\n");

    return ctx;
}

int config_reload(config_context *ctx, const char *path) {
    if (!ctx) {
        fprintf(stderr, "Error: Invalid config context\n");
        return 1;
    }

    /* TODO: Reload Lua configuration in Hito 3 */
    fprintf(stderr, "Note: Config reload not yet implemented (Hito 3)\n");
    return 1;
}

validation_result config_validate_transaction(config_context *ctx,
                                               const char *json_tx) {
    validation_result result = {1, {NULL}, {NULL}, 0, 0};

    if (!ctx) {
        fprintf(stderr, "Error: Invalid config context\n");
        result.valid = 0;
        return result;
    }

    /* TODO: Validate transaction with Lua rules in Hito 3 */
    return result;
}

char *config_get_categories_json(config_context *ctx) {
    if (!ctx) {
        return NULL;
    }

    /* TODO: Return categories as JSON in Hito 3 */
    char *json = malloc(2);
    strcpy(json, "{}");
    return json;
}

char *config_get_budget_json(config_context *ctx) {
    if (!ctx) {
        return NULL;
    }

    /* TODO: Return budget limits as JSON in Hito 3 */
    char *json = malloc(2);
    strcpy(json, "{}");
    return json;
}

void config_free_validation(validation_result *result) {
    if (!result) return;

    for (int i = 0; i < result->error_count; i++) {
        if (result->errors[i]) {
            free(result->errors[i]);
        }
    }
    for (int i = 0; i < result->warning_count; i++) {
        if (result->warnings[i]) {
            free(result->warnings[i]);
        }
    }
}

void config_free(config_context *ctx) {
    if (!ctx) return;

    /* TODO: Close Lua state in Hito 3 */

    free(ctx);
}
