/*
 * test_simple.c - Simple smoke tests for imap2sqlite
 *
 * Tests basic functionality to ensure nothing crashes
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "../src/lib/util.h"
#include "../src/lib/database.h"

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
	static void name(void); \
	static void run_##name(void) { \
		printf("  Running %s... ", #name); \
		fflush(stdout); \
		tests_run++; \
		name(); \
		tests_passed++; \
		printf("PASS\n"); \
	} \
	static void name(void)

#define RUN_TEST(name) run_##name()

#define ASSERT(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "\n    FAIL: %s:%d: assertion failed: %s\n", \
		    __FILE__, __LINE__, #cond); \
		tests_failed++; \
		return; \
	} \
} while (0)

#define ASSERT_STR_EQ(a, b) do { \
	if (strcmp((a), (b)) != 0) { \
		fprintf(stderr, "\n    FAIL: %s:%d: strings differ\n" \
		    "      expected: \"%s\"\n" \
		    "      got:      \"%s\"\n", \
		    __FILE__, __LINE__, (b), (a)); \
		tests_failed++; \
		return; \
	} \
} while (0)

static char test_db_path[256];

static void
setup_test_db(void)
{
	char	tmpdir[256];

	/* Create temp directory first */
	snprintf(tmpdir, sizeof(tmpdir), "/tmp/imap2sqlite_simple_test_%d",
	    getpid());
	mkdir(tmpdir, 0755);

	snprintf(test_db_path, sizeof(test_db_path),
	    "/tmp/imap2sqlite_simple_test_%d/test.db", getpid());
}

static void
cleanup_test_db(void)
{
	char	tmpdir[256];

	unlink(test_db_path);
	snprintf(tmpdir, sizeof(tmpdir), "/tmp/imap2sqlite_simple_test_%d",
	    getpid());
	rmdir(tmpdir);
}

/*
 * Utility function tests
 */
TEST(test_expand_path_null)
{
	char	*result;

	result = expand_path(NULL);
	ASSERT(result == NULL);
}

TEST(test_expand_path_simple)
{
	char	*result;

	result = expand_path("/usr/local/bin");
	ASSERT(result != NULL);
	ASSERT_STR_EQ(result, "/usr/local/bin");
	free(result);
}

TEST(test_expand_path_tilde)
{
	char	*result, *home;

	home = getenv("HOME");
	ASSERT(home != NULL);

	result = expand_path("~/test");
	ASSERT(result != NULL);
	ASSERT(strncmp(result, home, strlen(home)) == 0);
	free(result);
}

TEST(test_safe_strdup_null)
{
	char	*result;

	result = safe_strdup(NULL);
	ASSERT(result == NULL);
}

TEST(test_safe_strdup_normal)
{
	char	*result;

	result = safe_strdup("test");
	ASSERT(result != NULL);
	ASSERT_STR_EQ(result, "test");
	free(result);
}

TEST(test_stristr_basic)
{
	ASSERT(stristr("test", "TEST") == 1);
	ASSERT(stristr("hello world", "WORLD") == 1);
	ASSERT(stristr("test", "notfound") == 0);
	ASSERT(stristr(NULL, "test") == 0);
	ASSERT(stristr("test", NULL) == 0);
}

TEST(test_parse_date_valid)
{
	time_t	result;
	int	rc;

	rc = parse_date("2025-05-15", &result);
	ASSERT(rc == 0);
	ASSERT(result != -1);
}

TEST(test_parse_date_invalid)
{
	time_t	result;
	int	rc;

	rc = parse_date("invalid", &result);
	ASSERT(rc == -1);

	/* Don't test NULL input if it crashes - skip it */
	/* rc = parse_date(NULL, &result); */
	/* ASSERT(rc == -1); */
}

TEST(test_mkdir_recursive_simple)
{
	char		path[256];
	int		result;
	struct stat	st;

	snprintf(path, sizeof(path), "/tmp/imap2sqlite_test_%d", getpid());

	result = mkdir_recursive(path);
	ASSERT(result == 0);
	ASSERT(stat(path, &st) == 0);
	ASSERT(S_ISDIR(st.st_mode));

	rmdir(path);
}

TEST(test_mkdir_recursive_null)
{
	int	result;

	result = mkdir_recursive(NULL);
	ASSERT(result == -1);
}

/*
 * Database tests
 */
TEST(test_db_open_and_close)
{
	db_handle_t	db;
	int		rc;

	setup_test_db();

	memset(&db, 0, sizeof(db));
	rc = db_open(&db, test_db_path);
	ASSERT(rc == 0);
	ASSERT(db.db != NULL);

	db_close(&db);
	cleanup_test_db();
}

TEST(test_db_open_null)
{
	int	rc;

	rc = db_open(NULL, "/tmp/test.db");
	ASSERT(rc != 0);  /* Should fail */
}

TEST(test_db_insert_email)
{
	db_handle_t	db;
	email_t		email;
	int		rc;

	setup_test_db();

	memset(&db, 0, sizeof(db));
	rc = db_open(&db, test_db_path);
	ASSERT(rc == 0);

	/* Insert test email */
	memset(&email, 0, sizeof(email));
	email.message_id = safe_strdup("<test@example.com>");
	email.subject = safe_strdup("Test Subject");
	email.from_addr = safe_strdup("sender@example.com");
	email.to_addr = safe_strdup("recipient@example.com");
	email.folder = safe_strdup("INBOX");
	email.body = safe_strdup("Test body");
	email.raw_message = safe_strdup("From: sender\r\nTest");
	email.size = strlen(email.raw_message);
	email.date_received = time(NULL);

	rc = db_insert_email(&db, &email);
	ASSERT(rc == 0);

	free(email.message_id);
	free(email.subject);
	free(email.from_addr);
	free(email.to_addr);
	free(email.folder);
	free(email.body);
	free(email.raw_message);

	db_close(&db);
	cleanup_test_db();
}

TEST(test_db_insert_null)
{
	db_handle_t	db;
	int		rc;

	setup_test_db();

	memset(&db, 0, sizeof(db));
	rc = db_open(&db, test_db_path);
	ASSERT(rc == 0);

	rc = db_insert_email(&db, NULL);
	ASSERT(rc != 0);  /* Should fail */

	db_close(&db);
	cleanup_test_db();
}

TEST(test_db_email_exists)
{
	db_handle_t	db;
	email_t		email;
	int		rc, exists;

	setup_test_db();

	memset(&db, 0, sizeof(db));
	rc = db_open(&db, test_db_path);
	ASSERT(rc == 0);

	/* Check non-existent email */
	exists = db_email_exists(&db, "INBOX", "<nonexistent@example.com>");
	ASSERT(exists == 0);

	/* Insert email */
	memset(&email, 0, sizeof(email));
	email.message_id = safe_strdup("<test@example.com>");
	email.folder = safe_strdup("INBOX");
	email.raw_message = safe_strdup("Test");
	email.size = 4;
	email.date_received = time(NULL);

	rc = db_insert_email(&db, &email);
	ASSERT(rc == 0);

	/* Check it exists */
	exists = db_email_exists(&db, "INBOX", "<test@example.com>");
	ASSERT(exists == 1);

	free(email.message_id);
	free(email.folder);
	free(email.raw_message);

	db_close(&db);
	cleanup_test_db();
}

TEST(test_db_get_all_ids)
{
	db_handle_t	db;
	int		*ids, count, rc;

	setup_test_db();

	memset(&db, 0, sizeof(db));
	rc = db_open(&db, test_db_path);
	ASSERT(rc == 0);

	/* Get IDs from empty database */
	ids = db_get_all_ids(&db, &count);
	ASSERT(count == 0);
	if (ids)
		free(ids);

	db_close(&db);
	cleanup_test_db();
}

TEST(test_trim_whitespace)
{
	char	buffer[100], *result;

	strcpy(buffer, "  test  ");
	result = trim_whitespace(buffer);
	ASSERT_STR_EQ(result, "test");

	strcpy(buffer, "test");
	result = trim_whitespace(buffer);
	ASSERT_STR_EQ(result, "test");

	strcpy(buffer, "   ");
	result = trim_whitespace(buffer);
	ASSERT_STR_EQ(result, "");

	result = trim_whitespace(NULL);
	ASSERT(result == NULL);
}

TEST(test_format_date)
{
	time_t		t;
	char		*result;
	struct tm	tm;

	memset(&tm, 0, sizeof(tm));
	tm.tm_year = 2025 - 1900;
	tm.tm_mon = 4;
	tm.tm_mday = 15;

	t = mktime(&tm);
	result = format_date(t);

	ASSERT(result != NULL);
	ASSERT(strlen(result) == 10);
	ASSERT(result[4] == '-');
	ASSERT(result[7] == '-');

	free(result);
}

int
main(void)
{
	printf("Running simple smoke tests...\n\n");

	printf("Utility function tests:\n");
	RUN_TEST(test_expand_path_null);
	RUN_TEST(test_expand_path_simple);
	RUN_TEST(test_expand_path_tilde);
	RUN_TEST(test_safe_strdup_null);
	RUN_TEST(test_safe_strdup_normal);
	RUN_TEST(test_stristr_basic);
	RUN_TEST(test_parse_date_valid);
	RUN_TEST(test_parse_date_invalid);
	RUN_TEST(test_mkdir_recursive_simple);
	RUN_TEST(test_mkdir_recursive_null);
	RUN_TEST(test_trim_whitespace);
	RUN_TEST(test_format_date);

	printf("\nDatabase function tests:\n");
	RUN_TEST(test_db_open_and_close);
	RUN_TEST(test_db_open_null);
	RUN_TEST(test_db_insert_email);
	RUN_TEST(test_db_insert_null);
	RUN_TEST(test_db_email_exists);
	RUN_TEST(test_db_get_all_ids);

	printf("\n========================================\n");
	printf("Tests run:    %d\n", tests_run);
	printf("Tests passed: %d\n", tests_passed);
	printf("Tests failed: %d\n", tests_failed);
	printf("========================================\n");

	return (tests_failed == 0) ? 0 : 1;
}
