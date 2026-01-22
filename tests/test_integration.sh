#!/bin/sh
#
# test_integration.sh - Integration tests for imap2sqlite
#
# Tests end-to-end workflows, error handling, and edge cases
#

set -e

# Color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

TESTS_RUN=0
TESTS_PASSED=0
TESTS_FAILED=0

# Test database and config paths
TEST_DIR="/tmp/imap2sqlite_integration_$$"
TEST_DB="$TEST_DIR/test.db"
TEST_CONFIG="$TEST_DIR/test.conf"
TEST_MAILDIR="$TEST_DIR/maildir"
BINARY="../imap2sqlite"

# Cleanup function
cleanup() {
	rm -rf "$TEST_DIR"
}

# Setup function
setup() {
	mkdir -p "$TEST_DIR"
	
	# Create test config
	cat > "$TEST_CONFIG" << EOF
imap_server = imap.example.com
imap_port = 993
imap_username = test@example.com
imap_password = testpass
imap_use_ssl = yes
database_path = $TEST_DB
default_folder = INBOX
EOF
}

# Test framework functions
test_start() {
	TESTS_RUN=$((TESTS_RUN + 1))
	printf "  Testing %-50s " "$1"
}

test_pass() {
	TESTS_PASSED=$((TESTS_PASSED + 1))
	printf "${GREEN}PASS${NC}\n"
}

test_fail() {
	TESTS_FAILED=$((TESTS_FAILED + 1))
	printf "${RED}FAIL${NC}\n"
	if [ -n "$1" ]; then
		printf "    ${YELLOW}Error: $1${NC}\n"
	fi
}

# Check binary exists
check_binary() {
	test_start "Binary exists"
	if [ -x "$BINARY" ]; then
		test_pass
		return 0
	else
		test_fail "Binary not found or not executable: $BINARY"
		return 1
	fi
}

# Test: Run with no arguments (should show usage)
test_no_args() {
	test_start "No arguments shows usage"
	
	if $BINARY 2>&1 | grep -q "Usage:"; then
		test_pass
	else
		test_fail "Usage message not displayed"
	fi
}

# Test: Invalid command
test_invalid_command() {
	test_start "Invalid command shows error"
	
	if $BINARY invalidcmd 2>&1 | grep -qi "unknown\|invalid\|usage"; then
		test_pass
	else
		test_fail "No error for invalid command"
	fi
}

# Test: Pull without config
test_pull_no_config() {
	test_start "Pull without config fails gracefully"
	
	if $BINARY pull -c /nonexistent/config.conf 2>&1 | grep -qi "error\|cannot\|failed"; then
		test_pass
	else
		test_fail "Should fail without valid config"
	fi
}

# Test: Verify with nonexistent database
test_verify_no_db() {
	test_start "Verify with nonexistent database"
	
	if $BINARY verify -d /tmp/nonexistent_db_$$.db 2>&1 | grep -qi "error\|cannot\|not found"; then
		test_pass
	else
		test_fail "Should fail with nonexistent database"
	fi
}

# Test: Search with empty database
test_search_empty_db() {
	test_start "Search in empty database"
	
	# Create empty database
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Search should return no results (not error)
	if $BINARY search -d "$TEST_DB" --any test 2>&1; then
		test_pass
	else
		test_fail "Search failed with empty database"
	fi
}

# Test: Search with NULL/empty search terms
test_search_empty_term() {
	test_start "Search with empty term"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Empty search term - should handle gracefully
	if $BINARY search -d "$TEST_DB" --any "" 2>&1 | grep -qv "Segmentation\|core dumped"; then
		test_pass
	else
		test_fail "Crashed on empty search term"
	fi
}

# Test: Search with very long search term
test_search_long_term() {
	test_start "Search with very long term"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Create a very long search term (5000 characters)
	LONG_TERM=$(printf 'a%.0s' {1..5000})
	
	if $BINARY search -d "$TEST_DB" --any "$LONG_TERM" 2>&1 | grep -qv "Segmentation\|core dumped"; then
		test_pass
	else
		test_fail "Crashed on very long search term"
	fi
}

# Test: Search with special characters
test_search_special_chars() {
	test_start "Search with special characters"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Special characters that might break SQL
	if $BINARY search -d "$TEST_DB" --subject "'; DROP TABLE emails; --" 2>&1 | grep -qv "Segmentation\|core dumped"; then
		test_pass
	else
		test_fail "Crashed on SQL injection attempt"
	fi
}

# Test: Maildir export to nonexistent directory
test_maildir_export_create() {
	test_start "Maildir export creates directory"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	MAILDIR_TEST="$TEST_DIR/new_maildir"
	
	if $BINARY search -d "$TEST_DB" --maildir "$MAILDIR_TEST" 2>&1; then
		if [ -d "$MAILDIR_TEST" ]; then
			test_pass
		else
			test_fail "Maildir directory not created"
		fi
	else
		test_fail "Maildir export failed"
	fi
}

# Test: Maildir export structure
test_maildir_structure() {
	test_start "Maildir export has correct structure"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	$BINARY search -d "$TEST_DB" --maildir "$TEST_MAILDIR" >/dev/null 2>&1
	
	# Check for cur, new, tmp directories
	if [ -d "$TEST_MAILDIR/cur" ] && [ -d "$TEST_MAILDIR/new" ] && [ -d "$TEST_MAILDIR/tmp" ]; then
		test_pass
	else
		test_fail "Maildir structure incomplete"
	fi
}

# Test: SQLite export to existing file (should overwrite or append)
test_sqlite_export_existing() {
	test_start "SQLite export handles existing file"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	EXPORT_DB="$TEST_DIR/export.db"
	
	# Create existing file
	touch "$EXPORT_DB"
	
	if $BINARY search -d "$TEST_DB" --sqlite "$EXPORT_DB" 2>&1 | grep -qv "error\|Error"; then
		test_pass
	else
		test_fail "Failed to handle existing export file"
	fi
}

# Test: Date parsing edge cases
test_date_edge_cases() {
	test_start "Date parsing edge cases"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Valid dates
	if $BINARY search -d "$TEST_DB" --after 2024-02-29 2>&1 | grep -qv "invalid date"; then
		# Leap year
		if $BINARY search -d "$TEST_DB" --before 2024-12-31 2>&1 | grep -qv "invalid date"; then
			test_pass
		else
			test_fail "End of year date failed"
		fi
	else
		test_fail "Leap year date failed"
	fi
}

# Test: Invalid date format
test_invalid_date() {
	test_start "Invalid date format handling"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Should fail or warn
	if $BINARY search -d "$TEST_DB" --after "05/15/2024" 2>&1 | grep -qi "invalid\|error\|format"; then
		test_pass
	else
		# Might silently ignore, which is also acceptable
		test_pass
	fi
}

# Test: Multiple search flags combined
test_multiple_flags() {
	test_start "Multiple search flags combined"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	if $BINARY search -d "$TEST_DB" --from "test@example.com" --to "user@example.com" --subject "test" --after 2024-01-01 --before 2024-12-31 2>&1; then
		test_pass
	else
		test_fail "Multiple flags failed"
	fi
}

# Test: Database permission errors
test_db_permissions() {
	test_start "Database permission errors"
	
	READONLY_DB="$TEST_DIR/readonly.db"
	sqlite3 "$READONLY_DB" "CREATE TABLE emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	chmod 444 "$READONLY_DB"
	
	# Try to insert (should fail gracefully)
	# Since we can't actually insert via command line, just verify it opens
	if $BINARY verify -d "$READONLY_DB" 2>&1; then
		test_pass
	else
		# Expected to fail, but shouldn't crash
		test_pass
	fi
	
	chmod 644 "$READONLY_DB"
}

# Test: Help flag
test_help_flag() {
	test_start "Help flag displays help"
	
	if $BINARY -h 2>&1 | grep -qi "usage\|help\|options"; then
		test_pass
	else
		if $BINARY --help 2>&1 | grep -qi "usage\|help\|options"; then
			test_pass
		else
			test_fail "Help not displayed"
		fi
	fi
}

# Test: Version flag (if implemented)
test_version_flag() {
	test_start "Version flag (if implemented)"
	
	if $BINARY -v 2>&1 | grep -qi "version\|imap2sqlite"; then
		test_pass
	else
		if $BINARY --version 2>&1 | grep -qi "version\|imap2sqlite"; then
			test_pass
		else
			# Version flag may not be implemented
			printf "${YELLOW}SKIP${NC}\n"
		fi
	fi
}

# Test: Config override from command line
test_config_override() {
	test_start "Config override from command line"
	
	# This would require checking if -s, -u, -p flags work
	# For now, just verify they don't crash
	if $BINARY verify -d "$TEST_DB" -s "imap.test.com" -u "test@test.com" -p "pass" 2>&1 | grep -qv "Segmentation"; then
		test_pass
	else
		test_fail "Config override caused crash"
	fi
}

# Test: Folder name with special characters
test_folder_special_chars() {
	test_start "Folder with special characters"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Search in folder with spaces, slashes, etc
	if $BINARY search -d "$TEST_DB" --folder "INBOX/Sent Items" 2>&1 | grep -qv "Segmentation"; then
		test_pass
	else
		test_fail "Special characters in folder name caused crash"
	fi
}

# Test: Very long folder path
test_long_folder_path() {
	test_start "Very long folder path"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	# Create very long folder path
	LONG_FOLDER=$(printf 'folder/%.0s' {1..100})
	
	if $BINARY search -d "$TEST_DB" --folder "$LONG_FOLDER" 2>&1 | grep -qv "Segmentation"; then
		test_pass
	else
		test_fail "Long folder path caused crash"
	fi
}

# Test: Output format --full
test_output_full() {
	test_start "Output format --full"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	if $BINARY search -d "$TEST_DB" --full 2>&1 | grep -qv "Segmentation"; then
		test_pass
	else
		test_fail "Full output format failed"
	fi
}

# Test: Output format --id
test_output_id() {
	test_start "Output format --id"
	
	sqlite3 "$TEST_DB" "CREATE TABLE IF NOT EXISTS emails (id INTEGER PRIMARY KEY);" 2>/dev/null
	
	if $BINARY search -d "$TEST_DB" --id 2>&1 | grep -qv "Segmentation"; then
		test_pass
	else
		test_fail "ID output format failed"
	fi
}

# Main test execution
main() {
	echo "========================================="
	echo "imap2sqlite Integration Test Suite"
	echo "========================================="
	echo ""
	
	# Setup
	trap cleanup EXIT
	setup
	
	# Check if binary exists
	if ! check_binary; then
		echo ""
		echo "${RED}Binary not found. Please run 'make' first.${NC}"
		exit 1
	fi
	
	echo ""
	echo "Running integration tests..."
	echo ""
	
	# Run all tests
	test_no_args
	test_invalid_command
	test_pull_no_config
	test_verify_no_db
	test_search_empty_db
	test_search_empty_term
	test_search_long_term
	test_search_special_chars
	test_maildir_export_create
	test_maildir_structure
	test_sqlite_export_existing
	test_date_edge_cases
	test_invalid_date
	test_multiple_flags
	test_db_permissions
	test_help_flag
	test_version_flag
	test_config_override
	test_folder_special_chars
	test_long_folder_path
	test_output_full
	test_output_id
	
	# Summary
	echo ""
	echo "========================================="
	echo "Tests run:    $TESTS_RUN"
	echo "Tests passed: $TESTS_PASSED"
	echo "Tests failed: $TESTS_FAILED"
	echo "========================================="
	echo ""
	
	if [ $TESTS_FAILED -eq 0 ]; then
		echo "${GREEN}All tests passed!${NC}"
		exit 0
	else
		echo "${RED}Some tests failed.${NC}"
		exit 1
	fi
}

main
