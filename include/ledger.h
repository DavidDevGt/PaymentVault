#ifndef LEDGER_H
#define LEDGER_H

#include <time.h>
#include "db.h"

/* Transaction types */
typedef enum {
    TX_INCOME,
    TX_EXPENSE,
    TX_ADJUSTMENT
} tx_type_t;

/* Transaction structure */
typedef struct {
    int id;
    time_t timestamp;
    double amount;
    char category[64];
    tx_type_t type;
    char description[256];
    int recurring_id;
    int is_deleted;
    time_t created_at;
    time_t updated_at;
} ledger_transaction;

/* Insert transaction into ledger */
int ledger_insert_transaction(db_context *ctx, const ledger_transaction *tx);

/* Get current balance */
double ledger_get_balance(db_context *ctx);

/* Get monthly summary for a given month (YYYY-MM) */
typedef struct {
    double total_income;
    double total_expense;
    double balance;
    int transaction_count;
} monthly_summary;

monthly_summary ledger_get_month_summary(db_context *ctx, const char *month);

/* List transactions with filtering */
typedef struct {
    ledger_transaction *transactions;
    int count;
    int total;
} transaction_list;

transaction_list ledger_list_transactions(db_context *ctx,
                                          const char *month,
                                          const char *category,
                                          int limit,
                                          int offset);

/* Update transaction (soft update) */
int ledger_update_transaction(db_context *ctx, const ledger_transaction *tx);

/* Delete transaction (soft delete) */
int ledger_delete_transaction(db_context *ctx, int tx_id);

/* Free transaction list */
void ledger_free_list(transaction_list *list);

#endif /* LEDGER_H */
