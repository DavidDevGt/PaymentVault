#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../include/db.h"
#include "../include/http.h"
#include "../include/json.h"

/* HTTP API Tests */

static void test_json_builder() {
    printf("Test: JSON builder... ");
    json_builder *jb = json_create(1024);
    assert(jb != NULL);

    json_start_object(jb);
    json_add_string(jb, "name", "John");
    json_add_number(jb, "age", 30);
    json_add_bool(jb, "active", 1);
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    assert(json_str != NULL);
    assert(strlen(json_str) > 0);

    json_free(jb);
    printf("✓\n");
}

static void test_json_parser() {
    printf("Test: JSON parser... ");
    const char *json_data = "{\"amount\": 500.50, \"category\": \"groceries\"}";
    json_parser *jp = json_parse_create(json_data, strlen(json_data));
    assert(jp != NULL);

    double amount = json_get_number_value(jp, "amount");
    assert(amount == 500.50);

    char *category = json_get_string_value(jp, "category");
    assert(category != NULL);
    assert(strcmp(category, "groceries") == 0);

    json_parse_free(jp);
    free(category);
    printf("✓\n");
}

static void test_api_health() {
    printf("Test: GET /api/v1/health... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    http_request req = {0};
    strcpy(req.method, "GET");
    strcpy(req.path, "/api/v1/health");
    req.query_string[0] = '\0';

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 200);
    assert(resp->body != NULL);
    assert(strstr(resp->body, "healthy") != NULL);

    http_free_response(resp);
    db_close(ctx);
    printf("✓\n");
}

static void test_api_get_balance() {
    printf("Test: GET /api/v1/balance... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Add some transactions */
    ledger_transaction tx = {
        .amount = 1000.0,
        .type = TX_INCOME,
        .recurring_id = 0,
    };
    strcpy(tx.category, "salary");
    strcpy(tx.description, "Test");
    ledger_insert_transaction(ctx, &tx);

    http_request req = {0};
    strcpy(req.method, "GET");
    strcpy(req.path, "/api/v1/balance");

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 200);
    assert(strstr(resp->body, "1000") != NULL);

    http_free_response(resp);
    db_close(ctx);
    printf("✓\n");
}

static void test_api_create_transaction() {
    printf("Test: POST /api/v1/transactions... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    http_request req = {0};
    strcpy(req.method, "POST");
    strcpy(req.path, "/api/v1/transactions");

    const char *body = "{\"amount\": -500.0, \"category\": \"groceries\", \"type\": \"expense\", \"description\": \"Test\"}";
    req.body = malloc(strlen(body) + 1);
    strcpy(req.body, body);
    req.body_length = strlen(body);

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 201);
    assert(resp->body != NULL);
    assert(strstr(resp->body, "groceries") != NULL);

    http_free_response(resp);
    http_free_request(&req);
    db_close(ctx);
    printf("✓\n");
}

static void test_api_list_transactions() {
    printf("Test: GET /api/v1/transactions... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    /* Add test data */
    for (int i = 0; i < 3; i++) {
        ledger_transaction tx = {
            .amount = -(100.0 * (i + 1)),
            .type = TX_EXPENSE,
            .recurring_id = 0,
        };
        strcpy(tx.category, "groceries");
        sprintf(tx.description, "Item %d", i);
        ledger_insert_transaction(ctx, &tx);
    }

    http_request req = {0};
    strcpy(req.method, "GET");
    strcpy(req.path, "/api/v1/transactions");
    strcpy(req.query_string, "limit=10&offset=0");

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 200);
    assert(strstr(resp->body, "groceries") != NULL);

    http_free_response(resp);
    db_close(ctx);
    printf("✓\n");
}

static void test_api_404_not_found() {
    printf("Test: 404 Not Found... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    http_request req = {0};
    strcpy(req.method, "GET");
    strcpy(req.path, "/api/v1/nonexistent");

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 404);

    http_free_response(resp);
    db_close(ctx);
    printf("✓\n");
}

static void test_api_bad_request() {
    printf("Test: 400 Bad Request (missing fields)... ");
    db_context *ctx = db_init(":memory:");
    assert(ctx != NULL);
    db_migrate(ctx);

    http_request req = {0};
    strcpy(req.method, "POST");
    strcpy(req.path, "/api/v1/transactions");

    const char *body = "{\"amount\": 500}";  /* Missing category and type */
    req.body = malloc(strlen(body) + 1);
    strcpy(req.body, body);
    req.body_length = strlen(body);

    http_response *resp = http_handle_request(ctx, &req);
    assert(resp != NULL);
    assert(resp->status_code == 400);

    http_free_response(resp);
    http_free_request(&req);
    db_close(ctx);
    printf("✓\n");
}

int main() {
    printf("\n=== HTTP API TESTS ===\n\n");

    test_json_builder();
    test_json_parser();
    test_api_health();
    test_api_get_balance();
    test_api_create_transaction();
    test_api_list_transactions();
    test_api_404_not_found();
    test_api_bad_request();

    printf("\n✓ All HTTP API tests passed!\n\n");
    return 0;
}
