#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

#include "db.h"
#include "ledger.h"
#include "http.h"
#include "config.h"

#define DEFAULT_DB_PATH "/var/lib/payments-core/ledger.db"
#define DEFAULT_CONFIG_PATH "/etc/payments-core"
#define DEFAULT_API_PORT 3000

/* Global context for signal handlers */
static http_server *g_http_srv = NULL;
static db_context *g_db_ctx = NULL;

/* Signal handler for graceful shutdown */
static void signal_handler(int sig) {
    if (sig == SIGTERM || sig == SIGINT) {
        fprintf(stderr, "\nReceived signal %d, shutting down...\n", sig);
        if (g_http_srv) {
            http_stop(g_http_srv);
        }
        if (g_db_ctx) {
            db_close(g_db_ctx);
        }
        exit(0);
    }
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_API_PORT;
    const char *db_path = DEFAULT_DB_PATH;
    const char *config_path = DEFAULT_CONFIG_PATH;

    /* Parse command line arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--db") == 0 && i + 1 < argc) {
            db_path = argv[++i];
        } else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            config_path = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("PAYMENTS-CORE - Personal Payment Tracking System\n\n");
            printf("Usage: %s [OPTIONS]\n\n", argv[0]);
            printf("Options:\n");
            printf("  --port PORT        API server port (default: %d)\n", DEFAULT_API_PORT);
            printf("  --db PATH          Database file path (default: %s)\n", DEFAULT_DB_PATH);
            printf("  --config PATH      Configuration directory (default: %s)\n", DEFAULT_CONFIG_PATH);
            printf("  --help, -h         Show this help message\n");
            return 0;
        }
    }

    printf("PAYMENTS-CORE v1.0\n");
    printf("==================\n\n");

    /* Setup signal handlers */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* Initialize database */
    printf("Initializing database at %s...\n", db_path);
    g_db_ctx = db_init(db_path);
    if (!g_db_ctx) {
        fprintf(stderr, "Failed to initialize database\n");
        return 1;
    }
    printf("✓ Database initialized\n");

    /* Run database migrations */
    printf("Running database migrations...\n");
    if (db_migrate(g_db_ctx) != 0) {
        fprintf(stderr, "Failed to run database migrations\n");
        db_close(g_db_ctx);
        return 1;
    }
    printf("✓ Migrations completed (v%d)\n", db_version(g_db_ctx));

    /* Start HTTP server */
    printf("Starting HTTP server on port %d...\n", port);
    g_http_srv = http_start(port, g_db_ctx);
    if (!g_http_srv) {
        fprintf(stderr, "Failed to start HTTP server\n");
        db_close(g_db_ctx);
        return 1;
    }
    printf("✓ HTTP server running at http://localhost:%d\n", port);

    printf("\nPress Ctrl+C to shutdown\n");

    /* Keep running */
    pause();

    return 0;
}
