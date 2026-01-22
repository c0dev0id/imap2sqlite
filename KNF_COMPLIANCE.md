# OpenBSD KNF Style Compliance Report for imap2sqlite

## Summary

The current code is C99/POSIX compliant and functional, but needs adjustments to match OpenBSD's Kernel Normal Form (KNF) style guide.

## Key Violations and Fixes Needed

### 1. Function Definitions
**Current:**
```c
static char *function(int a1, int a2) {
```

**KNF Style:**
```c
static char *
function(int a1, int a2)
{
```

**Action:** Return type must be on its own line.

### 2. Indentation
**Current:** Mix of spaces and tabs, 4-space indents
**KNF Style:** 8-character tabs, 4-space continuation
**Action:** Use tabs for primary indentation

### 3. Variable Declarations in Functions
**Current:**
```c
char *str;
int count;
size_t len;
```

**KNF Style:** Sort by size (largest to smallest), then alphabetically
```c
size_t\t len;
int\t count;
char\t*str;
```

### 4. Struct Member Ordering
**Current:**
```c
typedef struct {
    int id;
    char *folder;
    time_t date_received;
    size_t size;
} email_t;
```

**KNF Style:** Sort by size, use tabs
```c
typedef struct {
\tchar\t*raw_message;\t/* Largest pointer */
\tchar\t*folder;
\ttime_t\t date_received;\t/* time_t typically 8 bytes */
\tsize_t\t size;
\tint\t id;\t\t/* Smallest */
} email_t;
```

### 5. Function Prototypes
**Current:**
```c
int db_open(db_handle_t *handle, const char *db_path);
```

**KNF Style:** No parameter names, or aligned with tabs
```c
int\t db_open(db_handle_t *, const char *);
```

### 6. Error Handling
**Current:**
```c
fprintf(stderr, "Error: ...\n");
return 1;
```

**KNF Style:** Use err(3) family
```c
err(1, "operation failed");
errx(1, "bad value: %s", value);
warn("cannot open file");
```

### 7. NULL Usage
**Current:** Some uses of 0 for pointers
**KNF Style:** Always use NULL for pointers
```c
if (ptr == NULL)  /* not if (!ptr) or if (ptr == 0) */
```

### 8. Boolean Tests
**Current:**
```c
if (!*p)
```

**KNF Style:** Explicit comparison for non-booleans
```c
if (*p == '\0')
```

### 9. Comments
**Current:**
```c
/* Single line comment */
```

**KNF Style:**
```c
/*
 * Multi-line comments look like this.  Make them real sentences.
 * Fill them so they look like real paragraphs.
 */

/* Most single-line comments look like this. */
```

### 10. Include File Ordering
**Current:** Mixed ordering
**KNF Style:**
```c
#include <sys/types.h>  /* System includes first */

#include <stdio.h>      /* Then /usr/include, sorted */
#include <stdlib.h>
#include <string.h>

#include "local.h"      /* Local includes last, in quotes */
```

## Priority Fixes

### High Priority (Affects Readability)
1. ✅ Function return types on separate lines
2. ✅ Proper indentation (tabs vs spaces)
3. ✅ Variable declaration ordering
4. Switch to err()/warn() functions

### Medium Priority (Style Consistency)
5. ✅ Struct member ordering
6. ✅ Function prototype format
7. Comment style consistency
8. Include file ordering

### Low Priority (Minor Style)
9. NULL usage consistency
10. Boolean test style

## Files Requiring Updates

### Headers (Partially Fixed)
- [x] src/lib/util.h - Prototypes updated
- [x] src/lib/config.h - Partially updated
- [x] src/lib/database.h - Structs reordered
- [ ] src/lib/imap.h - Needs completion
- [ ] src/lib/search.h - Needs completion

### Implementation Files (Need Major Updates)
- [ ] src/lib/util.c - Functions need return type separation
- [ ] src/lib/config.c - Full KNF pass needed
- [ ] src/lib/database.c - Full KNF pass needed
- [ ] src/lib/imap.c - Full KNF pass needed
- [ ] src/lib/search.c - Full KNF pass needed
- [ ] src/main.c - Full KNF pass needed

## Recommended Approach

### Option 1: Gradual Migration
Keep current code working, apply KNF style to new code and major refactors.

### Option 2: Full KNF Pass
Use indent(1) with KNF flags, then manual cleanup:
```sh
indent -nbad -bap -nbc -bbo -hnl -br -brs -c33 -cd33 -ncdb -ce -ci4 -cli0 \\
       -d0 -di1 -nfc1 -i8 -ip0 -l79 -lp -npcs -nprs -npsl -sai -saf -saw \\
       -ncs -nsc -sob -nfca -cp33 -ss -ts8 -il1 file.c
```

Then manually fix:
- err()/warn() usage
- Variable declaration ordering
- Return types on separate lines
- Comment style

### Option 3: Fresh Rewrite (Recommended for OpenBSD)
- Create KNF-compliant versions incrementally
- Test each module as it's rewritten
- Ensures clean, maintainable code from start

## Testing After Style Changes

```sh
# Check warnings
cc -Wall -W -Wpointer-arith -Wbad-function-cast -Wcast-align \\
   -Wwrite-strings -Wstrict-prototypes -Wmissing-prototypes \\
   -Wdeclaration-after-statement -c file.c

# Build and test
make clean && make
./imap2sqlite search
```

## Notes

The current code is **functionally correct** and follows C99/POSIX standards.
The KNF style changes are primarily **aesthetic and organizational**, making
the code more consistent with OpenBSD conventions and easier to maintain in
that environment.

For production OpenBSD use, prioritize:
1. Add err()/warn() error handling
2. Fix function definition style
3. Proper tab indentation
4. Consider adding pledge()/unveil() for security
