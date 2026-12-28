#!/bin/sh

vpn_conf="/etc/storage/softethervpn"
vpn_ro_dir="/etc_ro/softethervpn"
vpn_exec_dir="/tmp/softethervpn"

func_log(){
	logger -st "softethervpn" "$1"
}

# The runtime directory lives under shared /tmp. Never follow a pre-existing
# symlink or take ownership of a directory that may belong to an untrusted user.
func_exec_dir_validate()
{
	if [ -L "$vpn_exec_dir" ] || [ ! -d "$vpn_exec_dir" ]; then
		func_log "refusing unsafe runtime directory: $vpn_exec_dir"
		return 1
	fi

	exec_dir_info=$(stat -c '%u:%g:%a' "$vpn_exec_dir" 2>/dev/null) || {
		exec_dir_status=$?
		func_log "cannot inspect runtime directory (status=$exec_dir_status)"
		return "$exec_dir_status"
	}
	case "$exec_dir_info" in
		0:0:700)
			return 0
			;;
		# The old launcher used mkdir -p with the usual 022 umask. A root-owned
		# 0755 directory is not writable by other users and can be tightened.
		0:0:755)
			if chmod 700 "$vpn_exec_dir"; then
				:
			else
				exec_dir_status=$?
				func_log "cannot restrict runtime directory permissions (status=$exec_dir_status)"
				return "$exec_dir_status"
			fi
			exec_dir_info=$(stat -c '%u:%g:%a' "$vpn_exec_dir" 2>/dev/null) || {
				exec_dir_status=$?
				func_log "cannot recheck runtime directory permissions (status=$exec_dir_status)"
				return "$exec_dir_status"
			}
			[ "$exec_dir_info" = "0:0:700" ] || {
				func_log "runtime directory ownership or permissions changed during validation"
				return 1
			}
			return 0
			;;
		*)
			func_log "refusing non-root-owned or writable runtime directory: $vpn_exec_dir ($exec_dir_info)"
			return 1
			;;
	esac
}

func_exec_dir_prepare()
{
	if [ -L "$vpn_exec_dir" ] ||
	   { [ -e "$vpn_exec_dir" ] && [ ! -d "$vpn_exec_dir" ]; }; then
		func_log "refusing unsafe runtime path: $vpn_exec_dir"
		return 1
	fi
	if [ ! -d "$vpn_exec_dir" ]; then
		if (umask 077; mkdir "$vpn_exec_dir"); then
			:
		else
			exec_dir_status=$?
			func_log "cannot create private runtime directory (status=$exec_dir_status)"
			return "$exec_dir_status"
		fi
	fi
	func_exec_dir_validate
}

func_install_exec_link()
{
	exec_link_source=$1
	exec_link_target=$2
	exec_link_attempt=0
	exec_link_stage=

	if [ -L "$exec_link_source" ] || [ ! -f "$exec_link_source" ]; then
		func_log "refusing unsafe or missing runtime executable source: $exec_link_source"
		return 1
	fi
	if [ -L "$vpn_exec_dir" ] || [ ! -d "$vpn_exec_dir" ]; then
		func_log "refusing unsafe runtime executable directory: $vpn_exec_dir"
		return 1
	fi
	case "$exec_link_target" in
		"$vpn_exec_dir"/*) ;;
		*)
			func_log "refusing runtime executable target outside private directory: $exec_link_target"
			return 1
			;;
	esac
	if [ -L "$exec_link_target" ]; then
		if [ -d "$exec_link_target" ]; then
			func_log "refusing directory symlink as runtime executable target: $exec_link_target"
			return 1
		fi
	elif [ -f "$exec_link_target" ]; then
		:
	elif [ -e "$exec_link_target" ]; then
		func_log "refusing non-file runtime link target: $exec_link_target"
		return 1
	fi

	while [ "$exec_link_attempt" -lt 32 ]; do
		exec_link_stage="$vpn_exec_dir/.softethervpn-link.$exec_link_attempt"
		if ln -s "$exec_link_source" "$exec_link_stage" 2>/dev/null; then
			break
		else
			exec_link_status=$?
			if [ ! -e "$exec_link_stage" ] && [ ! -L "$exec_link_stage" ]; then
				func_log "cannot create temporary runtime link (status=$exec_link_status): $exec_link_stage"
				return "$exec_link_status"
			fi
		fi
		exec_link_attempt=$((exec_link_attempt + 1))
	done
	if [ "$exec_link_attempt" -ge 32 ]; then
		func_log "cannot allocate a temporary runtime link in $vpn_exec_dir"
		return 1
	fi

	if [ -L "$exec_link_target" ]; then
		if [ -d "$exec_link_target" ]; then
			if rm -f "$exec_link_stage"; then
				:
			else
				exec_link_cleanup_status=$?
				func_log "cannot remove rejected temporary runtime link (status=$exec_link_cleanup_status): $exec_link_stage"
			fi
			func_log "runtime link destination changed to a directory symlink: $exec_link_target"
			return 1
		fi
	elif [ -f "$exec_link_target" ]; then
		:
	elif [ -e "$exec_link_target" ]; then
		if rm -f "$exec_link_stage"; then
			:
		else
			exec_link_cleanup_status=$?
			func_log "cannot remove rejected temporary runtime link (status=$exec_link_cleanup_status): $exec_link_stage"
		fi
		func_log "runtime link destination changed to a non-file path: $exec_link_target"
		return 1
	fi
	if mv -f "$exec_link_stage" "$exec_link_target"; then
		return 0
	else
		exec_link_status=$?
		if rm -f "$exec_link_stage"; then
			:
		else
			exec_link_cleanup_status=$?
			func_log "cannot remove unpublished runtime link (status=$exec_link_cleanup_status): $exec_link_stage"
		fi
		func_log "cannot atomically publish runtime link (status=$exec_link_status): $exec_link_target"
		return "$exec_link_status"
	fi
}

func_copy_config_if_present()
{
	config_name=$1
	config_source="$vpn_conf/$config_name"
	config_target="$vpn_exec_dir/$config_name"
	config_stage_dir=
	config_stage_file=
	config_attempt=0

	case "$config_name" in
		vpn_client.config|vpn_server.config)
			;;
		*)
			func_log "refusing unsupported runtime configuration name: $config_name"
			return 1
			;;
	esac
	if [ -L "$vpn_conf" ] ||
	   { [ -e "$vpn_conf" ] && [ ! -d "$vpn_conf" ]; }; then
		func_log "refusing unsafe persistent configuration directory: $vpn_conf"
		return 1
	fi
	if [ -L "$vpn_exec_dir" ] || [ ! -d "$vpn_exec_dir" ]; then
		func_log "refusing unsafe runtime configuration directory: $vpn_exec_dir"
		return 1
	fi
	if [ -L "$config_source" ] ||
	   { [ -e "$config_source" ] && [ ! -f "$config_source" ]; }; then
		func_log "refusing unsafe persistent configuration file: $config_source"
		return 1
	fi
	if [ ! -f "$config_source" ]; then
		return 0
	fi
	if [ -L "$config_target" ] ||
	   { [ -e "$config_target" ] && [ ! -f "$config_target" ]; }; then
		func_log "refusing unsafe runtime configuration target: $config_target"
		return 1
	fi

	# Stage beside the runtime target so a failed copy never deletes the
	# previous config and the final rename remains on the same filesystem.
	while [ "$config_attempt" -lt 32 ]; do
		config_stage_dir="$vpn_exec_dir/.$config_name.start.$config_attempt"
		if (umask 077; mkdir "$config_stage_dir" 2>/dev/null); then
			break
		else
			config_status=$?
			if [ ! -e "$config_stage_dir" ] && [ ! -L "$config_stage_dir" ]; then
				func_log "cannot allocate private runtime configuration staging directory (status=$config_status)"
				return "$config_status"
			fi
		fi
		config_attempt=$((config_attempt + 1))
	done
	if [ "$config_attempt" -ge 32 ]; then
		func_log "cannot allocate a free private runtime configuration staging directory: $vpn_exec_dir"
		return 1
	fi

	config_stage_file="$config_stage_dir/$config_name"
	if cp -f "$config_source" "$config_stage_file"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean failed runtime configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot stage persistent runtime configuration (status=$config_status): $config_source"
		return "$config_status"
	fi
	if chmod 600 "$config_stage_file"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean unprotected runtime configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot protect staged runtime configuration (status=$config_status): $config_target"
		return "$config_status"
	fi
	if [ -L "$config_target" ] ||
	   { [ -e "$config_target" ] && [ ! -f "$config_target" ]; }; then
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean rejected runtime configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "runtime configuration destination changed to an unsafe path: $config_target"
		return 1
	fi
	if mv -f "$config_stage_file" "$config_target"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean unpublished runtime configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot publish runtime configuration (status=$config_status): $config_target"
		return "$config_status"
	fi
	if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
		return 0
	else
		config_status=$?
		func_log "runtime configuration was published but its private staging directory could not be removed (status=$config_status): $config_stage_dir"
		return "$config_status"
	fi
}

func_cleanup_config_stage()
{
	cleanup_stage_file=$1
	cleanup_stage_dir=$2
	cleanup_status=0

	if rm -f "$cleanup_stage_file"; then
		:
	else
		cleanup_status=$?
	fi
	if rmdir "$cleanup_stage_dir"; then
		:
	else
		cleanup_dir_status=$?
		if [ "$cleanup_status" -eq 0 ]; then
			cleanup_status=$cleanup_dir_status
		fi
	fi
	return "$cleanup_status"
}

func_save_config_if_present()
{
	config_name=$1
	config_source="$vpn_exec_dir/$config_name"
	config_target="$vpn_conf/$config_name"
	config_stage_dir=
	config_stage_file=
	config_attempt=0

	case "$config_name" in
		vpn_client.config|vpn_server.config)
			;;
		*)
			func_log "refusing unsupported persistent configuration name: $config_name"
			return 1
			;;
	esac
	if [ -L "$vpn_conf" ] || [ ! -d "$vpn_conf" ]; then
		func_log "refusing unsafe persistent configuration directory: $vpn_conf"
		return 1
	fi
	if [ -L "$config_source" ] ||
	   { [ -e "$config_source" ] && [ ! -f "$config_source" ]; }; then
		func_log "refusing unsafe runtime configuration source: $config_source"
		return 1
	fi
	if [ ! -f "$config_source" ]; then
		return 0
	fi
	if [ -L "$config_target" ] ||
	   { [ -e "$config_target" ] && [ ! -f "$config_target" ]; }; then
		func_log "refusing unsafe persistent configuration target: $config_target"
		return 1
	fi

	# Keep the last-good target intact until a complete private copy is ready.
	# Staging below vpn_conf guarantees the final rename stays on one filesystem.
	while [ "$config_attempt" -lt 32 ]; do
		config_stage_dir="$vpn_conf/.$config_name.save.$config_attempt"
		if (umask 077; mkdir "$config_stage_dir" 2>/dev/null); then
			break
		else
			config_status=$?
			if [ ! -e "$config_stage_dir" ] && [ ! -L "$config_stage_dir" ]; then
				func_log "cannot allocate private configuration staging directory (status=$config_status)"
				return "$config_status"
			fi
		fi
		config_attempt=$((config_attempt + 1))
	done
	if [ "$config_attempt" -ge 32 ]; then
		func_log "cannot allocate a free private configuration staging directory: $vpn_conf"
		return 1
	fi

	config_stage_file="$config_stage_dir/$config_name"
	if cp -f "$config_source" "$config_stage_file"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean failed configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot stage runtime configuration (status=$config_status): $config_target"
		return "$config_status"
	fi
	if chmod 600 "$config_stage_file"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean unprotected configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot protect staged persistent configuration (status=$config_status): $config_target"
		return "$config_status"
	fi
	if mv -f "$config_stage_file" "$config_target"; then
		:
	else
		config_status=$?
		if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
			:
		else
			config_cleanup_status=$?
			func_log "cannot clean unpublished configuration staging directory (status=$config_cleanup_status): $config_stage_dir"
		fi
		func_log "cannot publish persistent configuration (status=$config_status): $config_target"
		return "$config_status"
	fi
	if func_cleanup_config_stage "$config_stage_file" "$config_stage_dir"; then
		return 0
	else
		config_status=$?
		func_log "configuration was published but its private staging directory could not be removed (status=$config_status): $config_stage_dir"
		return "$config_status"
	fi
}
func_start(){
	if [ -L "$vpn_ro_dir" ] || [ ! -d "$vpn_ro_dir" ] ||
	   [ -L "$vpn_ro_dir/$1" ] || [ ! -f "$vpn_ro_dir/$1" ]; then
		func_log "refusing missing or unsafe SoftEther executable: $vpn_ro_dir/$1"
		return 1
	fi
	if [ -L "$vpn_ro_dir/hamcore.se2" ] || [ ! -f "$vpn_ro_dir/hamcore.se2" ]; then
		func_log "refusing missing or unsafe SoftEther hamcore: $vpn_ro_dir/hamcore.se2"
		return 1
	fi
	func_exec_dir_prepare || return $?
	case "$1" in
		vpnserver)
			func_copy_config_if_present vpn_server.config || return $?
			;;
		vpnclient)
			func_copy_config_if_present vpn_client.config || return $?
			;;
		vpncmd)
			;;
		*)
			func_log "refusing unsupported SoftEther executable: $1"
			return 1
			;;
	esac
	func_install_exec_link "$vpn_ro_dir/$1" "$vpn_exec_dir/$1" || return $?
	func_install_exec_link "$vpn_ro_dir/hamcore.se2" "$vpn_exec_dir/hamcore.se2" || return $?
	if [ "$1" = "vpncmd" ]; then
		LANG=en_US.UTF-8 "$vpn_exec_dir/$1"
	else
		LANG=en_US.UTF-8 "$vpn_exec_dir/$1" start && func_log "$1 Started"
	fi
}

func_stop(){
	if [ -L "$vpn_exec_dir" ] ||
	   { [ -e "$vpn_exec_dir" ] && [ ! -d "$vpn_exec_dir" ]; }; then
		func_log "refusing unsafe runtime path during stop: $vpn_exec_dir"
		return 1
	fi
	[ -d "$vpn_exec_dir" ] || return 0
	func_exec_dir_validate || return $?
	[ -f "$vpn_exec_dir/$1" ] || return 0
	LANG=en_US.UTF-8 "$vpn_exec_dir/$1" stop && func_log "$1 Stopped"
}

func_save(){
	if [ -L "$vpn_exec_dir" ] ||
	   { [ -e "$vpn_exec_dir" ] && [ ! -d "$vpn_exec_dir" ]; }; then
		func_log "refusing unsafe runtime path during save: $vpn_exec_dir"
		return 1
	fi
	if [ -d "$vpn_exec_dir" ]; then
		func_exec_dir_validate || return $?
	fi
	if [ -L "$vpn_conf" ] ||
	   { [ -e "$vpn_conf" ] && [ ! -d "$vpn_conf" ]; }; then
		func_log "refusing unsafe persistent configuration directory: $vpn_conf"
		return 1
	fi
	if mkdir -p "$vpn_conf"; then
		:
	else
		config_status=$?
		func_log "cannot prepare persistent configuration directory (status=$config_status)"
		return "$config_status"
	fi
	func_save_config_if_present vpn_client.config || return $?
	func_save_config_if_present vpn_server.config || return $?
	mtd_storage.sh save
}

case "$1" in
save)
		func_save
	;;
cmd)
		func_start vpncmd
	;;
start_srv)
		func_start vpnserver
	;;
start_cli)
		func_start vpnclient
	;;
stop_srv)
		func_stop vpnserver
	;;
stop_cli)
		func_stop vpnclient
	;;
*)
		echo "Usage: $0 { cmd | start_srv | start_cli | stop_srv | stop_cli | save }"
		exit 1
	;;
esac
