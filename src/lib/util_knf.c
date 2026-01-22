/*
 * util.c - Utility functions implementation
 */
#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

/*
 * Expand tilde (~) in paths to home directory.
 * Returns newly allocated string or NULL on error.
 */
char *
expand_path(const char *path)
{
\tchar\t\t*expanded;
\tconst char\t*home;
\tstruct passwd\t*pw;
\tsize_t\t\t home_len, path_len;

\tif (path == NULL || path[0] != '~')
\t\treturn safe_strdup(path);

\thome = getenv("HOME");
\tif (home == NULL) {
\t\tpw = getpwuid(getuid());
\t\tif (pw == NULL)
\t\t\treturn safe_strdup(path);
\t\thome = pw->pw_dir;
\t}

\t/* Allocate space for home + rest of path */
\thome_len = strlen(home);
\tpath_len = strlen(path);
\texpanded = malloc(home_len + path_len);
\tif (expanded == NULL) {
\t\tperror("malloc");
\t\treturn NULL;
\t}

\tstrcpy(expanded, home);
\tstrcat(expanded, path + 1);\t/* Skip the ~ */
\treturn expanded;
}

/*
 * Create directory and all parent directories (like mkdir -p).
 * Returns 0 on success, -1 on error.
 */
int
mkdir_recursive(const char *path)
{
\tchar\t*p, *tmp;
\tsize_t\t len;

\ttmp = safe_strdup(path);
\tif (tmp == NULL)
\t\treturn -1;

\tlen = strlen(tmp);
\tif (tmp[len - 1] == '/')
\t\ttmp[len - 1] = '\\0';

\tfor (p = tmp + 1; *p != '\\0'; p++) {
\t\tif (*p == '/') {
\t\t\t*p = '\\0';
\t\t\tif (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
\t\t\t\tperror("mkdir");
\t\t\t\tfree(tmp);
\t\t\t\treturn -1;
\t\t\t}
\t\t\t*p = '/';
\t\t}
\t}

\tif (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
\t\tperror("mkdir");
\t\tfree(tmp);
\t\treturn -1;
\t}

\tfree(tmp);
\treturn 0;
}

/*
 * Parse date in YYYY-mm-dd format to time_t.
 * Returns 0 on success, -1 on error.
 */
int
parse_date(const char *datestr, time_t *result)
{
\tstruct tm\t tm;

\tmemset(&tm, 0, sizeof(tm));

\tif (sscanf(datestr, "%d-%d-%d", &tm.tm_year, &tm.tm_mon,
\t    &tm.tm_mday) != 3)
\t\treturn -1;

\ttm.tm_year -= 1900;\t/* Years since 1900 */
\ttm.tm_mon -= 1;\t\t/* Months since January (0-11) */
\ttm.tm_hour = 12;\t/* Noon to avoid DST issues */

\t*result = mktime(&tm);
\treturn (*result == -1) ? -1 : 0;
}

/*
 * Format time_t to YYYY-mm-dd string.
 * Returns newly allocated string or NULL on error.
 */
char *
format_date(time_t t)
{
\tstruct tm\t*tm;
\tchar\t\t*buf;

\ttm = localtime(&t);
\tbuf = malloc(11);\t/* YYYY-mm-dd\\0 */
\tif (buf == NULL)
\t\treturn NULL;

\tsnprintf(buf, 11, "%04d-%02d-%02d",
\t    tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
\treturn buf;
}

/*
 * Safe string duplication with error checking.
 * Returns newly allocated string or NULL on error.
 */
char *
safe_strdup(const char *s)
{
\tchar\t*dup;

\tif (s == NULL)
\t\treturn NULL;

\tdup = strdup(s);
\tif (dup == NULL)
\t\tperror("strdup");

\treturn dup;
}

/*
 * Trim whitespace from both ends of string (modifies in place).
 * Returns pointer to trimmed string.
 */
char *
trim_whitespace(char *str)
{
\tchar\t*end, *start;

\tif (str == NULL)
\t\treturn NULL;

\t/* Trim leading whitespace */
\tstart = str;
\twhile (isspace((unsigned char)*start))
\t\tstart++;

\t/* All spaces? */
\tif (*start == '\\0') {
\t\tstr[0] = '\\0';
\t\treturn str;
\t}

\t/* Trim trailing whitespace */
\tend = str + strlen(str) - 1;
\twhile (end > start && isspace((unsigned char)*end))
\t\tend--;

\t*(end + 1) = '\\0';

\t/* Move trimmed string to beginning if needed */
\tif (start != str)
\t\tmemmove(str, start, strlen(start) + 1);

\treturn str;
}

/*
 * Case-insensitive substring search.
 * Returns 1 if needle found in haystack, 0 if not.
 */
int
stristr(const char *haystack, const char *needle)
{
\tsize_t\t haystack_len, i, j, needle_len;
\tint\t match;

\tif (haystack == NULL || needle == NULL)
\t\treturn 0;

\tneedle_len = strlen(needle);
\thaystack_len = strlen(haystack);

\tif (needle_len > haystack_len)
\t\treturn 0;

\tfor (i = 0; i <= haystack_len - needle_len; i++) {
\t\tmatch = 1;
\t\tfor (j = 0; j < needle_len; j++) {
\t\t\tif (tolower((unsigned char)haystack[i + j]) !=
\t\t\t    tolower((unsigned char)needle[j])) {
\t\t\t\tmatch = 0;
\t\t\t\tbreak;
\t\t\t}
\t\t}
\t\tif (match)
\t\t\treturn 1;
\t}

\treturn 0;
}
