#!/bin/sh

# NVRAM reads are deferred until a lifecycle command actually needs them.
# Keep a failed/unknown snapshot distinct from a successful empty value.
XTUN_CONFIG_LOADED=0
XTUN_ROUTE_CONFIG_AVAILABLE=1

xtun_load_config() {
    [ "${XTUN_CONFIG_LOADED:-0}" = "1" ] && return 0

    XTUN_CONFIG_LOADED=0
    XTUN_ROUTE_CONFIG_AVAILABLE=0
    IFACE=
    CIDR=
    SERVER=
    PORT=
    TCP=
    KEY=
    DNS=
    BLACK_LIST=

    if xtun_iface_value=$(nvram get_checked xTun_iface); then :; else return $?; fi
    if xtun_cidr_value=$(nvram get_checked xTun_cidr); then :; else return $?; fi
    if xtun_server_value=$(nvram get_checked xTun_server); then :; else return $?; fi
    if xtun_port_value=$(nvram get_checked xTun_port); then :; else return $?; fi
    if xtun_tcp_value=$(nvram get_checked xTun_tcp); then :; else return $?; fi
    if xtun_key_value=$(nvram get_checked xTun_key); then :; else return $?; fi
    if xtun_dns_value=$(nvram get_checked xTun_dns); then :; else return $?; fi
    if xtun_black_list_value=$(nvram get_checked xTun_black_list); then :; else return $?; fi

    IFACE=$xtun_iface_value
    CIDR=$xtun_cidr_value
    SERVER=$xtun_server_value
    PORT=$xtun_port_value
    TCP=$xtun_tcp_value
    KEY=$xtun_key_value
    DNS=$xtun_dns_value
    BLACK_LIST=$xtun_black_list_value
    XTUN_ROUTE_CONFIG_AVAILABLE=1
    XTUN_CONFIG_LOADED=1
    return 0
}

IP_ROUTE_TABLE=xTun
IP_ROUTE_TABLE_ID=200
# Kept as a fixed production root; host tests replace this shell variable
# after sourcing so no writes are made to the host's procfs.
XTUN_PROC_CONF_ROOT=/proc/sys/net/ipv4/conf
FWMARK="0x23/0x23"
SETNAME=wall
XTUN_ACL_TMP_DIR=${XTUN_ACL_TMP_DIR:-/tmp}
CHAIN=xTun

get_arg_tcp() {
	if [ "$TCP" = "1" ]; then
		echo "-t"
	fi
}

start() {
    # Do not launch or mutate routing until the complete NVRAM snapshot is
    # known to be readable. Empty values remain distinct from backend errors.
    xtun_load_config || return $?

    # Keep every NVRAM value as one argument; unquoted expansion splits keys
    # and addresses and can expand wildcard characters in their contents.
    if [ "$TCP" = "1" ]; then
        xTun -i "$IFACE" -I "$CIDR" -k "$KEY" -c "$SERVER" -p "$PORT" -t
    else
        xTun -i "$IFACE" -I "$CIDR" -k "$KEY" -c "$SERVER" -p "$PORT"
    fi || return $?

    # A failed route/firewall setup must not leave the tunnel daemon running.
    if net_start; then
        :
    else
        xtun_start_status=$?
        net_stop >/dev/null 2>&1 || :
        acl del >/dev/null 2>&1 || :
        xTun --signal stop >/dev/null 2>&1 || :
        return "$xtun_start_status"
    fi

    # ACL setup is part of startup too. Roll back all resources on failure,
    # but preserve the original setup error if cleanup also fails.
    if acl add; then
        return 0
    else
        xtun_start_status=$?
        net_stop >/dev/null 2>&1 || :
        acl del >/dev/null 2>&1 || :
        xTun --signal stop >/dev/null 2>&1 || :
        return "$xtun_start_status"
    fi
}

# Teardown is best-effort: attempt every action while preserving the
# first failure instead of allowing the final signal status to mask it.
xtun_teardown() {
    xtun_teardown_signal=$1
    if xtun_load_config; then
        xtun_teardown_status=0
    else
        # Still remove configuration-independent firewall hooks and signal
        # the daemon, but never guess interface/DNS routes from failed reads.
        xtun_teardown_status=$?
    fi
    if net_stop; then
        :
    else
        xtun_teardown_step_status=$?
        [ "$xtun_teardown_status" -ne 0 ] || xtun_teardown_status=$xtun_teardown_step_status
    fi
    if acl del; then
        :
    else
        xtun_teardown_step_status=$?
        [ "$xtun_teardown_status" -ne 0 ] || xtun_teardown_status=$xtun_teardown_step_status
    fi
    if xTun --signal "$xtun_teardown_signal"; then
        :
    else
        xtun_teardown_step_status=$?
        [ "$xtun_teardown_status" -ne 0 ] || xtun_teardown_status=$xtun_teardown_step_status
    fi
    return "$xtun_teardown_status"
}

stop() {
    xtun_teardown stop
}

shutdown() {
    xtun_teardown quit
}

restart() {
    stop || return $?
    start
}

net_start() {
    sysctl -w net.ipv4.ip_forward=1 >/dev/null || return $?

    for f in "$XTUN_PROC_CONF_ROOT"/*/rp_filter; do
        [ -f "$f" ] || continue
        printf '0\n' > "$f" || return $?
    done

    if iptables -t nat -N "$CHAIN" >/dev/null 2>&1; then
        :
    else
        xtun_start_create_status=$?
        if xtun_start_chain_exists nat "$CHAIN"; then
            xtun_start_reset_existing_chain nat "$CHAIN" POSTROUTING || return $?
        else
            xtun_start_chain_status=$?
            [ "$xtun_start_chain_status" -eq 1 ] && return "$xtun_start_create_status"
            return "$xtun_start_chain_status"
        fi
    fi
    iptables -t nat -A "$CHAIN" -o "$IFACE" -j MASQUERADE || return $?
    iptables -t nat -A POSTROUTING -j "$CHAIN" || return $?

    if iptables -N "$CHAIN" >/dev/null 2>&1; then
        :
    else
        xtun_start_create_status=$?
        if xtun_start_chain_exists filter "$CHAIN"; then
            xtun_start_reset_existing_chain filter "$CHAIN" FORWARD || return $?
        else
            xtun_start_chain_status=$?
            [ "$xtun_start_chain_status" -eq 1 ] && return "$xtun_start_create_status"
            return "$xtun_start_chain_status"
        fi
    fi
    iptables -I "$CHAIN" 1 -i "$IFACE" -m state --state RELATED,ESTABLISHED -j ACCEPT || return $?
    iptables -I "$CHAIN" 1 -o "$IFACE" -j ACCEPT || return $?
    iptables -I FORWARD -j "$CHAIN" || return $?

    if iptables -t mangle -N "$CHAIN" >/dev/null 2>&1; then
        :
    else
        xtun_start_create_status=$?
        if xtun_start_chain_exists mangle "$CHAIN"; then
            xtun_start_reset_existing_chain mangle "$CHAIN" PREROUTING OUTPUT || return $?
        else
            xtun_start_chain_status=$?
            [ "$xtun_start_chain_status" -eq 1 ] && return "$xtun_start_create_status"
            return "$xtun_start_chain_status"
        fi
    fi
    ipset -N "$SETNAME" iphash -exist || return $?
    iptables -t mangle -A "$CHAIN" -m set --match-set "$SETNAME" dst -j MARK --set-mark "$FWMARK" || return $?
    iptables -t mangle -A PREROUTING -j "$CHAIN" || return $?
    iptables -t mangle -A OUTPUT -j "$CHAIN" || return $?

    xTun_rule_list=$(ip rule list) || return $?
    xTun_rule_ids=$(printf '%s\n' "$xTun_rule_list" | awk -v table="$IP_ROUTE_TABLE" '
        {
            for (i = 1; i < NF; i++) {
                if ($i == "lookup" && $(i + 1) == table) {
                    id = $1
                    sub(/:$/, "", id)
                    if (id !~ /^[0-9]+$/)
                        exit 1
                    print id
                    break
                }
            }
        }
    ') || return $?
    for rule_id in $xTun_rule_ids; do
        ip rule del prio "$rule_id" || return $?
    done

    # grep -q $IP_ROUTE_TABLE /etc/iproute2/rt_tables
    # if [ "$?" -ne 0 ]; then
    #     echo "$IP_ROUTE_TABLE_ID $IP_ROUTE_TABLE" >> /etc/iproute2/rt_tables
    # fi

    xTun_default_route_list=$(ip route list table "$IP_ROUTE_TABLE_ID") || return $?
    if xtun_route_list_has_default_device "$xTun_default_route_list" "$IFACE"; then
        :
    else
        xtun_default_route_match_status=$?
        [ "$xtun_default_route_match_status" -eq 1 ] || return "$xtun_default_route_match_status"
        ip route add default dev "$IFACE" table "$IP_ROUTE_TABLE_ID" || return $?
    fi
    # DNS is optional; match teardown semantics and avoid an empty route destination.
    if [ -n "$DNS" ]; then
        xTun_route_list=$(ip route list) || return $?
        if xtun_route_list_has_dns_interface "$xTun_route_list" "$DNS" "$IFACE"; then
            :
        else
            xTun_route_match_status=$?
            [ "$xTun_route_match_status" -eq 1 ] || return "$xTun_route_match_status"
            ip route add "$DNS" dev "$IFACE" || return $?
        fi
    fi

    xTun_rule_list=$(ip rule list) || return $?
    if xtun_rule_list_has_fwmark_table "$xTun_rule_list" "$FWMARK" "$IP_ROUTE_TABLE_ID"; then
        :
    else
        xTun_rule_match_status=$?
        [ "$xTun_rule_match_status" -eq 1 ] || return "$xTun_rule_match_status"
        ip rule add fwmark "$FWMARK" table "$IP_ROUTE_TABLE_ID" || return $?
    fi

    ip route flush cache || return $?
    return 0
}

# Match a route only when both its destination field and dev token are exact.
# iproute2 may append other attributes after dev, so inspect fields rather than
# searching an unbounded substring.
xtun_route_list_has_dns_interface() {
    xtun_route_snapshot=$1
    xtun_route_destination=$2
    xtun_route_device=$3
    printf '%s\n' "$xtun_route_snapshot" | awk \
        -v destination="$xtun_route_destination" \
        -v device="$xtun_route_device" '
        $1 == destination {
            has_device = 0
            has_gateway = 0
            for (i = 2; i < NF; i++) {
                if ($i == "dev" && $(i + 1) == device)
                    has_device = 1
                if ($i == "via")
                    has_gateway = 1
            }
            if (has_device && !has_gateway)
                found = 1
        }
        END { exit(found ? 0 : 1) }
    '
}
# Match an iproute2 default route only when its dev token is exact.
xtun_route_list_has_default_device() {
    xtun_default_route_snapshot=$1
    xtun_default_route_device=$2
    printf '%s\n' "$xtun_default_route_snapshot" | awk \
        -v device="$xtun_default_route_device" '
        $1 == "default" {
            has_device = 0
            has_gateway = 0
            for (i = 2; i < NF; i++) {
                if ($i == "dev" && $(i + 1) == device)
                    has_device = 1
                if ($i == "via")
                    has_gateway = 1
            }
            if (has_device && !has_gateway)
                found = 1
        }
        END { exit(found ? 0 : 1) }
    '
}
# Match the complete fwmark/mask and lookup-table tokens from ip rule output.
# iproute2 prints numeric marks canonically (for example 0x23, not 0x023).
xtun_rule_list_has_fwmark_table() {
    xtun_rule_snapshot=$1
    xtun_rule_mark=$2
    xtun_rule_table=$3
    printf '%s\n' "$xtun_rule_snapshot" | awk \
        -v mark="$xtun_rule_mark" \
        -v table="$xtun_rule_table" '
        {
            mark_match = 0
            table_match = 0
            for (i = 1; i < NF; i++) {
                if ($i == "fwmark" && $(i + 1) == mark)
                    mark_match = 1
                if ($i == "lookup" && $(i + 1) == table)
                    table_match = 1
            }
            if (mark_match && table_match) {
                found = 1
                exit
            }
        }
        END { exit(found ? 0 : 1) }
    '
}

# Return 0 when the requested chain is present, 1 only when a successful
# ruleset snapshot proves it is absent, and propagate inventory failures.
xtun_start_chain_exists() {
    xtun_start_table=$1
    xtun_start_chain=$2
    xtun_start_rules=$(iptables -t "$xtun_start_table" -S) || return $?
    if xtun_iptables_line_present "$xtun_start_rules" "-N $xtun_start_chain"; then
        return 0
    else
        xtun_start_match_status=$?
        [ "$xtun_start_match_status" -eq 1 ] && return 1
        return "$xtun_start_match_status"
    fi
}

# Reusing a chain is safe only after every parent hook is confirmed detached.
# A failed detach must never be followed by a flush of the live chain.
xtun_start_reset_existing_chain() {
    xtun_start_table=$1
    xtun_start_chain=$2
    xtun_start_parent_one=$3
    xtun_start_parent_two=${4:-}

    xtun_remove_iptables_jump "$xtun_start_table" "$xtun_start_parent_one" || return $?
    if [ -n "$xtun_start_parent_two" ]; then
        xtun_remove_iptables_jump "$xtun_start_table" "$xtun_start_parent_two" || return $?
    fi
    iptables -t "$xtun_start_table" -F "$xtun_start_chain" || return $?
    iptables -t "$xtun_start_table" -Z "$xtun_start_chain" || return $?
    return 0
}

# Exact line checks distinguish an absent resource from a failed snapshot.
xtun_iptables_line_present() {
    printf '%s\n' "$1" | grep -F -x -e "$2" >/dev/null
}

xtun_remove_iptables_jump() {
    xtun_table=$1
    xtun_parent=$2
    xtun_rule="-A $xtun_parent -j $CHAIN"
    xtun_rules=$(iptables -t "$xtun_table" -S) || return $?

    # Remove duplicate copies too, but bound the loop in case an iptables
    # backend reports success without actually changing its ruleset.
    xtun_remove_attempts=0
    while :; do
        if xtun_iptables_line_present "$xtun_rules" "$xtun_rule"; then
            [ "$xtun_remove_attempts" -lt 32 ] || return 1
            iptables -t "$xtun_table" -D "$xtun_parent" -j "$CHAIN" >/dev/null 2>&1 || return $?
            xtun_remove_attempts=$((xtun_remove_attempts + 1))
            xtun_rules=$(iptables -t "$xtun_table" -S) || return $?
        else
            xtun_match_status=$?
            [ "$xtun_match_status" -eq 1 ] && return 0
            return "$xtun_match_status"
        fi
    done
}

xtun_clear_iptables_chain() {
    xtun_table=$1
    xtun_chain=$2
    xtun_rules=$(iptables -t "$xtun_table" -S) || return $?
    if xtun_iptables_line_present "$xtun_rules" "-N $xtun_chain"; then
        iptables -t "$xtun_table" -F "$xtun_chain" || return $?
        iptables -t "$xtun_table" -X "$xtun_chain" || return $?
    else
        xtun_match_status=$?
        [ "$xtun_match_status" -eq 1 ] && return 0
        return "$xtun_match_status"
    fi
    return 0
}

xtun_delete_default_route() {
    xtun_routes=$(ip route list table "$IP_ROUTE_TABLE_ID") || return $?
    if xtun_route_list_has_default_device "$xtun_routes" "$IFACE"; then
        ip route del default dev "$IFACE" table "$IP_ROUTE_TABLE_ID" >/dev/null 2>&1 || return $?
    else
        xtun_match_status=$?
        [ "$xtun_match_status" -eq 1 ] && return 0
        return "$xtun_match_status"
    fi
    return 0
}

xtun_delete_dns_route() {
    [ -n "$DNS" ] || return 0
    xtun_routes=$(ip route list) || return $?
    if xtun_route_list_has_dns_interface "$xtun_routes" "$DNS" "$IFACE"; then
        ip route del "$DNS" dev "$IFACE" >/dev/null 2>&1 || return $?
    else
        xtun_match_status=$?
        [ "$xtun_match_status" -eq 1 ] && return 0
        return "$xtun_match_status"
    fi
    return 0
}

xtun_delete_route_rules() {
    xtun_rules=$(ip rule list) || return $?
    xtun_rule_ids=$(printf '%s\n' "$xtun_rules" | awk -v table="$IP_ROUTE_TABLE_ID" '
        {
            for (i = 1; i < NF; i++) {
                if ($i == "lookup" && $(i + 1) == table) {
                    id = $1
                    sub(/:$/, "", id)
                    if (id !~ /^[0-9]+$/)
                        exit 1
                    print id
                    break
                }
            }
        }
    ') || return $?

    xtun_rule_status=0
    for xtun_rule_id in $xtun_rule_ids; do
        if ip rule del prio "$xtun_rule_id"; then
            :
        else
            xtun_step_status=$?
            [ "$xtun_rule_status" -ne 0 ] || xtun_rule_status=$xtun_step_status
        fi
    done
    return "$xtun_rule_status"
}

xtun_net_stop_record_failure() {
    [ "$xtun_net_stop_status" -ne 0 ] || xtun_net_stop_status=$1
}

# Teardown is idempotent when resources are already absent. It verifies each
# live snapshot before mutation, attempts independent cleanup stages even
# after a failure, and preserves the first real cleanup error.
# Teardown remains idempotent for absent resources. Do not flush a chain
# while its parent jump could not be detached: that can weaken the active
# firewall. Continue independent tables and routes, retaining the first error.
net_stop() {
    xtun_net_stop_status=0
    xtun_nat_stop_status=0
    xtun_filter_stop_status=0
    xtun_mangle_stop_status=0

    if xtun_remove_iptables_jump nat POSTROUTING; then
        :
    else
        xtun_nat_stop_status=$?
        xtun_net_stop_record_failure "$xtun_nat_stop_status"
    fi
    if [ "$xtun_nat_stop_status" -eq 0 ]; then
        if xtun_clear_iptables_chain nat "$CHAIN"; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
    fi

    if xtun_remove_iptables_jump filter FORWARD; then
        :
    else
        xtun_filter_stop_status=$?
        xtun_net_stop_record_failure "$xtun_filter_stop_status"
    fi
    if [ "$xtun_filter_stop_status" -eq 0 ]; then
        if xtun_clear_iptables_chain filter "$CHAIN"; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
    fi

    if xtun_remove_iptables_jump mangle PREROUTING; then
        :
    else
        xtun_mangle_stop_status=$?
        xtun_net_stop_record_failure "$xtun_mangle_stop_status"
    fi
    if xtun_remove_iptables_jump mangle OUTPUT; then
        :
    else
        xtun_step_status=$?
        [ "$xtun_mangle_stop_status" -ne 0 ] || xtun_mangle_stop_status=$xtun_step_status
        xtun_net_stop_record_failure "$xtun_step_status"
    fi
    if [ "$xtun_mangle_stop_status" -eq 0 ]; then
        if xtun_clear_iptables_chain mangle "$CHAIN"; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
    fi

    if [ "${XTUN_ROUTE_CONFIG_AVAILABLE:-1}" = "1" ]; then
        if xtun_delete_default_route; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
        if xtun_delete_dns_route; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
        if xtun_delete_route_rules; then
            :
        else
            xtun_step_status=$?
            xtun_net_stop_record_failure "$xtun_step_status"
        fi
    fi

    # Cache invalidation does not depend on the xTun NVRAM route settings.
    # Attempt it even when the route snapshot is unavailable, and preserve
    # earlier cleanup errors if the flush itself also fails.
    if ip route flush cache; then
        :
    else
        xtun_step_status=$?
        xtun_net_stop_record_failure "$xtun_step_status"
    fi

    return "$xtun_net_stop_status"
}

acl() {
    case "$1" in
        add|del) ;;
        *) return 2 ;;
    esac
    [ -f "$BLACK_LIST" ] || return 0

    # A while-read loop returns its last body status, not the status of a
    # failed read at EOF. Copy the list to a private temporary file first so
    # read errors are detected before any ACL entries are changed.
    xtun_acl_snapshot="$XTUN_ACL_TMP_DIR/xTun-acl.$"
    rm -f "$xtun_acl_snapshot" || return $?
    if (umask 077; set -C; : > "$xtun_acl_snapshot") 2>/dev/null; then
        :
    else
        return 1
    fi
    if cat "$BLACK_LIST" > "$xtun_acl_snapshot"; then
        :
    else
        xtun_acl_read_status=$?
        rm -f "$xtun_acl_snapshot" || :
        return "$xtun_acl_read_status"
    fi

    xtun_acl_status=0
    while IFS= read -r line || [ -n "$line" ]; do
        [ -n "$line" ] || continue
        case "$line" in \\#*) continue ;; esac
        if ipset "$1" "$SETNAME" "$line" --exist; then
            :
        else
            xtun_acl_step_status=$?
            [ "$xtun_acl_status" -ne 0 ] || xtun_acl_status=$xtun_acl_step_status
        fi
    done < "$xtun_acl_snapshot"
    if rm -f "$xtun_acl_snapshot"; then
        :
    else
        xtun_acl_remove_status=$?
        [ "$xtun_acl_status" -ne 0 ] || xtun_acl_status=$xtun_acl_remove_status
    fi
    return "$xtun_acl_status"
}

show_help() {
    echo "Usage: $ProgName <command> [options]"
    echo "Commands:"
    echo "    start     start tun"
    echo "    stop      stop tun"
    echo "    restart   restart tun"
    echo ""
    echo "For help with each command run:"
    echo "$ProgName <command> -h|--help"
    echo ""
}

ProgName=$(basename $0)

command=${1:-}
case $command in
    "" | "-h" | "--help")
        show_help
        ;;
    *)
        # Resolve the command before invocation so a nested status 127 is not
        # confused with an unknown command. Preserve argv boundaries and the
        # lifecycle function's exit status for init/service callers.
        if ! command -v "$command" >/dev/null 2>&1; then
            echo "Error: '$command' is not a known command." >&2
            echo "       Run '$ProgName --help' for a list of known commands." >&2
            exit 1
        fi
        shift
        if "$command" "$@"; then
            exit 0
        else
            xtun_command_status=$?
            exit "$xtun_command_status"
        fi
        ;;

esac
