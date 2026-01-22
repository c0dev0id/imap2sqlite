# Building imap2sqlite

## Quick Start

### OpenBSD, FreeBSD, Linux
```sh
make
```

### macOS with Homebrew OpenSSL
```sh
make OPENSSL_PREFIX=$(brew --prefix openssl@3)
```

Or set it once:
```sh
export OPENSSL_PREFIX=$(brew --prefix openssl@3)
make
```

## Installation

```sh
make install
```

Or to a custom prefix:
```sh
make PREFIX=/opt/local install
```

## Requirements

- C99 compiler
- SQLite3
- OpenSSL or LibreSSL
- BSD make or GNU make

## Platform Notes

**OpenBSD**: Uses system LibreSSL, builds with default settings.

**macOS**: Requires Homebrew OpenSSL. Set OPENSSL_PREFIX as shown above.

**Linux**: May need `libbsd-dev` for `strlcpy()`/`strlcat()` functions.
