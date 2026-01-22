/*
 * util.h - Utility functions for imap2sqlite
 */
#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>
#include <time.h>

char	*expand_path(const char *);
int	 mkdir_recursive(const char *);
int	 parse_date(const char *, time_t *);
char	*format_date(time_t);
char	*safe_strdup(const char *);
char	*trim_whitespace(char *);
int	 stristr(const char *, const char *);

#endif /* UTIL_H */
