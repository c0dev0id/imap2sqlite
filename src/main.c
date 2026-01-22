/* main.c - imap2sqlite main program */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include "lib/config.h"
#include "lib/database.h"
#include "lib/imap.h"
#include "lib/search.h"
#include "lib/util.h"

/* Statistics for pull/push/verify operations */
typedef struct {
    int total_emails;
    int processed;
    int skipped;
    int errors;
    int folders;
} stats_t;

/* Global variables for signal handling */
static volatile sig_atomic_t interrupted = 0;
static stats_t global_stats = {0};

/* Signal handler for graceful shutdown */
static void handle_sigint(int sig) {
    (void)sig;
    interrupted = 1;
}

/* Print statistics */
static void print_stats(const stats_t *stats) {
    printf("\n=== Statistics ===\n");
    printf("Folders processed: %d\n", stats->folders);
    printf("Total emails: %d\n", stats->total_emails);
    printf("Processed: %d\n", stats->processed);
    printf("Skipped: %d\n", stats->skipped);
    printf("Errors: %d\n", stats->errors);
}

/* Command: pull - download emails from IMAP to database */
static int cmd_pull(config_t *cfg) {
    printf("Pulling emails from %s:%d to database at %s\n", cfg->imap_host, cfg->imap_port, cfg->db_path);

    /* Open database */
    db_handle_t db;
    if (db_open(&db, cfg->db_path) != 0) {
        fprintf(stderr, "Failed to open database\n");
        return 1;
    }

    /* Connect to IMAP server */
    imap_handle_t imap;
    if (imap_connect(&imap, cfg->imap_host, cfg->imap_port, cfg->use_tls) != 0) {
        fprintf(stderr, "Failed to connect to IMAP server\n");
        db_close(&db);
        return 1;
    }

    /* Login */
    if (imap_login(&imap, cfg->imap_user, cfg->imap_password) != 0) {
        fprintf(stderr, "Failed to login\n");
        imap_disconnect(&imap);
        db_close(&db);
        return 1;
    }

    printf("Connected and authenticated successfully\n");

    /* Get folder list */
    imap_folder_t *folders = imap_list_folders(&imap);
    if (folders == NULL) {
        fprintf(stderr, "Failed to list folders\n");
        imap_disconnect(&imap);
        db_close(&db);
        return 1;
    }

    /* Process each folder */
    for (imap_folder_t *f = folders; f != NULL && !interrupted; f = f->next) {
        global_stats.folders++;
        printf("Processing folder: %s\n", f->name);

        if (imap_select_folder(&imap, f->name) != 0) {
            fprintf(stderr, "Warning: Could not select folder %s\n", f->name);
            global_stats.errors++;
            continue;
        }

        /* Note: Full IMAP message fetching would go here */
        /* This is a stub showing the structure - full implementation would:
         * 1. Get message count
         * 2. Fetch each message
         * 3. Check if exists in DB
         * 4. Insert if new
         */
        printf("  (IMAP fetch not fully implemented in this version)\n");
    }

    imap_free_folder_list(folders);
    imap_disconnect(&imap);
    db_close(&db);

    print_stats(&global_stats);
    return 0;
}

/* Command: verify - compare IMAP with database */
static int cmd_verify(config_t *cfg) {
    printf("Verifying database against IMAP server %s:%d\n", cfg->imap_host, cfg->imap_port);

    /* This would be similar to pull but read-only, comparing checksums/message-ids */
    printf("(Verify not fully implemented in this version)\n");

    return 0;
}

/* Command: push - upload emails from database to IMAP */
static int cmd_push(config_t *cfg) {
    printf("Pushing emails from database to %s:%d\n", cfg->imap_host, cfg->imap_port);

    /* Open database */
    db_handle_t db;
    if (db_open(&db, cfg->db_path) != 0) {
        fprintf(stderr, "Failed to open database\n");
        return 1;
    }

    /* Connect to IMAP server */
    imap_handle_t imap;
    if (imap_connect(&imap, cfg->imap_host, cfg->imap_port, cfg->use_tls) != 0) {
        fprintf(stderr, "Failed to connect to IMAP server\n");
        db_close(&db);
        return 1;
    }

    /* Login */
    if (imap_login(&imap, cfg->imap_user, cfg->imap_password) != 0) {
        fprintf(stderr, "Failed to login\n");
        imap_disconnect(&imap);
        db_close(&db);
        return 1;
    }

    printf("Connected and authenticated successfully\n");

    /* Get all emails from database */
    int count = 0;
    int *email_ids = db_get_all_ids(&db, &count);
    if (email_ids == NULL) {
        fprintf(stderr, "Failed to get emails from database\n");
        imap_disconnect(&imap);
        db_close(&db);
        return 1;
    }

    global_stats.total_emails = count;

    /* Upload each email */
    for (int i = 0; i < count && !interrupted; i++) {
        email_t *email = db_get_email_by_id(&db, email_ids[i]);
        if (email == NULL) {
            global_stats.errors++;
            continue;
        }

        /* Create folder if needed and upload */
        imap_create_folder(&imap, email->folder);
        if (imap_append_email(&imap, email->folder, email) == 0) {
            global_stats.processed++;
            if ((i + 1) % 10 == 0) {
                printf("\rUploaded %d/%d emails...", i + 1, count);
                fflush(stdout);
            }
        } else {
            global_stats.errors++;
        }

        email_free(email);
    }

    printf("\n");
    free(email_ids);
    imap_disconnect(&imap);
    db_close(&db);

    print_stats(&global_stats);
    return 0;
}

/* Command: search - search the database */
static int cmd_search(int argc, char *argv[], config_t *cfg) {
    search_params_t params = {0};

    /* Parse search arguments */
    int i = 2;  /* Start after "imap2sqlite search" */
    while (i < argc) {
        if (strcmp(argv[i], "--any") == 0) {
            params.flags |= SEARCH_ANY;
            i++;
        } else if (strcmp(argv[i], "--to") == 0) {
            params.flags |= SEARCH_TO;
            i++;
        } else if (strcmp(argv[i], "--from") == 0) {
            params.flags |= SEARCH_FROM;
            i++;
        } else if (strcmp(argv[i], "--cc") == 0) {
            params.flags |= SEARCH_CC;
            i++;
        } else if (strcmp(argv[i], "--bcc") == 0) {
            params.flags |= SEARCH_BCC;
            i++;
        } else if (strcmp(argv[i], "--subject") == 0) {
            params.flags |= SEARCH_SUBJECT;
            i++;
        } else if (strcmp(argv[i], "--header") == 0) {
            params.flags |= SEARCH_HEADER;
            i++;
        } else if (strcmp(argv[i], "--body") == 0) {
            params.flags |= SEARCH_BODY;
            i++;
        } else if (strcmp(argv[i], "--folder") == 0) {
            params.flags |= SEARCH_FOLDER;
            i++;
        } else if (strcmp(argv[i], "--before") == 0 && i + 1 < argc) {
            if (parse_date(argv[i + 1], &params.date_before) != 0) {
                fprintf(stderr, "Invalid date format for --before (use YYYY-mm-dd)\n");
                return 1;
            }
            i += 2;
        } else if (strcmp(argv[i], "--after") == 0 && i + 1 < argc) {
            if (parse_date(argv[i + 1], &params.date_after) != 0) {
                fprintf(stderr, "Invalid date format for --after (use YYYY-mm-dd)\n");
                return 1;
            }
            i += 2;
        } else if (strcmp(argv[i], "--date") == 0 && i + 1 < argc) {
            time_t date;
            if (parse_date(argv[i + 1], &date) != 0) {
                fprintf(stderr, "Invalid date format for --date (use YYYY-mm-dd)\n");
                return 1;
            }
            /* Set before to end of day, after to start of day */
            params.date_after = date;
            params.date_before = date + 86400;  /* +24 hours */
            i += 2;
        } else if (strcmp(argv[i], "--id") == 0 && i + 1 < argc) {
            params.specific_id = atoi(argv[i + 1]);
            i += 2;
        } else if (strcmp(argv[i], "--full") == 0) {
            params.output_full = 1;
            i++;
        } else if (strcmp(argv[i], "--maildir") == 0 && i + 1 < argc) {
            params.maildir_path = argv[i + 1];
            i += 2;
        } else if (strcmp(argv[i], "--sqlite") == 0 && i + 1 < argc) {
            params.sqlite_path = argv[i + 1];
            i += 2;
        } else {
            /* Assume it's the search term */
            params.search_term = argv[i];
            i++;
        }
    }

    /* Default to SEARCH_ANY if no specific field selected */
    if (params.flags == 0 && params.search_term != NULL) {
        params.flags = SEARCH_ANY;
    }

    /* Open database */
    db_handle_t db;
    if (db_open(&db, cfg->db_path) != 0) {
        fprintf(stderr, "Failed to open database\n");
        return 1;
    }

    /* Execute search */
    int result = search_execute(&db, &params);

    db_close(&db);
    return result;
}

/* Print usage information */
static void print_usage(const char *progname) {
    printf("Usage: %s <command> [options]\n\n", progname);
    printf("Commands:\n");
    printf("  pull      Download emails from IMAP server to database\n");
    printf("  push      Upload emails from database to IMAP server\n");
    printf("  verify    Verify database against IMAP server\n");
    printf("  search    Search emails in database\n\n");
    printf("Options for pull/push/verify:\n");
    printf("  -h <host>:<port>  IMAP server (overrides config)\n");
    printf("  -u <user>         IMAP username\n");
    printf("  -p <password>     IMAP password\n");
    printf("  -db <path>        Database directory\n");
    printf("  -tls <yes|no>     Use TLS\n\n");
    printf("Options for search:\n");
    printf("  --any             Search all fields (default)\n");
    printf("  --to              Search To: field\n");
    printf("  --from            Search From: field\n");
    printf("  --cc              Search Cc: field\n");
    printf("  --bcc             Search Bcc: field\n");
    printf("  --subject         Search Subject: field\n");
    printf("  --header          Search all headers\n");
    printf("  --body            Search email body\n");
    printf("  --folder          Search folder path\n");
    printf("  --before <date>   Received before date (YYYY-mm-dd)\n");
    printf("  --after <date>    Received after date (YYYY-mm-dd)\n");
    printf("  --date <date>     Received on date (YYYY-mm-dd)\n");
    printf("  --id <num>        Display specific email by ID\n");
    printf("  --full            Display full RFC 2822 format\n");
    printf("  --maildir <path>  Export to maildir\n");
    printf("  --sqlite <db>     Export to SQLite database\n\n");
    printf("Config file: imap2sqlite.conf (current dir or ~/.config/imap2sqlite/)\n");
}

/* Main entry point */
int main(int argc, char *argv[]) {
    /* Setup signal handlers */
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    /* Initialize configuration */
    config_t cfg;
    config_init(&cfg);

    /* Load config file (ignore errors - we can work with command-line args only) */
    config_load(&cfg);

    /* Parse command-line overrides */
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 && i + 1 < argc) {
            config_override(&cfg, "host", argv[++i]);
        } else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc) {
            config_override(&cfg, "user", argv[++i]);
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            config_override(&cfg, "password", argv[++i]);
        } else if (strcmp(argv[i], "-db") == 0 && i + 1 < argc) {
            config_override(&cfg, "db", argv[++i]);
        } else if (strcmp(argv[i], "-tls") == 0 && i + 1 < argc) {
            config_override(&cfg, "tls", argv[++i]);
        }
    }

    /* Execute command */
    int result = 0;
    const char *command = argv[1];

    if (strcmp(command, "pull") == 0) {
        result = cmd_pull(&cfg);
    } else if (strcmp(command, "verify") == 0) {
        result = cmd_verify(&cfg);
    } else if (strcmp(command, "push") == 0) {
        result = cmd_push(&cfg);
    } else if (strcmp(command, "search") == 0) {
        result = cmd_search(argc, argv, &cfg);
    } else {
        fprintf(stderr, "Unknown command: %s\n\n", command);
        print_usage(argv[0]);
        result = 1;
    }

    config_free(&cfg);
    return result;
}
