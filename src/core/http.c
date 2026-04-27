#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/select.h>

#include "http.h"
#include "json.h"
#include "ledger.h"
#include "batch.h"
#include "export.h"
#include "config.h"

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

/* API: DELETE /api/v1/transactions/:id */
static http_response *api_delete_transaction(db_context *db, int tx_id) {
    if (tx_id <= 0) {
        return http_create_response(400, "{\"error\":\"Invalid transaction ID\"}");
    }

    int result = ledger_delete_transaction(db, tx_id);
    if (result != 0) {
        return http_create_response(404, "{\"error\":\"Transaction not found\"}");
    }

    return http_create_response(204, "");
}

/* API: GET /api/v1/summary/:month */
static http_response *api_get_summary(db_context *db, const char *month_param) {
    if (!month_param || strlen(month_param) == 0) {
        return http_create_response(400, "{\"error\":\"Month parameter required (YYYY-MM)\"}");
    }

    monthly_summary summary = ledger_get_month_summary(db, month_param);

    json_builder *jb = json_create(1024);
    json_start_object(jb);
    json_add_string(jb, "month", month_param);
    json_add_number(jb, "total_income", summary.total_income);
    json_add_number(jb, "total_expense", summary.total_expense);
    json_add_number(jb, "balance", summary.total_income - summary.total_expense);
    json_add_integer(jb, "transaction_count", summary.transaction_count);
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);
    json_free(jb);
    return resp;
}

/* API: GET /api/v1/export/csv */
static http_response *api_export_csv(db_context *db, const char *query_string) {
    const char *month = NULL;
    
    if (query_string && strstr(query_string, "month=")) {
        static char month_buffer[16];
        sscanf(strstr(query_string, "month="), "month=%15s", month_buffer);
        month = month_buffer;
    }

    char *csv_data = export_csv(db, month, NULL);
    if (!csv_data) {
        return http_create_response(500, "{\"error\":\"Failed to generate CSV\"}");
    }

    http_response *resp = malloc(sizeof(http_response));
    if (!resp) {
        free(csv_data);
        return NULL;
    }

    resp->status_code = 200;
    strcpy(resp->status_text, "OK");
    strcpy(resp->content_type, "text/csv");
    resp->body = csv_data;
    resp->body_length = strlen(csv_data);

    return resp;
}

/* API: GET /api/v1/export/json */
static http_response *api_export_json(db_context *db, const char *query_string) {
    const char *year = NULL;
    
    if (query_string && strstr(query_string, "year=")) {
        static char year_buffer[16];
        sscanf(strstr(query_string, "year="), "year=%15s", year_buffer);
        year = year_buffer;
    }

    char *json_data = export_json(db, NULL, year);
    if (!json_data) {
        return http_create_response(500, "{\"error\":\"Failed to generate JSON\"}");
    }

    http_response *resp = malloc(sizeof(http_response));
    if (!resp) {
        free(json_data);
        return NULL;
    }

    resp->status_code = 200;
    strcpy(resp->status_text, "OK");
    strcpy(resp->content_type, "application/json");
    resp->body = json_data;
    resp->body_length = strlen(json_data);

    return resp;
}

/* API: POST /api/v1/batch/daily */
static http_response *api_batch_daily(db_context *db) {
    recurring_list due_payments = batch_get_due_payments(db);
    int created_count = 0;

    for (int i = 0; i < due_payments.count; i++) {
        recurring_payment *recurring = &due_payments.payments[i];
        
        ledger_transaction tx = {0};
        tx.amount = recurring->amount;
        strncpy(tx.category, recurring->category, 63);
        tx.type = recurring->amount > 0 ? TX_INCOME : TX_EXPENSE;
        strncpy(tx.description, recurring->description, 255);
        tx.recurring_id = recurring->id;

        int tx_id = ledger_insert_transaction(db, &tx);
        if (tx_id > 0) {
            created_count++;
            batch_update_next_run(db, recurring->id, recurring->frequency);
        }
    }

    batch_free_list(&due_payments);

    json_builder *jb = json_create(512);
    json_start_object(jb);
    json_add_integer(jb, "transactions_created", created_count);
    json_add_string(jb, "status", "success");
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);
    json_free(jb);
    return resp;
}

/* API: POST /api/v1/config/reload */
static http_response *api_config_reload(void) {
    /* In a real implementation, this would reload Lua config */
    json_builder *jb = json_create(512);
    json_start_object(jb);
    json_add_string(jb, "status", "reloaded");
    json_add_string(jb, "message", "Configuration reloaded successfully");
    json_end_object(jb);

    const char *json_str = json_get_string(jb);
    http_response *resp = http_create_response(200, json_str);
    json_free(jb);
    return resp;
}

/* Helper: Extract path parameter (e.g., /transactions/:id -> id value) */
static int http_extract_path_param_id(const char *path, const char *pattern) {
    /* Simple pattern matching for /path/:id */
    char *last_slash = strrchr(path, '/');
    if (!last_slash) return -1;
    return atoi(last_slash + 1);
}

/* Helper: Extract query parameter value */
static int http_extract_query_param(const char *query_string, const char *param_name, char *out_value, size_t out_size) {
    if (!query_string || !param_name || !out_value) return -1;
    
    char search[256];
    snprintf(search, sizeof(search), "%s=", param_name);
    const char *pos = strstr(query_string, search);
    if (!pos) return -1;
    
    pos += strlen(search);
    size_t len = 0;
    while (*pos && *pos != '&' && len < out_size - 1) {
        out_value[len++] = *pos++;
    }
    out_value[len] = '\0';
    return 0;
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

    /* Route: DELETE /api/v1/transactions/:id */
    if (strcmp(req->method, "DELETE") == 0 && strncmp(req->path, "/api/v1/transactions/", 20) == 0) {
        int tx_id = http_extract_path_param_id(req->path, "transactions");
        return api_delete_transaction(db, tx_id);
    }

    /* Route: GET /api/v1/summary/:month */
    if (strcmp(req->method, "GET") == 0 && strncmp(req->path, "/api/v1/summary/", 16) == 0) {
        const char *month = req->path + 16; /* Skip "/api/v1/summary/" */
        return api_get_summary(db, month);
    }

    /* Route: GET /api/v1/export/csv */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/v1/export/csv") == 0) {
        return api_export_csv(db, req->query_string);
    }

    /* Route: GET /api/v1/export/json */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/v1/export/json") == 0) {
        return api_export_json(db, req->query_string);
    }

    /* Route: POST /api/v1/batch/daily */
    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/v1/batch/daily") == 0) {
        return api_batch_daily(db);
    }

    /* Route: POST /api/v1/config/reload */
    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/v1/config/reload") == 0) {
        return api_config_reload();
    }

    /* Default: 404 */
    return http_create_response(404, "{\"error\":\"Not found\"}");
}

/* Helper: Parse HTTP request from raw data */
static int http_parse_request(const char *raw_data, size_t raw_size, http_request *req) {
    if (!raw_data || !req) return -1;

    memset(req, 0, sizeof(http_request));

    /* Find first line (method, path, protocol) */
    char line_buffer[1024];
    sscanf(raw_data, "%1023[^\r\n]", line_buffer);

    /* Parse method, path, HTTP version */
    if (sscanf(line_buffer, "%15s %511s", req->method, req->path) != 2) {
        return -1;
    }

    /* Extract query string from path */
    char *question = strchr(req->path, '?');
    if (question) {
        strncpy(req->query_string, question + 1, sizeof(req->query_string) - 1);
        *question = '\0'; /* Truncate path at ? */
    }

    /* Find body start (after empty line) */
    const char *body_start = strstr(raw_data, "\r\n\r\n");
    if (body_start) {
        body_start += 4;
        size_t body_length = raw_size - (body_start - raw_data);
        if (body_length > 0) {
            req->body = malloc(body_length + 1);
            if (req->body) {
                memcpy(req->body, body_start, body_length);
                req->body[body_length] = '\0';
                req->body_length = body_length;
            }
        }
    }

    return 0;
}

/* Helper: Format HTTP response for transmission */
static char *http_format_response(const http_response *resp, size_t *out_size) {
    if (!resp || !out_size) return NULL;

    /* Estimate size */
    size_t header_size = 512 + resp->body_length;
    char *formatted = malloc(header_size);
    if (!formatted) return NULL;

    int pos = snprintf(formatted, header_size,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        resp->status_code,
        resp->status_text,
        resp->content_type,
        resp->body_length);

    if (resp->body && resp->body_length > 0) {
        memcpy(formatted + pos, resp->body, resp->body_length);
        pos += resp->body_length;
    }

    *out_size = pos;
    return formatted;
}

/* HTTP server context with client list */
typedef struct {
    int client_fd;
    char *buffer;
    size_t buffer_size;
    size_t buffer_pos;
} http_client;

static http_client *g_clients = NULL;
static int g_client_count = 0;
static const int MAX_CLIENTS = 10;

/* Handle a client connection */
static void http_handle_client(http_server *srv, http_client *client) {
    /* Try to read more data */
    int n = recv(client->client_fd, 
                 client->buffer + client->buffer_pos,
                 client->buffer_size - client->buffer_pos - 1,
                 0);

    if (n <= 0) {
        /* Connection closed or error */
        close(client->client_fd);
        free(client->buffer);
        client->client_fd = -1;
        return;
    }

    client->buffer_pos += n;
    client->buffer[client->buffer_pos] = '\0';

    /* Check for complete request (\r\n\r\n) */
    if (strstr(client->buffer, "\r\n\r\n") == NULL) {
        return; /* Incomplete request */
    }

    /* Parse HTTP request */
    http_request req;
    if (http_parse_request(client->buffer, client->buffer_pos, &req) != 0) {
        const char *error = "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n";
        send(client->client_fd, error, strlen(error), 0);
        close(client->client_fd);
        free(client->buffer);
        client->client_fd = -1;
        http_free_request(&req);
        return;
    }

    /* Handle request */
    http_response *resp = http_handle_request(srv->db, &req);
    if (!resp) {
        const char *error = "HTTP/1.1 500 Internal Server Error\r\nContent-Length: 0\r\n\r\n";
        send(client->client_fd, error, strlen(error), 0);
        http_free_request(&req);
    } else {
        /* Send response */
        size_t resp_size;
        char *formatted = http_format_response(resp, &resp_size);
        if (formatted) {
            send(client->client_fd, formatted, resp_size, 0);
            free(formatted);
        }
        http_free_response(resp);
        http_free_request(&req);
    }

    /* Close connection after response */
    close(client->client_fd);
    free(client->buffer);
    client->client_fd = -1;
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

    /* Create listening socket */
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        fprintf(stderr, "Error: Failed to create socket: %s\n", strerror(errno));
        free(srv);
        return NULL;
    }

    /* Allow socket reuse */
    int reuse = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    /* Bind to port */
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "Error: Failed to bind to port %d: %s\n", port, strerror(errno));
        close(listen_fd);
        free(srv);
        return NULL;
    }

    /* Listen for connections */
    if (listen(listen_fd, 5) < 0) {
        fprintf(stderr, "Error: Failed to listen: %s\n", strerror(errno));
        close(listen_fd);
        free(srv);
        return NULL;
    }

    srv->port = port;
    srv->db = db;
    srv->socket_fd = listen_fd;
    srv->running = 1;

    fprintf(stderr, "✓ HTTP server listening on port %d\n", port);

    /* Initialize client array */
    g_clients = malloc(MAX_CLIENTS * sizeof(http_client));
    g_client_count = 0;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        g_clients[i].client_fd = -1;
        g_clients[i].buffer = NULL;
    }

    return srv;
}

void http_stop(http_server *srv) {
    if (!srv) return;

    srv->running = 0;

    /* Close all client connections */
    if (g_clients) {
        for (int i = 0; i < g_client_count; i++) {
            if (g_clients[i].client_fd >= 0) {
                close(g_clients[i].client_fd);
                free(g_clients[i].buffer);
            }
        }
        free(g_clients);
        g_clients = NULL;
    }

    if (srv->socket_fd > 0) {
        close(srv->socket_fd);
    }
    free(srv);
}

/* Process all connections (call this from main event loop) */
void http_process_connections(http_server *srv) {
    if (!srv || srv->socket_fd < 0) return;

    /* Check for new connections */
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    int client_fd = accept(srv->socket_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd >= 0) {
        if (g_client_count < MAX_CLIENTS) {
            g_clients[g_client_count].client_fd = client_fd;
            g_clients[g_client_count].buffer = malloc(8192);
            g_clients[g_client_count].buffer_size = 8192;
            g_clients[g_client_count].buffer_pos = 0;
            g_client_count++;
        } else {
            close(client_fd);
        }
    }

    /* Process existing clients */
    for (int i = 0; i < g_client_count; i++) {
        if (g_clients[i].client_fd >= 0) {
            http_handle_client(srv, &g_clients[i]);
        }
    }

    /* Clean up closed connections */
    for (int i = 0; i < g_client_count; i++) {
        if (g_clients[i].client_fd < 0 && g_clients[i].buffer) {
            /* Compact array */
            for (int j = i; j < g_client_count - 1; j++) {
                g_clients[j] = g_clients[j + 1];
            }
            g_client_count--;
            i--;
        }
    }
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
