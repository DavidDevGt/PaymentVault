#ifndef EXPORT_H
#define EXPORT_H

#include "db.h"

/* Export functions for different formats */

/* Export transactions as CSV
 * Returns allocated CSV string, caller must free
 * Returns NULL on error */
char *export_csv(db_context *ctx, const char *month, const char *year);

/* Export transactions as JSON
 * Returns allocated JSON string, caller must free
 * Returns NULL on error */
char *export_json(db_context *ctx, const char *month, const char *year);

/* Get CSV header */
const char *export_csv_header(void);

/* Write CSV to file */
int export_csv_to_file(db_context *ctx, const char *month, const char *year,
                       const char *filepath);

/* Write JSON to file */
int export_json_to_file(db_context *ctx, const char *month, const char *year,
                        const char *filepath);

#endif /* EXPORT_H */
