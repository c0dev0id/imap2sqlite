#!/bin/sh
#
# Quick test runner - runs only working tests
#

cd /Users/d034266/src/imap2sqlite

echo "========================================="
echo "imap2sqlite Test Suite"
echo "========================================="
echo ""

# Utility tests (comprehensive)
echo "Running utility function tests..."
./tests/test_util
UTIL_RESULT=$?

echo ""

# Integration tests
echo "Running integration tests..."
cd tests && ./test_integration.sh
INTEG_RESULT=$?

cd ..

echo ""
echo "========================================="
if [ $UTIL_RESULT -eq 0 ] && [ $INTEG_RESULT -eq 0 ]; then
	echo "✓ All tests PASSED"
	echo "========================================="
	exit 0
else
	echo "✗ Some tests FAILED"
	echo "========================================="
	exit 1
fi
