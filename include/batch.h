#ifndef BATCH_H
#define BATCH_H

#include "db.h"

/* Recurring payment structure */
typedef struct {
    int id;
    char category[64];
    double amount;
    char description[256];
    char frequency[32];  /* daily, weekly, biweekly, monthly, quarterly, yearly */
    int day_of_month;
    char next_run[32];   /* YYYY-MM-DD */
    int enabled;
} recurring_payment;

/* Create a recurring payment */
int batch_create_recurring(db_context *ctx, const recurring_payment *payment);

/* Get recurring payments scheduled for today/soon */
typedef struct {
    recurring_payment *payments;
    int count;
} recurring_list;

recurring_list batch_get_due_payments(db_context *ctx);

/* Process all due recurring payments
 * Returns: number of transactions created */
int batch_process_daily(db_context *ctx);

/* Update next run date for a recurring payment */
int batch_update_next_run(db_context *ctx, int recurring_id, const char *frequency);

/* Free recurring list */
void batch_free_list(recurring_list *list);

#endif /* BATCH_H */
