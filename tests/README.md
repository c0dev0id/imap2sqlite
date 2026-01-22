# imap2sqlite Test Suite

This directory contains comprehensive tests for the imap2sqlite project.

## Test Structure

The test suite is organized into the following test files:

### Unit Tests

- **test_util.c** - Tests for utility functions (util.h/util.c)
  - Path expansion and tilde handling
  - Recursive directory creation
  - Date parsing and formatting
  - String utilities (safe_strdup, trim_whitespace, stristr)
  - Edge cases: NULL inputs, empty strings, very long strings
  - Boundary conditions for date parsing

- **test_database.c** - Tests for database operations (database.h/database.c)
  - Database creation and opening
  - Email insertion with various field combinations
  - Search functionality with filters
  - Statistics gathering
  - NULL pointer handling
  - Special characters and very long strings
  - Duplicate handling

- **test_config.c** - Tests for configuration parsing (config.h/config.c)
  - Config file loading from various paths
  - Comment and whitespace handling
  - Missing or malformed configuration
  - Boolean and numeric value parsing
  - Config overrides from command line
  - Edge cases: empty values, very long lines, unknown options

### Integration Tests

- **test_integration.sh** - End-to-end tests
  - Full command workflows (pull/push/verify/search)
  - Maildir export functionality
  - SQLite export functionality
  - Error handling and recovery
  - Signal handling (SIGINT/SIGTERM)

## Running Tests

### Build and Run All Tests

```sh
make test
```

This will compile all test executables and run them, showing a summary of results.

### Run Individual Test Suites

```sh
# Utility tests
./tests/test_util

# Database tests
./tests/test_database

# Configuration tests
./tests/test_config

# Integration tests
sh tests/test_integration.sh
```

### Build Test Executables Only

```sh
make tests
```

### Clean Test Build Artifacts

```sh
make clean-tests
```

## Test Coverage

The test suite covers:

### Positive Cases
- Normal expected behavior with valid inputs
- Typical use cases for each function
- Standard workflows

### Negative Cases
- Invalid inputs (NULL pointers, empty strings)
- Missing required data
- File/database access errors
- Network errors (for IMAP operations)

### Edge Cases
- Boundary conditions (very long strings, maximum values)
- Empty/minimal data
- Special characters in strings
- Date edge cases (leap years, end of year, invalid dates)
- Filesystem edge cases (existing directories, permissions)

### Wrong Input
- Malformed configuration files
- Invalid date formats
- Invalid email addresses
- Corrupted database files
- Incorrect command-line arguments

### Undefined Behavior
- NULL pointer handling
- Uninitialized structures
- Memory allocation failures
- Resource cleanup

## Test Framework

The tests use a simple custom testing framework with macros:

- `TEST(name)` - Define a test function
- `RUN_TEST(name)` - Execute a test
- `ASSERT(condition)` - Assert that a condition is true
- `ASSERT_STR_EQ(actual, expected)` - Assert string equality

Tests automatically count passes and failures, providing a summary at the end.

## Adding New Tests

To add a new test:

1. Add a new test file in `tests/test_*.c`
2. Include the header of the module you're testing
3. Define test cases using the `TEST()` macro
4. Add `RUN_TEST()` calls in `main()`
5. Update the Makefile to build the new test executable
6. Update this README with the test description

Example:

```c
TEST(test_my_function_valid)
{
	int result;

	result = my_function("valid input");
	ASSERT(result == 0);
}

int
main(void)
{
	printf("Running my tests...\n");
	RUN_TEST(test_my_function_valid);
	
	printf("\nTests run: %d, passed: %d, failed: %d\n",
	    tests_run, tests_passed, tests_failed);
	
	return (tests_failed == 0) ? 0 : 1;
}
```

## Test Data

Test data files and fixtures are created on-the-fly in `/tmp` with unique names based on process ID to avoid conflicts. All tests clean up their temporary files after execution.

## Continuous Integration

These tests are designed to be run in CI environments. Exit codes:
- `0` - All tests passed
- `1` - One or more tests failed

## Known Limitations

- IMAP tests are currently stubs due to the IMAP implementation being incomplete
- Some tests require write access to `/tmp`
- Integration tests require a valid SQLite3 installation
- Some filesystem permission tests may behave differently on different platforms

## Troubleshooting

If tests fail:

1. Check that all dependencies are installed (SQLite3, LibreSSL/OpenSSL)
2. Ensure write access to `/tmp`
3. Verify that the main project builds successfully
4. Check for platform-specific issues (OpenBSD vs Linux vs macOS)

For more details on failures, examine the assertion messages which show:
- File and line number of the failure
- Expected vs actual values (for string comparisons)
- The condition that failed
