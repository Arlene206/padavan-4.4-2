#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

MAX_PRODUCT_ID=12345678901234567890123

cat > "$TMP_DIR/print-board-pid.mk" <<'EOF'
.PHONY: print-board-pid
print-board-pid:
	@printf '%s\n' "$(BOARD_PID)"
EOF

check_board_pid()
{
	board_dir=$1
	expected=$2
	board_dir_path=$3
	actual=$(make -s --no-print-directory \
		-f "$ROOT_DIR/trunk/vendors/Ralink/Makefile" \
		-f "$TMP_DIR/print-board-pid.mk" \
		ROOTDIR="$ROOT_DIR/trunk" \
		BOARD_DIR="$board_dir_path" \
		CONFIG_FIRMWARE_PRODUCT_ID="$board_dir" print-board-pid)
	if [ "$actual" != "$expected" ]; then
		echo "BOARD_PID extraction for $board_dir: expected [$expected], got [$actual]" >&2
		exit 1
	fi
}

# BOARD_PID is a quoted C string, not a whitespace-delimited third field.
# Include a multi-word PID and a board whose product ID differs from its
# config directory to verify that the maker passes the actual runtime ID.
check_board_pid TX1801 "H3C TX1801 Plus" "$ROOT_DIR/trunk/configs/boards/TX1801"
check_board_pid JDCLOUD-RE-CP-02 "RE-CP-02" "$ROOT_DIR/trunk/configs/boards/JDCLOUD-RE-CP-02"
check_board_pid XY-C1 "XY-C1" "$ROOT_DIR/trunk/configs/boards/XY-C1"
mkdir -p "$TMP_DIR/commented-board"
cat > "$TMP_DIR/commented-board/board.h" <<'EOF'
/* #define BOARD_PID "Commented Wrong PID" */
#define BOARD_PID "Correct Board Product"
EOF
check_board_pid COMMENTED "Correct Board Product" "$TMP_DIR/commented-board"
echo "Ralink Makefile preserves complete BOARD_PID strings: PASS"

# The wire-format product ID is 23 bytes; keep every board template's
# selector text in sync so users are not told the obsolete 12-symbol limit.
TEMPLATE_DIR="$ROOT_DIR/trunk/configs/templates"
OLD_PRODUCT_LABEL="Target ProductID (board select, max 12 symbols)"
NEW_PRODUCT_LABEL="Target ProductID (board select, max 23 bytes)"
if grep -R -n -F --include='*.config' "$OLD_PRODUCT_LABEL" "$TEMPLATE_DIR"; then
	echo "stale 12-symbol product ID guidance remains in board templates" >&2
	exit 1
fi
template_count=$(find "$TEMPLATE_DIR" -maxdepth 1 -type f -name '*.config' | wc -l | tr -d '[:space:]')
updated_count=$(grep -R -l -F --include='*.config' "$NEW_PRODUCT_LABEL" "$TEMPLATE_DIR" | wc -l | tr -d '[:space:]')
if [ "$template_count" -eq 0 ] || [ "$updated_count" -ne "$template_count" ]; then
	echo "expected every board template to describe the 23-byte product ID field (templates=$template_count updated=$updated_count)" >&2
	exit 1
fi
echo "All $updated_count board templates describe the 23-byte product ID field: PASS"

OVERLONG_PRODUCT_ID=123456789012345678901234
SHORT_PRODUCT_ID=XY-C1
PRODUCT_ID_OFFSET=36
PRODUCT_ID_SIZE=23

cat > "$TMP_DIR/crc32_stub.c" <<'EOF'
unsigned long crc32(unsigned long crc, const char *buf, unsigned int len)
{
	(void)buf;
	(void)len;
	return crc;
}
EOF

cc -std=gnu89 -O2 \
	-o "$TMP_DIR/mkimage" \
	"$ROOT_DIR/trunk/tools/mkimage/src/mkimage.c" \
	"$TMP_DIR/crc32_stub.c"

printf 'mkimage product-ID fixture kernel\n' > "$TMP_DIR/kernel.bin"
printf 'do-not-truncate-existing-output\n' > "$TMP_DIR/sentinel"

run_image()
{
	product_id=$1
	output=$2
	"$TMP_DIR/mkimage" \
		-A mips -O linux -T kernel -C none \
		-a 80000000 -e 80000000 \
		-n "$product_id" \
		-d "$TMP_DIR/kernel.bin" "$output" \
		>/dev/null 2>"$TMP_DIR/mkimage.log"
}

# The maximum representable ID must be written in full, without truncation.
run_image "$MAX_PRODUCT_ID" "$TMP_DIR/max.trx"
python3 - "$TMP_DIR/max.trx" "$MAX_PRODUCT_ID" "$PRODUCT_ID_OFFSET" "$PRODUCT_ID_SIZE" <<'PY'
import pathlib
import sys

image = pathlib.Path(sys.argv[1]).read_bytes()
expected = sys.argv[2].encode("ascii").ljust(int(sys.argv[4]), b"\0")
offset = int(sys.argv[3])
actual = image[offset:offset + int(sys.argv[4])]
assert actual == expected, (actual.hex(), expected.hex())
print("mkimage 23-byte product ID is emitted without truncation: PASS")
PY

# Multi-word IDs from board.h must survive the Makefile and image field intact.
MULTIWORD_PRODUCT_ID="H3C TX1801 Plus"
run_image "$MULTIWORD_PRODUCT_ID" "$TMP_DIR/multiword.trx"
python3 - "$TMP_DIR/multiword.trx" "$MULTIWORD_PRODUCT_ID" "$PRODUCT_ID_OFFSET" "$PRODUCT_ID_SIZE" <<'PY'
import pathlib
import sys

image = pathlib.Path(sys.argv[1]).read_bytes()
expected = sys.argv[2].encode("ascii").ljust(int(sys.argv[4]), b"\0")
offset = int(sys.argv[3])
actual = image[offset:offset + int(sys.argv[4])]
assert actual == expected, (actual.hex(), expected.hex())
print("mkimage multi-word board product ID is emitted intact: PASS")
PY

# Short IDs must retain canonical zero padding in the complete field.
run_image "$SHORT_PRODUCT_ID" "$TMP_DIR/short.trx"
python3 - "$TMP_DIR/short.trx" "$SHORT_PRODUCT_ID" "$PRODUCT_ID_OFFSET" "$PRODUCT_ID_SIZE" <<'PY'
import pathlib
import sys

image = pathlib.Path(sys.argv[1]).read_bytes()
expected = sys.argv[2].encode("ascii").ljust(int(sys.argv[4]), b"\0")
offset = int(sys.argv[3])
actual = image[offset:offset + int(sys.argv[4])]
assert actual == expected, (actual.hex(), expected.hex())
print("mkimage short product ID is zero-padded: PASS")
PY

assert_rejected_without_truncation()
{
	label=$1
	shift
	output="$TMP_DIR/$label.trx"
	printf 'do-not-truncate-existing-output\n' > "$output"
	if "$TMP_DIR/mkimage" \
		-A mips -O linux -T kernel -C none \
		-a 80000000 -e 80000000 \
		"$@" \
		-d "$TMP_DIR/kernel.bin" "$output" \
		>/dev/null 2>"$TMP_DIR/$label.log"; then
		echo "mkimage unexpectedly accepted $label product ID" >&2
		exit 1
	fi
	cmp -s "$TMP_DIR/sentinel" "$output"
}

# An overlong, empty, or omitted ID must fail before O_TRUNC touches output.
assert_rejected_without_truncation overlong -n "$OVERLONG_PRODUCT_ID"
grep -Fq "product ID exceeds the 23-byte image field" "$TMP_DIR/overlong.log"
assert_rejected_without_truncation empty -n ""
grep -Fq "product ID must not be empty" "$TMP_DIR/empty.log"
assert_rejected_without_truncation missing
grep -Fq "product ID must not be empty" "$TMP_DIR/missing.log"

echo "mkimage product ID producer bounds and pre-truncation validation: PASS"
