#!/bin/sh
set -eu
cd "$(dirname "$0")/.."

helix=components/esp-libhelix-mp3/libhelix-mp3
binary=$(mktemp "${TMPDIR:-/tmp}/lab4.XXXXXXXX")
trap 'unlink "$binary"' EXIT

test_player() {
    echo "Testing $1"
    shift
    # Helix uses wrapping signed fixed-point arithmetic.
    "${CC:-cc}" -std=c11 -O2 -fwrapv -fno-strict-aliasing "$@" \
        -Iinclude -Isrc -I"$helix/pub" -I"$helix/real" -include test/helix_host.h \
        test/player_test.c src/mp3_player.c "$helix"/*.c "$helix"/real/*.c \
        -o "$binary"
    "$binary"
}

test_player wroom
if [ -d media/lcd ]; then
    test_player wroom_lcd_test -DLAB4_LCD_TEST
else
    echo "Optional LCD test skipped because private media is absent."
fi
