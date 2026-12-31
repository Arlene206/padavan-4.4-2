#!/bin/sh
# Ensure a failed static compiler is reported and generated source edits roll back.
set -eu

package_dir=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
work_dir=$(mktemp -d "${TMPDIR:-/tmp}/ebtables-static-failure.XXXXXX")
trap 'rm -rf "$work_dir"' EXIT HUP INT TERM

mkdir "$work_dir/source" "$work_dir/original"
cp -R "$package_dir/." "$work_dir/source/"
# Ignore a static binary produced by the preceding success-path build.
rm -f "$work_dir/source/static"

cat > "$work_dir/failing-cc" <<'EOF'
#!/bin/sh
exit 37
EOF
chmod +x "$work_dir/failing-cc"

cd "$work_dir/source"
for file in ebtables-standalone.c include/ebtables_u.h extensions/ebt_*.c extensions/ebtable_*.c; do
	mkdir -p "$work_dir/original/$(dirname "$file")"
	cp "$file" "$work_dir/original/$file"
done

if make -C "$work_dir/source" static CC="$work_dir/failing-cc"; then
	echo "static target hid the compiler failure" >&2
	exit 1
fi

test ! -e "$work_dir/source/static"
for file in ebtables-standalone.c include/ebtables_u.h extensions/ebt_*.c extensions/ebtable_*.c; do
	cmp "$work_dir/original/$file" "$work_dir/source/$file"
done

echo "ebtables static compiler failure propagation: PASS"
