/*
 * database.h - SQLite database operations for imap2sqlite
 */
#ifndef DATABASE_H
#define DATABASE_H

#include <sqlite3.h>
#include <time.h>

typedef struct {
	char	*raw_message;
	char	*folder;
	char	*message_id;
	char	*subject;
	char	*from_addr;
	char	*to_addr;
	char	*cc_addr;
	char	*bcc_addr;
	char	*headers;
	char	*body;
	time_t	 date_received;
	size_t	 size;
	int	 id;
} email_t;

typedef struct {
	sqlite3	*db;
	char	*db_path;
} db_handle_t;

int	 db_open(db_handle_t *, const char *);
void	 db_close(db_handle_t *);
int	 db_email_exists(db_handle_t *, const char *, const char *);
int	 db_insert_email(db_handle_t *, const email_t *);
email_t	*db_get_email_by_id(db_handle_t *, int);
void	 email_free(email_t *);
int	*db_search(db_handle_t *, const char *, int, time_t, time_t,
	     const char *, int *);
int	 db_export_results(db_handle_t *, const int *, int, const char *);
int	*db_get_all_ids(db_handle_t *, int *);

#define SEARCH_ANY      0x0001
#define SEARCH_TO       0x0002
#define SEARCH_FROM     0x0004
#define SEARCH_CC       0x0008
#define SEARCH_BCC      0x0010
#define SEARCH_SUBJECT  0x0020
#define SEARCH_HEADER   0x0040
#define SEARCH_BODY     0x0080
#define SEARCH_FOLDER   0x0100

#endif /* DATABASE_H */
