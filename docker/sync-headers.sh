#!/bin/bash
# Copy the Linux C headers out of the oslab container so VS Code on Windows
# can check Linux code (sys/shm.h, sys/wait.h, pthread.h ...) without red squiggles.
#
# Run from Git Bash in the repo root, with the oslab container running:
#     bash docker/sync-headers.sh
# Then in VS Code: Ctrl+Shift+P -> "C/C++: Select a Configuration" -> "Linux (oslab)".
#
# The copy goes to .linux-headers/ (gitignored). Rerun after changing the image.
set -e
cd "$(dirname "$0")/.."
OUT=.linux-headers
GCC_INC=$(MSYS_NO_PATHCONV=1 docker exec oslab gcc -print-file-name=include)

rm -rf "$OUT"
mkdir -p "$OUT"
MSYS_NO_PATHCONV=1 docker cp oslab:/usr/include "$OUT/usr-include"
MSYS_NO_PATHCONV=1 docker cp "oslab:$GCC_INC" "$OUT/gcc-include"
# the macros gcc defines on its own (__linux__, __x86_64__, __GNUC__ ...),
# so IntelliSense takes the same #ifdef branches in the headers as the real compiler
MSYS_NO_PATHCONV=1 docker exec oslab bash -c 'gcc -dM -E -x c /dev/null' > "$OUT/gcc-defines.h"
echo "Linux headers copied to $OUT/"
