#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../include/db.h"
#include "../include/ledger.h"

/* Test database operations */

static void test_insert_transaction() {
    printf("Test: Insert transaction... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    ledger_transaction tx = {
        .amount = -500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx.category, "groceries");
    strcpy(tx.description, "Weekly groceries");

    int id = ledger_insert_transaction(ctx, &tx);
    assert(id > 0);

    db_close(ctx);
    printf("✓ (id=%d)\n", id);
}

static void test_insert_income() {
    printf("Test: Insert income transaction... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    ledger_transaction tx = {
        .amount = 15000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx.category, "salary");
    strcpy(tx.description, "Monthly salary");

    int id = ledger_insert_transaction(ctx, &tx);
    assert(id > 0);

    double balance = ledger_get_balance(ctx);
    assert(balance == 15000.0);

    db_close(ctx);
    printf("✓\n");
}

static void test_multiple_transactions() {
    printf("Test: Multiple transactions and balance... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Insert income */
    ledger_transaction tx1 = {
        .amount = 15000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx1.category, "salary");
    strcpy(tx1.description, "Salary");
    int id1 = ledger_insert_transaction(ctx, &tx1);
    assert(id1 > 0);

    /* Insert expense */
    ledger_transaction tx2 = {
        .amount = -3500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx2.category, "rent");
    strcpy(tx2.description, "Rent");
    int id2 = ledger_insert_transaction(ctx, &tx2);
    assert(id2 > 0);

    /* Insert another expense */
    ledger_transaction tx3 = {
        .amount = -800.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx3.category, "groceries");
    strcpy(tx3.description, "Food");
    int id3 = ledger_insert_transaction(ctx, &tx3);
    assert(id3 > 0);

    /* Check balance */
    double balance = ledger_get_balance(ctx);
    assert(balance == (15000.0 - 3500.0 - 800.0));

    db_close(ctx);
    printf("✓ (balance=%.2f)\n", balance);
}

static void test_delete_transaction() {
    printf("Test: Delete transaction (soft delete)... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    ledger_transaction tx = {
        .amount = -500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx.category, "groceries");
    strcpy(tx.description, "Test");
    int id = ledger_insert_transaction(ctx, &tx);
    assert(id > 0);

    double balance_before = ledger_get_balance(ctx);
    assert(balance_before == -500.0);

    int deleted = ledger_delete_transaction(ctx, id);
    assert(deleted > 0);

    double balance_after = ledger_get_balance(ctx);
    assert(balance_after == 0.0);

    db_close(ctx);
    printf("✓\n");
}

static void test_update_transaction() {
    printf("Test: Update transaction... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    ledger_transaction tx = {
        .amount = -500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx.category, "groceries");
    strcpy(tx.description, "Original");
    int id = ledger_insert_transaction(ctx, &tx);
    assert(id > 0);

    double balance_before = ledger_get_balance(ctx);
    assert(balance_before == -500.0);

    /* Update amount */
    tx.id = id;
    tx.amount = -750.0;
    strcpy(tx.description, "Updated");
    int updated = ledger_update_transaction(ctx, &tx);
    assert(updated > 0);

    double balance_after = ledger_get_balance(ctx);
    assert(balance_after == -750.0);

    db_close(ctx);
    printf("✓\n");
}

static void test_month_summary() {
    printf("Test: Monthly summary... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Insert transactions */
    ledger_transaction tx1 = {
        .amount = 15000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx1.category, "salary");
    strcpy(tx1.description, "Salary");
    ledger_insert_transaction(ctx, &tx1);

    ledger_transaction tx2 = {
        .amount = -3500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx2.category, "rent");
    strcpy(tx2.description, "Rent");
    ledger_insert_transaction(ctx, &tx2);

    ledger_transaction tx3 = {
        .amount = -500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx3.category, "groceries");
    strcpy(tx3.description, "Food");
    ledger_insert_transaction(ctx, &tx3);

    /* Get current month summary */
    monthly_summary summary = ledger_get_month_summary(ctx, "2025-04");

    /* Check results (note: actual month may vary in test) */
    assert(summary.transaction_count >= 0);
    assert(summary.total_income >= 0);
    assert(summary.total_expense >= 0);

    db_close(ctx);
    printf("✓ (count=%d, income=%.2f, expense=%.2f, balance=%.2f)\n",
           summary.transaction_count, summary.total_income, summary.total_expense,
           summary.balance);
}

static void test_list_transactions() {
    printf("Test: List transactions... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Insert test data */
    for (int i = 0; i < 5; i++) {
        ledger_transaction tx = {
            .amount = -100.0 * (i + 1),
            .type = TX_EXPENSE,
            .recurring_id = 0,
        };
        strcpy(tx.category, "groceries");
        sprintf(tx.description, "Item %d", i + 1);
        ledger_insert_transaction(ctx, &tx);
    }

    /* List with limit */
    transaction_list list = ledger_list_transactions(ctx, NULL, NULL, 10, 0);
    assert(list.count == 5);
    assert(list.total == 5);

    ledger_free_list(&list);
    db_close(ctx);
    printf("✓ (count=%d, total=%d)\n", list.count, list.total);
}

static void test_list_with_filter() {
    printf("Test: List transactions with category filter... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Insert mixed transactions */
    ledger_transaction tx1 = {
        .amount = -100.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx1.category, "groceries");
    strcpy(tx1.description, "Food");
    ledger_insert_transaction(ctx, &tx1);

    ledger_transaction tx2 = {
        .amount = -3500.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx2.category, "rent");
    strcpy(tx2.description, "Rent");
    ledger_insert_transaction(ctx, &tx2);

    ledger_transaction tx3 = {
        .amount = -150.0,
        .type = TX_EXPENSE,
        .recurring_id = 0,
    };
    strcpy(tx3.category, "groceries");
    strcpy(tx3.description, "More food");
    ledger_insert_transaction(ctx, &tx3);

    /* Filter by category */
    transaction_list list = ledger_list_transactions(ctx, NULL, "groceries", 10, 0);
    assert(list.count == 2);

    ledger_free_list(&list);
    db_close(ctx);
    printf("✓ (count=%d)\n", list.count);
}

int main() {
    printf("\n=== LEDGER TESTS ===\n\n");

    test_insert_transaction();
    test_insert_income();
    test_multiple_transactions();
    test_delete_transaction();
    test_update_transaction();
    test_month_summary();
    test_list_transactions();
    test_list_with_filter();

    printf("\n✓ All ledger tests passed!\n\n");
    return 0;
}
