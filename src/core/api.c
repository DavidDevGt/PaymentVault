#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "api.h"

api_context *api_start(int port, db_context *db) {
    if (!db) {
        fprintf(stderr, "Error: Invalid database context\n");
        return NULL;
    }

    api_context *ctx = malloc(sizeof(api_context));
    if (!ctx) {
        fprintf(stderr, "Error: Failed to allocate memory for api_context\n");
        return NULL;
    }

    ctx->port = port;
    ctx->db = db;

    /* TODO: Initialize HTTP server (civetweb) in Hito 2 */
    fprintf(stderr, "Note: HTTP server not yet implemented (Hito 2)\n");

    return ctx;
}

void api_stop(api_context *ctx) {
    if (!ctx) return;

    /* TODO: Stop HTTP server in Hito 2 */

    free(ctx);
}

void api_handle_request(const char *method, const char *path,
                        const char *query_string, const char *body,
                        char *response_buffer, int response_size) {
    /* TODO: Handle HTTP requests in Hito 2 */
    snprintf(response_buffer, response_size,
             "HTTP/1.1 501 Not Implemented\r\n"
             "Content-Type: application/json\r\n"
             "\r\n"
             "{\"error\": \"API not yet implemented\"}");
}
