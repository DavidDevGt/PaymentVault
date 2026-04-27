#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sqlite3.h>

#include "db.h"

/* Database schema as SQL */
static const char *DB_SCHEMA =
    "CREATE TABLE IF NOT EXISTS transactions ("
    "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  timestamp       DATETIME DEFAULT CURRENT_TIMESTAMP,"
    "  amount          REAL NOT NULL CHECK(amount != 0),"
    "  category        TEXT NOT NULL,"
    "  type            TEXT NOT NULL CHECK(type IN ('income', 'expense', 'adjustment')),"
    "  description     TEXT,"
    "  recurring_id    INTEGER,"
    "  metadata        TEXT,"
    "  is_deleted      BOOLEAN DEFAULT 0,"
    "  created_at      DATETIME DEFAULT CURRENT_TIMESTAMP,"
    "  updated_at      DATETIME DEFAULT CURRENT_TIMESTAMP"
    ");"
    ""
    "CREATE TABLE IF NOT EXISTS recurring_payments ("
    "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  category        TEXT NOT NULL,"
    "  amount          REAL NOT NULL,"
    "  description     TEXT,"
    "  frequency       TEXT NOT NULL CHECK(frequency IN ('daily', 'weekly', 'biweekly', 'monthly', 'quarterly', 'yearly')),"
    "  day_of_month    INTEGER,"
    "  next_run        DATE NOT NULL,"
    "  enabled         BOOLEAN DEFAULT 1,"
    "  created_at      DATETIME DEFAULT CURRENT_TIMESTAMP,"
    "  updated_at      DATETIME DEFAULT CURRENT_TIMESTAMP"
    ");"
    ""
    "CREATE TABLE IF NOT EXISTS monthly_summary ("
    "  year_month      TEXT NOT NULL,"
    "  category        TEXT NOT NULL,"
    "  total_income    REAL DEFAULT 0,"
    "  total_expense   REAL DEFAULT 0,"
    "  balance         REAL DEFAULT 0,"
    "  last_updated    DATETIME DEFAULT CURRENT_TIMESTAMP,"
    "  PRIMARY KEY (year_month, category)"
    ");"
    ""
    "CREATE TABLE IF NOT EXISTS budget_rules ("
    "  id              INTEGER PRIMARY KEY,"
    "  category        TEXT NOT NULL,"
    "  monthly_limit   REAL,"
    "  alert_threshold REAL,"
    "  enabled         BOOLEAN DEFAULT 1"
    ");"
    ""
    "CREATE TABLE IF NOT EXISTS _schema_version ("
    "  version         INTEGER PRIMARY KEY"
    ");"
    ""
    "INSERT OR IGNORE INTO _schema_version (version) VALUES (1);"
    ""
    "CREATE INDEX IF NOT EXISTS idx_transactions_timestamp ON transactions(timestamp DESC);"
    "CREATE INDEX IF NOT EXISTS idx_transactions_category ON transactions(category);"
    "CREATE INDEX IF NOT EXISTS idx_transactions_type ON transactions(type);"
    "CREATE INDEX IF NOT EXISTS idx_recurring_next_run ON recurring_payments(next_run);"
    "CREATE INDEX IF NOT EXISTS idx_summary_year_month ON monthly_summary(year_month DESC);";

db_context *db_init(const char *path) {
    if (!path) {
        fprintf(stderr, "Error: Database path is NULL\n");
        return NULL;
    }

    db_context *ctx = malloc(sizeof(db_context));
    if (!ctx) {
        fprintf(stderr, "Error: Failed to allocate memory for db_context\n");
        return NULL;
    }

    ctx->path = path;

    /* Open or create database */
    int rc = sqlite3_open(path, &ctx->handle);
    if (rc) {
        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(ctx->handle));
        free(ctx);
        return NULL;
    }

    /* Enable foreign keys */
    sqlite3_exec(ctx->handle, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);

    /* Enable WAL mode for better concurrency */
    sqlite3_exec(ctx->handle, "PRAGMA journal_mode = WAL;", NULL, NULL, NULL);

    return ctx;
}

void db_close(db_context *ctx) {
    if (!ctx) return;

    if (ctx->handle) {
        sqlite3_close(ctx->handle);
    }
    free(ctx);
}

int db_migrate(db_context *ctx) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return 1;
    }

    char *err_msg = 0;
    int rc = sqlite3_exec(ctx->handle, DB_SCHEMA, NULL, NULL, &err_msg);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        return 1;
    }

    return 0;
}

int db_version(db_context *ctx) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return 0;
    }

    sqlite3_stmt *stmt;
    const char *query = "SELECT version FROM _schema_version ORDER BY version DESC LIMIT 1;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return 0;
    }

    int version = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        version = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return version;
}

/* Internal helper: execute simple SQL with no return values */
int db_exec_simple(db_context *ctx, const char *sql) {
    if (!ctx || !ctx->handle || !sql) {
        fprintf(stderr, "Error: Invalid parameters for db_exec_simple\n");
        return 1;
    }

    char *err_msg = 0;
    int rc = sqlite3_exec(ctx->handle, sql, NULL, NULL, &err_msg);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        return 1;
    }

    return 0;
}

/* Get total transaction count */
int db_get_transaction_count(db_context *ctx) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return 0;
    }

    sqlite3_stmt *stmt;
    const char *query = "SELECT COUNT(*) FROM transactions WHERE is_deleted = 0;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return 0;
    }

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return count;
}

/* Get database file size in bytes */
long db_get_file_size(db_context *ctx) {
    if (!ctx) {
        return 0;
    }

    FILE *fp = fopen(ctx->path, "rb");
    if (!fp) {
        return 0;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fclose(fp);

    return size;
}
