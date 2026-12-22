#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
gcc -Wall -Wextra -Werror -O2 test-circle.c -lm -o "$tmp/test"
"$tmp/test"
gcc -Wall -Wextra -Werror -O2 zone.c $(pkg-config --libs --cflags libevdev) -lm -o "$tmp/reader"
install -m755 "$tmp/reader" reader.next
mv reader.next reader
