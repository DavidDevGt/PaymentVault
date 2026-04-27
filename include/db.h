#ifndef DB_H
#define DB_H

#include <sqlite3.h>

/* Database initialization and management */

typedef struct {
    sqlite3 *handle;
    const char *path;
} db_context;

/* Initialize database connection */
db_context *db_init(const char *path);

/* Close database connection */
void db_close(db_context *ctx);

/* Execute schema migration */
int db_migrate(db_context *ctx);

/* Get database version */
int db_version(db_context *ctx);

/* Execute simple SQL (no return values) */
int db_exec_simple(db_context *ctx, const char *sql);

/* Get total transaction count */
int db_get_transaction_count(db_context *ctx);

/* Get database file size in bytes */
long db_get_file_size(db_context *ctx);

#endif /* DB_H */
