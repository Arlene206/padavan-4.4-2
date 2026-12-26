#!/bin/sh
self_name="opt-revoke.sh"
. /sbin/optware_lifecycle_lock.sh || exit 1
# Run user hooks outside PID 1; do not unmount storage on firewall revocation.
if ! optware_lifecycle_lock_try_acquire; then
 logger -t "$self_name" "Optware lifecycle busy; defer runtime revoke"
 exit 1
fi
if ! optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then
 logger -t "$self_name" "cannot read a complete /proc/mounts inventory; refusing to skip Optware revoke"
 optware_lifecycle_lock_release
 exit 1
fi
case "$optware_mount_state" in
 mounted)
  ;;
 absent)
  optware_lifecycle_lock_release
  exit 0
  ;;
 *)
  logger -t "$self_name" "unexpected /proc/mounts result; refusing to skip Optware revoke"
  optware_lifecycle_lock_release
  exit 1
  ;;
esac
if [ -L /opt/etc/init.d ] || [ ! -d /opt/etc/init.d ] || [ ! -r /opt/etc/init.d ] || [ ! -x /opt/etc/init.d ]; then
 logger -t "$self_name" "cannot verify Optware init.d directory"
 optware_lifecycle_lock_release
 exit 1
fi
export PATH=/opt/sbin:/opt/bin:/usr/sbin:/usr/bin:/sbin:/bin
if optware_lifecycle_stop_services /opt/etc/init.d; then
 optware_lifecycle_lock_release
 exit 0
fi
logger -t "$self_name" "one or more Optware stop hooks failed; /opt remains mounted"
optware_lifecycle_lock_release
exit 1
