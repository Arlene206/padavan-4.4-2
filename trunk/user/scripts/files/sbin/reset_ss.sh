#!/bin/sh

script_dir=/etc/storage
script_start="$script_dir/start_script.sh"
script_tmp=

if [ -L "$script_dir" ] || [ ! -d "$script_dir" ]; then
	echo "reset_ss: unsafe storage script directory: $script_dir" >&2
	exit 1
fi
# mv treats a destination directory (including a symlink to one) as a
# container. Reject those targets so publication cannot land inside another
# directory instead of atomically replacing start_script.sh.
if { [ -L "$script_start" ] && [ -d "$script_start" ]; } ||
   { [ -e "$script_start" ] && [ ! -f "$script_start" ] && [ ! -L "$script_start" ]; }; then
	echo "reset_ss: unsafe existing start script target: $script_start" >&2
	exit 1
fi
script_tmp_dir=
script_tmp=
cleanup_script_tmp()
{
	cleanup_status=0
	if [ -n "$script_tmp_dir" ]; then
		case "$script_tmp_dir" in
			"$script_dir"/.start_script.sh.stage.*) ;;
			*) return 1 ;;
		esac
		if [ -L "$script_tmp_dir" ] ||
		   { [ -e "$script_tmp_dir" ] && [ ! -d "$script_tmp_dir" ]; }; then
			echo "reset_ss: unsafe start-script staging directory: $script_tmp_dir" >&2
			return 1
		fi
		if [ -d "$script_tmp_dir" ]; then
			if [ -n "$script_tmp" ]; then
				if [ -L "$script_tmp" ] ||
				   { [ -e "$script_tmp" ] && [ ! -f "$script_tmp" ]; }; then
					echo "reset_ss: unsafe staged start-script file: $script_tmp" >&2
					cleanup_status=1
				elif [ -e "$script_tmp" ] && ! rm -f "$script_tmp"; then
					echo "reset_ss: cannot remove staged start-script file: $script_tmp" >&2
					cleanup_status=1
				fi
			fi
			if [ "$cleanup_status" -eq 0 ] && ! rmdir "$script_tmp_dir"; then
				echo "reset_ss: cannot remove staging directory: $script_tmp_dir" >&2
				cleanup_status=1
			fi
		fi
	fi
	if [ "$cleanup_status" -eq 0 ]; then
		script_tmp=
		script_tmp_dir=
	fi
	return "$cleanup_status"
}
trap 'cleanup_script_tmp' EXIT
script_stage_attempt=0
while [ "$script_stage_attempt" -lt 16 ]; do
	script_stage_candidate="$script_dir/.start_script.sh.stage.$$.$script_stage_attempt"
	if (umask 077; mkdir "$script_stage_candidate") 2>/dev/null; then
		script_tmp_dir=$script_stage_candidate
		break
	fi
	script_stage_attempt=$((script_stage_attempt + 1))
done
if [ -z "$script_tmp_dir" ]; then
	echo "reset_ss: cannot allocate private start-script staging directory in $script_dir" >&2
	exit 1
fi
script_tmp="$script_tmp_dir/file"
if ! (umask 077; set -C; : > "$script_tmp") ||
   ! chmod 600 "$script_tmp"; then
	echo "reset_ss: cannot create private staged start script: $script_tmp" >&2
	exit 1
fi
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

# Publish the complete template atomically. Quoted EOF keeps runtime
# variables and command substitutions inside start_script.sh.
cat > "$script_tmp" <<'EOF'
#!/bin/sh

### Custom user script for tuning router before start

########################################################
### tune linux kernel
########################################################
# backlog for UNIX sockets
echo 64       > /proc/sys/net/unix/max_dgram_qlen

# igmp
echo 30       > /proc/sys/net/ipv4/igmp_max_memberships

# arp
echo 1        > /proc/sys/net/ipv4/conf/all/arp_announce
echo 1        > /proc/sys/net/ipv4/conf/default/arp_announce

# neigh ipv4
echo 256      > /proc/sys/net/ipv4/neigh/default/gc_thresh1
echo 1024     > /proc/sys/net/ipv4/neigh/default/gc_thresh2
echo 2048     > /proc/sys/net/ipv4/neigh/default/gc_thresh3

# ipv6
if [ -d /proc/sys/net/ipv6 ] ; then
  echo 256    > /proc/sys/net/ipv6/neigh/default/gc_thresh1
  echo 1024   > /proc/sys/net/ipv6/neigh/default/gc_thresh2
  echo 2048   > /proc/sys/net/ipv6/neigh/default/gc_thresh3
  echo 16384  > /proc/sys/net/ipv6/route/max_size
fi

# reverse-path filter
echo 1        > /proc/sys/net/ipv4/conf/default/rp_filter
echo 1        > /proc/sys/net/ipv4/conf/eth2/rp_filter

# conntrack
echo 0 > /proc/sys/net/netfilter/nf_conntrack_checksum
echo 1 > /proc/sys/net/netfilter/nf_conntrack_tcp_be_liberal
echo 1 > /proc/sys/net/netfilter/nf_conntrack_tcp_loose
echo 15 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_syn_sent
echo 15 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_syn_recv
echo 1800 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_established
echo 30 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_fin_wait
echo 30 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_close_wait
echo 30 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_last_ack
echo 30 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_time_wait
echo 30 > /proc/sys/net/netfilter/nf_conntrack_tcp_timeout_close
echo 30 > /proc/sys/net/netfilter/nf_conntrack_udp_timeout
echo 120 > /proc/sys/net/netfilter/nf_conntrack_udp_timeout_stream
echo 30 > /proc/sys/net/netfilter/nf_conntrack_icmp_timeout
echo 600 > /proc/sys/net/netfilter/nf_conntrack_generic_timeout

# CPU IRQ
set_rps_rfs() {
    echo f >/proc/irq/11/smp_affinity
    echo f >/proc/irq/12/smp_affinity
    for device in $(ls /sys/class/net); do
        echo f >/sys/class/net/$device/queues/rx-0/rps_cpus
        echo 32768 >/sys/class/net/$device/queues/rx-0/rps_flow_cnt
    done
    echo 32768 >/proc/sys/net/core/rps_sock_flow_entries
}
get_rps_rfs() {
    cat /proc/irq/11/smp_affinity
    cat /proc/irq/12/smp_affinity
    for device in $(ls /sys/class/net); do
        printf "%-10s %-5s %-10s\n" "$device" "$(cat /sys/class/net/$device/queues/rx-0/rps_cpus)" "$(cat /sys/class/net/$device/queues/rx-0/rps_flow_cnt)"
    done
    cat /proc/sys/net/core/rps_sock_flow_entries
}
case $1 in
get)
    get_rps_rfs
    ;;
set)
    set_rps_rfs
    ;;
*)
    get_rps_rfs
    ;;
esac

# panic
echo 1        > /proc/sys/kernel/panic
echo 1        > /proc/sys/kernel/panic_on_oops
echo 0        > /proc/sys/vm/panic_on_oom

EOF
if [ "$?" -ne 0 ]; then
	echo "reset_ss: cannot write staged start script" >&2
	exit 1
fi
if ! chmod 755 "$script_tmp"; then
	echo "reset_ss: cannot set start script permissions" >&2
	exit 1
fi
if ! mv -fT "$script_tmp" "$script_start"; then
	echo "reset_ss: cannot publish start script: $script_start" >&2
	exit 1
fi
if ! cleanup_script_tmp; then
	echo "reset_ss: published start script but cannot clean up its private stage" >&2
	exit 1
fi
trap - EXIT HUP INT TERM

if [ -z "$1" ] ; then
	"$script_start"
	mtd_storage.sh save
fi
