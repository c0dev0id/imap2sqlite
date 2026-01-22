/*
 * config.h - Configuration file parsing for imap2sqlite
 */
#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
	char	*imap_host;
	char	*imap_user;
	char	*imap_password;
	char	*db_path;
	int	 imap_port;
	int	 use_tls;
} config_t;

void	 config_init(config_t *);
void	 config_free(config_t *);
int	 config_load_file(config_t *, const char *);
int	 config_load(config_t *);
void	 config_override(config_t *, const char *, const char *);

#endif /* CONFIG_H */
