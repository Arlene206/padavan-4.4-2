#!/bin/sh
self_name="opt-revoke.sh"

optware_revoke_release_lock()
{
 if ! optware_lifecycle_lock_release; then
  logger -t "$self_name" "cannot release Optware lifecycle lock"
  return 1
 fi
 return 0
}
. /sbin/optware_lifecycle_lock.sh || exit 1
# Run user hooks outside PID 1; do not unmount storage on firewall revocation.
if ! optware_lifecycle_lock_try_acquire; then
 logger -t "$self_name" "Optware lifecycle busy; defer runtime revoke"
 exit 1
fi
if ! optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then
 logger -t "$self_name" "cannot read a complete /proc/mounts inventory; refusing to skip Optware revoke"
 optware_revoke_release_lock
 exit 1
fi
case "$optware_mount_state" in
 mounted)
  ;;
 absent)
  if ! optware_revoke_release_lock; then
   exit 1
  fi
  exit 0
  ;;
 *)
  logger -t "$self_name" "unexpected /proc/mounts result; refusing to skip Optware revoke"
  optware_revoke_release_lock
  exit 1
  ;;
esac
export PATH=/opt/sbin:/opt/bin:/usr/sbin:/usr/bin:/sbin:/bin
if optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then
 if ! optware_revoke_release_lock; then
  exit 1
 fi
 exit 0
fi
logger -t "$self_name" "Optware init.d path validation or one or more stop hooks failed; /opt remains mounted"
optware_revoke_release_lock || :
exit 1
