#!/bin/sh
#
# run_tests.sh - Master test runner for imap2sqlite
#
# This script builds and runs all tests, collecting results
#

set -e

# Color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

TOTAL_TESTS=0
TOTAL_PASSED=0
TOTAL_FAILED=0

echo "${BLUE}=========================================${NC}"
echo "${BLUE}imap2sqlite Comprehensive Test Suite${NC}"
echo "${BLUE}=========================================${NC}"
echo ""

# Build the project
echo "${YELLOW}Building imap2sqlite...${NC}"
if make clean >/dev/null 2>&1 && make >/dev/null 2>&1; then
	echo "${GREEN}✓ Build successful${NC}"
else
	echo "${RED}✗ Build failed${NC}"
	exit 1
fi
echo ""

# Build tests
echo "${YELLOW}Building test suite...${NC}"
if make tests >/dev/null 2>&1; then
	echo "${GREEN}✓ Test build successful${NC}"
else
	echo "${RED}✗ Test build failed${NC}"
	exit 1
fi
echo ""

# Function to run a test and collect results
run_test() {
	local test_name=$1
	local test_cmd=$2
	
	echo "${BLUE}=========================================${NC}"
	echo "${BLUE}Running: $test_name${NC}"
	echo "${BLUE}=========================================${NC}"
	echo ""
	
	# Run test and capture output
	if eval "$test_cmd"; then
		# Test passed - extract stats if available
		echo ""
		echo "${GREEN}✓ $test_name PASSED${NC}"
		return 0
	else
		echo ""
		echo "${RED}✗ $test_name FAILED${NC}"
		return 1
	fi
}

# Run each test suite
FAILED_SUITES=""

echo "${YELLOW}============================================${NC}"
echo "${YELLOW}UNIT TESTS${NC}"
echo "${YELLOW}============================================${NC}"
echo ""

# Utility tests
if run_test "Utility Functions" "./tests/test_util"; then
	:
else
	FAILED_SUITES="$FAILED_SUITES test_util"
fi
echo ""

# Database tests
if run_test "Database Operations" "./tests/test_database"; then
	:
else
	FAILED_SUITES="$FAILED_SUITES test_database"
fi
echo ""

# Config tests
if run_test "Configuration Parsing" "./tests/test_config"; then
	:
else
	FAILED_SUITES="$FAILED_SUITES test_config"
fi
echo ""

echo "${YELLOW}============================================${NC}"
echo "${YELLOW}INTEGRATION TESTS${NC}"
echo "${YELLOW}============================================${NC}"
echo ""

# Integration tests
if run_test "Integration Tests" "cd tests && ./test_integration.sh"; then
	:
else
	FAILED_SUITES="$FAILED_SUITES test_integration"
fi
echo ""

# Final summary
echo "${BLUE}=========================================${NC}"
echo "${BLUE}TEST SUITE SUMMARY${NC}"
echo "${BLUE}=========================================${NC}"
echo ""

if [ -z "$FAILED_SUITES" ]; then
	echo "${GREEN}✓ All test suites PASSED${NC}"
	echo ""
	echo "Test coverage:"
	echo "  - Utility functions (path expansion, date parsing, strings)"
	echo "  - Database operations (open, insert, search, stats)"
	echo "  - Configuration parsing (loading, validation, overrides)"
	echo "  - Integration tests (commands, edge cases, error handling)"
	echo ""
	echo "${GREEN}=========================================${NC}"
	echo "${GREEN}SUCCESS: Test suite completed${NC}"
	echo "${GREEN}=========================================${NC}"
	exit 0
else
	echo "${RED}✗ Failed test suites:$FAILED_SUITES${NC}"
	echo ""
	echo "${RED}=========================================${NC}"
	echo "${RED}FAILURE: Some tests failed${NC}"
	echo "${RED}=========================================${NC}"
	exit 1
fi
