#!/bin/sh

self_name="opt-mount.sh"

# check params
[ -z "$1" ] || [ -z "$2" ] && exit 1

mtd_device=`echo "$1" | egrep '^/dev/mtd|^/dev/ubi'`
optware_lifecycle_locked=0

optware_release_lifecycle_lock()
{
	if [ "$optware_lifecycle_locked" = "1" ]; then
		optware_lifecycle_lock_release
		optware_lifecycle_locked=0
	fi
}

optware_mount_owned=0
optware_home_link_changed=0
optware_localtime_link_changed=0

# Undo only the host-side links and bind mount this invocation created.
# Swap release and mount ownership are verified before any path is detached.
optware_abort_mount()
{
	local home_link=${1:-/home/admin}
	local home_target=${2:-/home/root}
	local localtime_link=${3:-/etc/localtime}
	local abort_status=0

	if [ "$optware_mount_owned" = "1" ]; then
		if ! optware_lifecycle_swapoff_file /opt/.swap; then
			logger -t "$self_name" "cannot verify /opt/.swap is inactive; keeping partial /opt mount attached"
			optware_release_lifecycle_lock
			return 1
		fi
		if ! optware_lifecycle_umount_opt; then
			logger -t "$self_name" "cannot unmount partial /opt setup; keeping host links and storage attached"
			optware_release_lifecycle_lock
			return 1
		fi
		optware_mount_owned=0
	fi

	if [ "$optware_home_link_changed" = "1" ]; then
		if optware_lifecycle_publish_host_link "$home_target" "$home_link"; then
			optware_home_link_changed=0
		else
			logger -t "$self_name" "cannot atomically restore home link after failed Optware setup"
			abort_status=1
		fi
	fi
	if [ "$optware_localtime_link_changed" = "1" ]; then
		if optware_lifecycle_restore_host_localtime "$localtime_link"; then
			optware_localtime_link_changed=0
		else
			logger -t "$self_name" "cannot restore original host localtime after failed Optware setup"
			abort_status=1
		fi
	fi

	optware_release_lifecycle_lock
	return "$abort_status"
}

optware_abort_failed_setup()
{
	if ! optware_abort_mount; then
		logger -t "$self_name" "Optware setup rollback incomplete; inspect mount, swap and host-link state"
	fi
}

if [ -z "$mtd_device" ] ; then
	. /sbin/optware_lifecycle_lock.sh || exit 1
	if ! optw_enable=$(optware_lifecycle_read_enable_mode); then
		logger -t "$self_name" "cannot read optw_enable from NVRAM; refusing removable-storage startup"
		exit 1
	fi
	[ "$optw_enable" != "1" -a "$optw_enable" != "2" ] && exit 0
else
	# Internal MTD/UBI startup is not covered by the removable-storage caller.
	# Serialize the entire /opt bind/setup/start sequence with opt-start/teardown.
	. /sbin/optware_lifecycle_lock.sh || exit 1
	if ! optware_lifecycle_lock_acquire; then
		logger -t "$self_name" "cannot acquire Optware lifecycle lock; refusing MTD startup"
		exit 1
	fi
	optware_lifecycle_locked=1
fi

# Check /opt from a complete procfs snapshot. UNKNOWN must never be
# interpreted as an absent mount before creating another bind mount.
if optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then
	case "$optware_mount_state" in
		mounted)
			optware_release_lifecycle_lock
			exit 0
			;;
		absent)
			;;
		*)
			logger -t "$self_name" "unexpected /opt mount state [$optware_mount_state]; refusing bind mount"
			optware_release_lifecycle_lock
			exit 1
			;;
	esac
else
	mount_state_status=$?
	logger -t "$self_name" "cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing bind mount"
	optware_release_lifecycle_lock
	exit 1
fi

# check dir "opt" exist on the drive root. Never follow a symlink
# supplied by a removable filesystem into an unrelated host directory.
optware_lifecycle_check_opt_source "$2/opt"
opt_source_status=$?
if [ "$opt_source_status" -eq 1 ]; then
	optware_release_lifecycle_lock
	exit 0
fi
if [ "$opt_source_status" -ne 0 ]; then
	logger -t "$self_name" "refusing unsafe or symbolic-link Optware source directory [$2/opt]"
	optware_release_lifecycle_lock
	exit 1
fi

logger -t "${self_name}" "started [$@]"

# mount /opt (bind only)
mount -o bind "$2/opt" /opt
if [ $? -ne 0 ] ; then
	logger -t "${self_name}" "Mount $2/opt to /opt FAILED! WTF?"
	optware_release_lifecycle_lock
	exit 1
fi
optware_mount_owned=1

# The filesystem under /opt belongs to removable media. Validate each
# existing component before creating the next one; mkdir -p would follow a
# symlinked ancestor and could create directories in the router's rootfs.
for i in "bin" "etc" "etc/init.d" "home" "home/admin" "lib" "sbin" "var" "var/log"; do
	optware_dir="/opt/$i"
	if ! optware_lifecycle_validate_opt_path /opt "$optware_dir" directory; then
		logger -t "$self_name" "refusing symlinked or non-directory Optware path [$optware_dir]"
		optware_abort_failed_setup
		exit 1
	fi
	if [ ! -d "$optware_dir" ] && ! mkdir "$optware_dir"; then
		logger -t "$self_name" "cannot create Optware directory [$optware_dir]"
		optware_abort_failed_setup
		exit 1
	fi
	if ! optware_lifecycle_validate_opt_path /opt "$optware_dir" directory; then
		logger -t "$self_name" "Optware directory changed during setup [$optware_dir]"
		optware_abort_failed_setup
		exit 1
	fi
done

# Publish the default profile from a private same-filesystem stage.
# The helper refuses links/special files and never truncates a concurrent winner.
if ! optware_lifecycle_create_default_file /opt /opt/etc/profile 644 <<EOF

# If running interactively, then
if [ "\$PS1" ] ; then

    export TERM=xterm
    export LANG=en_US.UTF-8
    export TMP=/opt/tmp
    export TEMP=/opt/tmp

    alias mc='mc -c'

fi;

EOF
then
	logger -t "$self_name" "cannot safely publish Optware profile"
	optware_abort_failed_setup
	exit 1
fi

# expand home to opt
if ! optware_lifecycle_validate_opt_path /opt /opt/home/admin directory; then
	logger -t "$self_name" "refusing unsafe Optware home directory"
	optware_abort_failed_setup
	exit 1
fi
if [ -d /opt/home/admin ] ; then
	if ! optware_lifecycle_publish_host_link /opt/home/admin /home/admin; then
		logger -t "$self_name" "cannot atomically link home directory to Optware"
		optware_abort_failed_setup
		exit 1
	fi
	optware_home_link_changed=1
	if ! chmod 700 /opt/home/admin; then
		logger -t "$self_name" "cannot protect Optware home directory"
		optware_abort_failed_setup
		exit 1
	fi
fi

# Recover any interrupted prior setup/teardown before evaluating the mounted source.
if ! optware_lifecycle_restore_host_localtime /etc/localtime; then
	logger -t "$self_name" "cannot recover the original host localtime; refusing Optware setup"
	optware_abort_failed_setup
	exit 1
fi

# Entware may intentionally make /opt/etc/localtime a symlink to the
# host's existing /etc/localtime, or to a zoneinfo file inside /opt. Do not
# turn either into a host -> Optware symlink: the former forms a cycle and the
# latter cannot be safely distinguished from an arbitrary external target
# without a configured readlink applet. Keep the current host timezone.
if optware_lifecycle_localtime_source_state /opt /opt/etc/localtime; then
	# Retain the exact host entry (or prior absence) until confirmed unmount.
	optware_localtime_link_changed=1
	if ! optware_lifecycle_save_host_localtime /etc/localtime; then
		logger -t "$self_name" "cannot preserve original host localtime before Optware publication"
		optware_abort_failed_setup
		exit 1
	fi
	if ! optware_lifecycle_publish_host_link /opt/etc/localtime /etc/localtime; then
		logger -t "$self_name" "cannot atomically link localtime to Optware"
		optware_abort_failed_setup
		exit 1
	fi
else
	localtime_source_status=$?
	if [ "$localtime_source_status" -eq 2 ]; then
		logger -t "$self_name" "keeping host localtime unchanged for Optware-managed symlink"
	else
		logger -t "$self_name" "refusing unsafe Optware localtime path"
		optware_abort_failed_setup
		exit 1
	fi
fi
# prepare ssh authorized_keys
if [ -f /etc/storage/authorized_keys ]; then
	if ! optware_lifecycle_validate_opt_path /opt /opt/home/admin/.ssh directory; then
		logger -t "$self_name" "refusing unsafe Optware SSH directory"
		optware_abort_failed_setup
		exit 1
	fi
	if [ ! -d /opt/home/admin/.ssh ] && ! mkdir /opt/home/admin/.ssh; then
		logger -t "$self_name" "cannot create Optware SSH directory"
		optware_abort_failed_setup
		exit 1
	fi
	if ! optware_lifecycle_validate_opt_path /opt /opt/home/admin/.ssh directory; then
		logger -t "$self_name" "refusing unsafe Optware SSH directory"
		optware_abort_failed_setup
		exit 1
	fi
	if ! optware_lifecycle_create_default_file /opt /opt/home/admin/.ssh/authorized_keys 600 < /etc/storage/authorized_keys; then
		logger -t "$self_name" "cannot safely publish Optware authorized_keys"
		optware_abort_failed_setup
		exit 1
	fi
	if ! chmod 700 /opt/home/admin/.ssh; then
		logger -t "$self_name" "cannot protect Optware SSH directory"
		optware_abort_failed_setup
		exit 1
	fi
fi

# check swap file exist
if ! optware_lifecycle_validate_opt_path /opt /opt/.swap file; then
	logger -t "$self_name" "refusing unsafe Optware swap-file path"
	optware_abort_failed_setup
	exit 1
fi
if [ -z "$mtd_device" ] && [ -f /opt/.swap ] ; then
	swap_part=`cat /proc/swaps | grep 'partition' 2>/dev/null`
	swap_file=`cat /proc/swaps | grep 'file' 2>/dev/null`
	if [ -z "$swap_part" ] && [ -z "$swap_file" ] ; then
		if swapon /opt/.swap; then
			logger -t "${self_name}" "Activate swap file /opt/.swap SUCCESS!"
		fi
	fi
fi


# Create stock hooks without overwriting existing regular user files. Each
# default is staged privately and published atomically by the lifecycle helper.
system_init_d="/opt/etc/init.d/S01system"
if ! optware_lifecycle_create_default_file /opt "$system_init_d" 755 <<EOF
#!/bin/sh

### Custom user script for system tweak

func_start()
{
	echo "Start system tweak"
	# insert your custom code below
}

func_stop()
{
	echo "Stop system tweak"
	# insert your custom code below
}

case "\$1" in
start)
	func_start
	;;
stop)
	func_stop
	;;
restart)
	func_stop
	func_start
	;;
*)
	echo "Usage: \$0 {start|stop|restart}"
	exit 1
	;;
esac

EOF
then
	logger -t "$self_name" "cannot safely create default Optware hook [$system_init_d]"
	optware_abort_failed_setup
	exit 1
fi

iptables_script="/opt/bin/update_iptables.sh"
iptables_init_d="/opt/etc/init.d/S10iptables"
if ! optware_lifecycle_create_default_file /opt "$iptables_script" 755 <<EOF
#!/bin/sh

### Custom user script for post-update iptables
### This script auto called after internal firewall restart
### First param is:
###  "start" (call at start optware),
###  "stop" (call before stop optware),
###  "update" (call after internal firewall restart).
### Include your custom rules below:

case "\$1" in
start|update)
	# add your custom rules below
	echo "firewall started"
	;;
stop)
	# delete your custom rules below
	echo "firewall stopped"
	;;
*)
	echo "Usage: \$0 {start|stop|update}"
	exit 1
	;;
esac

EOF
then
	logger -t "$self_name" "cannot safely create default iptables hook [$iptables_script]"
	optware_abort_failed_setup
	exit 1
fi
if ! optware_lifecycle_ensure_service_link /opt "$iptables_init_d" "$iptables_script"; then
	logger -t "$self_name" "cannot safely install default Optware service link [$iptables_init_d]"
	optware_abort_failed_setup
	exit 1
fi

wps_script="/opt/bin/on_wps.sh"
if ! optware_lifecycle_create_default_file /opt "$wps_script" 755 <<EOF
#!/bin/sh

### Custom user script for WPS button events handling

case "\$1" in
1)
	# WPS short pressed
	echo "WPS button short pressed!"
	;;
2)
	# WPS long pressed
	echo "WPS button long pressed!"
	;;
esac

EOF
then
	logger -t "$self_name" "cannot safely create default Optware hook [$wps_script]"
	optware_abort_failed_setup
	exit 1
fi

lph_script="/opt/bin/on_hotplug_printer.sh"
if ! optware_lifecycle_create_default_file /opt "$lph_script" 755 <<EOF
#!/bin/sh

[ -z "\$1" ] && exit 1

### Custom user script for printer hotplug event handling
### First param is /dev/usb/lp[0-9]

### Example: load firmware to printer HP LJ1020
lpfw="/opt/share/firmware/sihp1020.dl"
if [ -r "\$lpfw" ] ; then
	cat "\$lpfw" > "\$1"
fi

EOF
then
	logger -t "$self_name" "cannot safely create default Optware hook [$lph_script]"
	optware_abort_failed_setup
	exit 1
fi

# mark opt needed start
if [ -z "$mtd_device" ] ; then
	if ! optware_lifecycle_request_mount_start; then
		logger -t "$self_name" "cannot request Optware startup; NVRAM update failed"
		optware_abort_failed_setup
		exit 1
	fi
	exit 0
fi

logger -t "${self_name}" "call /opt/etc/init.d"

# extend path to /opt
export PATH=/opt/sbin:/opt/bin:/usr/sbin:/usr/bin:/sbin:/bin

# Revalidate every mounted-tree component immediately before user hooks run.
# Use the same supervised, rollback-capable startup contract as opt-start.sh.
if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d start; then
	logger -t "${self_name}" "MTD Optware service startup failed; retaining /opt because hook rollback may be incomplete"
	optware_release_lifecycle_lock
	exit 1
fi

optware_release_lifecycle_lock
exit 0
