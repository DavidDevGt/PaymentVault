#ifndef API_H
#define API_H

#include "db.h"

/* HTTP API server management */

typedef struct {
    int port;
    db_context *db;
} api_context;

/* Start HTTP API server */
api_context *api_start(int port, db_context *db);

/* Stop HTTP API server */
void api_stop(api_context *ctx);

/* Handle API request (used by HTTP server) */
void api_handle_request(const char *method, const char *path,
                        const char *query_string, const char *body,
                        char *response_buffer, int response_size);

#endif /* API_H */
