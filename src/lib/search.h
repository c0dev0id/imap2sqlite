/*
 * search.h - Search and output functions for imap2sqlite
 */
#ifndef SEARCH_H
#define SEARCH_H

#include "database.h"

typedef struct {
	const char	*search_term;
	const char	*folder_pattern;
	const char	*maildir_path;
	const char	*sqlite_path;
	time_t		 date_before;
	time_t		 date_after;
	int		 flags;
	int		 specific_id;
	int		 output_full;
} search_params_t;

int	 search_execute(db_handle_t *, const search_params_t *);
void	 search_print_list_item(const email_t *, const char *);
void	 search_print_rfc2822(const email_t *);
int	 search_export_maildir(db_handle_t *, const int *, int, const char *);
void	 search_print_mbox(const email_t *);

#endif /* SEARCH_H */
