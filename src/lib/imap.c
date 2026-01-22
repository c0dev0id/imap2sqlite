/* imap.c - IMAP protocol handling implementation */
#include "imap.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <ctype.h>

/* Initialize SSL library (OpenSSL/LibreSSL compatible) */
static void init_openssl(void) {
    static int initialized = 0;
    if (!initialized) {
#if OPENSSL_VERSION_NUMBER < 0x10100000L || defined(LIBRESSL_VERSION_NUMBER)
        /* OpenSSL < 1.1.0 or LibreSSL */
        SSL_library_init();
        SSL_load_error_strings();
        OpenSSL_add_all_algorithms();
#else
        /* OpenSSL >= 1.1.0 (auto-initialization) */
        OPENSSL_init_ssl(0, NULL);
#endif
        initialized = 1;
    }
}

/* Read a line from IMAP server (with or without TLS) */
static int imap_read_line(imap_handle_t *handle, char *buffer, size_t size) {
    size_t pos = 0;
    while (pos < size - 1) {
        char c;
        int n;

        if (handle->ssl != NULL) {
            n = SSL_read(handle->ssl, &c, 1);
        } else {
            n = read(handle->sockfd, &c, 1);
        }

        if (n <= 0) {
            return -1;
        }

        buffer[pos++] = c;
        if (c == '\n') {
            break;
        }
    }
    buffer[pos] = '\0';
    return pos;
}

/* Write data to IMAP server (with or without TLS) */
static int imap_write(imap_handle_t *handle, const char *data, size_t len) {
    if (handle->ssl != NULL) {
        return SSL_write(handle->ssl, data, len);
    } else {
        return write(handle->sockfd, data, len);
    }
}

/* Send command to IMAP server and get response tag */
static char *imap_send_command(imap_handle_t *handle, const char *command) {
    char cmd_buffer[8192];
    char *tag = malloc(16);
    if (tag == NULL) {
        return NULL;
    }

    snprintf(tag, 16, "A%04d", handle->tag_counter++);
    snprintf(cmd_buffer, sizeof(cmd_buffer), "%s %s\r\n", tag, command);

    if (imap_write(handle, cmd_buffer, strlen(cmd_buffer)) < 0) {
        free(tag);
        return NULL;
    }

    return tag;
}

/* Read IMAP response until we get the tagged response */
static int imap_read_response(imap_handle_t *handle, const char *tag, char **response_data, size_t *data_len) {
    char line[8192];
    size_t capacity = 8192;
    size_t used = 0;
    char *buffer = malloc(capacity);
    if (buffer == NULL) {
        return -1;
    }
    buffer[0] = '\0';

    while (1) {
        if (imap_read_line(handle, line, sizeof(line)) <= 0) {
            free(buffer);
            return -1;
        }

        /* Append line to buffer */
        size_t line_len = strlen(line);
        if (used + line_len >= capacity) {
            capacity *= 2;
            char *new_buffer = realloc(buffer, capacity);
            if (new_buffer == NULL) {
                free(buffer);
                return -1;
            }
            buffer = new_buffer;
        }
        strcpy(buffer + used, line);
        used += line_len;

        /* Check if this is our tagged response */
        if (strncmp(line, tag, strlen(tag)) == 0) {
            /* Check if OK or error */
            if (strstr(line, " OK") != NULL) {
                if (response_data != NULL) {
                    *response_data = buffer;
                    if (data_len != NULL) {
                        *data_len = used;
                    }
                } else {
                    free(buffer);
                }
                return 0;
            } else {
                fprintf(stderr, "IMAP error: %s", line);
                free(buffer);
                return -1;
            }
        }
    }
}

/* Connect to IMAP server */
int imap_connect(imap_handle_t *handle, const char *host, int port, int use_tls) {
    if (handle == NULL || host == NULL) {
        return -1;
    }

    memset(handle, 0, sizeof(imap_handle_t));
    handle->host = safe_strdup(host);
    handle->port = port;
    handle->use_tls = use_tls;
    handle->tag_counter = 1;

    /* Resolve hostname */
    struct hostent *he = gethostbyname(host);
    if (he == NULL) {
        fprintf(stderr, "Failed to resolve hostname: %s\n", host);
        return -1;
    }

    /* Create socket */
    handle->sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (handle->sockfd < 0) {
        perror("socket");
        free(handle->host);
        return -1;
    }

    /* Connect to server */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    memcpy(&server_addr.sin_addr, he->h_addr_list[0], he->h_length);

    if (connect(handle->sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(handle->sockfd);
        free(handle->host);
        return -1;
    }

    /* Read greeting */
    char greeting[1024];
    if (imap_read_line(handle, greeting, sizeof(greeting)) <= 0) {
        fprintf(stderr, "Failed to read IMAP greeting\n");
        close(handle->sockfd);
        free(handle->host);
        return -1;
    }

    /* Initialize TLS if requested */
    if (use_tls) {
        init_openssl();

#if OPENSSL_VERSION_NUMBER < 0x10100000L || defined(LIBRESSL_VERSION_NUMBER)
        SSL_CTX *ctx = SSL_CTX_new(SSLv23_client_method());
#else
        SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
#endif
        if (ctx == NULL) {
            ERR_print_errors_fp(stderr);
            close(handle->sockfd);
            free(handle->host);
            return -1;
        }
        handle->ssl_ctx = ctx;

        SSL *ssl = SSL_new(ctx);
        if (ssl == NULL) {
            ERR_print_errors_fp(stderr);
            SSL_CTX_free(ctx);
            close(handle->sockfd);
            free(handle->host);
            return -1;
        }
        handle->ssl = ssl;

        SSL_set_fd(ssl, handle->sockfd);
        if (SSL_connect(ssl) != 1) {
            ERR_print_errors_fp(stderr);
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            close(handle->sockfd);
            free(handle->host);
            return -1;
        }
    }

    return 0;
}

/* Authenticate with IMAP server */
int imap_login(imap_handle_t *handle, const char *user, const char *password) {
    if (handle == NULL || user == NULL || password == NULL) {
        return -1;
    }

    char command[1024];
    snprintf(command, sizeof(command), "LOGIN %s %s", user, password);

    char *tag = imap_send_command(handle, command);
    if (tag == NULL) {
        return -1;
    }

    int result = imap_read_response(handle, tag, NULL, NULL);
    free(tag);
    return result;
}

/* Disconnect from IMAP server */
void imap_disconnect(imap_handle_t *handle) {
    if (handle == NULL) {
        return;
    }

    /* Send LOGOUT */
    if (handle->sockfd >= 0) {
        char *tag = imap_send_command(handle, "LOGOUT");
        if (tag != NULL) {
            imap_read_response(handle, tag, NULL, NULL);
            free(tag);
        }
    }

    /* Clean up TLS */
    if (handle->ssl != NULL) {
        SSL_shutdown(handle->ssl);
        SSL_free(handle->ssl);
    }
    if (handle->ssl_ctx != NULL) {
        SSL_CTX_free(handle->ssl_ctx);
    }

    /* Close socket */
    if (handle->sockfd >= 0) {
        close(handle->sockfd);
    }

    free(handle->host);
    free(handle->current_folder);
    memset(handle, 0, sizeof(imap_handle_t));
}

/* List all folders */
imap_folder_t *imap_list_folders(imap_handle_t *handle) {
    if (handle == NULL) {
        return NULL;
    }

    char *tag = imap_send_command(handle, "LIST \"\" \"*\"");
    if (tag == NULL) {
        return NULL;
    }

    char *response = NULL;
    if (imap_read_response(handle, tag, &response, NULL) != 0) {
        free(tag);
        return NULL;
    }
    free(tag);

    /* Parse LIST response to extract folder names */
    imap_folder_t *head = NULL;
    imap_folder_t *tail = NULL;

    char *line = strtok(response, "\n");
    while (line != NULL) {
        /* Look for * LIST lines */
        if (strstr(line, "* LIST") != NULL) {
            /* Extract folder name (quoted or unquoted after last space) */
            char *last_quote = strrchr(line, '"');
            if (last_quote != NULL && last_quote > line + 1) {
                char *first_quote = last_quote - 1;
                while (first_quote > line && *first_quote != '"') {
                    first_quote--;
                }
                if (*first_quote == '"') {
                    size_t len = last_quote - first_quote - 1;
                    char *folder_name = malloc(len + 1);
                    if (folder_name != NULL) {
                        strncpy(folder_name, first_quote + 1, len);
                        folder_name[len] = '\0';

                        imap_folder_t *folder = malloc(sizeof(imap_folder_t));
                        if (folder != NULL) {
                            folder->name = folder_name;
                            folder->next = NULL;
                            if (tail == NULL) {
                                head = tail = folder;
                            } else {
                                tail->next = folder;
                                tail = folder;
                            }
                        }
                    }
                }
            }
        }
        line = strtok(NULL, "\n");
    }

    free(response);
    return head;
}

/* Free folder list */
void imap_free_folder_list(imap_folder_t *folders) {
    while (folders != NULL) {
        imap_folder_t *next = folders->next;
        free(folders->name);
        free(folders);
        folders = next;
    }
}

/* Select a folder */
int imap_select_folder(imap_handle_t *handle, const char *folder) {
    if (handle == NULL || folder == NULL) {
        return -1;
    }

    char command[1024];
    snprintf(command, sizeof(command), "SELECT \"%s\"", folder);

    char *tag = imap_send_command(handle, command);
    if (tag == NULL) {
        return -1;
    }

    int result = imap_read_response(handle, tag, NULL, NULL);
    free(tag);

    if (result == 0) {
        free(handle->current_folder);
        handle->current_folder = safe_strdup(folder);
    }

    return result;
}

/* Get message count in current folder */
int imap_get_message_count(imap_handle_t *handle) {
    if (handle == NULL) {
        return -1;
    }

    char *tag = imap_send_command(handle, "STATUS \"INBOX\" (MESSAGES)");
    if (tag == NULL) {
        return -1;
    }

    char *response = NULL;
    if (imap_read_response(handle, tag, &response, NULL) != 0) {
        free(tag);
        return -1;
    }
    free(tag);

    /* Parse response for message count */
    int count = 0;
    char *msg_str = strstr(response, "MESSAGES ");
    if (msg_str != NULL) {
        sscanf(msg_str + 9, "%d", &count);
    }
    free(response);

    return count;
}

/* Fetch email by sequence number - stub for now as full IMAP parser is complex */
email_t *imap_fetch_email(imap_handle_t *handle, int seq_num, const char *folder) {
    (void)seq_num;   /* Suppress unused parameter warning */
    (void)folder;    /* Suppress unused parameter warning */

    if (handle == NULL) {
        return NULL;
    }

    /* This is a simplified stub - a full implementation would parse IMAP FETCH responses */
    fprintf(stderr, "Note: IMAP fetch not fully implemented in this version\n");
    return NULL;
}

/* Upload email to folder */
int imap_append_email(imap_handle_t *handle, const char *folder, const email_t *email) {
    if (handle == NULL || folder == NULL || email == NULL || email->raw_message == NULL) {
        return -1;
    }

    /* Format: APPEND "folder" {size}\r\n<message data> */
    char command[1024];
    snprintf(command, sizeof(command), "APPEND \"%s\" {%zu}", folder, strlen(email->raw_message));

    char *tag = imap_send_command(handle, command);
    if (tag == NULL) {
        return -1;
    }

    /* Wait for continuation response (+ ...) */
    char response[256];
    if (imap_read_line(handle, response, sizeof(response)) <= 0 || response[0] != '+') {
        free(tag);
        return -1;
    }

    /* Send message data */
    imap_write(handle, email->raw_message, strlen(email->raw_message));
    imap_write(handle, "\r\n", 2);

    int result = imap_read_response(handle, tag, NULL, NULL);
    free(tag);
    return result;
}

/* Create folder if it doesn't exist */
int imap_create_folder(imap_handle_t *handle, const char *folder) {
    if (handle == NULL || folder == NULL) {
        return -1;
    }

    char command[1024];
    snprintf(command, sizeof(command), "CREATE \"%s\"", folder);

    char *tag = imap_send_command(handle, command);
    if (tag == NULL) {
        return -1;
    }

    int result = imap_read_response(handle, tag, NULL, NULL);
    free(tag);
    return result;
}
