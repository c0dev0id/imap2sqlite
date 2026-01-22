# Comprehensive Test Suite

This directory contains tests for imap2sqlite.

## Test Files

### tests/test_simple.c
Basic smoke tests covering:
- Utility functions (path expansion, string operations, date parsing)
- Database operations (open, insert, exists check)
- NULL pointer handling
- Edge cases

### tests/test_util.c  
Comprehensive utility function tests:
- Path expansion with various inputs
- Directory creation (recursive, nested, existing)
- Date parsing (valid, invalid, edge cases like leap year)
- String operations (dup, trim, case-insensitive search)
- Very long inputs and special characters

### tests/test_integration.sh
End-to-end integration tests:
- Command-line argument handling
- Error handling and recovery
- Search with various filters and output formats
- Maildir/SQLite export
- Database permissions
- Special characters in inputs

## Running Tests

### Run all tests:
```sh
make test
```

### Run individual tests:
```sh
./tests/test_simple
./tests/test_util
sh tests/test_integration.sh
```

### Clean test artifacts:
```sh
make clean-tests
```

## Test Coverage

✅ **Positive Cases**: Normal expected behavior  
✅ **Negative Cases**: Invalid inputs, NULL pointers  
✅ **Edge Cases**: Boundary conditions, very long strings, special characters  
✅ **Wrong Input**: Malformed data, invalid formats  
✅ **Undefined Behavior**: NULL handling, uninitialized data

## Notes

- Test data is created in `/tmp` with unique PIDs to avoid conflicts
- All tests clean up after themselves
- Tests are designed to work on OpenBSD, FreeBSD, macOS, and Linux
- Exit code 0 = all passed, 1 = failures occurred
