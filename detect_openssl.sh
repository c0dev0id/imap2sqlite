#!/bin/sh
# Helper script to detect OpenSSL path on macOS
if [ "$(uname -s)" = "Darwin" ]; then
	if command -v brew >/dev/null 2>&1; then
		brew --prefix openssl 2>/dev/null || echo ""
	fi
fi
