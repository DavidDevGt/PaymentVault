#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sqlite3.h>

#include "batch.h"
#include "ledger.h"

int batch_create_recurring(db_context *ctx, const recurring_payment *payment) {
    if (!ctx || !ctx->handle || !payment) {
        fprintf(stderr, "Error: Invalid parameters for batch_create_recurring\n");
        return -1;
    }

    sqlite3_stmt *stmt;
    const char *query =
        "INSERT INTO recurring_payments (category, amount, description, frequency, day_of_month, next_run, enabled) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return -1;
    }

    sqlite3_bind_text(stmt, 1, payment->category, -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 2, payment->amount);
    sqlite3_bind_text(stmt, 3, payment->description, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, payment->frequency, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, payment->day_of_month);
    sqlite3_bind_text(stmt, 6, payment->next_run, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 7, payment->enabled);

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

recurring_list batch_get_due_payments(db_context *ctx) {
    recurring_list list = {NULL, 0};

    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return list;
    }

    sqlite3_stmt *stmt;
    const char *query =
        "SELECT id, category, amount, description, frequency, day_of_month, next_run, enabled "
        "FROM recurring_payments "
        "WHERE enabled = 1 AND next_run <= date('now') "
        "ORDER BY next_run;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return list;
    }

    /* First, count the results */
    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        count++;
    }

    sqlite3_finalize(stmt);

    if (count == 0) {
        return list;
    }

    /* Allocate space for results */
    list.payments = malloc(count * sizeof(recurring_payment));
    if (!list.payments) {
        fprintf(stderr, "Error: Failed to allocate memory\n");
        return list;
    }

    /* Re-query and populate results */
    rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        free(list.payments);
        list.payments = NULL;
        return list;
    }

    list.count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && list.count < count) {
        recurring_payment *p = &list.payments[list.count++];
        p->id = sqlite3_column_int(stmt, 0);
        strncpy(p->category, (const char *)sqlite3_column_text(stmt, 1), 63);
        p->amount = sqlite3_column_double(stmt, 2);
        strncpy(p->description, (const char *)sqlite3_column_text(stmt, 3), 255);
        strncpy(p->frequency, (const char *)sqlite3_column_text(stmt, 4), 31);
        p->day_of_month = sqlite3_column_int(stmt, 5);
        strncpy(p->next_run, (const char *)sqlite3_column_text(stmt, 6), 31);
        p->enabled = sqlite3_column_int(stmt, 7);
    }

    sqlite3_finalize(stmt);
    return list;
}

/* Helper: Calculate next run date based on frequency */
static void calculate_next_run(recurring_payment *p, char *next_run_buffer, size_t buffer_size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (strcmp(p->frequency, "daily") == 0) {
        tm_info->tm_mday++;
    } else if (strcmp(p->frequency, "weekly") == 0) {
        tm_info->tm_mday += 7;
    } else if (strcmp(p->frequency, "biweekly") == 0) {
        tm_info->tm_mday += 14;
    } else if (strcmp(p->frequency, "monthly") == 0) {
        tm_info->tm_mon++;
        if (p->day_of_month > 0) {
            tm_info->tm_mday = p->day_of_month;
        }
    } else if (strcmp(p->frequency, "quarterly") == 0) {
        tm_info->tm_mon += 3;
    } else if (strcmp(p->frequency, "yearly") == 0) {
        tm_info->tm_year++;
    }

    mktime(tm_info);
    strftime(next_run_buffer, buffer_size, "%Y-%m-%d", tm_info);
}

int batch_process_daily(db_context *ctx) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return 0;
    }

    recurring_list list = batch_get_due_payments(ctx);
    int created = 0;

    for (int i = 0; i < list.count; i++) {
        recurring_payment *p = &list.payments[i];

        /* Create transaction for this recurring payment */
        ledger_transaction tx = {0};
        tx.amount = p->amount;
        strncpy(tx.category, p->category, 63);
        tx.type = p->amount > 0 ? TX_INCOME : TX_EXPENSE;
        strncpy(tx.description, p->description, 255);
        tx.recurring_id = p->id;

        int tx_id = ledger_insert_transaction(ctx, &tx);
        if (tx_id > 0) {
            created++;
            fprintf(stderr, "Created transaction #%d from recurring payment #%d\n", tx_id, p->id);

            /* Update next run date using frequency */
            batch_update_next_run(ctx, p->id, p->frequency);
        } else {
            fprintf(stderr, "Error: Failed to create transaction from recurring payment #%d\n", p->id);
        }
    }

    batch_free_list(&list);
    return created;
}

int batch_update_next_run(db_context *ctx, int recurring_id, const char *frequency) {
    if (!ctx || !ctx->handle || recurring_id <= 0 || !frequency) {
        fprintf(stderr, "Error: Invalid parameters for batch_update_next_run\n");
        return -1;
    }

    /* Calculate next run date based on frequency */
    time_t now = time(NULL);
    struct tm tm_info = *localtime(&now);

    if (strcmp(frequency, "daily") == 0) {
        tm_info.tm_mday++;
    } else if (strcmp(frequency, "weekly") == 0) {
        tm_info.tm_mday += 7;
    } else if (strcmp(frequency, "biweekly") == 0) {
        tm_info.tm_mday += 14;
    } else if (strcmp(frequency, "monthly") == 0) {
        tm_info.tm_mon++;
    } else if (strcmp(frequency, "quarterly") == 0) {
        tm_info.tm_mon += 3;
    } else if (strcmp(frequency, "yearly") == 0) {
        tm_info.tm_year++;
    }

    mktime(&tm_info);
    char next_date[32];
    strftime(next_date, sizeof(next_date), "%Y-%m-%d", &tm_info);

    sqlite3_stmt *stmt;
    const char *query = "UPDATE recurring_payments SET next_run = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?;";

    int rc = sqlite3_prepare_v2(ctx->handle, query, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", sqlite3_errmsg(ctx->handle));
        return -1;
    }

    sqlite3_bind_text(stmt, 1, next_date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, recurring_id);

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

void batch_free_list(recurring_list *list) {
    if (!list) return;
    if (list->payments) {
        free(list->payments);
        list->payments = NULL;
    }
    list->count = 0;
}
