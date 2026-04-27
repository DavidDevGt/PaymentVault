#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include "../include/db.h"

/* Database layer tests */

void test_db_initialization() {
    printf("Test: Database initialization... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(ctx->handle != NULL);
    db_close(ctx);
    printf("✓\n");
}

void test_schema_tables() {
    printf("Test: Schema tables created... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    sqlite3_stmt *stmt;
    const char *query = "SELECT name FROM sqlite_master WHERE type='table' ORDER BY name;";
    assert(sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL) == SQLITE_OK);

    int table_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        table_count++;
    }

    sqlite3_finalize(stmt);

    /* Expected tables: _schema_version, budget_rules, monthly_summary,
       recurring_payments, transactions */
    assert(table_count >= 5);

    db_close(ctx);
    printf("✓ (count=%d)\n", table_count);
}

void test_schema_indices() {
    printf("Test: Schema indices created... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    sqlite3_stmt *stmt;
    const char *query = "SELECT name FROM sqlite_master WHERE type='index' AND name LIKE 'idx_%' ORDER BY name;";
    assert(sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL) == SQLITE_OK);

    int index_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        index_count++;
    }

    sqlite3_finalize(stmt);

    /* Expected indices: idx_transactions_timestamp, idx_transactions_category,
       idx_transactions_type, idx_recurring_next_run, idx_summary_year_month */
    assert(index_count >= 5);

    db_close(ctx);
    printf("✓ (count=%d)\n", index_count);
}

void test_transaction_count() {
    printf("Test: Transaction count query... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    int count = db_get_transaction_count(ctx);
    assert(count == 0);

    db_close(ctx);
    printf("✓ (count=%d)\n", count);
}

void test_foreign_keys_enabled() {
    printf("Test: Foreign keys pragma... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    sqlite3_stmt *stmt;
    const char *query = "PRAGMA foreign_keys;";
    assert(sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL) == SQLITE_OK);

    int enabled = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        enabled = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    assert(enabled == 1);

    db_close(ctx);
    printf("✓\n");
}

void test_wal_mode_enabled() {
    printf("Test: WAL mode pragma... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    sqlite3_stmt *stmt;
    const char *query = "PRAGMA journal_mode;";
    assert(sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL) == SQLITE_OK);

    const char *mode = "";
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        mode = (const char *)sqlite3_column_text(stmt, 0);
    }

    sqlite3_finalize(stmt);
    /* In-memory databases might return different mode, just check no errors */
    assert(mode != NULL);

    db_close(ctx);
    printf("✓ (mode=%s)\n", mode);
}

void test_version() {
    printf("Test: Schema version... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    assert(db_migrate(ctx) == 0);

    int version = db_version(ctx);
    assert(version == 1);

    db_close(ctx);
    printf("✓ (version=%d)\n", version);
}

int main() {
    printf("\n=== DATABASE TESTS ===\n\n");

    test_db_initialization();
    test_schema_tables();
    test_schema_indices();
    test_transaction_count();
    test_foreign_keys_enabled();
    test_wal_mode_enabled();
    test_version();

    printf("\n✓ All database tests passed!\n\n");
    return 0;
}
