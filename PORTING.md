# Porting Notes

## OpenBSD

The code is specifically designed to work well on OpenBSD:

### LibreSSL Support
- The code automatically detects and uses LibreSSL (OpenBSD's default SSL library)
- Compatible with both old and new LibreSSL APIs
- Falls back to OpenSSL-compatible functions when needed

### Building on OpenBSD
```sh
# Install SQLite if needed (usually already present)
pkg_add sqlite3

# Build
make

# Install
doas make install
```

### Differences from OpenSSL
The code handles API differences between LibreSSL and OpenSSL:
- `SSL_library_init()` - Used for LibreSSL and OpenSSL < 1.1.0
- `SSLv23_client_method()` - LibreSSL compatible TLS method
- Version detection via `LIBRESSL_VERSION_NUMBER` macro

### Testing on OpenBSD
```sh
# Create a test config
mkdir -p ~/.config/imap2sqlite
cat > ~/.config/imap2sqlite/imap2sqlite.conf << EOF
host=imap.example.com
port=993
user=test@example.com
password=testpass
tls=yes
db_path=~/.local/imap2sqlite
EOF

# Test the binary
./imap2sqlite search --help
```

## Platform-Specific Build Flags

The Makefile automatically sets appropriate flags:

### OpenBSD
```makefile
CFLAGS += -I/usr/local/include
LDFLAGS += -L/usr/local/lib
LIBS = -lsqlite3 -lssl -lcrypto
```
Uses system LibreSSL by default.

### FreeBSD
```makefile
CFLAGS += -I/usr/local/include
LDFLAGS += -L/usr/local/lib
LIBS = -lsqlite3 -lssl -lcrypto
```

### Linux
```makefile
CFLAGS += -I/usr/local/include
LDFLAGS += -L/usr/local/lib
LIBS = -lsqlite3 -lssl -lcrypto
```
Uses OpenSSL.

### macOS
```makefile
# Auto-detects Homebrew OpenSSL
CFLAGS += -I/opt/homebrew/opt/openssl@3/include
LDFLAGS += -L/opt/homebrew/opt/openssl@3/lib
LIBS = -lsqlite3 -lssl -lcrypto
```

## C99 and POSIX Compliance

The code strictly adheres to C99 and POSIX standards:
- No GNU extensions
- No compiler-specific features
- Standard headers only
- POSIX system calls

This ensures portability across:
- OpenBSD
- FreeBSD  
- NetBSD
- Linux
- macOS
- Other Unix-like systems

## Known Limitations

1. **IMAP FETCH**: Currently a stub implementation. Full RFC 3501 IMAP parsing
   will be added in future versions.

2. **Database Schema**: Uses SQLite's default settings. For very large mailboxes
   (>100k emails), consider tuning SQLite parameters.

3. **TLS Verification**: Currently doesn't verify server certificates. Production
   use should enable certificate verification.

## Future Enhancements

For OpenBSD-specific improvements:
- Use `pledge()` and `unveil()` for privilege separation
- Consider using `libtls` instead of raw OpenSSL/LibreSSL
- Add bcrypt support for password storage
