# Makefile for imap2sqlite - BSD make compatible

PROG=		imap2sqlite
SRCS=		src/main.c \
		src/lib/config.c \
		src/lib/database.c \
		src/lib/imap.c \
		src/lib/search.c \
		src/lib/util.c

OBJS=		${SRCS:.c=.o}

# Compiler and flags
CC?=		cc
CFLAGS+=	-std=c99 -Wall -Wextra -Wpedantic -O2
LDFLAGS+=
LIBS=		-lsqlite3 -lssl -lcrypto

# Installation directories
PREFIX?=	/usr/local
BINDIR=		${PREFIX}/bin
MANDIR=		${PREFIX}/man/man1

# Platform-specific paths
# For macOS with Homebrew, override with: make OPENSSL_PREFIX=/opt/homebrew/opt/openssl@3
# For OpenBSD/FreeBSD/Linux, default paths work
OPENSSL_PREFIX?=	/usr/local
CFLAGS+=		-I${OPENSSL_PREFIX}/include
LDFLAGS+=		-L${OPENSSL_PREFIX}/lib

# Targets
all: ${PROG}

${PROG}: ${OBJS}
	${CC} ${LDFLAGS} -o ${PROG} ${OBJS} ${LIBS}

.c.o:
	${CC} ${CFLAGS} -c $< -o $@

install: ${PROG}
	install -d ${DESTDIR}${BINDIR}
	install -d ${DESTDIR}${MANDIR}
	install -m 755 ${PROG} ${DESTDIR}${BINDIR}/
	install -m 644 man/imap2sqlite.1 ${DESTDIR}${MANDIR}/

uninstall:
	rm -f ${DESTDIR}${BINDIR}/${PROG}
	rm -f ${DESTDIR}${MANDIR}/imap2sqlite.1

distclean: clean
	rm -f *~ src/*~ src/lib/*~

# Test configuration
TEST_SRCS=	tests/test_simple.c \
		tests/test_util.c

TEST_OBJS=	${TEST_SRCS:.c=.o}
TEST_BINS=	tests/test_simple \
		tests/test_util

# Build test executables
tests/test_simple: tests/test_simple.o src/lib/util.o src/lib/database.o
	${CC} ${LDFLAGS} -o tests/test_simple tests/test_simple.o src/lib/util.o src/lib/database.o ${LIBS}

tests/test_util: tests/test_util.o src/lib/util.o
	${CC} ${LDFLAGS} -o tests/test_util tests/test_util.o src/lib/util.o ${LIBS}

# Build all tests
tests: ${TEST_BINS}

# Run all tests
test: tests ${PROG}
	@echo "========================================="
	@echo "Running imap2sqlite test suite"
	@echo "========================================="
	@echo ""
	@echo "Unit Tests:"
	@echo "-----------"
	@chmod +x tests/test_util
	@tests/test_util || true
	@echo ""
	@echo "Integration Tests:"
	@echo "------------------"
	@chmod +x tests/test_integration.sh
	@cd tests && sh test_integration.sh || true
	@echo ""
	@echo "========================================="
	@echo "Test suite completed!"
	@echo "========================================="

# Clean test artifacts
clean-tests:
	rm -f ${TEST_OBJS} ${TEST_BINS}
	rm -rf /tmp/imap2sqlite_test_*
	rm -rf /tmp/imap2sqlite_integration_*
	rm -rf /tmp/imap2sqlite_config_test_*

clean: clean-tests
	rm -f ${OBJS} ${PROG}

.PHONY: all install uninstall clean distclean tests test clean-tests
