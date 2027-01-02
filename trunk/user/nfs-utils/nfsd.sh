#!/bin/sh

proc_root="${NFSD_PROC_ROOT:-/proc}"
nfsd_kill_command="kill"

# Return 0 when exactly the expected source/filesystem is mounted at the
# path, 1 when the path is unused, and 2 for conflicts or inventory errors.
func_mount_status()
{
	expected_mountpoint="$1"
	expected_filesystem="$2"
	expected_source="$3"

	# /proc/mounts is complete only when every record is a well-formed
	# six-field mount row. An unrelated truncated row must not make a target
	# mount look absent and authorize mount, unmount or export-state cleanup.
	mount_result=$(awk -v mountpoint="$expected_mountpoint" \
		-v filesystem="$expected_filesystem" \
		-v expected_source="$expected_source" '
		{
			record_count++
			if (NF != 6 || $1 == "" || $2 == "" || $3 == "" ||
			    $4 == "" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/) {
				inventory_invalid = 1
				next
			}
			if ($2 == mountpoint) {
				entry_count++
				if ($1 == expected_source && $3 == filesystem)
					expected_count++
			}
		}
		END {
			if (inventory_invalid || record_count == 0)
				print "invalid"
			else if (entry_count == 0)
				print "absent"
			else if (entry_count == 1 && expected_count == 1)
				print "present"
			else
				print "conflict"
		}' /proc/mounts)
	awk_status=$?
	[ "$awk_status" -eq 0 ] || return 2

	case "$mount_result" in
	present)
		return 0
		;;
	absent)
		return 1
		;;
	*)
		return 2
		;;
	esac
}

# Both reserved mountpoints must remain absent or owned by their expected
# pseudo-filesystems. UNKNOWN and conflicting rows block NFS stop work.
func_stop_mount_inventory_valid()
{
	func_mount_status /proc/fs/nfsd nfsd nfsd
	nfsd_mount_status=$?
	func_mount_status /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs
	rpc_pipefs_mount_status=$?
	[ "$nfsd_mount_status" -ne 2 ] &&
		[ "$rpc_pipefs_mount_status" -ne 2 ]
}

# Revalidate reserved mountpoints immediately before destructive startup state
# writes. Process and directory setup may take long enough to stale the entry check.
func_start_mount_inventory_valid()
{
	func_mount_status /proc/fs/nfsd nfsd nfsd
	nfsd_mount_status=$?
	func_mount_status /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs
	rpc_pipefs_mount_status=$?
	[ "$nfsd_mount_status" -ne 2 ] &&
		[ "$rpc_pipefs_mount_status" -ne 2 ]
}

# Export reload is safe only while both NFS control pseudo-filesystems are
# positively mounted from their expected sources. ABSENT is not sufficient.
func_active_mount_inventory_valid()
{
	func_mount_status /proc/fs/nfsd nfsd nfsd
	nfsd_mount_status=$?
	func_mount_status /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs
	rpc_pipefs_mount_status=$?
	[ "$nfsd_mount_status" -eq 0 ] &&
		[ "$rpc_pipefs_mount_status" -eq 0 ]
}

func_mount_if_needed()
{
	mountpoint="$1"
	filesystem="$2"
	source="$3"

	func_mount_status "$mountpoint" "$filesystem" "$source"
	mount_status=$?
	case "$mount_status" in
	0)
		return 0
		;;
	1)
		mount -t "$filesystem" "$source" "$mountpoint" || return 1
		func_mount_status "$mountpoint" "$filesystem" "$source"
		mount_status=$?
		[ "$mount_status" -eq 0 ] && return 0
		logger -t "NFS server" "mount command did not publish the expected $filesystem mount at $mountpoint"
		return 1
		;;
	*)
		logger -t "NFS server" "refusing conflicting or unreadable mount state at $mountpoint"
		return 1
		;;
	esac
}

# A matching comm value alone is not a daemon identity: unprivileged callers
# can set it with PR_SET_NAME. The NFS kernel threads and RPC daemons run with
# real/effective UID 0; a malformed status record is UNKNOWN, not absence.
func_process_uid_status()
{
	local process_pid="$1"
	local process_dir="$proc_root/$process_pid"
	local uid_pair

	case "$process_pid" in
		""|*[!0-9]*) return 2 ;;
	esac
	[ -d "$process_dir" ] || return 1
	if ! uid_pair=$(awk '
		$1 == "Uid:" {
			if (NF != 5 || $2 !~ /^[0-9]+$/ || $3 !~ /^[0-9]+$/ ||
			    $4 !~ /^[0-9]+$/ || $5 !~ /^[0-9]+$/)
				exit 2
			printf "%s %s\n", $2, $3
			found = 1
			exit
		}
		END {
			if (!found)
				exit 2
		}
	' "$process_dir/status"); then
		[ ! -d "$process_dir" ] && return 1
		return 2
	fi
	set -- $uid_pair
	[ "$#" -eq 2 ] || return 2
	[ "$1" = "0" ] && [ "$2" = "0" ] && return 0
	return 1
}

# Return 0 when a matching process is running, 1 when absent and 2 when
# procfs cannot provide a complete answer. UNKNOWN must never authorize
# destructive NFS state reset, export withdrawal, or pseudo-filesystem unmount.
func_process_presence()
{
	local wanted_name="$1"
	local process_dir process_pid process_comm process_start_status

	[ -d "$proc_root" ] && [ -r "$proc_root" ] || return 2
	# An accessible ordinary directory at the /proc mountpoint is not a
	# complete process inventory. Require the procfs self descriptor.
	[ -r "$proc_root/self/comm" ] || return 2
	if ! IFS= read -r process_comm < "$proc_root/self/comm"; then
		return 2
	fi
	[ -n "$process_comm" ] || return 2
	for process_dir in "$proc_root"/[0-9]*; do
		[ -d "$process_dir" ] || continue
		if ! IFS= read -r process_comm < "$process_dir/comm"; then
			[ ! -d "$process_dir" ] && continue
			return 2
		fi
		[ -n "$process_comm" ] || return 2
		[ "$process_comm" = "$wanted_name" ] || continue
		process_pid=${process_dir##*/}
		case "$process_pid" in
			""|*[!0-9]*) continue ;;
		esac
		# Re-read comm between stat start-time samples. A matching comm from a
		# dead PID must not be paired with the replacement PID's stat record.
		func_process_identity_start_time "$process_pid" "$wanted_name" >/dev/null
		process_start_status=$?
		case "$process_start_status" in
			0) return 0 ;;
			1) continue ;;
			*) return 2 ;;
		esac
	done
	return 1
}


# Capture a process start-time from field 22 of /proc/PID/stat. The comm
# field is parenthesized and may itself contain spaces or closing parens;
# discard through its final ") " delimiter before counting numeric fields.
func_process_start_time()
{
	local process_pid="$1"
	local process_dir="$proc_root/$process_pid"
	local stat_line stat_tail process_state process_start_time
	local IFS=' '

	[ -d "$process_dir" ] || return 1
	if ! IFS= read -r stat_line < "$process_dir/stat"; then
		[ ! -d "$process_dir" ] && return 1
		return 2
	fi
	case "$stat_line" in
		"$process_pid ("*) ;;
		*) return 2 ;;
	esac
	stat_tail=${stat_line##*) }
	[ "$stat_tail" != "$stat_line" ] || return 2
	set -- $stat_tail
	[ "$#" -ge 20 ] || return 2
	process_state=$1
	case "$process_state" in
		R|S|D|T|t|X|Z|x|K|W|P|I) ;;
		*) return 2 ;;
	esac
	process_start_time=${20}
	case "$process_start_time" in
		""|*[!0-9]*) return 2 ;;
		*[1-9]*) ;;
		*) return 2 ;;
	esac
	# Zombie/dead tasks are valid procfs records, but are not running daemons.
	# Keep malformed records UNKNOWN; only return ABSENT after validating stat.
	case "$process_state" in
		Z|X|x) return 1 ;;
	esac
	printf '%s\n' "$process_start_time"
	return 0
}

# Return a start-time only when the process name is bracketed by the same
# /proc/PID/stat generation and the comm value remains stable. start_time does
# not change across execve, so re-read comm after the trailing stat sample.
func_process_identity_start_time()
{
	local process_pid="$1"
	local wanted_name="$2"
	local process_dir="$proc_root/$process_pid"
	local start_time_before start_time_after start_status process_comm process_comm_after uid_status

	case "$process_pid" in
		""|*[!0-9]*) return 2 ;;
	esac

	func_process_uid_status "$process_pid"
	uid_status=$?
	case "$uid_status" in
		0) ;;
		1) return 1 ;;
		*) return 2 ;;
	esac

	if start_time_before=$(func_process_start_time "$process_pid"); then
		:
	else
		start_status=$?
		[ "$start_status" -eq 1 ] && return 1
		return 2
	fi

	if ! IFS= read -r process_comm < "$process_dir/comm"; then
		[ ! -d "$process_dir" ] && return 1
		return 2
	fi
	[ -n "$process_comm" ] || return 2
	[ "$process_comm" = "$wanted_name" ] || return 1

	if start_time_after=$(func_process_start_time "$process_pid"); then
		:
	else
		start_status=$?
		if [ "$start_status" -eq 1 ] && [ ! -d "$process_dir" ]; then
			return 1
		fi
		return 2
	fi

	[ "$start_time_before" = "$start_time_after" ] || return 2

	# execve can change comm without changing PID or start_time. Confirm that
	# the process still has the name observed before the trailing stat sample.
	if ! IFS= read -r process_comm_after < "$process_dir/comm"; then
		[ ! -d "$process_dir" ] && return 1
		return 2
	fi
	[ -n "$process_comm_after" ] || return 2
	[ "$process_comm_after" = "$process_comm" ] || return 2

	# Recheck ownership after the trailing comm/stat sample so a process that
	# drops privileges during identity collection is not accepted as a daemon.
	func_process_uid_status "$process_pid"
	uid_status=$?
	case "$uid_status" in
		0) ;;
		1) return 1 ;;
		*) return 2 ;;
	esac

	printf '%s\n' "$start_time_before"
	return 0
}

# Snapshot only exact process names, recording PID and kernel start-time.
# An unreadable/malformed matching process identity makes the whole snapshot
# UNKNOWN; callers must not signal any process from a partial snapshot.
func_snapshot_processes()
{
	local wanted_name="$1"
	local process_dir process_pid process_comm process_start_time start_status

	for process_dir in "$proc_root"/[0-9]*; do
		[ -d "$process_dir" ] || continue
		process_pid=${process_dir##*/}
		case "$process_pid" in
			""|*[!0-9]*) continue ;;
		esac
		if ! IFS= read -r process_comm < "$process_dir/comm"; then
			[ ! -d "$process_dir" ] && continue
			return 2
		fi
		[ -n "$process_comm" ] || return 2
		[ "$process_comm" = "$wanted_name" ] || continue

		process_start_time=$(func_process_identity_start_time "$process_pid" "$wanted_name")
		start_status=$?
		case "$start_status" in
			0) ;;
			1) continue ;;
			*) return 2 ;;
		esac
		printf '%s %s\n' "$process_pid" "$process_start_time" || return 2
	done
	return 0
}

# Revalidate both comm and start-time immediately before signalling. Linux
# 4.4 has no pidfd interface, so this narrows (but cannot eliminate) the
# final check-to-kill PID-reuse window.
func_process_identity_matches()
{
	local process_pid="$1"
	local wanted_name="$2"
	local expected_start_time="$3"
	local process_dir="$proc_root/$process_pid"
	local actual_start_time start_status

	case "$process_pid" in
		""|*[!0-9]*) return 2 ;;
	esac
	actual_start_time=$(func_process_identity_start_time "$process_pid" "$wanted_name")
	start_status=$?
	case "$start_status" in
		0) ;;
		1) return 1 ;;
		*) return 2 ;;
	esac
	[ "$actual_start_time" = "$expected_start_time" ] && return 0
	return 1
}

# Signal only identities captured in a complete snapshot and revalidated
# just before kill(2). A process that vanished or changed identity is skipped.
func_signal_snapshot()
{
	local signal_number="$1"
	local wanted_name="$2"
	local process_snapshot="$3"
	local signal_status=0
	local process_pid process_start_time identity_status

	while IFS=' ' read -r process_pid process_start_time; do
		[ -n "$process_pid" ] || continue
		func_stop_mount_inventory_valid || {
			logger -t "NFS server" "NFS mount inventory changed before process signal (name=$wanted_name pid=$process_pid)"
			signal_status=1
			break
		}
		func_process_identity_matches "$process_pid" "$wanted_name" "$process_start_time"
		identity_status=$?
		case "$identity_status" in
			0) ;;
			1) continue ;;
			*)
				logger -t "NFS server" "process identity became unknown before signal (name=$wanted_name pid=$process_pid)"
				signal_status=1
				continue
				;;
		esac

		if ! "$nfsd_kill_command" "-$signal_number" "$process_pid"; then
			func_process_identity_matches "$process_pid" "$wanted_name" "$process_start_time"
			identity_status=$?
			if [ "$identity_status" -eq 0 ] || [ "$identity_status" -eq 2 ]; then
				logger -t "NFS server" "cannot signal verified process (name=$wanted_name pid=$process_pid signal=$signal_number)"
				signal_status=1
			fi
		fi
	done <<EOF
$process_snapshot
EOF
	return "$signal_status"
}


# rpcbind and rpc.mountd can daemonize before their children become visible
# in procfs. Use a bounded readiness window rather than one immediate
# snapshot. UNKNOWN aborts immediately; ABSENT is retried.
func_wait_process_running()
{
	wanted_name="$1"
	attempt=0

	while [ "$attempt" -lt 4 ]; do
		func_process_presence "$wanted_name"
		presence=$?
		case "$presence" in
		0)
			return 0
			;;
		1)
			;;
		*)
			return 2
			;;
		esac

		attempt=$((attempt + 1))
		[ "$attempt" -lt 4 ] || break
		sleep 1 || return 2
	done

	return 1
}

# Reset NFS recovery tables without following symlinks or truncating
# hard-linked files. Stage in a private sibling directory and rename the leaf.
# BusyBox 1.24's stat %y/%z formatter emits second-resolution timestamps.
# Pair metadata with a content digest so same-size writes within one second
# cannot pass the pre-publication recheck.
func_nfs_state_checksum()
{
	local checksum

	checksum=$(md5sum < "$1") || return 1
	checksum=${checksum%% *}
	[ "${#checksum}" -eq 32 ] || return 1
	case "$checksum" in
		*[!0-9a-f]*) return 1 ;;
	esac
	printf '%s\n' "$checksum"
}

func_reset_nfs_state_file()
{
	local destination state_dir state_name stage_dir stage_file
	local target_identity current_identity target_links
	local target_checksum current_checksum


	destination=$1
	state_dir=${destination%/*}
	state_name=${destination##*/}
	case "$state_name" in
		etab|rmtab|xtab) ;;
		*) logger -t "NFS server" "refusing unexpected NFS state path: $destination"; return 1 ;;
	esac
	if [ -L "$state_dir" ] || [ ! -d "$state_dir" ]; then
		logger -t "NFS server" "refusing unsafe NFS state directory: $state_dir"
		return 1
	fi
	if [ -L "$destination" ] || { [ -e "$destination" ] && [ ! -f "$destination" ]; }; then
		logger -t "NFS server" "refusing non-regular NFS state file: $destination"
		return 1
	fi

	target_identity=absent
	if [ -e "$destination" ]; then
		target_links=$(stat -c '%h' "$destination") || {
			logger -t "NFS server" "cannot inspect NFS state link count: $destination"
			return 1
		}
		if [ "$target_links" != "1" ]; then
			logger -t "NFS server" "refusing hard-linked NFS state file: $destination"
			return 1
		fi
		target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$destination") || {
			logger -t "NFS server" "cannot snapshot NFS state file: $destination"
			return 1
		}
		target_checksum=$(func_nfs_state_checksum "$destination") || {
			logger -t "NFS server" "cannot fingerprint NFS state file: $destination"
			return 1
		}
		current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$destination") || {
			logger -t "NFS server" "cannot complete NFS state snapshot: $destination"
			return 1
		}
		if [ "$current_identity" != "$target_identity" ]; then
			logger -t "NFS server" "NFS state target changed while snapshotting: $destination"
			return 1
		fi
	fi

	stage_dir="$state_dir/.$state_name.reset.$$"
	stage_file="$stage_dir/$state_name"
	if ! (umask 077; mkdir "$stage_dir"); then
		logger -t "NFS server" "cannot create private NFS state stage: $stage_dir"
		return 1
	fi
	if ! : > "$stage_file" || ! chmod 600 "$stage_file"; then
		rm -f "$stage_file"
		rmdir "$stage_dir" || logger -t "NFS server" "cannot remove failed NFS state stage: $stage_dir"
		logger -t "NFS server" "cannot prepare NFS state stage for $destination"
		return 1
	fi

	# Recheck before publication. mv -T uses rename semantics on the firmware
	# BusyBox applet, replacing the leaf itself rather than following a link.
	if [ -L "$destination" ] || { [ -e "$destination" ] && [ ! -f "$destination" ]; }; then
		rm -f "$stage_file"
		rmdir "$stage_dir" || logger -t "NFS server" "cannot remove rejected NFS state stage: $stage_dir"
		logger -t "NFS server" "NFS state target became unsafe before publication: $destination"
		return 1
	fi
	if [ "$target_identity" = "absent" ]; then
		if [ -e "$destination" ] || [ -L "$destination" ]; then
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove raced NFS state stage: $stage_dir"
			logger -t "NFS server" "NFS state target appeared before publication: $destination"
			return 1
		fi
	else
		current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$destination") || {
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove stale NFS state stage: $stage_dir"
			logger -t "NFS server" "cannot recheck NFS state target: $destination"
			return 1
		}
		current_checksum=$(func_nfs_state_checksum "$destination") || {
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove unreadable NFS state stage: $stage_dir"
			logger -t "NFS server" "cannot refingerprint NFS state target: $destination"
			return 1
		}
		if [ "$current_identity" != "$target_identity" ] ||
		   [ "$current_checksum" != "$target_checksum" ]; then
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove replaced NFS state stage: $stage_dir"
			logger -t "NFS server" "NFS state target changed before publication: $destination"
			return 1
		fi
	fi
	if [ "$target_identity" = "absent" ]; then
		# The destination may be created after the last lstat-style check.
		# No-clobber rename closes that window; BusyBox mv -n may return
		# success while leaving the staged source untouched, so verify it moved.
		if ! mv -nT "$stage_file" "$destination"; then
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove failed NFS state stage: $stage_dir"
			logger -t "NFS server" "cannot atomically create NFS state file: $destination"
			return 1
		fi
		if [ -e "$stage_file" ] || [ -L "$stage_file" ]; then
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove raced NFS state stage: $stage_dir"
			logger -t "NFS server" "NFS state target appeared during publication: $destination"
			return 1
		fi
	else
		if ! mv -fT "$stage_file" "$destination"; then
			rm -f "$stage_file"
			rmdir "$stage_dir" || logger -t "NFS server" "cannot remove failed NFS state stage: $stage_dir"
			logger -t "NFS server" "cannot atomically reset NFS state file: $destination"
			return 1
		fi
	fi
	if ! rmdir "$stage_dir"; then
		logger -t "NFS server" "NFS state reset succeeded but stage cleanup failed: $stage_dir"
		return 1
	fi
	return 0
}


func_start()
{
	# Validate both reserved pseudo-filesystem mountpoints before touching
	# export/client recovery files. A conflict or incomplete mount inventory
	# must not authorize destructive NFS state reset.
	func_mount_status /proc/fs/nfsd nfsd nfsd
	nfsd_mount_preflight_status=$?
	func_mount_status /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs
	rpc_pipefs_mount_preflight_status=$?
	if [ "$nfsd_mount_preflight_status" -eq 2 ] ||
	   [ "$rpc_pipefs_mount_preflight_status" -eq 2 ]; then
		logger -t "NFS server" "cannot verify reserved NFS mountpoints; refusing to reset NFS state"
		return 1
	fi
	func_process_presence rpcbind
	rpcbind_state=$?
	case "$rpcbind_state" in
	0)
		;;
	1)
		/sbin/rpcbind || {
			logger -t "NFS server" "cannot start rpcbind"
			return 1
		}
		func_wait_process_running rpcbind
		rpcbind_state=$?
		if [ "$rpcbind_state" -ne 0 ]; then
			logger -t "NFS server" "rpcbind command returned success but the daemon did not become ready (state=$rpcbind_state)"
			return 1
		fi
		;;
	*)
		logger -t "NFS server" "cannot verify rpcbind process inventory; refusing NFS startup"
		return 1
		;;
	esac

	# A partial process scan must not be mistaken for an empty NFS service.
	func_process_presence nfsd
	nfsd_state=$?
	func_process_presence rpc.mountd
	mountd_state=$?
	if [ "$nfsd_state" -eq 2 ] || [ "$mountd_state" -eq 2 ]; then
		logger -t "NFS server" "cannot verify NFS daemon inventory; refusing to reset NFS state"
		return 1
	fi

	# A complete running service only needs its exports reloaded.
	if [ "$nfsd_state" -eq 0 ] && [ "$mountd_state" -eq 0 ]; then
		if [ ! -f /etc/exports ] ; then
			logger -t "NFS server" "cannot reload exports because /etc/exports is missing"
			return 1
		fi
		func_active_mount_inventory_valid || {
			logger -t "NFS server" "cannot reload exports because required NFS pseudo-filesystem ownership is absent or conflicting"
			return 1
		}
		/sbin/exportfs -r || {
			logger -t "NFS server" "cannot reload NFS exports"
			return 1
		}
		return 0
	fi

	# Do not erase export/recovery state while only half of the service is alive.
	if [ "$nfsd_state" -eq 0 ] || [ "$mountd_state" -eq 0 ]; then
		logger -t "NFS server" "refusing to reset NFS state while only one server daemon is running"
		return 1
	fi

	func_start_mount_inventory_valid || {
		logger -t "NFS server" "reserved mountpoints changed before startup state setup; refusing to reset NFS state"
		return 1
	}

	# Confirm the kernel NFS server support before touching persistent exports
	# or recovery tables. A missing/unreadable procfs entry must be non-destructive.
	grep -q nfsd /proc/filesystems
	filesystem_status=$?
	if [ "$filesystem_status" -eq 1 ] ; then
		modprobe -q nfsd || {
			logger -t "NFS server" "cannot load the nfsd kernel module"
			return 1
		}
	elif [ "$filesystem_status" -ne 0 ] ; then
		logger -t "NFS server" "cannot inspect /proc/filesystems"
		return 1
	fi

	# The module can remain loaded after its control filesystem was unmounted.
	if ! touch /etc/exports ; then
		logger -t "NFS server" "cannot create /etc/exports"
		return 1
	fi

	if ! mkdir -p /var/lib/nfs/sm /var/lib/nfs/sm.bak /var/lib/nfs/rpc_pipefs ; then
		logger -t "NFS server" "cannot create NFS state directories"
		return 1
	fi

	func_start_mount_inventory_valid || {
		logger -t "NFS server" "reserved mountpoints changed before resetting etab; refusing NFS startup"
		return 1
	}
	func_reset_nfs_state_file /var/lib/nfs/etab || {
		logger -t "NFS server" "cannot initialize NFS export state"
		return 1
	}
	func_start_mount_inventory_valid || {
		logger -t "NFS server" "reserved mountpoints changed before resetting rmtab; refusing NFS startup"
		return 1
	}
	func_reset_nfs_state_file /var/lib/nfs/rmtab || {
		logger -t "NFS server" "cannot initialize NFS client state"
		return 1
	}
	func_start_mount_inventory_valid || {
		logger -t "NFS server" "reserved mountpoints changed before resetting xtab; refusing NFS startup"
		return 1
	}
	func_reset_nfs_state_file /var/lib/nfs/xtab || {
		logger -t "NFS server" "cannot initialize NFS export compatibility state"
		return 1
	}


	func_mount_if_needed /proc/fs/nfsd nfsd nfsd || {
		logger -t "NFS server" "cannot mount the nfsd control filesystem"
		func_stop || logger -t "NFS server" "NFS startup cleanup after nfsd control mount failure was incomplete"
		return 1
	}
	func_mount_if_needed /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs || {
		logger -t "NFS server" "cannot mount rpc_pipefs"
		func_stop || logger -t "NFS server" "NFS startup cleanup after rpc_pipefs mount failure was incomplete"
		return 1
	}

	# This kernel tuning value is optional; a missing knob must not hide RPC failures.
	echo 65536 > /proc/fs/nfsd/max_block_size ||
		logger -t "NFS server" "cannot set nfsd max_block_size"

	/sbin/exportfs -r || {
		logger -t "NFS server" "cannot publish NFS exports"
		func_stop || logger -t "NFS server" "NFS startup cleanup after export publication failure was incomplete"
		return 1
	}

	/sbin/rpc.nfsd -N4 -N4.1 1 || {
		logger -t "NFS server" "cannot start nfsd"
		func_stop || logger -t "NFS server" "NFS startup cleanup after nfsd failure was incomplete"
		return 1
	}
	func_process_presence nfsd
	nfsd_state=$?
	if [ "$nfsd_state" -ne 0 ]; then
		logger -t "NFS server" "rpc.nfsd returned success but nfsd is not running"
		func_stop || logger -t "NFS server" "NFS startup cleanup after nfsd failure was incomplete"
		return 1
	fi

	/sbin/rpc.mountd || {
		logger -t "NFS server" "cannot start rpc.mountd"
		func_stop || logger -t "NFS server" "NFS startup cleanup after rpc.mountd failure was incomplete"
		return 1
	}
	func_wait_process_running rpc.mountd
	mountd_state=$?
	if [ "$mountd_state" -ne 0 ]; then
		logger -t "NFS server" "rpc.mountd returned success but the daemon did not become ready (state=$mountd_state)"
		func_stop || logger -t "NFS server" "NFS startup cleanup after rpc.mountd failure was incomplete"
		return 1
	fi

	# Logging is best-effort after both NFS daemons have passed readiness checks.
	logger -t "NFS server" "daemon is started" >/dev/null 2>&1 || true
	return 0
}

func_reload()
{
	func_process_presence rpcbind
	rpcbind_state=$?
	if [ "$rpcbind_state" -eq 2 ]; then
		logger -t "NFS server" "cannot reload NFS exports because rpcbind process inventory is unknown"
		return 1
	fi
	if [ "$rpcbind_state" -ne 0 ]; then
		logger -t "NFS server" "cannot reload NFS exports because rpcbind is not running"
		return 1
	fi
	func_process_presence nfsd
	nfsd_state=$?
	func_process_presence rpc.mountd
	mountd_state=$?
	if [ "$nfsd_state" -eq 2 ] || [ "$mountd_state" -eq 2 ]; then
		logger -t "NFS server" "cannot reload NFS exports because NFS daemon inventory is unknown"
		return 1
	fi
	if [ "$nfsd_state" -ne 0 ] || [ "$mountd_state" -ne 0 ]; then
		logger -t "NFS server" "cannot reload NFS exports because the NFS daemons are not both running"
		return 1
	fi
	if [ ! -f /etc/exports ] ; then
		logger -t "NFS server" "cannot reload NFS exports because /etc/exports is missing"
		return 1
	fi
	func_active_mount_inventory_valid || {
		logger -t "NFS server" "cannot reload NFS exports because required NFS pseudo-filesystem ownership is absent or conflicting"
		return 1
	}
	/sbin/exportfs -r || {
		logger -t "NFS server" "cannot reload NFS exports"
		return 1
	}
	return 0
}

func_unmount_if_mounted()
{
	mountpoint="$1"
	filesystem="$2"
	source="$3"

	func_mount_status "$mountpoint" "$filesystem" "$source"
	mount_status=$?
	case "$mount_status" in
	0)
		;;
	1)
		return 0
		;;
	*)
		logger -t "NFS server" "refusing to unmount conflicting or unreadable mount state at $mountpoint"
		return 1
		;;
	esac

	umount "$mountpoint" 2>/dev/null || return 1
	func_mount_status "$mountpoint" "$filesystem" "$source"
	mount_status=$?
	[ "$mount_status" -eq 1 ]
}

func_stop()
{
	# Do not signal daemons or withdraw exports if either reserved mountpoint
	# is conflicting or the mount inventory is incomplete.
	func_stop_mount_inventory_valid || {
		logger -t "NFS server" "cannot verify reserved NFS mountpoints; refusing stop"
		return 1
	}
	func_process_presence rpc.mountd
	mountd_state=$?
	func_process_presence nfsd
	nfsd_state=$?
	if [ "$mountd_state" -eq 2 ] || [ "$nfsd_state" -eq 2 ]; then
		logger -t "NFS server" "cannot verify NFS daemon inventory; refusing to withdraw exports or unmount filesystems"
		return 1
	fi

	# Take complete PID/start-time snapshots for both daemons before the
	# first signal. A partial snapshot must not authorize name-wide cleanup.
	mountd_snapshot=$(func_snapshot_processes rpc.mountd) || {
		logger -t "NFS server" "cannot snapshot rpc.mountd identities; refusing stop"
		return 1
	}
	nfsd_snapshot=$(func_snapshot_processes nfsd) || {
		logger -t "NFS server" "cannot snapshot nfsd identities; refusing stop"
		return 1
	}

	# Revalidate after PID snapshots and immediately before the first signal.
	func_stop_mount_inventory_valid || {
		logger -t "NFS server" "NFS mount inventory changed while preparing stop; refusing daemon signals"
		return 1
	}

	# Preserve the legacy signal semantics: TERM for rpc.mountd, SIGINT for
	# kernel nfsd. Recheck between calls so a changed mount blocks the next.
	func_signal_snapshot TERM rpc.mountd "$mountd_snapshot" ||
		logger -t "NFS server" "one or more rpc.mountd TERM signals failed"
	func_stop_mount_inventory_valid || {
		logger -t "NFS server" "NFS mount inventory changed during graceful stop; refusing further signals"
		return 1
	}
	func_signal_snapshot 2 nfsd "$nfsd_snapshot" ||
		logger -t "NFS server" "one or more nfsd SIGINT signals failed"

	for i in 1 2 3 ; do
		func_process_presence rpc.mountd
		mountd_state=$?
		func_process_presence nfsd
		nfsd_state=$?
		if [ "$mountd_state" -eq 2 ] || [ "$nfsd_state" -eq 2 ]; then
			logger -t "NFS server" "NFS daemon inventory became unknown during graceful stop"
			return 1
		fi
		[ "$mountd_state" -eq 1 ] && [ "$nfsd_state" -eq 1 ] && break
		sleep 1 || {
			logger -t "NFS server" "graceful stop wait failed; refusing early forced termination"
			return 1
		}
	done

	# Force termination only after the graceful stop window has expired.
	if [ "$mountd_state" -eq 0 ] || [ "$nfsd_state" -eq 0 ]; then
		mountd_snapshot=$(func_snapshot_processes rpc.mountd) || {
			logger -t "NFS server" "cannot snapshot rpc.mountd identities for forced stop"
			return 1
		}
		nfsd_snapshot=$(func_snapshot_processes nfsd) || {
			logger -t "NFS server" "cannot snapshot nfsd identities for forced stop"
			return 1
		}
		func_stop_mount_inventory_valid || {
			logger -t "NFS server" "NFS mount inventory changed before forced stop; refusing SIGKILL"
			return 1
		}
		func_signal_snapshot 9 rpc.mountd "$mountd_snapshot" ||
			logger -t "NFS server" "one or more rpc.mountd SIGKILL signals failed"
		func_stop_mount_inventory_valid || {
			logger -t "NFS server" "NFS mount inventory changed during forced stop; refusing further signals"
			return 1
		}
		func_signal_snapshot 9 nfsd "$nfsd_snapshot" ||
			logger -t "NFS server" "one or more nfsd SIGKILL signals failed"
		for i in 1 2 3 ; do
			func_process_presence rpc.mountd
			mountd_state=$?
			func_process_presence nfsd
			nfsd_state=$?
			if [ "$mountd_state" -eq 2 ] || [ "$nfsd_state" -eq 2 ]; then
				logger -t "NFS server" "NFS daemon inventory became unknown during forced stop"
				return 1
			fi
			[ "$mountd_state" -eq 1 ] && [ "$nfsd_state" -eq 1 ] && break
			sleep 1 || {
				logger -t "NFS server" "forced-stop wait failed; retaining NFS exports and mounts"
				return 1
			}
		done
	fi

	# Never unexport or detach pseudo-filesystems while either daemon survives.
	func_process_presence rpc.mountd
	mountd_state=$?
	func_process_presence nfsd
	nfsd_state=$?
	if [ "$mountd_state" -ne 1 ] || [ "$nfsd_state" -ne 1 ]; then
		logger -t "NFS server" "stop incomplete; retaining NFS state"
		return 1
	fi

	# Recheck the complete mount inventory immediately before export withdrawal.
	func_stop_mount_inventory_valid || {
		logger -t "NFS server" "NFS mount inventory changed during stop; retaining export state"
		return 1
	}
	# etab records exported state. Keep it as recovery evidence on any failure.
	if [ -f /var/lib/nfs/etab ] ; then
		/sbin/exportfs -ua || return 1
	fi
	func_unmount_if_mounted /var/lib/nfs/rpc_pipefs rpc_pipefs rpc_pipefs || return 1
	func_unmount_if_mounted /proc/fs/nfsd nfsd nfsd || return 1
	rm -f /var/lib/nfs/etab || return 1
	return 0
}

case "$1" in
start)
	func_start
	;;
stop)
	func_stop
	;;
restart)
	func_stop || exit $?
	sleep 1 || {
		logger -t "NFS server" "restart settling wait failed; refusing premature daemon startup"
		exit 1
	}
	func_start
	;;
reload)
	func_reload
	;;
*)
	echo "Usage: $0 {start|stop|restart|reload}"
	exit 1
esac

exit $?

