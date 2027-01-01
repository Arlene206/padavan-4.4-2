#!/bin/sh

dir_storage="${SSHD_STORAGE_DIR:-/etc/storage/openssh}"
sshd_config="${SSHD_CONFIG_FILE:-$dir_storage/sshd_config}"

rsa_key="${SSHD_RSA_KEY:-$dir_storage/ssh_host_rsa_key}"
ed25519_key="${SSHD_ED25519_KEY:-$dir_storage/ssh_host_ed25519_key}"
old_path="${SSHD_OLD_PATH:-/etc/storage}"
sshd_bin="${SSHD_BIN:-/usr/sbin/sshd}"
ssh_keygen_bin="${SSHD_KEYGEN_BIN:-/usr/bin/ssh-keygen}"
utmp_file="${SSHD_UTMP_FILE:-/var/run/utmp}"
pid_file="${SSHD_PID_FILE:-/var/run/sshd.pid}"
PROCESS_LIFECYCLE_LIB="${PROCESS_LIFECYCLE_LIB:-/usr/lib/process_lifecycle.sh}"

func_storage_dir_check()
{
	if [ -L "$dir_storage" ] ||
	   { [ -e "$dir_storage" ] && [ ! -d "$dir_storage" ]; }; then
		logger -t "sshd" "refusing unsafe host-key storage directory"
		return 1
	fi
	if [ -d "$dir_storage" ]; then
		storage_owner_mode=$(stat -c '%u:%a' "$dir_storage" 2>/dev/null)
		storage_stat_status=$?
		if [ "$storage_stat_status" -ne 0 ]; then
			logger -t "sshd" "cannot inspect host-key storage directory (status=$storage_stat_status)"
			return "$storage_stat_status"
		fi
		case "$storage_owner_mode" in
			*:*)
				storage_owner=${storage_owner_mode%%:*}
				storage_mode=${storage_owner_mode#*:}
				;;
			*)
				logger -t "sshd" "invalid host-key storage ownership/mode metadata"
				return 1
				;;
		esac
		storage_expected_uid=$(id -u 2>/dev/null)
		storage_uid_status=$?
		if [ "$storage_uid_status" -ne 0 ]; then
			logger -t "sshd" "cannot determine sshd effective user id (status=$storage_uid_status)"
			return "$storage_uid_status"
		fi
		case "$storage_expected_uid" in
			''|*[!0-9]*)
				logger -t "sshd" "invalid sshd effective user id"
				return 1
				;;
		esac
		if [ "$storage_owner" != "$storage_expected_uid" ]; then
			logger -t "sshd" "refusing host-key storage directory owned by a different user"
			return 1
		fi
		case "$storage_mode" in
			''|*[!0-7]*|*[2367][0-7]|*[0-7][2367])
				logger -t "sshd" "refusing group/other-writable or invalid host-key storage mode"
				return 1
				;;
		esac
	fi
	return 0
}

func_storage_dir_prepare()
{
	func_storage_dir_check || return $?
	if [ ! -d "$dir_storage" ]; then
		if mkdir -p -m 755 "$dir_storage"; then
			:
		else
			storage_status=$?
			logger -t "sshd" "cannot create host-key storage (status=$storage_status)"
			return "$storage_status"
		fi
	fi
	# Recheck after creation so a replaced path is not accepted.
	func_storage_dir_check
}

func_config_path_check()
{
	func_storage_dir_check || return $?
	if [ -L "$sshd_config" ] ||
	   { [ -e "$sshd_config" ] && [ ! -f "$sshd_config" ]; }; then
		logger -t "sshd" "refusing unsafe configuration path"
		return 1
	fi
	if [ ! -e "$sshd_config" ]; then
		return 0
	fi
	config_owner_mode_links=$(stat -c '%u:%a:%h' "$sshd_config" 2>/dev/null)
	config_stat_status=$?
	if [ "$config_stat_status" -ne 0 ]; then
		logger -t "sshd" "cannot inspect configuration owner/mode/link count (status=$config_stat_status)"
		return "$config_stat_status"
	fi
	case "$config_owner_mode_links" in
		*:*:*)
			config_owner=${config_owner_mode_links%%:*}
			config_mode_links=${config_owner_mode_links#*:}
			config_mode=${config_mode_links%%:*}
			config_links=${config_mode_links#*:}
			;;
		*)
			logger -t "sshd" "invalid configuration owner/mode/link metadata"
			return 2
			;;
	esac
	config_expected_owner=$(id -u 2>/dev/null)
	config_uid_status=$?
	if [ "$config_uid_status" -ne 0 ]; then
		logger -t "sshd" "cannot determine sshd effective user id (status=$config_uid_status)"
		return "$config_uid_status"
	fi
	case "$config_expected_owner" in
		''|*[!0-9]*)
			logger -t "sshd" "invalid sshd effective user id while checking configuration"
			return 2
			;;
	esac
	case "$config_owner" in
		''|*[!0-9]*)
			logger -t "sshd" "invalid configuration owner metadata"
			return 2
			;;
	esac
	if [ "$config_owner" != "$config_expected_owner" ]; then
		logger -t "sshd" "refusing configuration owned by a different user"
		return 1
	fi
	case "$config_mode" in
		''|*[!0-7]*|*[2367][0-7]|*[0-7][2367])
			logger -t "sshd" "refusing group/other-writable or invalid configuration mode"
			return 1
			;;
	esac
	case "$config_links" in
		1) ;;
		''|*[!0-9]*)
			logger -t "sshd" "invalid configuration link count"
			return 2
			;;
		*)
			logger -t "sshd" "refusing multiply-linked sshd configuration"
			return 1
			;;
	esac
	return 0
}

func_create_config()
{
	func_config_path_check || return $?
	if [ -e "$sshd_config" ]; then
		logger -t "sshd" "refusing to replace an existing configuration"
		return 1
	fi
		config_tmp_id=$(stat -L -c '%i' /proc/self 2>/dev/null)
	config_tmp_id_status=$?
	if [ "$config_tmp_id_status" -ne 0 ]; then
		logger -t "sshd" "cannot obtain unique configuration staging ID (status=$config_tmp_id_status)"
		return "$config_tmp_id_status"
	fi
	case "$config_tmp_id" in
		''|*[!0-9]*)
			logger -t "sshd" "invalid configuration staging ID"
			return 1
			;;
	esac
	config_tmp="${sshd_config}.tmp.${config_tmp_id}"
	if (umask 077; set -C; : > "$config_tmp") 2>/dev/null; then
		:
	else
		config_tmp_status=$?
		logger -t "sshd" "cannot create private configuration staging file (status=$config_tmp_status)"
		return "$config_tmp_status"
	fi
	cat > "$config_tmp" <<EOF
# The strategy used for options in this file is to specify options with
# their default value where possible, but leave them commented.
# Uncommented options override the default value.

#Port 22
#AddressFamily any
#ListenAddress 0.0.0.0
#ListenAddress ::

# The default requires explicit activation of protocol 1
Protocol 2

# HostKey for protocol version 1
#HostKey ${dir_storage}/ssh_host_key

# HostKeys for protocol version 2
HostKey ${rsa_key}
# OpenSSH 9.7 no longer generates DSA host keys.
#HostKey ${dir_storage}/ssh_host_ecdsa_key
HostKey ${ed25519_key}

# Lifetime and size of ephemeral version 1 server key
#KeyRegenerationInterval 1h
#ServerKeyBits 1024

# Ciphers and keying
#RekeyLimit default none

# Logging
# obsoletes QuietMode and FascistLogging
#SyslogFacility AUTH
#LogLevel INFO

# Authentication:

LoginGraceTime 1m
PermitRootLogin yes
#StrictModes yes
MaxAuthTries 3
#MaxSessions 10

#RSAAuthentication yes
#PubkeyAuthentication yes

# The default is to check both .ssh/authorized_keys and .ssh/authorized_keys2
# but this is overridden so installations will only check .ssh/authorized_keys
AuthorizedKeysFile	.ssh/authorized_keys

#AuthorizedPrincipalsFile none

#AuthorizedKeysCommand none
#AuthorizedKeysCommandUser nobody

# For this to work you will also need host keys in ${dir_storage}/ssh_known_hosts
#RhostsRSAAuthentication no
# similar for protocol version 2
#HostbasedAuthentication no
# Change to yes if you don't trust ~/.ssh/known_hosts for
# RhostsRSAAuthentication and HostbasedAuthentication
IgnoreUserKnownHosts yes
# Don't read the user's ~/.rhosts and ~/.shosts files
#IgnoreRhosts yes

# To disable tunneled clear text passwords, change to no here!
#PasswordAuthentication yes
#PermitEmptyPasswords no

# Change to no to disable s/key passwords
ChallengeResponseAuthentication no

AllowAgentForwarding no
#AllowTcpForwarding yes
#GatewayPorts no
#X11Forwarding no
#X11DisplayOffset 10
#X11UseLocalhost yes
#PermitTTY yes
#PrintMotd yes
#PrintLastLog yes
#TCPKeepAlive yes
#UseLogin no
#PermitUserEnvironment no
#Compression delayed
#ClientAliveInterval 0
#ClientAliveCountMax 3
#UseDNS no
PidFile /var/run/sshd.pid
#MaxStartups 10:30:100
#PermitTunnel no
#ChrootDirectory none
#VersionAddendum none

# no default banner path
#Banner none

# override default of no subsystems
Subsystem	sftp	/usr/libexec/sftp-server

EOF
	config_write_status=$?
	if [ "$config_write_status" -ne 0 ]; then
		rm -f "$config_tmp"
		logger -t "sshd" "configuration staging write failed (status=$config_write_status)"
		return "$config_write_status"
	fi
	if chmod 644 "$config_tmp"; then :; else
		config_chmod_status=$?
		rm -f "$config_tmp"
		logger -t "sshd" "configuration staging permission update failed (status=$config_chmod_status)"
		return "$config_chmod_status"
	fi
	func_config_path_check || { config_path_status=$?; rm -f "$config_tmp"; return "$config_path_status"; }
	if [ -e "$sshd_config" ]; then
		rm -f "$config_tmp"
		logger -t "sshd" "configuration path appeared during publication"
		return 1
	fi
	if mv "$config_tmp" "$sshd_config"; then
		return 0
	else
		config_publish_status=$?
		rm -f "$config_tmp"
		logger -t "sshd" "configuration publication failed (status=$config_publish_status)"
		return "$config_publish_status"
	fi
}

func_validate_host_key()
{
	key_path="$1"
	key_requirement="$2"
	if [ -L "$key_path" ] ||
	   { [ -e "$key_path" ] && [ ! -f "$key_path" ]; }; then
		logger -t "sshd" "refusing unsafe host-key path: $key_path"
		return 1
	fi
	if [ ! -e "$key_path" ]; then
		if [ "$key_requirement" = "required" ]; then
			logger -t "sshd" "required host key is missing: $key_path"
			return 1
		fi
		return 0
	fi
	if [ ! -s "$key_path" ]; then
		logger -t "sshd" "host key is empty: $key_path"
		return 1
	fi
	key_owner_links=$(stat -c '%u:%h' "$key_path" 2>/dev/null)
	key_stat_status=$?
	if [ "$key_stat_status" -ne 0 ]; then
		logger -t "sshd" "cannot inspect host-key owner/link count (status=$key_stat_status): $key_path"
		return "$key_stat_status"
	fi
	case "$key_owner_links" in
		*:*)
			key_owner=${key_owner_links%%:*}
			key_links=${key_owner_links#*:}
			;;
		*)
			logger -t "sshd" "invalid host-key ownership/link metadata: $key_path"
			return 2
			;;
	esac
	key_expected_owner=$(id -u 2>/dev/null)
	key_uid_status=$?
	if [ "$key_uid_status" -ne 0 ]; then
		logger -t "sshd" "cannot determine sshd effective user id (status=$key_uid_status): $key_path"
		return "$key_uid_status"
	fi
	case "$key_expected_owner" in
		''|*[!0-9]*)
			logger -t "sshd" "invalid sshd effective user id while validating host key: $key_path"
			return 2
			;;
	esac
	case "$key_owner" in
		''|*[!0-9]*)
			logger -t "sshd" "invalid host-key owner metadata: $key_path"
			return 2
			;;
	esac
	if [ "$key_owner" != "$key_expected_owner" ]; then
		logger -t "sshd" "refusing host key owned by a different user: $key_path"
		return 1
	fi
	case "$key_links" in
		1) ;;
		''|*[!0-9]*)
			logger -t "sshd" "invalid host-key link count: $key_path"
			return 2
			;;
		*)
			logger -t "sshd" "refusing multiply-linked host key: $key_path"
			return 1
			;;
	esac
	if chmod 600 "$key_path"; then :; else
		key_chmod_status=$?
		logger -t "sshd" "cannot restrict host-key permissions (status=$key_chmod_status): $key_path"
		return "$key_chmod_status"
	fi
	if "$ssh_keygen_bin" -y -P "" -f "$key_path" >/dev/null 2>&1; then
		return 0
	else
		key_validation_status=$?
		logger -t "sshd" "host-key validation failed (status=$key_validation_status): $key_path"
		return "$key_validation_status"
	fi
}

func_validate_host_keys()
{
	func_storage_dir_check || return $?
	key_requirement="$1"
	func_validate_host_key "$rsa_key" "$key_requirement" || return $?
	func_validate_host_key "$ed25519_key" "$key_requirement"
}

func_start()
{
	if [ ! -f "$sshd_bin" ] || [ ! -x "$sshd_bin" ]; then
		logger -t "sshd" "sshd executable is missing or not executable; preserving existing host keys and configuration."
		return 127
	fi

	func_config_path_check
	config_path_status=$?
	if [ "$config_path_status" -ne 0 ]; then
		return "$config_path_status"
	fi
	func_storage_dir_prepare || return $?

	rm -f "${old_path}/sshd_config"
	# Preserve legacy DSA keys when upgrading, but do not require them for OpenSSH 9.7.
	for i in ssh_host_rsa_key ssh_host_dsa_key ; do
		[ -f "${old_path}/${i}" ] && mv -n "${old_path}/${i}" "$dir_storage"
		[ -f "${old_path}/${i}.pub" ] && mv -n "${old_path}/${i}.pub" "$dir_storage"
	done

	func_validate_host_keys
	key_validation_status=$?
	if [ "$key_validation_status" -ne 0 ]; then
		return "$key_validation_status"
	fi
	if [ ! -f "$rsa_key" ] || [ ! -f "$ed25519_key" ] ; then
		# Keep -A output under the configured persistent HostKey prefix, not /etc/ssh.
		if "$ssh_keygen_bin" -A -f "$dir_storage/ssh_host"; then
			:
		else
			keygen_status=$?
			logger -t "sshd" "host-key generation failed (status=$keygen_status)"
			return "$keygen_status"
		fi
		func_validate_host_keys required
		key_validation_status=$?
		if [ "$key_validation_status" -ne 0 ]; then
			return "$key_validation_status"
		fi
	fi

	if [ ! -f "$sshd_config" ] ; then
		func_create_config
		config_status=$?
		if [ "$config_status" -ne 0 ]; then
			logger -t "sshd" "configuration creation failed (status=$config_status)"
			return "$config_status"
		fi
	fi

	if touch "$utmp_file"; then
		:
	else
		utmp_status=$?
		logger -t "sshd" "cannot prepare utmp (status=$utmp_status)"
		return "$utmp_status"
	fi

	if [ -n "$1" ] ; then
		if "$sshd_bin" -o PasswordAuthentication=no; then
			return 0
		else
			launch_status=$?
			logger -t "sshd" "daemon launch failed (status=$launch_status)"
			return "$launch_status"
		fi
	else
		if "$sshd_bin"; then
			return 0
		else
			launch_status=$?
			logger -t "sshd" "daemon launch failed (status=$launch_status)"
			return "$launch_status"
		fi
	fi
}

func_stop()
{
	if [ ! -f "$PROCESS_LIFECYCLE_LIB" ] ||
	   [ -L "$PROCESS_LIFECYCLE_LIB" ] ||
	   [ ! -r "$PROCESS_LIFECYCLE_LIB" ]; then
		logger -t "sshd" "stop refused: shared process lifecycle helper is missing or unsafe"
		return 2
	fi
	. "$PROCESS_LIFECYCLE_LIB" || {
		logger -t "sshd" "stop refused: cannot load shared process lifecycle helper"
		return 2
	}
	# Invoke the loaded helper directly; do not depend on optional ash
	# CONFIG_ASH_CMDCMD (the actual call below fails closed if unavailable).

	if pl_stop_named sshd 3 2; then
		return 0
	else
		stop_status=$?
		logger -t "sshd" "daemon stop was not confirmed (status=$stop_status)"
		return "$stop_status"
	fi
}

# Resolve an sshd PID to a stable procfs start-time identity.
# PID files are untrusted state: never signal a recycled PID or another daemon.
sshd_process_start_time()
{
	local pid="$1"
	local proc_root="${SSHD_PROC_ROOT:-/proc}"
	local process_dir="$proc_root/$pid"
	local process_comm stat_line start_time expected_executable actual_executable

	case "$pid" in
	''|*[!0-9]*|0|1)
		return 1
		;;
	esac
	[ "$pid" -gt 1 ] 2>/dev/null || return 1
	[ -d "$process_dir" ] || return 1
	# comm and root UID alone do not prove this PID is the configured OpenSSH
	# daemon: another root process can adopt the same comm value. Bind reload
	# to the executable inode currently resolved by the configured sshd path.
	expected_executable=$(readlink -f "$sshd_bin" 2>/dev/null) || return 1
	[ -n "$expected_executable" ] || return 1
	actual_executable=$(readlink "$process_dir/exe" 2>/dev/null) || return 1
	[ "$actual_executable" = "$expected_executable" ] || return 1
	IFS= read -r process_comm < "$process_dir/comm" || return 1
	[ "$process_comm" = "sshd" ] || return 1
	# A stale PID can be reused by an unprivileged process that renames comm.
	# The PID-file owner is the root sshd master, so require all proc UIDs root.
	if ! awk '
		$1 == "Uid:" {
			count++
			if (NF != 5)
				invalid = 1
			for (i = 2; i <= 5; i++)
				if ($i != "0")
					invalid = 1
		}
		END {
			if (count != 1 || invalid)
				exit 1
		}
	' "$process_dir/status"; then
		return 1
	fi
	IFS= read -r stat_line < "$process_dir/stat" || return 1
	case "$stat_line" in
	"$pid ("*") "*) ;;
	*) return 1 ;;
	esac
	start_time=$(printf '%s\n' "$stat_line" |
		awk '{ sub(/^.*\) /, ""); if (NF >= 20) print $20 }') || return 1
	case "$start_time" in
	''|*[!0-9]*)
		return 1
		;;
	esac
	# A zero-only field 22 is not a usable Linux process generation.
	case "$start_time" in *[1-9]*) ;; *) return 1 ;; esac
	printf '%s\n' "$start_time"
}

func_reload()
{
	local pid pid_again start_time current_start_time reload_status

	if [ ! -f "$pid_file" ] || [ -L "$pid_file" ] || [ ! -r "$pid_file" ]; then
		logger -t "sshd" "reload refused: PID file is missing, unreadable or unsafe"
		return 1
	fi
	pid=$(cat "$pid_file" 2>/dev/null) || {
		logger -t "sshd" "reload refused: cannot read PID file"
		return 1
	}
	case "$pid" in
	''|*[!0-9]*|0|1)
		logger -t "sshd" "reload refused: PID file does not contain one valid PID"
		return 1
		;;
	esac
	[ "$pid" -gt 1 ] 2>/dev/null || {
		logger -t "sshd" "reload refused: PID is outside the valid process range"
		return 1
	}
	start_time=$(sshd_process_start_time "$pid") || {
		logger -t "sshd" "reload refused: PID does not identify a live sshd process"
		return 1
	}
	if [ -L "$pid_file" ] || [ ! -f "$pid_file" ]; then
		logger -t "sshd" "reload refused: PID file changed during validation"
		return 1
	fi
	pid_again=$(cat "$pid_file" 2>/dev/null) || {
		logger -t "sshd" "reload refused: PID file disappeared during validation"
		return 1
	}
	if [ "$pid_again" != "$pid" ]; then
		logger -t "sshd" "reload refused: PID file changed during validation"
		return 1
	fi
	current_start_time=$(sshd_process_start_time "$pid") || {
		logger -t "sshd" "reload refused: sshd process disappeared during validation"
		return 1
	}
	if [ "$current_start_time" != "$start_time" ]; then
		logger -t "sshd" "reload refused: PID identity changed during validation"
		return 1
	fi

	kill -HUP "$pid"
	reload_status=$?
	if [ "$reload_status" -ne 0 ]; then
		logger -t "sshd" "reload signal failed for PID $pid (status=$reload_status)"
	fi
	return "$reload_status"
}

action_status=0
case "$1" in
start)
	func_start "$2"
	action_status=$?
	;;
stop)
	func_stop
	action_status=$?
	;;
reload)
	func_reload
	action_status=$?
	;;
*)
	echo "Usage: $0 {start|stop|reload}"
	action_status=2
	;;
esac

exit "$action_status"
