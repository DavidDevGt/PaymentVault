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

#endif /* DB_H */
