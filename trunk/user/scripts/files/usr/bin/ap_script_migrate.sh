#!/bin/sh
#
# Upgrade only the one previously shipped stock AP script. User-edited,
# symlinked, or otherwise unknown persistent scripts are deliberately kept.
#
LEGACY_SHA256=8d94a244022c46b6f5e921065fd6b6cadcaa58134a034f8332a8fc12b5af3251

if [ "$#" -ne 2 ]; then
	exit 2
fi

stored_script=$1
rom_script=$2

# Never follow or replace a persistent symlink, and never migrate a file that
# is not currently executable (the normal autostart copy path handles that).
if [ ! -f "$stored_script" ] || [ ! -x "$stored_script" ] || [ -L "$stored_script" ]; then
	exit 0
fi
if [ ! -f "$rom_script" ] || [ -L "$rom_script" ]; then
	exit 0
fi

# Resolve the optional digest applet directly from PATH. BusyBox ash may
# omit its optional command builtin even when sha256sum itself is installed.
ap_script_migrate_command_available()
{
	ap_migrate_lookup_name=$1
	case "$ap_migrate_lookup_name" in
		''|*[!A-Za-z0-9_.+-]*) return 2 ;;
	esac
	ap_migrate_lookup_path=${PATH-/bin:/usr/bin}
	while :; do
		case "$ap_migrate_lookup_path" in
			*:* )
				ap_migrate_lookup_dir=${ap_migrate_lookup_path%%:*}
				ap_migrate_lookup_path=${ap_migrate_lookup_path#*:}
				ap_migrate_lookup_more=1
				;;
			*)
				ap_migrate_lookup_dir=$ap_migrate_lookup_path
				ap_migrate_lookup_more=0
				;;
		esac
		[ -n "$ap_migrate_lookup_dir" ] || ap_migrate_lookup_dir=.
		if [ -f "$ap_migrate_lookup_dir/$ap_migrate_lookup_name" ] &&
		   [ -x "$ap_migrate_lookup_dir/$ap_migrate_lookup_name" ]; then
			return 0
		fi
		[ "$ap_migrate_lookup_more" -eq 1 ] || break
	done
	return 127
}

# Without a strong digest, leave the persistent script untouched rather than
# risk overwriting user customizations on firmware that lacks SHA256SUM.
if ap_script_migrate_command_available sha256sum; then
	digest_line=$(sha256sum "$stored_script" 2>/dev/null) || exit 0
	digest=$(printf '%s\n' "$digest_line" | cut -d ' ' -f 1)
	[ "$digest" = "$LEGACY_SHA256" ] || exit 0
else
	logger -t "AP script migration" "sha256sum unavailable; preserving persistent script" 2>/dev/null || :
	exit 0
fi

storage_dir=$(dirname "$stored_script") || exit 0

# BusyBox target lacks a secure temporary-file helper. Claim a private
# directory with atomic mkdir, then stage beside the destination for rename.
old_umask=$(umask)
umask 077
attempt=0
tmp_dir=
while [ "$attempt" -lt 32 ]; do
	candidate_dir="$storage_dir/.ap_script_migrate.$$.$attempt"
	if mkdir "$candidate_dir" 2>/dev/null; then
		tmp_dir=$candidate_dir
		break
	fi
	attempt=$((attempt + 1))
done
umask "$old_umask"
if [ -z "$tmp_dir" ]; then
	logger -t "AP script migration" "cannot claim private staging directory" 2>/dev/null || :
	exit 0
fi

tmp_script="$tmp_dir/ap_script.sh"
cleanup()
{
	[ -n "$tmp_script" ] && rm -f "$tmp_script"
	[ -n "$tmp_dir" ] && rmdir "$tmp_dir" 2>/dev/null
}
trap cleanup 0
trap 'exit 0' HUP INT TERM

if ! cp "$rom_script" "$tmp_script" || ! chmod 700 "$tmp_script"; then
	logger -t "AP script migration" "cannot stage current ROM default; preserving old script" 2>/dev/null || :
	exit 0
fi

# The destination can become a symlink to a directory after preflight.
# -T forces rename of the leaf itself instead of moving inside that directory.
if ! mv -fT "$tmp_script" "$stored_script"; then
	logger -t "AP script migration" "atomic replacement failed; preserving old script" 2>/dev/null || :
	exit 0
fi

tmp_script=
rmdir "$tmp_dir" 2>/dev/null || :
tmp_dir=
trap - 0 HUP INT TERM
umask "$old_umask"
logger -t "AP script migration" "replaced byte-identical legacy stock script with current ROM default" 2>/dev/null || :
exit 0
