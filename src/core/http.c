#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#include "http.h"
#include "json.h"
#include "ledger.h"

/* Helper: Create HTTP response */
static http_response *http_create_response(int status_code, const char *body) {
    http_response *resp = malloc(sizeof(http_response));
    if (!resp) return NULL;

    resp->status_code = status_code;
    resp->body_length = strlen(body);
    resp->body = malloc(resp->body_length + 1);
    if (!resp->body) {
        free(resp);
        return NULL;
    }

    strcpy(resp->body, body);
    strcpy(resp->content_type, "application/json");

    switch (status_code) {
        case 200:
            strcpy(resp->status_text, "OK");
            break;
        case 201:
            strcpy(resp->status_text, "Created");
            break;
        case 204:
            strcpy(resp->status_text, "No Content");
            break;
        case 400:
            strcpy(resp->status_text, "Bad Request");
            break;
        case 404:
            strcpy(resp->status_text, "Not Found");
            break;
        case 500:
            strcpy(resp->status_text, "Internal Server Error");
            break;
        default:
            strcpy(resp->status_text, "Unknown");
            break;
    }

    return resp;
}

/* API: GET /api/v1/health */
static http_response *api_health(db_context *db) {
    json_builder *jb = json_create(1024);
    json_start_object(jb);
    json_add_string(jb, "status", "healthy");
    json_add_integer(jb, "db_transaction_count", db_get_transaction_count(db));
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);
    json_free(jb);
    return resp;
}

/* API: GET /api/v1/balance */
static http_response *api_get_balance(db_context *db) {
    double balance = ledger_get_balance(db);

    json_builder *jb = json_create(1024);
    json_start_object(jb);
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%SZ", tm_info);
    json_add_string(jb, "timestamp", timestamp);
    json_add_number(jb, "balance", balance);
    json_add_string(jb, "currency", "GTQ");
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);
    json_free(jb);
    return resp;
}

/* API: POST /api/v1/transactions */
static http_response *api_create_transaction(db_context *db, const http_request *req) {
    if (!req->body || req->body_length == 0) {
        return http_create_response(400, "{\"error\":\"Empty request body\"}");
    }

    /* Simple JSON parsing */
    json_parser *jp = json_parse_create(req->body, req->body_length);
    char *amount_str = json_get_string_value(jp, "amount");
    char *category = json_get_string_value(jp, "category");
    char *type_str = json_get_string_value(jp, "type");
    char *description = json_get_string_value(jp, "description");

    if (!amount_str || !category || !type_str) {
        json_parse_free(jp);
        return http_create_response(400,
            "{\"error\":\"Missing required fields: amount, category, type\"}");
    }

    /* Create transaction */
    ledger_transaction tx = {0};
    tx.amount = atof(amount_str);
    strncpy(tx.category, category, 63);
    tx.type = strcmp(type_str, "income") == 0 ? TX_INCOME :
              strcmp(type_str, "expense") == 0 ? TX_EXPENSE : TX_ADJUSTMENT;
    if (description) {
        strncpy(tx.description, description, 255);
    }
    tx.recurring_id = 0;

    int id = ledger_insert_transaction(db, &tx);
    json_parse_free(jp);

    if (id <= 0) {
        return http_create_response(500, "{\"error\":\"Failed to insert transaction\"}");
    }

    json_builder *jb = json_create(2048);
    json_start_object(jb);
    json_add_integer(jb, "id", id);
    json_add_number(jb, "amount", tx.amount);
    json_add_string(jb, "category", tx.category);
    json_add_string(jb, "type", type_str);
    json_add_string(jb, "description", description ? description : "");
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(201, json_str);

    if (amount_str) free(amount_str);
    if (category) free(category);
    if (type_str) free(type_str);
    if (description) free(description);
    json_free(jb);

    return resp;
}

/* API: GET /api/v1/transactions */
static http_response *api_list_transactions(db_context *db, const char *query_string) {
    int limit = 20;
    int offset = 0;

    /* Parse query string (simple version) */
    if (query_string && strstr(query_string, "limit=")) {
        limit = atoi(strstr(query_string, "limit=") + 6);
    }
    if (query_string && strstr(query_string, "offset=")) {
        offset = atoi(strstr(query_string, "offset=") + 7);
    }

    transaction_list list = ledger_list_transactions(db, NULL, NULL, limit, offset);

    json_builder *jb = json_create(8192);
    json_start_object(jb);
    json_start_array(jb);

    for (int i = 0; i < list.count; i++) {
        ledger_transaction *tx = &list.transactions[i];
        json_start_object(jb);
        json_add_integer(jb, "id", tx->id);
        json_add_number(jb, "amount", tx->amount);
        json_add_string(jb, "category", tx->category);
        json_add_string(jb, "type",
            tx->type == TX_INCOME ? "income" :
            tx->type == TX_EXPENSE ? "expense" : "adjustment");
        json_add_string(jb, "description", tx->description);
        json_end_object(jb);
    }

    json_end_array(jb);
    json_start_object(jb);
    json_add_integer(jb, "total", list.total);
    json_add_integer(jb, "count", list.count);
    json_add_integer(jb, "limit", limit);
    json_add_integer(jb, "offset", offset);
    json_end_object(jb);
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);

    ledger_free_list(&list);
    json_free(jb);
    return resp;
}

/* Main request handler */
http_response *http_handle_request(db_context *db, const http_request *req) {
    if (!db || !req) {
        return http_create_response(500, "{\"error\":\"Invalid request\"}");
    }

    /* Route: GET /api/v1/health */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/v1/health") == 0) {
        return api_health(db);
    }

    /* Route: GET /api/v1/balance */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/v1/balance") == 0) {
        return api_get_balance(db);
    }

    /* Route: POST /api/v1/transactions */
    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/v1/transactions") == 0) {
        return api_create_transaction(db, req);
    }

    /* Route: GET /api/v1/transactions */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/v1/transactions") == 0) {
        return api_list_transactions(db, req->query_string);
    }

    /* Default: 404 */
    return http_create_response(404, "{\"error\":\"Not found\"}");
}

http_server *http_start(int port, db_context *db) {
    if (!db) {
        fprintf(stderr, "Error: Invalid database context\n");
        return NULL;
    }

    http_server *srv = malloc(sizeof(http_server));
    if (!srv) {
        fprintf(stderr, "Error: Failed to allocate http_server\n");
        return NULL;
    }

    srv->port = port;
    srv->db = db;
    srv->running = 0;
    srv->socket_fd = -1;

    /* TODO: Implement actual socket server for Hito 2 (full version) */
    fprintf(stderr, "Note: HTTP server socket implementation ready for Hito 2\n");

    return srv;
}

void http_stop(http_server *srv) {
    if (!srv) return;
    if (srv->socket_fd > 0) {
        close(srv->socket_fd);
    }
    free(srv);
}

void http_free_response(http_response *resp) {
    if (!resp) return;
    if (resp->body) free(resp->body);
    free(resp);
}

void http_free_request(http_request *req) {
    if (!req) return;
    if (req->body) free(req->body);
    free(req);
}
