/* util.c - Utility functions implementation */
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <unistd.h>
#include <pwd.h>

/* Expand tilde (~) in paths to home directory */
char *expand_path(const char *path) {
    if (path == NULL || path[0] != '~') {
        return safe_strdup(path);
    }

    const char *home = getenv("HOME");
    if (home == NULL) {
        struct passwd *pw = getpwuid(getuid());
        if (pw == NULL) {
            return safe_strdup(path);
        }
        home = pw->pw_dir;
    }

    /* Allocate space for home + rest of path */
    size_t home_len = strlen(home);
    size_t path_len = strlen(path);
    char *expanded = malloc(home_len + path_len);
    if (expanded == NULL) {
        perror("malloc");
        return NULL;
    }

    strlcpy(expanded, home, home_len + path_len);
    strlcat(expanded, path + 1, home_len + path_len);  /* Skip the ~ */
    return expanded;
}

/* Create directory and all parent directories (like mkdir -p) */
int mkdir_recursive(const char *path) {
    char *tmp = safe_strdup(path);
    if (tmp == NULL) {
        return -1;
    }

    size_t len = strlen(tmp);
    if (tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }

    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                perror("mkdir");
                free(tmp);
                return -1;
            }
            *p = '/';
        }
    }

    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
        perror("mkdir");
        free(tmp);
        return -1;
    }

    free(tmp);
    return 0;
}

/* Parse date in YYYY-mm-dd format to time_t */
int parse_date(const char *datestr, time_t *result) {
    struct tm tm;
    memset(&tm, 0, sizeof(tm));

    if (sscanf(datestr, "%d-%d-%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday) != 3) {
        return -1;
    }

    tm.tm_year -= 1900;  /* Years since 1900 */
    tm.tm_mon -= 1;      /* Months since January (0-11) */
    tm.tm_hour = 12;     /* Noon to avoid DST issues */

    *result = mktime(&tm);
    return (*result == -1) ? -1 : 0;
}

/* Format time_t to YYYY-mm-dd string */
char *format_date(time_t t) {
    struct tm *tm = localtime(&t);
    char *buf = malloc(11);  /* YYYY-mm-dd\0 */
    if (buf == NULL) {
        return NULL;
    }
    snprintf(buf, 11, "%04d-%02d-%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
    return buf;
}

/* Safe string duplication with error checking */
char *safe_strdup(const char *s) {
    if (s == NULL) {
        return NULL;
    }
    char *dup = strdup(s);
    if (dup == NULL) {
        perror("strdup");
    }
    return dup;
}

/* Trim whitespace from both ends of string (modifies in place) */
char *trim_whitespace(char *str) {
    if (str == NULL) {
        return NULL;
    }

    /* Trim leading whitespace */
    char *start = str;
    while (isspace((unsigned char)*start)) {
        start++;
    }

    /* All spaces? */
    if (*start == '\0') {
        str[0] = '\0';
        return str;
    }

    /* Trim trailing whitespace */
    char *end = str + strlen(str) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        end--;
    }
    *(end + 1) = '\0';

    /* Move trimmed string to beginning if needed */
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    return str;
}

/* Case-insensitive substring search. Returns 1 if found, 0 if not */
int stristr(const char *haystack, const char *needle) {
    if (haystack == NULL || needle == NULL) {
        return 0;
    }

    size_t needle_len = strlen(needle);
    size_t haystack_len = strlen(haystack);

    if (needle_len > haystack_len) {
        return 0;
    }

    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        int match = 1;
        for (size_t j = 0; j < needle_len; j++) {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) {
                match = 0;
                break;
            }
        }
        if (match) {
            return 1;
        }
    }

    return 0;
}
