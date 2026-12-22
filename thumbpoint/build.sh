#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if command -v lua >/dev/null; then XDG_RUNTIME_DIR="$tmp" lua test-speed.lua "$tmp"; fi
wayland-scanner client-header virtual-pointer.xml "$tmp/virtual-pointer.h"
wayland-scanner private-code virtual-pointer.xml "$tmp/virtual-pointer.c"
for test in test test-edge test-two test-circle; do
  gcc -Wall -Wextra -Werror -O2 "$test.c" -lm -o "$tmp/$test"
  "$tmp/$test"
done
gcc -Wall -Wextra -Werror -O2 test-finger.c -I"$tmp" "$tmp/virtual-pointer.c" $(pkg-config --libs --cflags wayland-client) -o "$tmp/test-finger"
"$tmp/test-finger"
gcc -Wall -Wextra -Werror -O2 zone.c -I"$tmp" "$tmp/virtual-pointer.c" $(pkg-config --libs --cflags libevdev wayland-client) -lm -o "$tmp/reader"
install -m755 "$tmp/reader" reader.next
mv reader.next reader
