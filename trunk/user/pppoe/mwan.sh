#!/bin/sh

# This helper is an RC-internal continuation: the caller owns the shared VPN
# lifecycle barrier. Read-only preflight precedes PPPD stop; launch and cleanup
# run in their respective post-stop lifecycle phases.
MWAN_CLEANUP_ONLY=0
MWAN_PREFLIGHT_ONLY=0
MWAN_CALLBACK_GENERATION=
MWAN_IPV6CP_ENABLED=0
if [ "$#" -eq 2 ] && [ "$1" = "--rc-lifecycle-locked" ] && [ "$2" = "--cleanup" ]; then
	MWAN_CLEANUP_ONLY=1
elif [ "$#" -eq 2 ] && [ "$1" = "--rc-lifecycle-locked" ] && [ "$2" = "--preflight" ]; then
	MWAN_PREFLIGHT_ONLY=1
elif [ "$#" -eq 3 ] && [ "$1" = "--rc-lifecycle-locked" ]; then
	MWAN_CALLBACK_GENERATION="$2"
	MWAN_IPV6CP_ENABLED="$3"
	case "$MWAN_IPV6CP_ENABLED" in
		0|1) ;;
		*) logger -t "MWAN" "refusing invalid IPv6CP mode"; exit 2;;
	esac
else
	logger -t "MWAN" "refusing direct launch; use the RC WAN PPP lifecycle path"
	exit 1
fi

umask 077
LC_ALL=C
export LC_ALL
MWAN_INTERFACE_ALIAS_PREFIX=padavan-pppoe-mwan-v1:
MWAN_STATUS=0

mwan_log() { logger -t MWAN "$*" >/dev/null 2>&1 || :; }
mwan_fail() {
	mwan_rc="$1"
	shift
	[ "$mwan_rc" -ne 0 ] || return 0
	[ "$MWAN_STATUS" -ne 0 ] || MWAN_STATUS="$mwan_rc"
	mwan_log "operation failed (status=$mwan_rc): $*"
	return 0
}
mwan_die() {
	mwan_rc="$1"
	shift
	mwan_fail "$mwan_rc" "$*"
	exit "$MWAN_STATUS"
}
mwan_uint_normalize() {
	mwan_value="$1"
	mwan_maxlen="$2"
	case "$mwan_value" in ''|*[!0-9]*) return 1;; esac
	[ "${#mwan_value}" -le "$mwan_maxlen" ] || return 1
	while [ "${mwan_value#0}" != "$mwan_value" ]; do
		mwan_value="${mwan_value#0}"
	done
	[ -n "$mwan_value" ] || mwan_value=0
	printf '%s' "$mwan_value"
}

# These eight startup inputs must share a single NVRAM generation.
MWAN_SNAPSHOT_DECODE_SENTINEL='__PADAVAN_MWAN_SNAPSHOT_END__'
MWAN_SNAPSHOT_DECODED=

mwan_decode_snapshot_field() {
	[ "$#" -eq 1 ] || return 1
	MWAN_SNAPSHOT_DECODED=""
	case "$1" in
		-)
			return 0
			;;
		""|*[!ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=]*)
			return 1
			;;
	esac

	mwan_snapshot_decoded_output="$(
		printf '%s' "$1" | base64 -d || exit 1
		printf '%s' "$MWAN_SNAPSHOT_DECODE_SENTINEL"
	)" || return 1
	case "$mwan_snapshot_decoded_output" in
		*"$MWAN_SNAPSHOT_DECODE_SENTINEL")
			MWAN_SNAPSHOT_DECODED=${mwan_snapshot_decoded_output%"$MWAN_SNAPSHOT_DECODE_SENTINEL"}
			;;
		*)
			return 1
			;;
	esac
	return 0
}

# Every PPP link must carry the generation selected by the RC lifecycle
# transaction so ip-up/ip-down callbacks can reject stale sessions.
if [ "$MWAN_CLEANUP_ONLY" -eq 0 ] && [ "$MWAN_PREFLIGHT_ONLY" -eq 0 ]; then
	if MWAN_GENERATION_NORMALIZED="$(mwan_uint_normalize "$MWAN_CALLBACK_GENERATION" 20)" &&
	   [ "$MWAN_GENERATION_NORMALIZED" = "$MWAN_CALLBACK_GENERATION" ] &&
	   [ "$MWAN_GENERATION_NORMALIZED" != 0 ]; then
		:
	else
		mwan_die 2 "invalid PPP callback generation"
	fi
fi

mwan_mtu_normalize() {
	mwan_value="$1"
	case "$mwan_value" in ''|*[!0-9]*) printf '1492'; return 0;; esac
	[ "${#mwan_value}" -le 4 ] || { printf '1492'; return 0; }
	while [ "${mwan_value#0}" != "$mwan_value" ]; do
		mwan_value="${mwan_value#0}"
	done
	[ -n "$mwan_value" ] || mwan_value=0
	if [ "$mwan_value" -lt 1000 ] || [ "$mwan_value" -gt 1492 ]; then
		mwan_value=1492
	fi
	printf '%s' "$mwan_value"
}
# Match ppp_options_write_quoted(): single-quote the value and escape both
# backslashes and apostrophes. Reject line/control characters and overflow.
mwan_pppd_quote() {
	case "$1" in *'
'*) return 1;; esac
	mwan_quoted=$(printf '%s' "$1" | awk '
		BEGIN { ORS = "" }
		{
			for (i = 1; i <= length($0); ++i) {
				ch = substr($0, i, 1)
				if (ch ~ /[[:cntrl:]]/) exit 2
				if (ch == sprintf("%c", 39) || ch == "\\") printf "\\"
				printf "%s", ch
			}
		}
	') || return 1
	[ "${#mwan_quoted}" -le 254 ] || return 1
	printf "'%s'" "$mwan_quoted"
}

# Resolve required applets using PATH directly; BusyBox ash may omit
# CONFIG_ASH_CMDCMD, so command -v is not a firmware-safe preflight.
mwan_command_available() {
	[ "$#" -eq 1 ] || return 2
	mwan_lookup_name=$1
	case "$mwan_lookup_name" in ''|*[!A-Za-z0-9._+-]*) return 2 ;; esac
	mwan_lookup_path=${PATH-}
	while :; do
		case "$mwan_lookup_path" in
			*:* )
				mwan_lookup_dir=${mwan_lookup_path%%:*}
				mwan_lookup_path=${mwan_lookup_path#*:}
				mwan_lookup_more=1
				;;
			*)
				mwan_lookup_dir=$mwan_lookup_path
				mwan_lookup_more=0
				;;
		esac
		[ -n "$mwan_lookup_dir" ] || mwan_lookup_dir=.
		if [ -f "$mwan_lookup_dir/$mwan_lookup_name" ] &&
		   [ -x "$mwan_lookup_dir/$mwan_lookup_name" ]; then
			return 0
		fi
		[ "$mwan_lookup_more" -eq 1 ] || break
	done
	return 127
}

# Names are not ownership. Require the kernel-reported link kind before
# inspecting the versioned helper alias or a bounded legacy PPP association.
mwan_interface_is_macvlan() {
	mwan_interface_check_name="$1"
	mwan_interface_details="$(ip -d link show dev "$mwan_interface_check_name" 2>/dev/null)" || return 1
	case "$mwan_interface_details" in
		*'
    macvlan mode '*) return 0 ;;
	esac
	return 1
}

# Older releases did not tag links. A legacy link is accepted only when the
# root/effective-uid-owned private options file names this exact interface.
mwan_legacy_interface_options_match() {
	mwan_legacy_interface="$1"
	mwan_legacy_index="$2"
	case "$mwan_legacy_index" in ''|*[!0-9]*) return 1 ;; esac
	[ "$mwan_legacy_index" -ge 1 ] && [ "$mwan_legacy_index" -le 255 ] || return 1
	mwan_legacy_unit=$((mwan_legacy_index - 1))
	mwan_legacy_file="/tmp/ppp/options.wan$mwan_legacy_unit"

	if [ -L /tmp/ppp ] || [ ! -d /tmp/ppp ] || [ ! -O /tmp/ppp ]; then
		return 1
	fi
	if mwan_legacy_directory_mode="$(stat -c '%a' /tmp/ppp 2>/dev/null)"; then :; else
		return 1
	fi
	case "$mwan_legacy_directory_mode" in ''|*[!01234567]*) return 1 ;; esac
	[ $((0$mwan_legacy_directory_mode & 022)) -eq 0 ] || return 1

	if [ -L "$mwan_legacy_file" ] || [ ! -f "$mwan_legacy_file" ] ||
	   [ ! -O "$mwan_legacy_file" ]; then
		return 1
	fi
	if mwan_legacy_metadata="$(stat -c '%a %h %s' "$mwan_legacy_file" 2>/dev/null)"; then :; else
		return 1
	fi
	case "$mwan_legacy_metadata" in ''|*[!0123456789\ ]*) return 1 ;; esac
	IFS=' ' read -r mwan_legacy_file_mode mwan_legacy_file_links mwan_legacy_file_size mwan_legacy_extra <<EOF
$mwan_legacy_metadata
EOF
	[ -z "$mwan_legacy_extra" ] || return 1
	case "$mwan_legacy_file_mode" in ''|*[!01234567]*) return 1 ;; esac
	case "$mwan_legacy_file_links$mwan_legacy_file_size" in *[!0123456789]*) return 1 ;; esac
	[ "$mwan_legacy_file_links" -eq 1 ] || return 1
	[ "$mwan_legacy_file_size" -gt 0 ] && [ "$mwan_legacy_file_size" -le 4096 ] || return 1
	[ $((0$mwan_legacy_file_mode & 077)) -eq 0 ] || return 1

	mwan_legacy_line_count=0
	mwan_legacy_nic_count=0
	mwan_legacy_line=
	while IFS= read -r mwan_legacy_line || [ -n "$mwan_legacy_line" ]; do
		mwan_legacy_line_count=$((mwan_legacy_line_count + 1))
		[ "$mwan_legacy_line_count" -le 64 ] || return 1
		case "$mwan_legacy_line" in
			nic-*)
				mwan_legacy_nic_count=$((mwan_legacy_nic_count + 1))
				[ "$mwan_legacy_line" = "nic-$mwan_legacy_interface" ] || return 1
				;;
		esac
	done < "$mwan_legacy_file"
	[ "$mwan_legacy_nic_count" -eq 1 ]
}

mwan_interface_owned_by_helper() {
	mwan_owned_name="$1"
	mwan_owned_index="$2"
	mwan_interface_is_macvlan "$mwan_owned_name" || return 1
	mwan_owned_alias_path="/sys/class/net/$mwan_owned_name/ifalias"
	[ -r "$mwan_owned_alias_path" ] || return 1
	if mwan_owned_alias="$(cat "$mwan_owned_alias_path")"; then :; else
		return 1
	fi
	[ "$mwan_owned_alias" = "$MWAN_INTERFACE_ALIAS_PREFIX$mwan_owned_name" ] && return 0
	[ -z "$mwan_owned_alias" ] || return 1
	mwan_legacy_interface_options_match "$mwan_owned_name" "$mwan_owned_index"
}

# This runs in read-only RC preflight, before PPPD is stopped. Any unverified
# reserved name blocks teardown rather than being reclaimed speculatively.
mwan_preflight_reserved_interfaces() {
	[ -d /sys/class/net ] || {
		mwan_fail 1 "cannot inspect reserved interface names: /sys/class/net"
		return 1
	}
	mwan_preflight_index=1
	while [ "$mwan_preflight_index" -le 255 ]; do
		mwan_preflight_name="macvlan$mwan_preflight_index"
		if [ -e "/sys/class/net/$mwan_preflight_name" ] ||
		   [ -L "/sys/class/net/$mwan_preflight_name" ]; then
			if mwan_interface_owned_by_helper "$mwan_preflight_name" "$mwan_preflight_index"; then
				:
			else
				mwan_fail 1 "reserved interface name is occupied by an unverified device: $mwan_preflight_name"
				return 1
			fi
		fi
		mwan_preflight_index=$((mwan_preflight_index + 1))
	done
	return 0
}

# The full index scan ensures count reductions cannot orphan old helper links.
# Scan the full namespace after PPPD shutdown. Remove only exact helper-owned
# devices; preserve any foreign, non-macvlan, or unverifiable name collision.
mwan_cleanup_interfaces() {
	[ -d /sys/class/net ] || {
		mwan_fail 1 "cannot inspect network interface inventory: /sys/class/net"
		return "$MWAN_STATUS"
	}
	mwan_cleanup_found=0
	mwan_cleanup_index=1
	while [ "$mwan_cleanup_index" -le 255 ]; do
		mwan_cleanup_name="macvlan$mwan_cleanup_index"
		if [ -e "/sys/class/net/$mwan_cleanup_name" ] ||
		   [ -L "/sys/class/net/$mwan_cleanup_name" ]; then
			mwan_cleanup_found=1
			break
		fi
		mwan_cleanup_index=$((mwan_cleanup_index + 1))
	done
	[ "$mwan_cleanup_found" -eq 1 ] || return 0
	if mwan_command_available ip; then :; else
		mwan_cleanup_rc=$?
		mwan_fail "$mwan_cleanup_rc" "required command not found: ip (macvlan cleanup)"
		return "$mwan_cleanup_rc"
	fi

	mwan_cleanup_status=0
	mwan_cleanup_index=1
	while [ "$mwan_cleanup_index" -le 255 ]; do
		mwan_cleanup_name="macvlan$mwan_cleanup_index"
		if [ -e "/sys/class/net/$mwan_cleanup_name" ] ||
		   [ -L "/sys/class/net/$mwan_cleanup_name" ]; then
			if mwan_interface_owned_by_helper "$mwan_cleanup_name" "$mwan_cleanup_index"; then
				if ip link del "$mwan_cleanup_name" >/dev/null 2>&1; then
					:
				else
					mwan_cleanup_rc=$?
					# Ignore disappearance races only when sysfs confirms absence.
					if [ -e "/sys/class/net/$mwan_cleanup_name" ] ||
					   [ -L "/sys/class/net/$mwan_cleanup_name" ]; then
						mwan_fail "$mwan_cleanup_rc" "cannot remove owned interface $mwan_cleanup_name"
						[ "$mwan_cleanup_status" -ne 0 ] || mwan_cleanup_status=$mwan_cleanup_rc
					fi
				fi
			else
				mwan_fail 1 "preserving $mwan_cleanup_name: PPPoE-MWAN ownership not verified"
				[ "$mwan_cleanup_status" -ne 0 ] || mwan_cleanup_status=1
			fi
		fi
		mwan_cleanup_index=$((mwan_cleanup_index + 1))
	done
	return "$mwan_cleanup_status"
}

# Close the cleanup-to-create race: no selected name may have reappeared.
mwan_reserved_slots_clear() {
	mwan_slot_index=1
	while [ "$mwan_slot_index" -le "$PPP_COUNT" ]; do
		mwan_slot_name="macvlan$mwan_slot_index"
		if [ -e "/sys/class/net/$mwan_slot_name" ] ||
		   [ -L "/sys/class/net/$mwan_slot_name" ]; then
			mwan_fail 1 "reserved PPP interface slot remains occupied after cleanup: $mwan_slot_name"
			return 1
		fi
		mwan_slot_index=$((mwan_slot_index + 1))
	done
	return 0
}

# Remove stale credential-bearing PPP options files after every PPPD has stopped.
# Published files and interrupted staging files can both contain passwords.
# Unlink symlinks themselves, refuse other non-regular objects, and continue
# checking the remaining bounded namespace after an individual failure.
mwan_cleanup_options_files() {
	if [ -L /tmp/ppp ] || { [ -e /tmp/ppp ] && [ ! -d /tmp/ppp ]; }; then
		mwan_fail 1 "refusing unsafe PPP options directory /tmp/ppp"
		return 1
	fi
	[ -d /tmp/ppp ] || return 0
	if mwan_command_available rm; then :; else
		mwan_cleanup_rc=$?
		mwan_fail "$mwan_cleanup_rc" "required command not found: rm (PPP options cleanup)"
		return "$mwan_cleanup_rc"
	fi

	mwan_options_cleanup_status=0
	mwan_options_cleanup_index=0
	while [ "$mwan_options_cleanup_index" -le 255 ]; do
		for mwan_options_cleanup_path in \
			"/tmp/ppp/options.wan$mwan_options_cleanup_index" \
			/tmp/ppp/.options.wan"$mwan_options_cleanup_index".*; do
			if [ -L "$mwan_options_cleanup_path" ] || [ -f "$mwan_options_cleanup_path" ]; then
				if rm -f "$mwan_options_cleanup_path"; then
					:
				else
					mwan_cleanup_rc=$?
					mwan_fail "$mwan_cleanup_rc" "cannot remove PPP options file $mwan_options_cleanup_path"
					[ "$mwan_options_cleanup_status" -ne 0 ] || mwan_options_cleanup_status=$mwan_cleanup_rc
				fi
			elif [ -e "$mwan_options_cleanup_path" ]; then
				mwan_fail 1 "refusing non-regular PPP options path $mwan_options_cleanup_path"
				[ "$mwan_options_cleanup_status" -ne 0 ] || mwan_options_cleanup_status=1
			fi
		done
		mwan_options_cleanup_index=$((mwan_options_cleanup_index + 1))
	done
	return "$mwan_options_cleanup_status"
}

# Cleanup-only runs after PPPD shutdown/fencing; preflight-only is read-only.
# Both bypass normal configuration reads and peer reconciliation.
if [ "$MWAN_CLEANUP_ONLY" -eq 1 ]; then
	# One failed cleanup must not prevent removal of independent credentials.
	mwan_cleanup_interfaces || :
	mwan_cleanup_options_files || :
	exit "$MWAN_STATUS"
fi

for mwan_command in nvram ip ifconfig cat awk chmod mv rm stat base64; do
	if mwan_command_available "$mwan_command"; then :; else
		mwan_die 127 "required command not found: $mwan_command"
	fi
done

# Validate the absolute executable before deleting previous PPP state or
# publishing new macvlan interfaces/options. PATH checks do not cover pppd.
if [ ! -f /usr/sbin/pppd ] || [ ! -x /usr/sbin/pppd ]; then
	mwan_die 127 "required command not executable: /usr/sbin/pppd"
fi

if mwan_config_snapshot="$(nvram get_snapshot_checked -- pppoesync_enable pppoe_num vlan_filter vlan_vid_cpu wan_pppoe_username wan_pppoe_passwd wan_pppoe_mtu wan_pppoe_mru)"; then :; else
	mwan_rc=$?
	mwan_die "$mwan_rc" "cannot read atomic PPPoE-MWAN configuration snapshot"
fi

# Eight encoded values, with '-' representing a deliberately empty NVRAM key.
mwan_snapshot_rest=$mwan_config_snapshot
mwan_snapshot_field_count=1
while :; do
	case "$mwan_snapshot_rest" in
		*:*)
			mwan_snapshot_field_count=$((mwan_snapshot_field_count + 1))
			mwan_snapshot_rest=${mwan_snapshot_rest#*:}
			;;
		*)
			break
			;;
	esac
done
case "$mwan_config_snapshot" in
	""|:*|*::*|*:)
		mwan_die 2 "malformed PPPoE-MWAN configuration snapshot framing"
		;;
esac
[ "$mwan_snapshot_field_count" -eq 8 ] || mwan_die 2 "PPPoE-MWAN configuration snapshot must contain eight fields"

mwan_snapshot_rest=$mwan_config_snapshot
mwan_sync_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_ppp_num_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_vlan_enable_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_vlan_id_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_username_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_password_encoded=${mwan_snapshot_rest%%:*}
mwan_snapshot_rest=${mwan_snapshot_rest#*:}
mwan_mtu_encoded=${mwan_snapshot_rest%%:*}
mwan_mru_encoded=${mwan_snapshot_rest#*:}

mwan_decode_snapshot_field "$mwan_sync_encoded" || mwan_die 2 "cannot decode pppoesync_enable snapshot"
sync=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_ppp_num_encoded" || mwan_die 2 "cannot decode pppoe_num snapshot"
PPP_NUM=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_vlan_enable_encoded" || mwan_die 2 "cannot decode vlan_filter snapshot"
vlanen=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_vlan_id_encoded" || mwan_die 2 "cannot decode vlan_vid_cpu snapshot"
vlanid=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_username_encoded" || mwan_die 2 "cannot decode wan_pppoe_username snapshot"
userid=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_password_encoded" || mwan_die 2 "cannot decode wan_pppoe_passwd snapshot"
userpw=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_mtu_encoded" || mwan_die 2 "cannot decode wan_pppoe_mtu snapshot"
raw_mtu=$MWAN_SNAPSHOT_DECODED
mwan_decode_snapshot_field "$mwan_mru_encoded" || mwan_die 2 "cannot decode wan_pppoe_mru snapshot"
raw_mru=$MWAN_SNAPSHOT_DECODED

case "$sync" in ''|0) sync=0;; 1) ;; *) mwan_die 2 "invalid pppoesync_enable value";; esac
case "$vlanen" in ''|0) vlanen=0;; 1) ;; *) mwan_die 2 "invalid vlan_filter value";; esac
if PPP_COUNT="$(mwan_uint_normalize "$PPP_NUM" 3)"; then :; else
	mwan_die 2 "invalid pppoe_num value"
fi
if [ "$PPP_COUNT" -lt 1 ] || [ "$PPP_COUNT" -gt 255 ]; then
	mwan_die 2 "pppoe_num is outside 1..255"
fi

if [ "$vlanen" = 1 ]; then
	if vlanid="$(mwan_uint_normalize "$vlanid" 4)"; then :; else
		mwan_die 2 "invalid vlan_vid_cpu value"
	fi
	if [ "$vlanid" -lt 1 ] || [ "$vlanid" -gt 4094 ]; then
		mwan_die 2 "vlan_vid_cpu is outside 1..4094"
	fi
	ethname="eth3.$vlanid"
else
	ethname="eth3"
fi

if quoted_user="$(mwan_pppd_quote "$userid")"; then :; else
	mwan_die 2 "refusing unsafe or oversized PPP username"
fi
if quoted_pass="$(mwan_pppd_quote "$userpw")"; then :; else
	mwan_die 2 "refusing unsafe or oversized PPP password"
fi
usermtu="$(mwan_mtu_normalize "$raw_mtu")"
usermru="$(mwan_mtu_normalize "$raw_mru")"
# Validate the parent address before creating interfaces. The generated
# macvlan suffix sequence must never reuse the parent interface MAC.
if base_mac="$(cat "/sys/class/net/$ethname/address")"; then :; else
	mwan_rc=$?
	mwan_die "$mwan_rc" "read MAC address for $ethname"
fi
case "$base_mac" in
	[0-9a-fA-F][0-9a-fA-F]:[0-9a-fA-F][0-9a-fA-F]:[0-9a-fA-F][0-9a-fA-F]:[0-9a-fA-F][0-9a-fA-F]:[0-9a-fA-F][0-9a-fA-F]:[0-9a-fA-F][0-9a-fA-F]) ;;
	*) mwan_die 2 "invalid base MAC address for $ethname" ;;
esac

# Validate the full reserved namespace before RC stops existing PPPD sessions.
if mwan_preflight_reserved_interfaces; then :; else
	mwan_die "$MWAN_STATUS" "reserved PPPoE-MWAN interface preflight failed"
fi

# RC invokes this mode while existing PPP sessions are still preserved. Validate
# checked NVRAM inputs and the parent interface without changing runtime state.
if [ "$MWAN_PREFLIGHT_ONLY" -eq 1 ]; then
	exit 0
fi

# RC creates and validates this private directory before invoking this helper.
if [ ! -d /tmp/ppp ] || [ -L /tmp/ppp ]; then
	mwan_die 1 "private PPP options directory is unavailable"
fi



# Reconcile old interfaces and secret-bearing options before replacement.
# Attempt both cleanups even if one fails, but never start PPPD on top of an
# incomplete previous-session cleanup.
mwan_cleanup_interfaces || :
mwan_cleanup_options_files || :
if [ "$MWAN_STATUS" -ne 0 ]; then
	mwan_die "$MWAN_STATUS" "cannot reconcile old PPPoE-MWAN runtime state"
fi
if mwan_reserved_slots_clear; then :; else
	mwan_die "$MWAN_STATUS" "requested PPPoE-MWAN interface slots are not empty after cleanup"
fi

base_mac_suffix=$((0x${base_mac##*:}))
mac_suffix_value=16

i=1
while [ "$i" -le "$PPP_COUNT" ]; do
	macvlan="macvlan$i"
	count=$((i - 1))
	if ip link add link "$ethname" "$macvlan" type macvlan; then :; else
		mwan_rc=$?
		mwan_fail "$mwan_rc" "ip link add $macvlan"
		i=$((i + 1))
		continue
	fi
	mwan_alias_path="/sys/class/net/$macvlan/ifalias"
	mwan_expected_alias="$MWAN_INTERFACE_ALIAS_PREFIX$macvlan"
	if printf '%s\n' "$mwan_expected_alias" > "$mwan_alias_path" &&
	   mwan_actual_alias="$(cat "$mwan_alias_path")" &&
	   [ "$mwan_actual_alias" = "$mwan_expected_alias" ]; then
		:
	else
		mwan_rc=$?
		[ "$mwan_rc" -ne 0 ] || mwan_rc=1
		mwan_fail "$mwan_rc" "cannot verify ownership tag for newly created $macvlan"
		# This exact interface was created by the immediately preceding add.
		if ip link del "$macvlan" >/dev/null 2>&1; then
			:
		else
			mwan_cleanup_rc=$?
			if [ -e "/sys/class/net/$macvlan" ] || [ -L "/sys/class/net/$macvlan" ]; then
				mwan_fail "$mwan_cleanup_rc" "cannot remove untagged newly created $macvlan"
			fi
		fi
		i=$((i + 1))
		continue
	fi
	mac_prefix="${base_mac%:*}"
	mac_suffix_value=$(((mac_suffix_value + 1) % 256))
	if [ "$mac_suffix_value" -eq "$base_mac_suffix" ]; then
		mac_suffix_value=$(((mac_suffix_value + 1) % 256))
	fi
	mac_suffix=$(printf '%02X' "$mac_suffix_value") || {
		mwan_rc=$?
		mwan_fail "$mwan_rc" "cannot calculate MAC suffix for $macvlan"
		i=$((i + 1))
		continue
	}
	if ifconfig "$macvlan" hw ether "$mac_prefix:$mac_suffix"; then :; else
		mwan_rc=$?
		mwan_fail "$mwan_rc" "set hardware address for $macvlan"
		i=$((i + 1))
		continue
	fi
	if ifconfig "$macvlan" up; then :; else
		mwan_rc=$?
		mwan_fail "$mwan_rc" "bring up $macvlan"
		i=$((i + 1))
		continue
	fi

	options_file="/tmp/ppp/options.wan$count"
	options_tmp="/tmp/ppp/.options.wan$count.$$"
	if [ -L "$options_file" ]; then
		mwan_fail 1 "refusing symlink PPP options file $options_file"
		i=$((i + 1))
		continue
	fi
	# mv treats an existing directory as a container, not a file to replace.
	# Reject every pre-existing non-regular path before staging or launching PPPD.
	if [ -e "$options_file" ] && [ ! -f "$options_file" ]; then
		mwan_fail 1 "refusing non-regular PPP options path $options_file"
		i=$((i + 1))
		continue
	fi
	if ( set -C; : > "$options_tmp" ) 2>/dev/null; then :; else
		mwan_rc=$?
		mwan_fail "$mwan_rc" "cannot create temporary PPP options file for $macvlan"
		i=$((i + 1))
		continue
	fi
	if (
		if [ "$sync" = 1 ]; then
			printf 'syncppp %s\n' "$PPP_COUNT" || exit 1
		fi
		printf 'user %s\n' "$quoted_user" || exit 1
		printf 'password %s\n' "$quoted_pass" || exit 1
		if [ "$MWAN_IPV6CP_ENABLED" = 1 ]; then
			printf '+ipv6\n' || exit 1
		fi
		printf 'refuse-eap\nplugin rp-pppoe.so\n' || exit 1
		printf 'nic-%s\n' "$macvlan" || exit 1
		printf 'persist\nmaxfail 0\nholdoff 10\n' || exit 1
		printf 'ipcp-accept-remote\nipcp-accept-local\nnoipdefault\n' || exit 1
		printf 'mtu %s\nmru %s\n' "$usermtu" "$usermru" || exit 1
		printf 'usepeerdns\ndefault-asyncmap\nnopcomp\nnoaccomp\nnovj\nnobsdcomp\nnodeflate\nnomppe\nnomppc\n' || exit 1
		printf 'lcp-echo-interval 20\nlcp-echo-failure 6\nminunit 0\n' || exit 1
		printf 'linkname wan%s\nktune\n' "$count" || exit 1
		printf 'ipparam %s\n' "$MWAN_CALLBACK_GENERATION" || exit 1
	) > "$options_tmp"; then :; else
		mwan_rc=$?
		rm -f "$options_tmp"
		mwan_fail "$mwan_rc" "write PPP options for $macvlan"
		i=$((i + 1))
		continue
	fi
	if chmod 600 "$options_tmp"; then :; else
		mwan_rc=$?
		rm -f "$options_tmp"
		mwan_fail "$mwan_rc" "protect PPP options for $macvlan"
		i=$((i + 1))
		continue
	fi
	if mv -f "$options_tmp" "$options_file"; then :; else
		mwan_rc=$?
		rm -f "$options_tmp"
		mwan_fail "$mwan_rc" "publish PPP options for $macvlan"
		i=$((i + 1))
		continue
	fi
	if /usr/sbin/pppd file "$options_file"; then :; else
		mwan_rc=$?
		mwan_fail "$mwan_rc" "launch pppd for $macvlan"
	fi
	i=$((i + 1))
done

exit "$MWAN_STATUS"
