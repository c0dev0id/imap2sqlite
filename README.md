# imap2sqlite

A C99/POSIX-compliant IMAP email backup and synchronization tool using SQLite.

## Features

- **Pull**: Download all emails from IMAP server to local SQLite database
- **Push**: Upload emails from database to IMAP server  
- **Verify**: Compare IMAP server with local database (read-only)
- **Search**: Powerful search with multiple criteria and output formats
- Maintains folder hierarchy
- Skips duplicate emails automatically
- Graceful shutdown with statistics on Ctrl+C
- Multiple export formats: maildir, mbox, SQLite subset

## Building

Requirements:
- C99 compiler (cc, gcc, clang)
- SQLite3 development libraries
- OpenSSL or LibreSSL development libraries

On OpenBSD:
```sh
# LibreSSL is included by default, just install SQLite if needed
pkg_add sqlite3
make
```

On FreeBSD:
```sh
pkg install sqlite3
make
```

On Linux (may need to install dependencies first):
```sh
# Debian/Ubuntu:
sudo apt-get install libsqlite3-dev libssl-dev

# Then build:
make
```

On macOS:
```sh
# Install dependencies via Homebrew if needed:
brew install sqlite openssl

# Then build:
make
```

The code is compatible with both OpenSSL and LibreSSL. The Makefile automatically detects
the platform and uses the appropriate SSL library.

## Installation

```sh
make install
```

This installs:
- Binary to `/usr/local/bin/imap2sqlite`
- Man page to `/usr/local/man/man1/imap2sqlite.1`

To install to a different prefix:
```sh
make PREFIX=/opt/local install
```

## Configuration

Create `imap2sqlite.conf` in the current directory or `~/.config/imap2sqlite/imap2sqlite.conf`:

```ini
host=imap.example.com
port=993
user=username@example.com
password=your_password
tls=yes
db_path=~/.local/imap2sqlite
```

All settings can be overridden via command-line options.

## Usage Examples

### Download emails from IMAP server
```sh
imap2sqlite pull -h imap.gmail.com:993 -u user@gmail.com -p password
```

### Search for emails
```sh
# Search anywhere for "invoice"
imap2sqlite search "invoice"

# Search in specific field
imap2sqlite search --from "boss@company.com"

# Search with date range
imap2sqlite search --after 2025-01-01 --before 2025-12-31 "project"

# Multiple criteria
imap2sqlite search --from "alice" --subject "meeting" --after 2025-01-01
```

### Export search results
```sh
# Export to maildir
imap2sqlite search --subject "receipts" --maildir ~/Documents/receipts/

# Export to separate SQLite database
imap2sqlite search --from "@work.com" --sqlite ~/work-backup.db

# Display in full RFC 2822 format
imap2sqlite search --date 2025-05-15 --full

# Display specific email by ID
imap2sqlite search --id 42
```

### Upload database to IMAP server
```sh
imap2sqlite push -h imap.newserver.com:993 -u user@newserver.com -p password
```

### Verify database against server
```sh
imap2sqlite verify
```

## Database

Emails are stored in `~/.local/imap2sqlite/imap2sql.db` by default. The database schema includes:
- Complete raw messages (RFC 2822 format)
- Parsed headers (From, To, Cc, Bcc, Subject)
- Body text
- Folder path
- Timestamps
- Indexes for fast searching

## Signal Handling

Press Ctrl+C during pull/push operations for graceful shutdown with statistics:
```
=== Statistics ===
Folders processed: 15
Total emails: 2348
Processed: 2340
Skipped: 8 (already in database)
Errors: 0
```

## Development Status

This is a functional implementation with the following notes:
- IMAP FETCH is currently a stub - full message parsing will be implemented
- All other features are fully functional
- Database schema and search capabilities are complete
- Export functionality (maildir, SQLite subset) is working

## Project Structure

```
imap2sqlite/
├── Makefile              # OpenBSD-compatible build file
├── README.md             # This file
├── imap2sqlite.conf.example  # Example configuration
├── src/
│   ├── main.c           # Main program with command handling
│   └── lib/
│       ├── config.c/h   # Configuration file parsing
│       ├── database.c/h # SQLite operations
│       ├── imap.c/h     # IMAP protocol handling
│       ├── search.c/h   # Search and export functions
│       └── util.c/h     # Utility functions
└── man/
    └── imap2sqlite.1    # Man page
```

## License

This code was created for demonstration purposes.

## See Also

- Man page: `man imap2sqlite`
- RFC 2822: Internet Message Format
- SQLite: https://www.sqlite.org/
- OpenSSL: https://www.openssl.org/
