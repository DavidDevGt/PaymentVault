#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../include/db.h"
#include "../include/ledger.h"
#include "../include/export.h"
#include "../include/batch.h"

/* Export and Batch Tests */

static void test_export_csv() {
    printf("Test: Export CSV... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Add test data */
    ledger_transaction tx1 = {
        .amount = 15000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx1.category, "salary");
    strcpy(tx1.description, "Monthly salary");
    ledger_insert_transaction(ctx, &tx1);

    ledger_transaction tx2 = {
        .amount = -500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx2.category, "groceries");
    strcpy(tx2.description, "Food");
    ledger_insert_transaction(ctx, &tx2);

    /* Export CSV */
    char *csv = export_csv(ctx, NULL, NULL);
    assert(csv != NULL);
    assert(strstr(csv, "ID,Date") != NULL);  /* Header */
    assert(strstr(csv, "salary") != NULL);
    assert(strstr(csv, "groceries") != NULL);

    free(csv);
    db_close(ctx);
    printf("✓\n");
}

static void test_export_json() {
    printf("Test: Export JSON... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Add test data */
    ledger_transaction tx1 = {
        .amount = 15000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx1.category, "salary");
    strcpy(tx1.description, "Salary");
    ledger_insert_transaction(ctx, &tx1);

    ledger_transaction tx2 = {
        .amount = -300.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx2.category, "utilities");
    strcpy(tx2.description, "Water bill");
    ledger_insert_transaction(ctx, &tx2);

    /* Export JSON */
    char *json = export_json(ctx, NULL, NULL);
    assert(json != NULL);
    assert(json[0] == '{');
    assert(strstr(json, "salary") != NULL);
    assert(strstr(json, "transaction_count") != NULL);

    free(json);
    db_close(ctx);
    printf("✓\n");
}

static void test_batch_create_recurring() {
    printf("Test: Create recurring payment... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    recurring_payment payment = {0};
    strcpy(payment.category, "salary");
    payment.amount = 15000.0;
    strcpy(payment.description, "Monthly salary");
    strcpy(payment.frequency, "monthly");
    payment.day_of_month = 30;
    strcpy(payment.next_run, "2025-05-30");
    payment.enabled = 1;

    int id = batch_create_recurring(ctx, &payment);
    assert(id > 0);

    db_close(ctx);
    printf("✓ (id=%d)\n", id);
}

static void test_batch_get_due_payments() {
    printf("Test: Get due recurring payments... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Create a recurring payment */
    recurring_payment payment = {0};
    strcpy(payment.category, "salary");
    payment.amount = 15000.0;
    strcpy(payment.description, "Salary");
    strcpy(payment.frequency, "monthly");
    payment.day_of_month = 30;
    strcpy(payment.next_run, "2020-01-01");  /* Past date so it's due */
    payment.enabled = 1;

    int id = batch_create_recurring(ctx, &payment);
    assert(id > 0);

    /* Get due payments */
    recurring_list list = batch_get_due_payments(ctx);
    assert(list.count >= 1);

    batch_free_list(&list);
    db_close(ctx);
    printf("✓\n");
}

static void test_batch_process_daily() {
    printf("Test: Process daily batch (recurring payments)... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Create a recurring payment */
    recurring_payment payment = {0};
    strcpy(payment.category, "salary");
    payment.amount = 15000.0;
    strcpy(payment.description, "Salary");
    strcpy(payment.frequency, "monthly");
    payment.day_of_month = 30;
    strcpy(payment.next_run, "2020-01-01");  /* Due */
    payment.enabled = 1;

    int recurring_id = batch_create_recurring(ctx, &payment);
    assert(recurring_id > 0);

    int initial_count = db_get_transaction_count(ctx);

    /* Process daily batch */
    int created = batch_process_daily(ctx);
    assert(created > 0);

    int final_count = db_get_transaction_count(ctx);
    assert(final_count > initial_count);

    db_close(ctx);
    printf("✓ (created=%d)\n", created);
}

static void test_batch_update_next_run() {
    printf("Test: Update next run date... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Create a recurring payment */
    recurring_payment payment = {0};
    strcpy(payment.category, "rent");
    payment.amount = -3500.0;
    strcpy(payment.description, "Rent");
    strcpy(payment.frequency, "monthly");
    payment.day_of_month = 30;
    strcpy(payment.next_run, "2025-05-30");
    payment.enabled = 1;

    int id = batch_create_recurring(ctx, &payment);
    assert(id > 0);

    /* Update next run */
    int updated = batch_update_next_run(ctx, id, "2025-06-30");
    assert(updated > 0);

    db_close(ctx);
    printf("✓\n");
}

int main() {
    printf("\n=== EXPORT & BATCH TESTS ===\n\n");

    test_export_csv();
    test_export_json();
    test_batch_create_recurring();
    test_batch_get_due_payments();
    test_batch_process_daily();
    test_batch_update_next_run();

    printf("\n✓ All export & batch tests passed!\n\n");
    return 0;
}
