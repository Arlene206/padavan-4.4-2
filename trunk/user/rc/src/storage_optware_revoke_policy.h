#ifndef PADAVAN_STORAGE_OPTWARE_REVOKE_POLICY_H
#define PADAVAN_STORAGE_OPTWARE_REVOKE_POLICY_H

#include <errno.h>
#define STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS 30U
#define STORAGE_OPTWARE_REVOKE_RETRY_SECONDS 5U
#define STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS 3U

/*
 * Firewall startup may proceed only after asynchronous Optware revocation
 * has finished its hooks and retired the complete private worker group.
 * Accepting a deferred-work request is not proof of containment.
 */
static inline int
storage_optware_revoke_listener_stop_status(int stop_required,
                                            int stop_complete)
{
	return stop_required && !stop_complete ? EBUSY : 0;
}

static inline int storage_optware_revoke_start_allowed(int revoke_pending,int active,int complete,unsigned int attempts,long now,long retry_at)
{
 if (!revoke_pending || active || complete || attempts >= STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS) return 0;
 return retry_at == 0 || now >= retry_at;
}
static inline int storage_optware_revoke_timed_out(long now,long deadline)
{
 return deadline > 0 && now >= deadline;
}

/*
 * A running MTD revoke worker must not hold a denied listener indefinitely.
 * Unknown clock/deadline state is treated as expired so PID 1 starts cleanup.
 */
static inline int
storage_optware_revoke_worker_timeout_required(int worker_active,
                                               int result_pending,
                                               long now, long deadline)
{
 return worker_active && result_pending &&
        (now < 0 || deadline <= 0 || now >= deadline);
}
static inline int storage_optware_revoke_group_signal_allowed(long wait_result,int group_ready)
{
 return wait_result == 0 && group_ready;
}
static inline int storage_optware_revoke_retry_allowed(int revoke_pending,unsigned int attempts)
{
 return revoke_pending && attempts < STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS;
}

/*
 * A completed stop may still be waiting to republish usb_opt_start after
 * transient NVRAM failure. Unrelated PID 1 events must respect that deadline.
 * A failed uptime read remains fail-closed while a retry deadline is active.
 */
static inline int
storage_optware_revoke_retry_wait_required(long now,long retry_at)
{
 return retry_at > 0 && (now < 0 || now < retry_at);
}

static inline int
storage_optware_revoke_resume_allowed(int restart_pending,
                                     int auth_status,
                                     int worker_active,
                                     int stop_complete)
{
 return restart_pending && auth_status == 0 &&
        !worker_active && stop_complete;
}

/*
 * A kill request is only the beginning of teardown. PID 1 may resume Optware
 * only after the direct worker is gone and the kernel reports the whole PGID
 * absent; unknown/present states are fail-closed.
 */
static inline int
storage_optware_revoke_cleanup_quiesced(int worker_absent, int group_absent)
{
 return worker_absent == 1 && group_absent == 1;
}

static inline int
storage_optware_revoke_cleanup_complete(int worker_absent, int group_absent,
                                        int hook_status)
{
 return storage_optware_revoke_cleanup_quiesced(worker_absent, group_absent) &&
        hook_status == 0;
}

/*
 * Keep a deferred wakeup while a revoked service still has a pending restart.
 * The timer is also the only retry trigger after stop completion or exhaustion.
 */
static inline int
storage_optware_revoke_authorization_poll_required(int pending,
                                                   int restart_pending,
                                                   int auth_status)
{
 return pending && restart_pending && auth_status != 0;
}

#endif
