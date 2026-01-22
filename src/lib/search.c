/* search.c - Search and output functions implementation */
#include "search.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>

/* Determine which field matched the search term */
static const char *find_match_location(const email_t *email, const char *search_term, int flags) {
    if (flags & SEARCH_ANY) {
        /* Check each field to find where it matched */
        if (email->subject && stristr(email->subject, search_term)) return "subject";
        if (email->from_addr && stristr(email->from_addr, search_term)) return "from";
        if (email->to_addr && stristr(email->to_addr, search_term)) return "to";
        if (email->cc_addr && stristr(email->cc_addr, search_term)) return "cc";
        if (email->bcc_addr && stristr(email->bcc_addr, search_term)) return "bcc";
        if (email->body && stristr(email->body, search_term)) return "body";
        if (email->headers && stristr(email->headers, search_term)) return "header";
        if (email->folder && stristr(email->folder, search_term)) return "folder";
    }
    return NULL;
}

/* Display single email in list format */
void search_print_list_item(const email_t *email, const char *match_location) {
    char *date_str = format_date(email->date_received);

    printf("%d Received:%s From:%s To:%s Subject:%s",
           email->id,
           date_str ? date_str : "unknown",
           email->from_addr ? email->from_addr : "",
           email->to_addr ? email->to_addr : "",
           email->subject ? email->subject : "");

    if (match_location != NULL) {
        printf(" (%s)", match_location);
    }
    printf("\n");

    free(date_str);
}

/* Display email in RFC 2822 format */
void search_print_rfc2822(const email_t *email) {
    if (email->raw_message != NULL) {
        printf("%s", email->raw_message);
    } else {
        /* Fallback: reconstruct from parts */
        if (email->headers) {
            printf("%s\n", email->headers);
        }
        if (email->body) {
            printf("\n%s\n", email->body);
        }
    }
}

/* Display email in mbox format */
void search_print_mbox(const email_t *email) {
    /* mbox format: starts with "From " line */
    char *date_str = format_date(email->date_received);
    printf("From %s %s\n", email->from_addr ? email->from_addr : "unknown", date_str ? date_str : "");
    free(date_str);

    search_print_rfc2822(email);
    printf("\n");  /* Blank line separates messages in mbox */
}

/* Export results to maildir */
int search_export_maildir(db_handle_t *handle, const int *email_ids, int count, const char *maildir_path) {
    if (handle == NULL || email_ids == NULL || count == 0 || maildir_path == NULL) {
        return -1;
    }

    /* Create maildir structure: maildir/{cur,new,tmp} */
    char path[1024];
    snprintf(path, sizeof(path), "%s", maildir_path);
    if (mkdir_recursive(path) != 0) {
        return -1;
    }

    snprintf(path, sizeof(path), "%s/cur", maildir_path);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        perror("mkdir cur");
        return -1;
    }

    snprintf(path, sizeof(path), "%s/new", maildir_path);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        perror("mkdir new");
        return -1;
    }

    snprintf(path, sizeof(path), "%s/tmp", maildir_path);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        perror("mkdir tmp");
        return -1;
    }

    /* Export each email */
    for (int i = 0; i < count; i++) {
        email_t *email = db_get_email_by_id(handle, email_ids[i]);
        if (email == NULL) {
            continue;
        }

        /* Generate unique filename: timestamp.pid_seq.hostname */
        snprintf(path, sizeof(path), "%s/cur/%ld.%d_%d.imap2sqlite:2,",
                 maildir_path, (long)email->date_received, getpid(), i);

        FILE *fp = fopen(path, "w");
        if (fp == NULL) {
            fprintf(stderr, "Failed to create %s: %s\n", path, strerror(errno));
            email_free(email);
            continue;
        }

        if (email->raw_message) {
            fprintf(fp, "%s", email->raw_message);
        } else if (email->headers && email->body) {
            fprintf(fp, "%s\n\n%s", email->headers, email->body);
        }

        fclose(fp);
        email_free(email);
    }

    printf("Exported %d emails to maildir: %s\n", count, maildir_path);
    return 0;
}

/* Execute search and display results */
int search_execute(db_handle_t *handle, const search_params_t *params) {
    if (handle == NULL || params == NULL) {
        return -1;
    }

    /* Handle --id option: display specific email */
    if (params->specific_id > 0) {
        email_t *email = db_get_email_by_id(handle, params->specific_id);
        if (email == NULL) {
            fprintf(stderr, "Email with ID %d not found\n", params->specific_id);
            return -1;
        }
        search_print_rfc2822(email);
        email_free(email);
        return 0;
    }

    /* Perform search */
    int result_count = 0;
    int *email_ids = db_search(handle, params->search_term, params->flags, params->date_before, params->date_after,
                               params->folder_pattern, &result_count);

    if (email_ids == NULL) {
        fprintf(stderr, "Search failed\n");
        return -1;
    }

    if (result_count == 0) {
        printf("No results found\n");
        free(email_ids);
        return 0;
    }

    /* Handle --sqlite option: export to database */
    if (params->sqlite_path != NULL) {
        int rc = db_export_results(handle, email_ids, result_count, params->sqlite_path);
        if (rc == 0) {
            printf("Exported %d emails to database: %s\n", result_count, params->sqlite_path);
        } else {
            fprintf(stderr, "Failed to export to database\n");
        }
        free(email_ids);
        return rc;
    }

    /* Handle --maildir option: export to maildir */
    if (params->maildir_path != NULL) {
        int rc = search_export_maildir(handle, email_ids, result_count, params->maildir_path);
        free(email_ids);
        return rc;
    }

    /* Display results */
    for (int i = 0; i < result_count; i++) {
        email_t *email = db_get_email_by_id(handle, email_ids[i]);
        if (email == NULL) {
            continue;
        }

        if (params->output_full) {
            /* --full option: display in mbox format */
            search_print_mbox(email);
        } else {
            /* Default: list format */
            const char *match_loc = find_match_location(email, params->search_term, params->flags);
            search_print_list_item(email, match_loc);
        }

        email_free(email);
    }

    free(email_ids);
    printf("\nFound %d result(s)\n", result_count);
    return 0;
}
