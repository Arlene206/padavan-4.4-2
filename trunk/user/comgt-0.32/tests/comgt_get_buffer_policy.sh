#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../../../../" && pwd)
TMP_DIR=/tmp/comgt-get-buffer.$$
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
mkdir -p "$TMP_DIR"

cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-omit-frame-pointer -I "$SCRIPT_DIR/.." \
    "$SCRIPT_DIR/comgt_get_buffer_policy_test.c" \
    -o "$TMP_DIR/comgt-get-buffer-policy"
ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 \
    UBSAN_OPTIONS=halt_on_error=1 "$TMP_DIR/comgt-get-buffer-policy"
python3 "$ROOT_DIR/scripts/check_comgt_get_buffer.py"
