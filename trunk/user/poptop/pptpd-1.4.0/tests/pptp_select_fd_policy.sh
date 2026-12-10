#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../../../../.." && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/pptp-select-fd.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

${CC:-cc} -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-omit-frame-pointer -I "$SCRIPT_DIR" \
    "$SCRIPT_DIR/pptp_select_fd_policy_test.c" \
    -o "$TMP_DIR/pptp-select-fd-policy"

${CC:-cc} -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-omit-frame-pointer -I "$SCRIPT_DIR" \
    "$SCRIPT_DIR/pptpd_sigpipe_policy_test.c" \
    -o "$TMP_DIR/pptpd-sigpipe-policy"

${CC:-cc} -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-omit-frame-pointer -I "$SCRIPT_DIR" \
    "$SCRIPT_DIR/pptpd_manager_cleanup_policy_test.c" \
    -o "$TMP_DIR/pptpd-manager-cleanup-policy"
ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 \
    UBSAN_OPTIONS=halt_on_error=1 "$TMP_DIR/pptp-select-fd-policy"
ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 \
    UBSAN_OPTIONS=halt_on_error=1 "$TMP_DIR/pptpd-sigpipe-policy"
ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 \
    UBSAN_OPTIONS=halt_on_error=1 "$TMP_DIR/pptpd-manager-cleanup-policy"
python3 "$ROOT_DIR/scripts/check_poptop_control_select.py"
