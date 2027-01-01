#!/bin/sh
# Publish SCUTClient auth state without truncating an attacker-controlled path.
status_value=${1-}
case "$status_value" in 0|1) ;; *) exit 2 ;; esac
status_file=${SCUTCLIENT_STATUS_FILE:-/tmp/scutclient_status}
case "$status_file" in /*) ;; *) exit 2 ;; esac
case "$status_file" in */) exit 2 ;; esac
status_dir=${status_file%/*}
[ -n "$status_dir" ] || status_dir=/
[ -d "$status_dir" ] && [ ! -L "$status_dir" ] || exit 1
[ ! -d "$status_file" ] || exit 1
status_dir_mode=$(stat -c '%a' "$status_dir" 2>/dev/null) || exit 1
case "$status_dir_mode" in ''|*[!0-7]*) exit 1 ;; esac
status_dir_mode_value=$((0$status_dir_mode))
if [ $((status_dir_mode_value & 0022)) -ne 0 ] &&
   [ $((status_dir_mode_value & 01000)) -eq 0 ]; then exit 1; fi
old_umask=$(umask) || exit 1
umask 077 || exit 1
tmp_file=
tmp_attempt=0
while [ "$tmp_attempt" -lt 64 ]; do
	tmp_candidate="$status_dir/.scutclient-status.$$.$tmp_attempt"
	if (set -C; : > "$tmp_candidate") 2>/dev/null; then
		tmp_file=$tmp_candidate
		break
	fi
	tmp_attempt=$((tmp_attempt + 1))
done
if [ -z "$tmp_file" ]; then umask "$old_umask" || :; exit 1; fi
scut_status_cleanup()
{
	cleanup_status=0
	if [ -n "$tmp_file" ]; then
		if [ -f "$tmp_file" ] && [ ! -L "$tmp_file" ]; then
			rm -f "$tmp_file" || cleanup_status=1
		else
			cleanup_status=1
		fi
	fi
	umask "$old_umask" || cleanup_status=1
	return "$cleanup_status"
}
trap 'scut_status_cleanup' 0
trap 'exit 1' HUP INT TERM
printf '%s\n' "$status_value" > "$tmp_file" || exit 1
chmod 600 "$tmp_file" || exit 1
[ ! -d "$status_file" ] || exit 1
mv -f "$tmp_file" "$status_file" || exit 1
tmp_file=
trap - 0 HUP INT TERM
umask "$old_umask" || exit 1
[ -f "$status_file" ] && [ ! -L "$status_file" ] || exit 1
exit 0
