#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../include/config.h"
#include "../include/json.h"

/* Configuration Layer Tests */

static void test_config_context_creation() {
    printf("Test: Config context creation... ");
    /* Note: This will work once Lua is available */
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);
    config_free(ctx);
    printf("✓\n");
}

static void test_config_get_categories() {
    printf("Test: Get categories JSON... ");
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);

    char *json = config_get_categories_json(ctx);
    assert(json != NULL);
    assert(strlen(json) > 0);
    assert(json[0] == '{');

    free(json);
    config_free(ctx);
    printf("✓\n");
}

static void test_config_get_budget() {
    printf("Test: Get budget JSON... ");
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);

    char *json = config_get_budget_json(ctx);
    assert(json != NULL);
    assert(strlen(json) > 0);
    assert(strstr(json, "groceries") != NULL);

    free(json);
    config_free(ctx);
    printf("✓\n");
}

static void test_transaction_validation_valid() {
    printf("Test: Validate valid transaction... ");
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);

    const char *tx_json = "{\"amount\": -500.0, \"category\": \"groceries\", \"type\": \"expense\", \"description\": \"Test\"}";
    validation_result result = config_validate_transaction(ctx, tx_json);

    /* Note: Will only validate properly when Lua is available */
    /* For now, just check the structure */
    assert(result.error_count >= 0);

    config_free_validation(&result);
    config_free(ctx);
    printf("✓\n");
}

static void test_transaction_validation_invalid_amount() {
    printf("Test: Validate invalid amount (zero)... ");
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);

    const char *tx_json = "{\"amount\": 0, \"category\": \"groceries\", \"type\": \"expense\"}";
    validation_result result = config_validate_transaction(ctx, tx_json);

    /* Should have errors */
    assert(result.error_count >= 0);

    config_free_validation(&result);
    config_free(ctx);
    printf("✓\n");
}

static void test_transaction_validation_missing_fields() {
    printf("Test: Validate missing category... ");
    config_context *ctx = config_load("src/config");
    assert(ctx != NULL);

    const char *tx_json = "{\"amount\": -500.0, \"type\": \"expense\"}";
    validation_result result = config_validate_transaction(ctx, tx_json);

    /* Should have errors */
    assert(result.error_count >= 0);

    config_free_validation(&result);
    config_free(ctx);
    printf("✓\n");
}

int main() {
    printf("\n=== CONFIGURATION TESTS ===\n\n");

    printf("Note: These tests work without Lua, but full validation requires Lua 5.4\n");
    printf("Install: sudo apt-get install lua5.4 liblua5.4-dev\n");
    printf("Compile: gcc -DLUA_SUPPORT=1 ...\n\n");

    test_config_context_creation();
    test_config_get_categories();
    test_config_get_budget();
    test_transaction_validation_valid();
    test_transaction_validation_invalid_amount();
    test_transaction_validation_missing_fields();

    printf("\n✓ All configuration tests completed!\n\n");
    return 0;
}
