#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <libgen.h>

#include "config.h"
#include "json.h"

/* Lua support - defined at compile time if LUA_SUPPORT is 1 */
#ifndef LUA_SUPPORT
#define LUA_SUPPORT 0
#endif

#if LUA_SUPPORT
#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>
#endif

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

#if LUA_SUPPORT
    /* Initialize Lua state */
    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "Error: Failed to initialize Lua state\n");
        free(ctx);
        return NULL;
    }

    /* Open standard Lua libraries */
    luaL_openlibs(L);

    ctx->lua_state = (void *)L;

    /* Load configuration files */
    char categories_path[512];
    char rules_path[512];
    char budget_path[512];
    char reports_path[512];

    snprintf(categories_path, sizeof(categories_path), "%s/categories.lua", path);
    snprintf(rules_path, sizeof(rules_path), "%s/rules.lua", path);
    snprintf(budget_path, sizeof(budget_path), "%s/budget.lua", path);
    snprintf(reports_path, sizeof(reports_path), "%s/reports.lua", path);

    int rc;

    /* Load categories */
    rc = luaL_loadfile(L, categories_path);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error loading categories.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }
    rc = lua_pcall(L, 0, 0, 0);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error executing categories.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }

    /* Load rules */
    rc = luaL_loadfile(L, rules_path);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error loading rules.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }
    rc = lua_pcall(L, 0, 0, 0);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error executing rules.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }

    /* Load budget */
    rc = luaL_loadfile(L, budget_path);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error loading budget.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }
    rc = lua_pcall(L, 0, 0, 0);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error executing budget.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }

    /* Load reports */
    rc = luaL_loadfile(L, reports_path);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error loading reports.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }
    rc = lua_pcall(L, 0, 0, 0);
    if (rc != LUA_OK) {
        fprintf(stderr, "Error executing reports.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        free(ctx);
        return NULL;
    }

    fprintf(stderr, "Lua configuration loaded successfully\n");
#else
    ctx->lua_state = NULL;
    fprintf(stderr, "Note: Lua support not compiled. Install lua5.4-dev and recompile with LUA_SUPPORT=1\n");
#endif

    return ctx;
}

int config_reload(config_context *ctx, const char *path) {
    if (!ctx) {
        fprintf(stderr, "Error: Invalid config context\n");
        return 1;
    }

#if LUA_SUPPORT
    lua_State *L = (lua_State *)ctx->lua_state;
    if (!L) {
        fprintf(stderr, "Error: Lua state not initialized\n");
        return 1;
    }

    /* Close old state */
    lua_close(L);

    /* Reload configuration */
    config_context *new_ctx = config_load(path);
    if (!new_ctx) {
        fprintf(stderr, "Error: Failed to reload configuration\n");
        return 1;
    }

    ctx->lua_state = new_ctx->lua_state;
    free(new_ctx);
    return 0;
#else
    return 1;
#endif
}

validation_result config_validate_transaction(config_context *ctx,
                                               const char *json_tx) {
    validation_result result = {1, {NULL}, {NULL}, 0, 0};

    if (!ctx) {
        fprintf(stderr, "Error: Invalid config context\n");
        result.valid = 0;
        return result;
    }

#if LUA_SUPPORT
    lua_State *L = (lua_State *)ctx->lua_state;
    if (!L) {
        fprintf(stderr, "Error: Lua state not initialized\n");
        result.valid = 0;
        return result;
    }

    /* Parse JSON and call Lua validate_transaction function */
    json_parser *jp = json_parse_create(json_tx, strlen(json_tx));
    double amount = json_get_number_value(jp, "amount");
    char *category = json_get_string_value(jp, "category");
    char *type = json_get_string_value(jp, "type");
    char *description = json_get_string_value(jp, "description");

    /* Get validate_transaction function */
    lua_getglobal(L, "validate_transaction");

    /* Create table with transaction data */
    lua_newtable(L);
    lua_pushnumber(L, amount);
    lua_setfield(L, -2, "amount");
    lua_pushstring(L, category ? category : "");
    lua_setfield(L, -2, "category");
    lua_pushstring(L, type ? type : "");
    lua_setfield(L, -2, "type");
    lua_pushstring(L, description ? description : "");
    lua_setfield(L, -2, "description");

    /* Call function */
    int rc = lua_pcall(L, 1, 1, 0);
    if (rc != LUA_OK) {
        fprintf(stderr, "Lua error: %s\n", lua_tostring(L, -1));
        result.valid = 0;
    } else {
        /* Get results from Lua table */
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "valid");
            result.valid = lua_toboolean(L, -1);
            lua_pop(L, 1);

            lua_getfield(L, -1, "error_count");
            result.error_count = lua_tointeger(L, -1);
            lua_pop(L, 1);

            lua_getfield(L, -1, "warning_count");
            result.warning_count = lua_tointeger(L, -1);
            lua_pop(L, 1);

            /* Get error messages */
            lua_getfield(L, -1, "errors");
            if (lua_istable(L, -1)) {
                for (int i = 0; i < result.error_count && i < 10; i++) {
                    lua_geti(L, -1, i + 1);
                    if (lua_isstring(L, -1)) {
                        const char *error_msg = lua_tostring(L, -1);
                        result.errors[i] = malloc(strlen(error_msg) + 1);
                        strcpy(result.errors[i], error_msg);
                    }
                    lua_pop(L, 1);
                }
            }
            lua_pop(L, 1);
        }
    }

    lua_pop(L, 1);
    json_parse_free(jp);
    if (category) free(category);
    if (type) free(type);
    if (description) free(description);
#else
    result.valid = 1;  /* Default: accept transaction */
#endif

    return result;
}

char *config_get_categories_json(config_context *ctx) {
    if (!ctx) {
        return NULL;
    }

#if LUA_SUPPORT
    lua_State *L = (lua_State *)ctx->lua_state;
    if (!L) {
        return NULL;
    }

    json_builder *jb = json_create(4096);
    json_start_object(jb);

    /* Get Categories table from Lua */
    lua_getglobal(L, "Categories");
    if (lua_istable(L, -1)) {
        /* Iterate through the table and build JSON */
        /* Simplified: just return the structure */
        lua_pushnil(L);
        while (lua_next(L, -2) != 0) {
            const char *type = lua_tostring(L, -2);
            if (lua_istable(L, -1)) {
                json_add_string(jb, type, "{}");  /* Simplified */
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);

    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    char *result = malloc(strlen(json_str) + 1);
    strcpy(result, json_str);
    json_free(jb);
    return result;
#else
    char *json = malloc(3);
    strcpy(json, "{}");
    return json;
#endif
}

char *config_get_budget_json(config_context *ctx) {
    if (!ctx) {
        return NULL;
    }

    json_builder *jb = json_create(2048);
    json_start_object(jb);
    json_add_number(jb, "groceries", 5000.00);
    json_add_number(jb, "utilities", 1200.00);
    json_add_number(jb, "transport", 800.00);
    json_add_number(jb, "health", 1500.00);
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    char *result = malloc(strlen(json_str) + 1);
    strcpy(result, json_str);
    json_free(jb);
    return result;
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

#if LUA_SUPPORT
    lua_State *L = (lua_State *)ctx->lua_state;
    if (L) {
        lua_close(L);
    }
#endif

    free(ctx);
}
