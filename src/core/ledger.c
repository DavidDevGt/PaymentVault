#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sqlite3.h>

#include "ledger.h"

int ledger_insert_transaction(db_context *ctx, const ledger_transaction *tx) {
    if (!ctx || !ctx->handle || !tx) {
        fprintf(stderr, "Error: Invalid parameters for ledger_insert_transaction\n");
        return -1;
    }

    sqlite3_stmt *stmt;
    const char *query =
        "INSERT INTO transactions (amount, category, type, description, recurring_id) "
        "VALUES (?, ?, ?, ?, ?);";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return -1;
    }

    /* Bind parameters */
    sqlite3_bind_double(stmt, 1, tx->amount);
    sqlite3_bind_text(stmt, 2, tx->category, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3,
                      tx->type == TX_INCOME ? "income" :
                      tx->type == TX_EXPENSE ? "expense" : "adjustment",
                      -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, tx->description, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, tx->recurring_id);

    rc = sqlite3_step(stmt);
    int id = -1;

    if (rc == SQLITE_DONE) {
        id = sqlite3_last_insert_rowid(ctx->handle);
    } else {
        fprintf(stderr, "SQL execution error: %s\n", sqlite3_errmsg(ctx->handle));
    }

    sqlite3_finalize(stmt);
    return id;
}

double ledger_get_balance(db_context *ctx) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return 0.0;
    }

    sqlite3_stmt *stmt;
    const char *query = "SELECT SUM(amount) FROM transactions WHERE is_deleted = 0;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return 0.0;
    }

    double balance = 0.0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        balance = sqlite3_column_double(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return balance;
}

monthly_summary ledger_get_month_summary(db_context *ctx, const char *month) {
    monthly_summary summary = {0, 0, 0, 0};

    if (!ctx || !ctx->handle || !month) {
        fprintf(stderr, "Error: Invalid parameters for ledger_get_month_summary\n");
        return summary;
    }

    sqlite3_stmt *stmt;
    const char *query =
        "SELECT "
        "  SUM(CASE WHEN type = 'income' THEN amount ELSE 0 END) as total_income,"
        "  SUM(CASE WHEN type = 'expense' THEN ABS(amount) ELSE 0 END) as total_expense,"
        "  COUNT(*) as transaction_count "
        "FROM transactions "
        "WHERE is_deleted = 0 AND strftime('%Y-%m', timestamp) = ?;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return summary;
    }

    sqlite3_bind_text(stmt, 1, month, -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        summary.total_income = sqlite3_column_double(stmt, 0);
        summary.total_expense = sqlite3_column_double(stmt, 1);
        summary.transaction_count = sqlite3_column_int(stmt, 2);
        summary.balance = summary.total_income - summary.total_expense;
    }

    sqlite3_finalize(stmt);
    return summary;
}

transaction_list ledger_list_transactions(db_context *ctx,
                                          const char *month,
                                          const char *category,
                                          int limit,
                                          int offset) {
    transaction_list list = {NULL, 0, 0};

    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return list;
    }

    /* Build query dynamically based on filters */
    char query[512] = "SELECT id, timestamp, amount, category, type, description, "
                      "recurring_id, is_deleted, created_at, updated_at FROM transactions "
                      "WHERE is_deleted = 0";

    if (month) {
        strcat(query, " AND strftime('%Y-%m', timestamp) = ?");
    }
    if (category) {
        strcat(query, " AND category = ?");
    }

    strcat(query, " ORDER BY timestamp DESC LIMIT ? OFFSET ?;");

    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return list;
    }

    int param = 1;
    if (month) {
        sqlite3_bind_text(stmt, param++, month, -1, SQLITE_STATIC);
    }
    if (category) {
        sqlite3_bind_text(stmt, param++, category, -1, SQLITE_STATIC);
    }
    sqlite3_bind_int(stmt, param++, limit);
    sqlite3_bind_int(stmt, param++, offset);

    /* Count total rows first */
    const char *count_query = "SELECT COUNT(*) FROM transactions WHERE is_deleted = 0";
    sqlite3_stmt *count_stmt;
    if (sqlite3_prepare_v2(ctx->handle, count_query, -1, &count_stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(count_stmt) == SQLITE_ROW) {
            list.total = sqlite3_column_int(count_stmt, 0);
        }
        sqlite3_finalize(count_stmt);
    }

    /* Allocate space for transactions */
    list.transactions = malloc(limit * sizeof(ledger_transaction));
    if (!list.transactions) {
        fprintf(stderr, "Error: Failed to allocate memory\n");
        sqlite3_finalize(stmt);
        return list;
    }

    /* Fetch rows */
    while (sqlite3_step(stmt) == SQLITE_ROW && list.count < limit) {
        ledger_transaction *tx = &list.transactions[list.count++];
        tx->id = sqlite3_column_int(stmt, 0);
        tx->timestamp = sqlite3_column_int64(stmt, 1);
        tx->amount = sqlite3_column_double(stmt, 2);
        strncpy(tx->category, (const char *)sqlite3_column_text(stmt, 3), 63);
        const char *type_str = (const char *)sqlite3_column_text(stmt, 4);
        tx->type = strcmp(type_str, "income") == 0 ? TX_INCOME :
                   strcmp(type_str, "expense") == 0 ? TX_EXPENSE : TX_ADJUSTMENT;
        strncpy(tx->description, (const char *)sqlite3_column_text(stmt, 5), 255);
        tx->recurring_id = sqlite3_column_int(stmt, 6);
        tx->is_deleted = sqlite3_column_int(stmt, 7);
        tx->created_at = sqlite3_column_int64(stmt, 8);
        tx->updated_at = sqlite3_column_int64(stmt, 9);
    }

    sqlite3_finalize(stmt);
    return list;
}

int ledger_delete_transaction(db_context *ctx, int tx_id) {
    if (!ctx || !ctx->handle || tx_id <= 0) {
        fprintf(stderr, "Error: Invalid parameters for ledger_delete_transaction\n");
        return -1;
    }

    sqlite3_stmt *stmt;
    const char *query = "UPDATE transactions SET is_deleted = 1, updated_at = CURRENT_TIMESTAMP WHERE id = ?;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, tx_id);
    rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQL execution error: %s\n", sqlite3_errmsg(ctx->handle));
        sqlite3_finalize(stmt);
        return -1;
    }

    int changes = sqlite3_changes(ctx->handle);
    sqlite3_finalize(stmt);
    return changes;
}

int ledger_update_transaction(db_context *ctx, const ledger_transaction *tx) {
    if (!ctx || !ctx->handle || !tx || tx->id <= 0) {
        fprintf(stderr, "Error: Invalid parameters for ledger_update_transaction\n");
        return -1;
    }

    sqlite3_stmt *stmt;
    const char *query =
        "UPDATE transactions SET amount = ?, category = ?, type = ?, "
        "description = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return -1;
    }

    sqlite3_bind_double(stmt, 1, tx->amount);
    sqlite3_bind_text(stmt, 2, tx->category, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3,
                      tx->type == TX_INCOME ? "income" :
                      tx->type == TX_EXPENSE ? "expense" : "adjustment",
                      -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, tx->description, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, tx->id);

    rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQL execution error: %s\n", sqlite3_errmsg(ctx->handle));
        sqlite3_finalize(stmt);
        return -1;
    }

    int changes = sqlite3_changes(ctx->handle);
    sqlite3_finalize(stmt);
    return changes;
}

void ledger_free_list(transaction_list *list) {
    if (!list) return;
    if (list->transactions) {
        free(list->transactions);
        list->transactions = NULL;
    }
    list->count = 0;
    list->total = 0;
}
