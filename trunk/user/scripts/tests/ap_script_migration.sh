#!/bin/sh
set -eu

tests_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
bin_dir="$tests_dir/../files/usr/bin"
helper="$bin_dir/ap_script_migrate.sh"
template="$bin_dir/ap_script.sh"
fixture="$tests_dir/fixtures/ap_script_legacy_stock.sh"
work=$(mktemp -d "/tmp/ap-script-migration.XXXXXX")
trap 'rm -rf "$work"' 0 HUP INT TERM

[ -x "$helper" ]
[ -f "$template" ]
[ -f "$fixture" ]

# A byte-identical legacy stock script is atomically upgraded to the ROM copy.
mkdir "$work/stock"
cp "$fixture" "$work/stock/ap_script.sh"
chmod 755 "$work/stock/ap_script.sh"
(
	command() { return 127; }
	set -- "$work/stock/ap_script.sh" "$template"
	. "$helper"
)
cmp "$template" "$work/stock/ap_script.sh"
[ -x "$work/stock/ap_script.sh" ]
[ "$(stat -c '%a' "$work/stock/ap_script.sh")" = 700 ]
[ -z "$(find "$work/stock" -name '.ap_script.sh.*' -print -quit)" ]

# A destination swapped to a symlink-to-directory after preflight must be
# replaced as a leaf. Plain mv -f would move the staged script into that dir.
mkdir "$work/race-bin" "$work/race" "$work/race-target"
cp "$fixture" "$work/race/ap_script.sh"
chmod 755 "$work/race/ap_script.sh"
real_mv=$(command -v mv)
cat > "$work/race-bin/mv" <<'STUB'
#!/bin/sh
if [ "${AP_SCRIPT_MIGRATE_RACE_DEST:-}" = "${3:-}" ]; then
	[ "${1:-}" = "-fT" ] || {
		echo "AP migration did not use mv -fT" >&2
		exit 91
	}
	rm -f "$3" || exit 92
	ln -s "$AP_SCRIPT_MIGRATE_RACE_TARGET" "$3" || exit 93
fi
exec "$AP_SCRIPT_MIGRATE_REAL_MV" "$@"
STUB
chmod 755 "$work/race-bin/mv"
(
	AP_SCRIPT_MIGRATE_REAL_MV=$real_mv
	AP_SCRIPT_MIGRATE_RACE_DEST="$work/race/ap_script.sh"
	AP_SCRIPT_MIGRATE_RACE_TARGET="$work/race-target"
	PATH="$work/race-bin:$PATH"
	export AP_SCRIPT_MIGRATE_REAL_MV AP_SCRIPT_MIGRATE_RACE_DEST
	export AP_SCRIPT_MIGRATE_RACE_TARGET PATH
	"$helper" "$work/race/ap_script.sh" "$template"
)
[ -f "$work/race/ap_script.sh" ] && [ ! -L "$work/race/ap_script.sh" ] || {
	echo "AP migration followed a raced directory symlink" >&2
	exit 1
}
cmp "$template" "$work/race/ap_script.sh"
[ "$(stat -c '%a' "$work/race/ap_script.sh")" = 700 ]
[ ! -e "$work/race-target/ap_script.sh" ] || {
	echo "AP migration published its staged script outside storage" >&2
	exit 1
}
[ -z "$(find "$work/race" -name '.ap_script_migrate.*' -print -quit)" ]

# Any local customization changes the digest and must be preserved byte-for-byte.
mkdir "$work/custom"
cp "$fixture" "$work/custom/ap_script.sh"
printf '\n# user customization: keep this file\n' >> "$work/custom/ap_script.sh"
chmod 755 "$work/custom/ap_script.sh"
cp "$work/custom/ap_script.sh" "$work/custom/before"
"$helper" "$work/custom/ap_script.sh" "$template"
cmp "$work/custom/before" "$work/custom/ap_script.sh"

# A symlink is never followed or replaced, even when its target is the old stock file.
mkdir "$work/symlink"
cp "$fixture" "$work/symlink/target"
chmod 755 "$work/symlink/target"
ln -s "$work/symlink/target" "$work/symlink/ap_script.sh"
"$helper" "$work/symlink/ap_script.sh" "$template"
[ -L "$work/symlink/ap_script.sh" ]

# A missing digest applet remains a conservative no-op even when the
# optional ash command builtin is unavailable.
mkdir "$work/no-sha-bin"
mkdir "$work/no-sha"
cp "$fixture" "$work/no-sha/ap_script.sh"
chmod 755 "$work/no-sha/ap_script.sh"
cp "$work/no-sha/ap_script.sh" "$work/no-sha/before"
(
	command() { return 127; }
	PATH="$work/no-sha-bin"
	set -- "$work/no-sha/ap_script.sh" "$template"
	. "$helper"
)
cmp "$work/no-sha/before" "$work/no-sha/ap_script.sh"

echo "AP persistent stock-script migration regression: OK"
