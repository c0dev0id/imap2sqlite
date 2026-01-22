/* config.c - Configuration file parsing implementation */
#include "config.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Initialize configuration with default values */
void config_init(config_t *cfg) {
    memset(cfg, 0, sizeof(config_t));
    cfg->imap_port = 993;  /* Default IMAP SSL port */
    cfg->use_tls = 1;      /* Use TLS by default */
    cfg->db_path = expand_path("~/.local/imap2sqlite");
}

/* Free configuration resources */
void config_free(config_t *cfg) {
    if (cfg == NULL) {
        return;
    }
    free(cfg->imap_host);
    free(cfg->imap_user);
    free(cfg->imap_password);
    free(cfg->db_path);
    memset(cfg, 0, sizeof(config_t));
}

/* Load configuration from file. Returns 0 on success, -1 on error */
int config_load_file(config_t *cfg, const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        return -1;
    }

    char line[1024];
    int line_num = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_num++;
        char *trimmed = trim_whitespace(line);

        /* Skip empty lines and comments */
        if (trimmed[0] == '\0' || trimmed[0] == '#') {
            continue;
        }

        /* Parse key=value */
        char *equals = strchr(trimmed, '=');
        if (equals == NULL) {
            fprintf(stderr, "Warning: Invalid line %d in %s\n", line_num, filepath);
            continue;
        }

        *equals = '\0';
        char *key = trim_whitespace(trimmed);
        char *value = trim_whitespace(equals + 1);

        /* Apply configuration */
        if (strcmp(key, "host") == 0) {
            free(cfg->imap_host);
            cfg->imap_host = safe_strdup(value);
        } else if (strcmp(key, "port") == 0) {
            cfg->imap_port = atoi(value);
        } else if (strcmp(key, "user") == 0) {
            free(cfg->imap_user);
            cfg->imap_user = safe_strdup(value);
        } else if (strcmp(key, "password") == 0) {
            free(cfg->imap_password);
            cfg->imap_password = safe_strdup(value);
        } else if (strcmp(key, "tls") == 0) {
            cfg->use_tls = (strcmp(value, "yes") == 0 || strcmp(value, "1") == 0 || strcmp(value, "true") == 0);
        } else if (strcmp(key, "db_path") == 0) {
            free(cfg->db_path);
            cfg->db_path = expand_path(value);
        } else {
            fprintf(stderr, "Warning: Unknown configuration key '%s' at line %d\n", key, line_num);
        }
    }

    fclose(fp);
    return 0;
}

/* Find and load configuration file from standard locations */
int config_load(config_t *cfg) {
    /* Try current directory first */
    if (access("imap2sqlite.conf", F_OK) == 0) {
        return config_load_file(cfg, "imap2sqlite.conf");
    }

    /* Try ~/.config/imap2sqlite/imap2sqlite.conf */
    char *config_path = expand_path("~/.config/imap2sqlite/imap2sqlite.conf");
    if (config_path != NULL && access(config_path, F_OK) == 0) {
        int result = config_load_file(cfg, config_path);
        free(config_path);
        return result;
    }
    free(config_path);

    return -1;  /* No config file found */
}

/* Override configuration from command line arguments */
void config_override(config_t *cfg, const char *key, const char *value) {
    if (strcmp(key, "host") == 0) {
        free(cfg->imap_host);
        /* Parse host:port if present */
        char *colon = strchr(value, ':');
        if (colon != NULL) {
            cfg->imap_host = strndup(value, colon - value);
            cfg->imap_port = atoi(colon + 1);
        } else {
            cfg->imap_host = safe_strdup(value);
        }
    } else if (strcmp(key, "port") == 0) {
        cfg->imap_port = atoi(value);
    } else if (strcmp(key, "user") == 0) {
        free(cfg->imap_user);
        cfg->imap_user = safe_strdup(value);
    } else if (strcmp(key, "password") == 0) {
        free(cfg->imap_password);
        cfg->imap_password = safe_strdup(value);
    } else if (strcmp(key, "tls") == 0) {
        cfg->use_tls = (strcmp(value, "yes") == 0 || strcmp(value, "1") == 0 || strcmp(value, "true") == 0);
    } else if (strcmp(key, "db") == 0 || strcmp(key, "db_path") == 0) {
        free(cfg->db_path);
        cfg->db_path = expand_path(value);
    }
}
