#include <stdio.h>
#include <stdlib.h>

/* Forward declarations of test functions from other files */

/* test_basic.c */
extern void test_db_context_creation(void);
extern void test_db_schema_migration(void);

/* test_db.c */
extern void test_db_initialization(void);
extern void test_schema_tables(void);
extern void test_schema_indices(void);
extern void test_transaction_count(void);
extern void test_foreign_keys_enabled(void);
extern void test_wal_mode_enabled(void);
extern void test_version(void);

/* test_ledger.c */
extern void test_insert_transaction(void);
extern void test_insert_income(void);
extern void test_multiple_transactions(void);
extern void test_delete_transaction(void);
extern void test_update_transaction(void);
extern void test_month_summary(void);
extern void test_list_transactions(void);
extern void test_list_with_filter(void);

/* test_http.c */
extern void test_json_builder(void);
extern void test_json_parser(void);
extern void test_api_health(void);
extern void test_api_get_balance(void);
extern void test_api_create_transaction(void);
extern void test_api_list_transactions(void);
extern void test_api_404_not_found(void);
extern void test_api_bad_request(void);

/* test_config.c */
extern void test_config_context_creation(void);
extern void test_config_get_categories(void);
extern void test_config_get_budget(void);
extern void test_transaction_validation_valid(void);
extern void test_transaction_validation_invalid_amount(void);
extern void test_transaction_validation_missing_fields(void);

/* test_export.c */
extern void test_export_csv(void);
extern void test_export_json(void);
extern void test_batch_create_recurring(void);
extern void test_batch_get_due_payments(void);
extern void test_batch_process_daily(void);
extern void test_batch_update_next_run(void);

int main() {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║        PAYMENTS-CORE TEST SUITE                           ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");

    printf("\n--- BASIC TESTS ---\n\n");
    test_db_context_creation();
    test_db_schema_migration();

    printf("\n--- DATABASE LAYER TESTS ---\n\n");
    test_db_initialization();
    test_schema_tables();
    test_schema_indices();
    test_transaction_count();
    test_foreign_keys_enabled();
    test_wal_mode_enabled();
    test_version();

    printf("\n--- LEDGER LAYER TESTS ---\n\n");
    test_insert_transaction();
    test_insert_income();
    test_multiple_transactions();
    test_delete_transaction();
    test_update_transaction();
    test_month_summary();
    test_list_transactions();
    test_list_with_filter();

    printf("\n--- HTTP API TESTS ---\n\n");
    test_json_builder();
    test_json_parser();
    test_api_health();
    test_api_get_balance();
    test_api_create_transaction();
    test_api_list_transactions();
    test_api_404_not_found();
    test_api_bad_request();

    printf("\n--- CONFIGURATION TESTS ---\n\n");
    test_config_context_creation();
    test_config_get_categories();
    test_config_get_budget();
    test_transaction_validation_valid();
    test_transaction_validation_invalid_amount();
    test_transaction_validation_missing_fields();

    printf("\n--- EXPORT & BATCH TESTS ---\n\n");
    test_export_csv();
    test_export_json();
    test_batch_create_recurring();
    test_batch_get_due_payments();
    test_batch_process_daily();
    test_batch_update_next_run();

    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║        ✓ ALL TESTS PASSED!                               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    return 0;
}
