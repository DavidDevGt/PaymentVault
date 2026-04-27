#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "export.h"
#include "ledger.h"
#include "json.h"

const char *export_csv_header(void) {
    return "ID,Date,Amount,Category,Type,Description\n";
}

char *export_csv(db_context *ctx, const char *month, const char *year) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return NULL;
    }

    /* Determine filter: month takes precedence */
    const char *filter_month = month;
    if (!filter_month && year) {
        /* If only year given, use it (all transactions in that year) */
        filter_month = year;
    }

    /* Get transactions */
    transaction_list list = ledger_list_transactions(ctx, filter_month, NULL, 1000, 0);

    /* Build CSV */
    size_t csv_size = 8192;
    char *csv = malloc(csv_size);
    if (!csv) return NULL;

    int pos = 0;

    /* Write header */
    const char *header = export_csv_header();
    pos += snprintf(csv + pos, csv_size - pos, "%s", header);

    /* Write rows */
    for (int i = 0; i < list.count; i++) {
        ledger_transaction *tx = &list.transactions[i];
        const char *type_str = tx->type == TX_INCOME ? "income" :
                               tx->type == TX_EXPENSE ? "expense" : "adjustment";

        /* Get date from timestamp */
        time_t ts = tx->timestamp;
        struct tm *tm_info = localtime(&ts);
        char date_str[32];
        strftime(date_str, sizeof(date_str), "%Y-%m-%d", tm_info);

        int needed = snprintf(NULL, 0,
            "%d,%s,%.2f,%s,%s,%s\n",
            tx->id, date_str, tx->amount, tx->category, type_str, tx->description) + 1;

        if (pos + needed >= csv_size) {
            csv_size *= 2;
            char *new_csv = realloc(csv, csv_size);
            if (!new_csv) {
                free(csv);
                ledger_free_list(&list);
                return NULL;
            }
            csv = new_csv;
        }

        pos += snprintf(csv + pos, csv_size - pos,
            "%d,%s,%.2f,%s,%s,%s\n",
            tx->id, date_str, tx->amount, tx->category, type_str, tx->description);
    }

    ledger_free_list(&list);
    return csv;
}

char *export_json(db_context *ctx, const char *month, const char *year) {
    if (!ctx || !ctx->handle) {
        fprintf(stderr, "Error: Invalid database context\n");
        return NULL;
    }

    /* Get transactions */
    const char *filter_month = month;
    if (!filter_month && year) {
        filter_month = year;
    }

    transaction_list list = ledger_list_transactions(ctx, filter_month, NULL, 1000, 0);

    /* Build JSON */
    json_builder *jb = json_create(16384);
    json_start_object(jb);

    json_add_string(jb, "month", month ? month : (year ? year : ""));
    json_add_integer(jb, "transaction_count", list.count);
    json_start_array(jb);

    for (int i = 0; i < list.count; i++) {
        ledger_transaction *tx = &list.transactions[i];
        const char *type_str = tx->type == TX_INCOME ? "income" :
                               tx->type == TX_EXPENSE ? "expense" : "adjustment";

        time_t ts = tx->timestamp;
        struct tm *tm_info = localtime(&ts);
        char date_str[32];
        strftime(date_str, sizeof(date_str), "%Y-%m-%dT%H:%M:%SZ", tm_info);

        json_start_object(jb);
        json_add_integer(jb, "id", tx->id);
        json_add_string(jb, "date", date_str);
        json_add_number(jb, "amount", tx->amount);
        json_add_string(jb, "category", tx->category);
        json_add_string(jb, "type", type_str);
        json_add_string(jb, "description", tx->description);
        json_end_object(jb);
    }

    json_end_array(jb);
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    char *result = malloc(strlen(json_str) + 1);
    strcpy(result, json_str);

    json_free(jb);
    ledger_free_list(&list);
    return result;
}

int export_csv_to_file(db_context *ctx, const char *month, const char *year,
                       const char *filepath) {
    if (!filepath) {
        fprintf(stderr, "Error: No filepath provided\n");
        return 1;
    }

    char *csv = export_csv(ctx, month, year);
    if (!csv) {
        fprintf(stderr, "Error: Failed to generate CSV\n");
        return 1;
    }

    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        fprintf(stderr, "Error: Failed to open file for writing: %s\n", filepath);
        free(csv);
        return 1;
    }

    size_t written = fwrite(csv, 1, strlen(csv), fp);
    fclose(fp);
    free(csv);

    if (written == 0) {
        fprintf(stderr, "Error: Failed to write CSV to file\n");
        return 1;
    }

    printf("CSV exported to: %s\n", filepath);
    return 0;
}

int export_json_to_file(db_context *ctx, const char *month, const char *year,
                        const char *filepath) {
    if (!filepath) {
        fprintf(stderr, "Error: No filepath provided\n");
        return 1;
    }

    char *json = export_json(ctx, month, year);
    if (!json) {
        fprintf(stderr, "Error: Failed to generate JSON\n");
        return 1;
    }

    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        fprintf(stderr, "Error: Failed to open file for writing: %s\n", filepath);
        free(json);
        return 1;
    }

    size_t written = fwrite(json, 1, strlen(json), fp);
    fclose(fp);
    free(json);

    if (written == 0) {
        fprintf(stderr, "Error: Failed to write JSON to file\n");
        return 1;
    }

    printf("JSON exported to: %s\n", filepath);
    return 0;
}
