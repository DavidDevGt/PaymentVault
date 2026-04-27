#ifndef CONFIG_H
#define CONFIG_H

/* Lua configuration management */

typedef struct {
    void *lua_state;  /* Opaque Lua state pointer */
} config_context;

/* Load Lua configuration from file */
config_context *config_load(const char *path);

/* Reload configuration (SIGHUP handler) */
int config_reload(config_context *ctx, const char *path);

/* Validate transaction using Lua rules */
typedef struct {
    int valid;
    char *errors[10];
    char *warnings[10];
    int error_count;
    int warning_count;
} validation_result;

validation_result config_validate_transaction(config_context *ctx,
                                               const char *json_tx);

/* Get categories as JSON */
char *config_get_categories_json(config_context *ctx);

/* Get current budget limits as JSON */
char *config_get_budget_json(config_context *ctx);

/* Free validation result */
void config_free_validation(validation_result *result);

/* Free config context */
void config_free(config_context *ctx);

#endif /* CONFIG_H */
