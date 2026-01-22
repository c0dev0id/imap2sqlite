/* database.c - SQLite database operations implementation */
#include "database.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SQL schema for the email database */
static const char *schema_sql =
    "CREATE TABLE IF NOT EXISTS emails ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  folder TEXT NOT NULL,"
    "  message_id TEXT,"
    "  subject TEXT,"
    "  from_addr TEXT,"
    "  to_addr TEXT,"
    "  cc_addr TEXT,"
    "  bcc_addr TEXT,"
    "  headers TEXT,"
    "  body TEXT,"
    "  date_received INTEGER,"
    "  size INTEGER,"
    "  raw_message TEXT NOT NULL"
    ");"
    "CREATE INDEX IF NOT EXISTS idx_message_id ON emails(message_id);"
    "CREATE INDEX IF NOT EXISTS idx_folder ON emails(folder);"
    "CREATE INDEX IF NOT EXISTS idx_date ON emails(date_received);";

/* Open/create database and initialize schema */
int db_open(db_handle_t *handle, const char *db_path) {
    if (handle == NULL || db_path == NULL) {
        return -1;
    }

    memset(handle, 0, sizeof(db_handle_t));

    /* Expand path and create directory if needed */
    char *expanded_path = expand_path(db_path);
    if (expanded_path == NULL) {
        return -1;
    }

    /* Create parent directory */
    char *dir_path = safe_strdup(expanded_path);
    char *last_slash = strrchr(dir_path, '/');
    if (last_slash != NULL) {
        *last_slash = '\0';
        if (mkdir_recursive(dir_path) != 0) {
            free(dir_path);
            free(expanded_path);
            return -1;
        }
    }
    free(dir_path);

    /* Construct full database file path */
    size_t path_len = strlen(expanded_path) + strlen("/imap2sql.db") + 1;
    handle->db_path = malloc(path_len);
    if (handle->db_path == NULL) {
        free(expanded_path);
        return -1;
    }
    snprintf(handle->db_path, path_len, "%s/imap2sql.db", expanded_path);
    free(expanded_path);

    /* Open database */
    int rc = sqlite3_open(handle->db_path, &handle->db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(handle->db));
        sqlite3_close(handle->db);
        free(handle->db_path);
        return -1;
    }

    /* Create schema */
    char *err_msg = NULL;
    rc = sqlite3_exec(handle->db, schema_sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        db_close(handle);
        return -1;
    }

    return 0;
}

/* Close database connection */
void db_close(db_handle_t *handle) {
    if (handle != NULL) {
        if (handle->db != NULL) {
            sqlite3_close(handle->db);
        }
        free(handle->db_path);
        memset(handle, 0, sizeof(db_handle_t));
    }
}

/* Check if email exists (by message_id and folder). Returns 1 if exists, 0 if not */
int db_email_exists(db_handle_t *handle, const char *message_id, const char *folder) {
    if (handle == NULL || handle->db == NULL || message_id == NULL || folder == NULL) {
        return 0;
    }

    sqlite3_stmt *stmt;
    const char *sql = "SELECT COUNT(*) FROM emails WHERE message_id = ? AND folder = ?";

    if (sqlite3_prepare_v2(handle->db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_text(stmt, 1, message_id, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, folder, -1, SQLITE_STATIC);

    int exists = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        exists = sqlite3_column_int(stmt, 0) > 0;
    }

    sqlite3_finalize(stmt);
    return exists;
}

/* Insert email into database. Returns 0 on success, -1 on error */
int db_insert_email(db_handle_t *handle, const email_t *email) {
    if (handle == NULL || handle->db == NULL || email == NULL) {
        return -1;
    }

    const char *sql = "INSERT INTO emails (folder, message_id, subject, from_addr, to_addr, cc_addr, bcc_addr, "
                      "headers, body, date_received, size, raw_message) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(handle->db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(handle->db));
        return -1;
    }

    sqlite3_bind_text(stmt, 1, email->folder, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, email->message_id, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, email->subject, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, email->from_addr, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, email->to_addr, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, email->cc_addr, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, email->bcc_addr, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, email->headers, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 9, email->body, -1, SQLITE_STATIC);
    sqlite3_bind_int64(stmt, 10, (sqlite3_int64)email->date_received);
    sqlite3_bind_int64(stmt, 11, (sqlite3_int64)email->size);
    sqlite3_bind_text(stmt, 12, email->raw_message, -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Failed to insert email: %s\n", sqlite3_errmsg(handle->db));
        return -1;
    }

    return 0;
}

/* Retrieve email by ID */
email_t *db_get_email_by_id(db_handle_t *handle, int id) {
    if (handle == NULL || handle->db == NULL) {
        return NULL;
    }

    const char *sql = "SELECT id, folder, message_id, subject, from_addr, to_addr, cc_addr, bcc_addr, "
                      "headers, body, date_received, size, raw_message FROM emails WHERE id = ?";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(handle->db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return NULL;
    }

    sqlite3_bind_int(stmt, 1, id);

    email_t *email = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        email = calloc(1, sizeof(email_t));
        if (email != NULL) {
            email->id = sqlite3_column_int(stmt, 0);
            email->folder = safe_strdup((const char *)sqlite3_column_text(stmt, 1));
            email->message_id = safe_strdup((const char *)sqlite3_column_text(stmt, 2));
            email->subject = safe_strdup((const char *)sqlite3_column_text(stmt, 3));
            email->from_addr = safe_strdup((const char *)sqlite3_column_text(stmt, 4));
            email->to_addr = safe_strdup((const char *)sqlite3_column_text(stmt, 5));
            email->cc_addr = safe_strdup((const char *)sqlite3_column_text(stmt, 6));
            email->bcc_addr = safe_strdup((const char *)sqlite3_column_text(stmt, 7));
            email->headers = safe_strdup((const char *)sqlite3_column_text(stmt, 8));
            email->body = safe_strdup((const char *)sqlite3_column_text(stmt, 9));
            email->date_received = sqlite3_column_int64(stmt, 10);
            email->size = sqlite3_column_int64(stmt, 11);
            email->raw_message = safe_strdup((const char *)sqlite3_column_text(stmt, 12));
        }
    }

    sqlite3_finalize(stmt);
    return email;
}

/* Free email structure */
void email_free(email_t *email) {
    if (email == NULL) {
        return;
    }
    free(email->folder);
    free(email->message_id);
    free(email->subject);
    free(email->from_addr);
    free(email->to_addr);
    free(email->cc_addr);
    free(email->bcc_addr);
    free(email->headers);
    free(email->body);
    free(email->raw_message);
    free(email);
}

/* Build search SQL query based on flags */
static char *build_search_query(const char *search_term, int search_flags, time_t date_before, time_t date_after,
                                 const char *folder_pattern) {
    /* Start with base query */
    char query[4096] = "SELECT id FROM emails WHERE 1=1";
    char condition[512];

    /* Add search term conditions */
    if (search_term != NULL && search_term[0] != '\0') {
        if (search_flags & SEARCH_ANY) {
            snprintf(condition, sizeof(condition),
                     " AND (subject LIKE '%%%s%%' OR from_addr LIKE '%%%s%%' OR to_addr LIKE '%%%s%%' "
                     "OR cc_addr LIKE '%%%s%%' OR bcc_addr LIKE '%%%s%%' OR headers LIKE '%%%s%%' "
                     "OR body LIKE '%%%s%%' OR folder LIKE '%%%s%%')",
                     search_term, search_term, search_term, search_term, search_term, search_term, search_term,
                     search_term);
            strcat(query, condition);
        } else {
            if (search_flags & SEARCH_SUBJECT) {
                snprintf(condition, sizeof(condition), " AND subject LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_FROM) {
                snprintf(condition, sizeof(condition), " AND from_addr LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_TO) {
                snprintf(condition, sizeof(condition), " AND to_addr LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_CC) {
                snprintf(condition, sizeof(condition), " AND cc_addr LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_BCC) {
                snprintf(condition, sizeof(condition), " AND bcc_addr LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_HEADER) {
                snprintf(condition, sizeof(condition), " AND headers LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_BODY) {
                snprintf(condition, sizeof(condition), " AND body LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
            if (search_flags & SEARCH_FOLDER) {
                snprintf(condition, sizeof(condition), " AND folder LIKE '%%%s%%'", search_term);
                strcat(query, condition);
            }
        }
    }

    /* Add date conditions */
    if (date_before > 0) {
        snprintf(condition, sizeof(condition), " AND date_received < %lld", (long long)date_before);
        strcat(query, condition);
    }
    if (date_after > 0) {
        snprintf(condition, sizeof(condition), " AND date_received > %lld", (long long)date_after);
        strcat(query, condition);
    }

    /* Add folder pattern */
    if (folder_pattern != NULL && folder_pattern[0] != '\0') {
        snprintf(condition, sizeof(condition), " AND folder LIKE '%%%s%%'", folder_pattern);
        strcat(query, condition);
    }

    strcat(query, " ORDER BY date_received DESC");

    return safe_strdup(query);
}

/* Search database with criteria */
int *db_search(db_handle_t *handle, const char *search_term, int search_flags, time_t date_before, time_t date_after,
               const char *folder_pattern, int *result_count) {
    if (handle == NULL || handle->db == NULL || result_count == NULL) {
        return NULL;
    }

    *result_count = 0;

    char *query = build_search_query(search_term, search_flags, date_before, date_after, folder_pattern);
    if (query == NULL) {
        return NULL;
    }

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(handle->db, query, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Search query failed: %s\n", sqlite3_errmsg(handle->db));
        free(query);
        return NULL;
    }
    free(query);

    /* Count results first */
    int capacity = 100;
    int *ids = malloc(capacity * sizeof(int));
    if (ids == NULL) {
        sqlite3_finalize(stmt);
        return NULL;
    }

    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (count >= capacity) {
            capacity *= 2;
            int *new_ids = realloc(ids, capacity * sizeof(int));
            if (new_ids == NULL) {
                free(ids);
                sqlite3_finalize(stmt);
                return NULL;
            }
            ids = new_ids;
        }
        ids[count++] = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    *result_count = count;
    return ids;
}

/* Export search results to another database */
int db_export_results(db_handle_t *src, const int *email_ids, int count, const char *dest_db_path) {
    if (src == NULL || email_ids == NULL || count == 0 || dest_db_path == NULL) {
        return -1;
    }

    /* Open destination database */
    db_handle_t dest;
    if (db_open(&dest, dest_db_path) != 0) {
        return -1;
    }

    /* Copy each email */
    for (int i = 0; i < count; i++) {
        email_t *email = db_get_email_by_id(src, email_ids[i]);
        if (email != NULL) {
            db_insert_email(&dest, email);
            email_free(email);
        }
    }

    db_close(&dest);
    return 0;
}

/* Get all email IDs from database */
int *db_get_all_ids(db_handle_t *handle, int *count) {
    if (handle == NULL || handle->db == NULL || count == NULL) {
        return NULL;
    }

    return db_search(handle, NULL, 0, 0, 0, NULL, count);
}
