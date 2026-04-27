#ifndef HTTP_H
#define HTTP_H

#include "db.h"

/* HTTP request structure */
typedef struct {
    char method[16];           /* GET, POST, DELETE, etc */
    char path[512];            /* /api/v1/transactions */
    char query_string[512];    /* ?month=2025-04 */
    char *body;                /* Request body for POST */
    size_t body_length;
} http_request;

/* HTTP response structure */
typedef struct {
    int status_code;           /* 200, 201, 400, 500, etc */
    char status_text[64];      /* OK, Created, Bad Request, etc */
    char content_type[64];     /* application/json, text/plain */
    char *body;                /* Response body */
    size_t body_length;
} http_response;

/* HTTP server context */
typedef struct {
    int port;
    int socket_fd;
    int running;
    db_context *db;
} http_server;

/* Start HTTP server */
http_server *http_start(int port, db_context *db);

/* Stop HTTP server */
void http_stop(http_server *srv);

/* Handle a single HTTP request (for testing) */
http_response *http_handle_request(db_context *db, const http_request *req);

/* Process all pending connections (call in main event loop) */
void http_process_connections(http_server *srv);

/* Free HTTP response */
void http_free_response(http_response *resp);

/* Free HTTP request */
void http_free_request(http_request *req);

#endif /* HTTP_H */
