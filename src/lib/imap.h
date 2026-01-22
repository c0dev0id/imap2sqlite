/*
 * imap.h - IMAP protocol handling for imap2sqlite
 */
#ifndef IMAP_H
#define IMAP_H

#include <time.h>
#include "database.h"

typedef struct {
	void	*ssl;
	void	*ssl_ctx;
	char	*host;
	char	*current_folder;
	int	 sockfd;
	int	 port;
	int	 use_tls;
	int	 tag_counter;
} imap_handle_t;

typedef struct imap_folder {
	char			*name;
	struct imap_folder	*next;
} imap_folder_t;

int		 imap_connect(imap_handle_t *, const char *, int, int);
int		 imap_login(imap_handle_t *, const char *, const char *);
void		 imap_disconnect(imap_handle_t *);
imap_folder_t	*imap_list_folders(imap_handle_t *);
void		 imap_free_folder_list(imap_folder_t *);
int		 imap_select_folder(imap_handle_t *, const char *);
int		 imap_get_message_count(imap_handle_t *);
email_t		*imap_fetch_email(imap_handle_t *, int, const char *);
int		 imap_append_email(imap_handle_t *, const char *,
		     const email_t *);
int		 imap_create_folder(imap_handle_t *, const char *);

#endif /* IMAP_H */
