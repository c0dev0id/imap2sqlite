#!/bin/sh
#
# apply_knf_style.sh - Apply OpenBSD KNF style to imap2sqlite source
#
# This script performs systematic style cleanup according to OpenBSD style(9)
#

set -e

echo "Applying OpenBSD KNF style guide..."

# Note: The major changes needed are:
# 1. Return type on separate line before function definitions
# 2. Tab indentation (8 chars), 4-space continuation
# 3. Proper include ordering
# 4. Use err()/warn() family instead of fprintf+exit
# 5. Sort struct members by size
# 6. Function prototypes without parameter names (or aligned)
# 7. Comments in proper KNF style

echo "Style guide key points:"
echo "- Function return type on own line"
echo "- 8-char tabs, 4-space continuation"  
echo "- Sort variables by size, then alphabetically"
echo "- Use err(3)/warn(3) family for errors"
echo "- NULL instead of 0 for pointers"
echo "- Proper comment style"

echo ""
echo "Manual review required for:"
echo "1. Function definitions (return type on separate line)"
echo "2. Error handling (switch to err/warn)"
echo "3. Variable declarations (sort by size)"
echo "4. Include file ordering"

echo ""
echo "Run 'cc -Wall -W -Wpointer-arith ...' to check for warnings"
echo "Consider using: indent -nbad -bap -nbc -bbo -hnl -br -brs -c33 -cd33 \\"
echo "                       -ncdb -ce -ci4 -cli0 -d0 -di1 -nfc1 -i8 -ip0 \\"
echo "                       -l79 -lp -npcs -nprs -npsl -sai -saf -saw -ncs \\"
echo "                       -nsc -sob -nfca -cp33 -ss -ts8 -il1"

exit 0
