#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "../include/db.h"

/* Basic sanity tests */

void test_db_context_creation() {
    printf("Test: Database context creation... ");
    /* In-memory database for testing */
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(ctx->handle != NULL);
    db_close(ctx);
    printf("✓\n");
}

void test_db_schema_migration() {
    printf("Test: Database schema migration... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);

    int ret = db_migrate(ctx);
    assert(ret == 0);

    int version = db_version(ctx);
    assert(version == 1);

    db_close(ctx);
    printf("✓\n");
}

int main() {
    printf("\n=== PAYMENTS-CORE Test Suite ===\n\n");

    test_db_context_creation();
    test_db_schema_migration();

    printf("\n✓ All tests passed!\n\n");
    return 0;
}
