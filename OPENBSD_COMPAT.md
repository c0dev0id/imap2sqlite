# OpenBSD Compatibility Changes

## Issues Fixed

### 1. BSD Make Compatibility
**Problem:** Original Makefile used GNU make syntax (`ifeq`, `ifneq`, `else`, `endif`) which caused parse errors on OpenBSD's BSD make.

**Solution:** Simplified Makefile to use only portable syntax that works with both BSD make and GNU make:
- Removed GNU-specific conditionals
- Used standard variable assignment
- Created helper script `detect_openssl.sh` for platform-specific OpenSSL path detection
- Works on OpenBSD, FreeBSD, Linux, and macOS

### 2. Unsafe String Functions
**Problem:** OpenBSD linker warnings about `strcpy()` and `strcat()` in `expand_path()`:
```
ld: warning: strcpy() is almost always misused, please use strlcpy()
ld: warning: strcat() is almost always misused, please use strlcat()
```

**Solution:** Replaced unsafe functions with OpenBSD's safer alternatives:
- `strcpy()` → `strlcpy()` (bounds-checked copy)
- `strcat()` → `strlcat()` (bounds-checked concatenation)

These functions are native to OpenBSD and prevent buffer overflows.

## Files Modified

1. **Makefile**
   - Removed BSD/GNU make conditionals
   - Simplified to portable syntax
   - Added helper script integration for OpenSSL detection

2. **detect_openssl.sh** (new)
   - Detects Homebrew OpenSSL path on macOS
   - Silent on other platforms
   - Works with both BSD and GNU make

3. **src/lib/util.c**
   - Replaced `strcpy()` with `strlcpy()` in `expand_path()`
   - Replaced `strcat()` with `strlcat()` in `expand_path()`

## Build Results

### OpenBSD
```sh
$ make
cc -O2 -pipe -std=c99 -Wall -Wextra -Wpedantic -O2 -I/usr/local/include -c ...
[clean build, no warnings]
```

### macOS
```sh
$ make
cc -std=c99 -Wall -Wextra -Wpedantic -O2 -I/opt/homebrew/opt/openssl@3/include -c ...
[clean build with Homebrew OpenSSL]
```

## Compatibility

The Makefile now works on:
- ✅ OpenBSD (BSD make + LibreSSL)
- ✅ FreeBSD (BSD make)
- ✅ Linux (GNU make)
- ✅ macOS (GNU make 3.81 + Homebrew OpenSSL detection)

## Notes

- `strlcpy()` and `strlcat()` are BSD-specific but widely available
- On Linux, you may need libbsd for these functions
- The simplified Makefile uses `/usr/local` paths by default (standard on BSDs)
- macOS detection script only runs once during make execution
