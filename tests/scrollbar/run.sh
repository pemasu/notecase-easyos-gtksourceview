#!/bin/sh
# Linux regression: actual NoteCase must use system zlib, not export bundled zlib.
# Run with: sh tests/scrollbar/run.sh [path-to-notecase]
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BINARY=${1:-"$ROOT/bin/notecase"}
OUT=$(mktemp -d "${TMPDIR:-/tmp}/notecase-scrollbar-test.XXXXXX")
trap 'rm -rf "$OUT"' 0
trap 'exit 130' INT
trap 'exit 143' TERM
for command in pkg-config nm readelf "${CXX:-g++}"; do
    command -v "$command" >/dev/null 2>&1 || { echo "Missing tool: $command" >&2; exit 1; }
done
if [ ! -f "$BINARY" ]; then
    echo "Build NoteCase first: make -j2 GTKSOURCEVIEW=0 (or GTKSOURCEVIEW=1)" >&2
    exit 1
fi
nm -D --defined-only "$BINARY" > "$OUT/symbols"
if grep -Eq ' (inflate[^ ]*|deflate[^ ]*|zlibVersion|zError|compress|compress2|compressBound|uncompress|uncompress2|adler32[^ ]*|crc32[^ ]*|get_crc_table|gz[^ ]*)(@[^ ]*)?$' "$OUT/symbols"; then
    echo "FAIL: NoteCase exports bundled zlib functions to GTK" >&2
    exit 1
fi
readelf -d "$BINARY" > "$OUT/dynamic"
if ! grep -Eq 'NEEDED.*\[libz\.so(\.[^]]+)?\]' "$OUT/dynamic"; then
    echo "FAIL: NoteCase has no direct dependency on system libz.so" >&2
    exit 1
fi
echo "PASS: actual NoteCase binary links system zlib without exporting bundled zlib"
pkg-config --exists gtk+-2.0 || { echo "GTK2 development files are required" >&2; exit 1; }
if [ -z "${DISPLAY:-}" ]; then
    echo "Run in a graphical session, or: xvfb-run -a sh tests/scrollbar/run.sh" >&2
    exit 1
fi
"${CXX:-g++}" -std=gnu++11 -Wno-deprecated-declarations     $(pkg-config --cflags gtk+-2.0) "$ROOT/tests/scrollbar/harness.cpp"     -o "$OUT/harness" $(pkg-config --libs gtk+-2.0) -lz
"$OUT/harness"
echo "PASS: scrollbar regression checks completed"
