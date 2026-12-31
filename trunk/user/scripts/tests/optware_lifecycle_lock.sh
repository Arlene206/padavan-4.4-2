#!/bin/sh
set -eu

# Do not probe with `command -v`: firmware ash may have CONFIG_ASH_CMDCMD
# disabled. The first lock acquisition below exercises the required flock
# applet directly and fails if the command is unavailable.

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
helper="$script_dir/../files/sbin/optware_lifecycle_lock.sh"
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/padavan-optware-lock.XXXXXX")
child_pid=
cleanup()
{
	if [ -n "$child_pid" ]; then
		kill "$child_pid" 2>/dev/null || true
	fi
	rm -rf "$tmpdir"
}
trap cleanup 0 HUP INT TERM

lock_file="$tmpdir/optware-lifecycle.lock"
(umask 077; : > "$lock_file")
[ "$(stat -c %a "$lock_file")" = 600 ] || {
	echo "Optware lock fixture was not created with mode 0600" >&2
	exit 1
}
. "$helper"

# A complete mount inventory must distinguish /opt mounted/absent from
# unreadable, empty, malformed, or duplicate entries.
mounts_file="$tmpdir/mounts"
printf '%s\n' "rootfs / rootfs rw 0 0" "/dev/sda1 /opt ext4 rw,relatime 0 0" > "$mounts_file"
[ "$(optware_lifecycle_mount_state /opt "$mounts_file")" = mounted ] || {
	echo "Optware mount-state helper missed a mounted /opt entry" >&2
	exit 1
}
printf '%s\n' "rootfs / rootfs rw 0 0" > "$mounts_file"
[ "$(optware_lifecycle_mount_state /opt "$mounts_file")" = absent ] || {
	echo "Optware mount-state helper did not report a complete absent inventory" >&2
	exit 1
}
for invalid_mounts in empty malformed duplicate bad-dump bad-pass; do
	case "$invalid_mounts" in
	empty)
		: > "$mounts_file"
		;;
		malformed)
			printf '%s\n' "malformed /opt" > "$mounts_file"
			;;
		duplicate)
			printf '%s\n' "rootfs / rootfs rw 0 0" "/dev/sda1 /opt ext4 rw 0 0" "/dev/sda2 /opt ext4 rw 0 0" > "$mounts_file"
			;;
		bad-dump)
			printf '%s\n' "rootfs / rootfs rw invalid 0" > "$mounts_file"
			;;
		bad-pass)
			printf '%s\n' "rootfs / rootfs rw 0 invalid" > "$mounts_file"
			;;
	esac
	if optware_lifecycle_mount_state /opt "$mounts_file" >/dev/null; then
		echo "Optware mount-state helper accepted $invalid_mounts inventory" >&2
		exit 1
	else
		mount_state_status=$?
		[ "$mount_state_status" -eq 2 ] || {
			echo "Optware $invalid_mounts mount inventory returned unexpected status $mount_state_status" >&2
			exit 1
		}
	fi
done
if optware_lifecycle_mount_state /opt "$tmpdir/missing-mounts" >/dev/null; then
	echo "Optware mount-state helper treated an unreadable inventory as absent" >&2
	exit 1
else
	mount_state_status=$?
	[ "$mount_state_status" -eq 2 ] || {
		echo "Optware unreadable mount inventory returned unexpected status $mount_state_status" >&2
		exit 1
	}
fi

# Lock paths are pre-provisioned. Reject redirection, aliases, weak modes,
# missing files and writable non-sticky parent directories before opening.
target="$tmpdir/lock-target"
printf '%s\n' sentinel > "$target"
symlink="$tmpdir/lock-symlink"
ln -s "$target" "$symlink"
if _optware_lifecycle_lock_open "$symlink"; then
	echo "Optware lifecycle lock followed a symbolic link" >&2
	exit 1
fi
grep -Fqx sentinel "$target"

hardlink="$tmpdir/lock-hardlink"
ln "$lock_file" "$hardlink"
if _optware_lifecycle_lock_open "$hardlink"; then
	echo "Optware lifecycle lock accepted a multiply-linked inode" >&2
	exit 1
fi
rm -f "$hardlink"

chmod 644 "$lock_file"
if _optware_lifecycle_lock_open "$lock_file"; then
	echo "Optware lifecycle lock accepted a non-private file mode" >&2
	exit 1
fi
chmod 600 "$lock_file"

missing="$tmpdir/missing.lock"
if _optware_lifecycle_lock_open "$missing"; then
	echo "Optware lifecycle lock implicitly created a missing file" >&2
	exit 1
fi
[ ! -e "$missing" ]

if _optware_lifecycle_lock_open relative.lock; then
	echo "Optware lifecycle lock accepted a relative pathname" >&2
	exit 1
fi
[ ! -e "$tmpdir/relative.lock" ]

untrusted_dir="$tmpdir/untrusted"
mkdir "$untrusted_dir"
chmod 777 "$untrusted_dir"
(umask 077; : > "$untrusted_dir/lock")
if _optware_lifecycle_lock_open "$untrusted_dir/lock"; then
	echo "Optware lifecycle lock accepted a writable non-sticky directory" >&2
	exit 1
fi

# A descriptor for another inode must not be mistaken for the global lock.
other_lock_file="$tmpdir/other.lock"
(umask 077; : > "$other_lock_file")
exec 9>>"$other_lock_file"
if optware_lifecycle_lock_is_inherited "$lock_file"; then
	echo "Optware inherited-lock check accepted an unrelated fd 9" >&2
	exit 1
fi
exec 9>&-

# A direct controller must reject, and preserve, an unrelated inherited fd 9.
exec 9>>"$other_lock_file"
other_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/9")
if optware_lifecycle_lock_enter_service "$lock_file"; then
	echo "direct service entry overwrote an unrelated fd 9" >&2
	exit 1
fi
[ "$(stat -L -c '%d:%i' "/proc/self/fd/9")" = "$other_fd_identity" ] || {
	echo "direct service entry changed the unrelated fd 9 inode" >&2
	exit 1
}
exec 9>&-

# A direct daemon-controller call owns the shared lock for its complete
# action. A second caller must not acquire it while the first controller runs.
optware_lifecycle_lock_enter_service "$lock_file" || {
	echo "direct service entry could not acquire an idle lifecycle lock" >&2
	exit 1
}
[ "${optware_lifecycle_service_lock_owned:-0}" = 1 ]
(
	exec 9>&-
	. "$helper"
	if optware_lifecycle_lock_try_acquire "$lock_file"; then
		echo "direct service entry did not retain the lifecycle lock" >&2
		exit 1
	fi
)
optware_lifecycle_lock_leave_service
if optware_lifecycle_lock_is_inherited "$lock_file"; then
	echo "direct service leave retained its private fd 9" >&2
	exit 1
fi

(
# Router daemon controllers move the global lock to fd 0, leaving fd 9
# available for their pinned removable-media directory.
optware_lifecycle_lock_enter_daemon_service "$lock_file" || {
	echo "daemon service entry could not move the lock to fd 0" >&2
	exit 1
}
[ ! -e "/proc/self/fd/9" ] || { echo "daemon service left the lock on fd 9" >&2; exit 1; }
daemon_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/0")
daemon_path_identity=$(stat -c '%d:%i' "$lock_file")
[ "$daemon_fd_identity" = "$daemon_path_identity" ] || { echo "daemon fd 0 does not reference the lock inode" >&2; exit 1; }
exec 9>>"$other_lock_file"
other_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/9")
[ "$other_fd_identity" = "$(stat -c '%d:%i' "$other_lock_file")" ] || { echo "fd 9 could not be reused for a storage directory" >&2; exit 1; }
(
	exec 0>&-
	exec 9>&-
	. "$helper"
	if optware_lifecycle_lock_try_acquire "$lock_file"; then
		echo "daemon fd 0 did not retain the lifecycle lock" >&2
		exit 1
	fi
)
optware_lifecycle_lock_leave_daemon_service || { echo "daemon lock leave failed" >&2; exit 1; }
[ ! -e "/proc/self/fd/0" ] || { echo "daemon lock leave retained fd 0" >&2; exit 1; }
[ "$(stat -L -c '%d:%i' "/proc/self/fd/9")" = "$other_fd_identity" ] || { echo "daemon lock leave changed fd 9" >&2; exit 1; }
exec 9>&-
if optware_lifecycle_lock_try_acquire "$lock_file"; then
	optware_lifecycle_lock_release
else
	echo "daemon lock leave did not release the lifecycle lock" >&2
	exit 1
fi

# A child controller moves an inherited K95 fd 9 to fd 0, but releasing
# that child reference must not release the parent's still-open fd 9.
optware_lifecycle_lock_acquire "$lock_file"
(
	. "$helper"
	optware_lifecycle_lock_enter_daemon_service "$lock_file" || exit 81
	[ ! -e "/proc/self/fd/9" ] || exit 82
	[ "$(stat -L -c '%d:%i' "/proc/self/fd/0")" = "$daemon_path_identity" ] || exit 83
	optware_lifecycle_lock_leave_daemon_service || exit 84
)
optware_lifecycle_lock_is_inherited "$lock_file" || {
	echo "daemon child unexpectedly released the inherited parent lock" >&2
	exit 1
}
optware_lifecycle_lock_release
echo "Optware daemon fd 0 handoff preserves fd 9 storage paths: PASS"
)

optware_lifecycle_lock_acquire "$lock_file"
optware_lifecycle_lock_is_inherited "$lock_file" || {
	echo "Optware inherited-lock check rejected the owner's descriptor" >&2
	exit 1
}

# POSIX shells preserve $ in subshells. Closing fd 9 in a child must not
# inspect the parent's /proc entry and falsely classify the lock as inherited.
(
	exec 9>&-
	. "$helper"
	if optware_lifecycle_lock_is_inherited "$lock_file"; then
		echo "child with closed fd 9 was mistaken for its lock-owning parent" >&2
		exit 1
	fi
)

# Nested daemon controllers must reuse, but never close, their K95 parent's fd.
optware_lifecycle_lock_enter_service "$lock_file"
[ "${optware_lifecycle_service_lock_owned:-1}" = 0 ]
optware_lifecycle_lock_leave_service
optware_lifecycle_lock_is_inherited "$lock_file" || {
	echo "service leave closed a parent-owned lifecycle descriptor" >&2
	exit 1
}

# Orchestration passes fd 9 only to a hook that explicitly declares support.
export TEST_OPTWARE_LOCK_FILE="$lock_file"
export TEST_OPTWARE_LOCK_HELPER="$helper"
export TEST_OPTWARE_SERVICE_CALLS="$tmpdir/service-calls"
service_dir="$tmpdir/services"
mkdir "$service_dir"
cat > "$service_dir/S10lock-aware" <<'LOCK_AWARE'
#!/bin/sh
# OPTWARE_LIFECYCLE_LOCK_FD=9
. "$TEST_OPTWARE_LOCK_HELPER"
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 41
printf 'inherited:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
LOCK_AWARE
cat > "$service_dir/S20ordinary" <<'ORDINARY'
#!/bin/sh
[ ! -e "/proc/self/fd/9" ] || exit 42
printf 'closed:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
ORDINARY
cat > "$service_dir/K95aria2" <<'K95_ARIA2'
#!/bin/sh
. "$TEST_OPTWARE_LOCK_HELPER" || exit 40
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 41
optware_lifecycle_lock_enter_service "$TEST_OPTWARE_LOCK_FILE" || exit 42
[ "${optware_lifecycle_service_lock_owned:-1}" = 0 ] || exit 43
optware_lifecycle_lock_leave_service || exit 44
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 45
printf 'k95-aria2:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
K95_ARIA2
cat > "$service_dir/K95transmission" <<'K95_TRANSMISSION'
#!/bin/sh
. "$TEST_OPTWARE_LOCK_HELPER" || exit 50
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 51
optware_lifecycle_lock_enter_service "$TEST_OPTWARE_LOCK_FILE" || exit 52
[ "${optware_lifecycle_service_lock_owned:-1}" = 0 ] || exit 53
optware_lifecycle_lock_leave_service || exit 54
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 55
printf 'k95-transmission:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
K95_TRANSMISSION
cat > "$service_dir/S95aria2" <<'S95_ARIA2'
#!/bin/sh
. "$TEST_OPTWARE_LOCK_HELPER" || exit 60
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 61
optware_lifecycle_lock_enter_service "$TEST_OPTWARE_LOCK_FILE" || exit 62
[ "${optware_lifecycle_service_lock_owned:-1}" = 0 ] || exit 63
optware_lifecycle_lock_leave_service || exit 64
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 65
printf 's95-aria2:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
S95_ARIA2
cat > "$service_dir/S95transmission" <<'S95_TRANSMISSION'
#!/bin/sh
. "$TEST_OPTWARE_LOCK_HELPER" || exit 70
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 71
optware_lifecycle_lock_enter_service "$TEST_OPTWARE_LOCK_FILE" || exit 72
[ "${optware_lifecycle_service_lock_owned:-1}" = 0 ] || exit 73
optware_lifecycle_lock_leave_service || exit 74
optware_lifecycle_lock_is_inherited "$TEST_OPTWARE_LOCK_FILE" || exit 75
printf 's95-transmission:%s\n' "$1" >> "$TEST_OPTWARE_SERVICE_CALLS"
S95_TRANSMISSION
chmod 755 "$service_dir/S10lock-aware" "$service_dir/S20ordinary" \
	"$service_dir/S95aria2" "$service_dir/S95transmission" \
	"$service_dir/K95aria2" "$service_dir/K95transmission"
: > "$TEST_OPTWARE_SERVICE_CALLS"
optware_lifecycle_start_services "$service_dir"
optware_lifecycle_stop_services "$service_dir"
optware_lifecycle_run_service "$service_dir/K95aria2" start
optware_lifecycle_run_service "$service_dir/K95transmission" stop
for expected in inherited:start closed:start inherited:stop closed:stop s95-aria2:start s95-transmission:start s95-transmission:stop s95-aria2:stop k95-aria2:start k95-transmission:stop; do
	grep -Fqx "$expected" "$TEST_OPTWARE_SERVICE_CALLS" || {
		echo "Optware service fd handoff regression missed [$expected]" >&2
		exit 1
	}
done
echo "Optware service entry, inherited lock, S/K daemon forwarding and ordinary-hook isolation: PASS"


(
	exec 9>&-
	. "$helper"
	if optware_lifecycle_lock_enter_service "$lock_file"; then
		echo "service controller blocked or bypassed the startup lifecycle lock" >&2
		exit 1
	fi
	if optware_lifecycle_lock_try_acquire "$lock_file"; then
		: > "$tmpdir/nonblocking-acquired"
		optware_lifecycle_lock_release
		exit 1
	fi
	: > "$tmpdir/nonblocking-refused"
	optware_lifecycle_lock_acquire "$lock_file"
	: > "$tmpdir/blocking-acquired"
	optware_lifecycle_lock_release
) &
child_pid=$!

attempt=0
while [ ! -f "$tmpdir/nonblocking-refused" ]; do
	if [ -f "$tmpdir/nonblocking-acquired" ]; then
		echo "nonblocking Optware teardown lock acquired while startup owned it" >&2
		exit 1
	fi
	attempt=$((attempt + 1))
	if [ "$attempt" -ge 5 ]; then
		echo "nonblocking Optware lock attempt did not return promptly" >&2
		exit 1
	fi
	sleep 1
done

sleep 1
if [ -f "$tmpdir/blocking-acquired" ]; then
	echo "blocking Optware lifecycle lock did not wait for the owner" >&2
	exit 1
fi

optware_lifecycle_lock_release
wait "$child_pid"
child_pid=
[ -f "$tmpdir/blocking-acquired" ]
echo "Optware teardown fails fast under a held lifecycle lock; startup waits for release: PASS"

# Verify that opt-revoke.sh propagates lifecycle lock-release failures.
revoke_script="$(dirname "$0")/../../optware/opt-revoke.sh"
revoke_wrapper="$(sed -n '/^optware_revoke_release_lock()/,/^}/p' "$revoke_script")"
[ -n "$revoke_wrapper" ] || {
    echo "FAIL: opt-revoke.sh lock-release wrapper was not found" >&2
    exit 1
}
(
    self_name="opt-revoke-test.sh"
    logger() { :; }
    optware_lifecycle_lock_release() { return 1; }
    eval "$revoke_wrapper"
    if optware_revoke_release_lock; then
        echo "FAIL: revoke wrapper hid a lifecycle lock-release failure" >&2
        exit 1
    fi

    optware_lifecycle_lock_release() { return 0; }
    if ! optware_revoke_release_lock; then
        echo "FAIL: revoke wrapper rejected a successful lifecycle lock release" >&2
        exit 1
    fi
)
echo "Optware revoke lock-release failure contract: PASS"
