/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <syslog.h>
#include <sys/fcntl.h>
#include <sys/vfs.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/swap.h>
#include <net/ethernet.h>
#if defined (APP_MINIDLNA)
#include <pwd.h>
#endif

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#include <dev_info.h>
#include <disk_initial.h>
#include <disk_share.h>

#include "rc.h"
#include "bridge_init_policy.h"
#include "shutils.h"
#include "bin_sem_asus.h"
#include "notify_rc.h"
#include "nvram_linux.h"
#include "service_start_status.h"
#include "modem_wan_start_policy.h"
#include "usb_hotplug_event_policy.h"
#include "process_inventory.h"
#include "detached_daemon_start_policy.h"
#include "service_wait_policy.h"
#include "rc_child_signal_reset_policy.h"
#include "rc_io_retry_policy.h"
#include "samba_child_wait_policy.h"
#include "service_daemon_wait_policy.h"
#include "storage_operation_lock.h"
#include "samba_share_policy.h"
#include "samba_config_mode_policy.h"
#include "wan_nvram_status_policy.h"
#include "service_connection_limit_policy.h"
#include "samba_fastpath_policy.h"
#if defined (APP_SMBD)
#include "samba_config_file.h"
#include "samba_daemon_policy.h"
#include "samba_process_policy.h"
#include "samba_config_transaction.h"
#endif
#include "samba_passdb_policy.h"
#include "ftp_share_policy.h"
#include "ftp_passive_port_policy.h"
#include "ftp_transfer_rate_policy.h"
#include "ftp_config_file.h"
#include "ftp_daemon_policy.h"
#include "storage_mount_inventory_policy.h"
#include "storage_optware_start_policy.h"
#include "storage_optware_revoke_policy.h"
#include "storage_deferred_start_policy.h"
#include "storage_hotplug_name_policy.h"
#include "storage_ejected_inventory_policy.h"
#include "storage_home_link_policy.h"
#include "storage_media_link_policy.h"
#if defined (APP_MINIDLNA)
#include "storage_tree_permissions.h"
#endif
#include "storage_nfs_export_policy.h"
#include "storage_nfs_module_unload_policy.h"
#include "config_file_sync.h"
#include "storage_service_stop_policy.h"
#if defined (APP_FIREFLY)
#include "firefly_process_identity_policy.h"
#endif
#include "storage_service_enable_policy.h"
#if defined (APP_MINIDLNA) || defined (APP_FIREFLY) || defined (APP_TRMD) || defined (APP_ARIA)
#include "storage_daemon_support_policy.h"
#endif
#include "firefly_config_file.h"
#include "minidlna_config_file.h"
#include "switch.h"

#ifndef PROC_SWAPS_FILE
#define PROC_SWAPS_FILE "/proc/swaps"
#endif

void
spindown_hdd(char *sd_dev)
{
	char *argv[3];
	int spindown_status;

	if (!sd_dev)
		return;

	if (strncmp(sd_dev, "sd", 2) != 0)
		return;

	argv[0] = "/sbin/spindown.sh";
	argv[1] = sd_dev;
	argv[2] = NULL;
	spindown_status = _eval(argv, NULL, 0, NULL);
	if (spindown_status != 0)
		logmessage("Storage", "disk spindown failed for %s (status=%d)",
			   sd_dev, spindown_status);
}

static int storage_optware_result_fd = -1;
static int storage_optware_start_ack_pending;

static int storage_optware_start_result_read(void);

#if defined (USE_USB_SUPPORT)
static int printer_unplug_action_done;
static int printer_hotplug_action_done;
static int modem_unplug_action_done;
static int modem_hotplug_action_done;

/*
 * A new queued event supersedes the previous marker-clear retry for the same
 * event type. Re-open its side effect so the current device state is applied.
 */
void
storage_note_deferred_usb_event(const char *event_name)
{
	if (!event_name)
		return;
	if (strcmp(event_name, "on_unplug_usb_printer") == 0)
		(void)usb_hotplug_event_reset_action_ack(&printer_unplug_action_done);
	else if (strcmp(event_name, "on_hotplug_usb_printer") == 0)
		(void)usb_hotplug_event_reset_action_ack(&printer_hotplug_action_done);
	else if (strcmp(event_name, "on_unplug_usb_modem") == 0)
		(void)usb_hotplug_event_reset_action_ack(&modem_unplug_action_done);
	else if (strcmp(event_name, "on_hotplug_usb_modem") == 0)
		(void)usb_hotplug_event_reset_action_ack(&modem_hotplug_action_done);
}
#endif


static int storage_optware_started;
static int storage_optware_revoke_pending;
static int storage_optware_revoke_restart_pending;
static int storage_optware_revoke_complete;
static int storage_optware_revoke_contained;
static int storage_optware_revoke_group_ready;
static pid_t storage_optware_revoke_pid = -1;
static int storage_optware_revoke_result_fd = -1;
static int storage_optware_revoke_control_fd = -1;
static long storage_optware_revoke_deadline;
static long storage_optware_revoke_retry_at;
static unsigned int storage_optware_revoke_attempts;
static int storage_optware_revoke_cleanup_pending;
static int storage_optware_revoke_cleanup_status;
static int storage_optware_revoke_group_signal_sent;
static int storage_optware_revoke_worker_signal_sent;
static int storage_optware_revoke_unpinned_logged;

static int storage_optware_revoke_close_adapter(int fd, void *context)
{
 (void)context;
 return close(fd);
}

static int storage_optware_revoke_close_fd(int *fd)
{
 return storage_optware_close_fd_once(fd,storage_optware_revoke_close_adapter,NULL);
}

/*
 * Only SIGCHLD is changed by the revoke worker's critical sections. If a
 * full-mask restore fails, restore that bit independently so PID 1 does not
 * remain unable to reap children when SIGCHLD was originally unblocked.
 * Preserve the full-mask restore error as the operation's primary result.
 */
static int storage_optware_revoke_restore_sigchld_mask(
 const sigset_t *old_mask,const sigset_t *child_mask)
{
 int restore_status,restore_how,membership,fallback_status=0;
 if(!old_mask || !child_mask) return EINVAL;
 if(sigprocmask(SIG_SETMASK,old_mask,NULL)==0) return 0;
 restore_status=errno>0?errno:EIO;
 errno=0;
 membership=sigismember(old_mask,SIGCHLD);
 if(membership<0) {
  fallback_status=errno>0?errno:EIO;
 } else {
  restore_how=storage_optware_sigchld_restore_how(membership);
  if(restore_how<0)
   fallback_status=EINVAL;
  else if(sigprocmask(restore_how,child_mask,NULL)!=0)
   fallback_status=errno>0?errno:EIO;
 }
 if(fallback_status!=0)
  logmessage("Storage","cannot restore prior SIGCHLD state after full-mask restore failed (primary=%d fallback=%d)",restore_status,fallback_status);
 errno=restore_status;
 return restore_status;
}

static int storage_optware_revoke_publish_restart(void)
{
 int write_status, saved_errno;
 if (!storage_optware_revoke_restart_pending) {
  storage_optware_revoke_pending=0;
  storage_optware_revoke_contained=0;
  storage_optware_revoke_complete=0;
  storage_optware_revoke_attempts=0;
  storage_optware_revoke_retry_at=0;
  storage_optware_revoke_cleanup_pending=0;
  storage_optware_revoke_cleanup_status=0;
  storage_optware_revoke_group_signal_sent=0;
  storage_optware_revoke_worker_signal_sent=0;
  storage_optware_revoke_unpinned_logged=0;
  return 0;
 }
 if (!storage_optware_revoke_complete) {
  logmessage("Storage","refusing to restart removable Optware after an incomplete runtime stop");
  return EBUSY;
 }
 errno=0;
 write_status=nvram_set_int_temp("usb_opt_start",1);
 saved_errno=errno;
 if (write_status==0) {
  storage_optware_revoke_restart_pending=0;
  storage_optware_revoke_pending=0;
  storage_optware_revoke_complete=0;
  storage_optware_revoke_contained=0;
  storage_optware_revoke_attempts=0;
  storage_optware_revoke_retry_at=0;
  storage_optware_revoke_cleanup_pending=0;
  storage_optware_revoke_cleanup_status=0;
  storage_optware_revoke_group_signal_sent=0;
  storage_optware_revoke_worker_signal_sent=0;
  storage_optware_revoke_unpinned_logged=0;
  storage_optware_started=0;
  storage_optware_start_ack_pending=0;
  init_schedule_alarm_earliest(1U);
  return 0;
 }
 if (saved_errno<=0) saved_errno=write_status>0?write_status:EIO;
 storage_optware_revoke_retry_at=uptime()+STORAGE_OPTWARE_REVOKE_RETRY_SECONDS;
 logmessage("Storage","cannot restore pending removable Optware startup (status=%d)",saved_errno);
 init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);
 return saved_errno;
}

static int storage_optware_revoke_start_worker(void)
{
 int result_pipe[2]={-1,-1}, control_pipe[2]={-1,-1};
 int saved_errno, restore_errno, blocked=0, group_ready=0;
 char start_token='R';
 ssize_t count;
 unsigned int interruptions=0;
 pid_t child;
 sigset_t mask,old_mask;
 if(storage_optware_revoke_pid>0) return 0;
 if(storage_optware_revoke_attempts>=STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS) return EIO;
 storage_optware_revoke_attempts++;
 if(pipe(result_pipe)!=0) goto failed;
 if(pipe(control_pipe)!=0) goto failed;
 if(storage_optware_configure_result_pipe(result_pipe[0],result_pipe[1])!=0 ||
    storage_optware_configure_control_pipe(control_pipe[0],control_pipe[1])!=0) goto failed;
 if(sigemptyset(&mask)!=0 || sigaddset(&mask,SIGCHLD)!=0 ||
    sigprocmask(SIG_BLOCK,&mask,&old_mask)!=0) goto failed;
 blocked=1;
 child=fork();
 if(child<0) goto failed;
 if(child==0) {
  int reset_status,command_status;
  unsigned char child_result=1;
  char release_token;
  ssize_t bytes;
  unsigned int child_interruptions=0;
  close(result_pipe[0]);
  close(control_pipe[1]);
  reset_status=rc_child_signal_reset_status();
  do { bytes=read(control_pipe[0],&release_token,sizeof(release_token)); }
  while(bytes<0 && rc_io_retry_on_eintr(errno,&child_interruptions));
  if(reset_status==0 && bytes==1 && release_token==start_token) {
   command_status=system("/usr/bin/opt-revoke.sh");
   child_result=(command_status!=-1 && WIFEXITED(command_status) && WEXITSTATUS(command_status)==0)?0:1;
  }
  do { count=write(result_pipe[1],&child_result,sizeof(child_result)); }
  while(count<0 && rc_io_retry_on_eintr(errno,&child_interruptions));
  close(result_pipe[1]);
  (void)kill(1,SIGALRM);
  for(;;) {
   bytes=read(control_pipe[0],&release_token,sizeof(release_token));
   if(bytes==0) break;
   if(bytes<0 && errno==EINTR) continue;
   if(bytes<0) break;
  }
  close(control_pipe[0]);
  _exit(child_result?1:0);
 }
 /* Child waits for R; no init hook runs before the private PGID is installed. */
 if(setpgid(child,child)!=0) { saved_errno=errno>0?errno:EIO; goto failed_child; }
 group_ready=1;
 close(result_pipe[1]); result_pipe[1]=-1;
 close(control_pipe[0]); control_pipe[0]=-1;
 do { count=write(control_pipe[1],&start_token,sizeof(start_token)); }
 while(count<0 && rc_io_retry_on_eintr(errno,&interruptions));
 if(count!=(ssize_t)sizeof(start_token)) { saved_errno=errno>0?errno:EIO; goto failed_child; }
 storage_optware_revoke_pid=child;
 storage_optware_revoke_result_fd=result_pipe[0];
 storage_optware_revoke_control_fd=control_pipe[1];
 storage_optware_revoke_group_ready=group_ready;
 storage_optware_revoke_deadline=uptime()+STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS;
 storage_optware_revoke_cleanup_pending=0;
 storage_optware_revoke_cleanup_status=0;
 storage_optware_revoke_group_signal_sent=0;
 storage_optware_revoke_worker_signal_sent=0;
 storage_optware_revoke_unpinned_logged=0;
 result_pipe[0]=-1;
 control_pipe[1]=-1;
 if(storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)!=0) {
  saved_errno=errno>0?errno:EIO;
  logmessage("Storage","cannot restore SIGCHLD mask after publishing Optware revoke worker (status=%d)",saved_errno);
  init_schedule_alarm_earliest(1U);
  return saved_errno;
 }
 blocked=0;
 logmessage("Storage","started bounded removable Optware revoke worker pid=%d timeout=%u",(int)child,STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS);
 init_schedule_alarm_earliest(1U);
 return 0;
failed_child:
 if(group_ready) {
  if(kill(-child,SIGKILL)!=0 && errno!=ESRCH)
   logmessage("Storage","cannot kill failed Optware worker group %d (errno=%d)",(int)child,errno);
 } else if(kill(child,SIGKILL)!=0 && errno!=ESRCH) {
  logmessage("Storage","cannot kill failed Optware worker %d (errno=%d)",(int)child,errno);
 }
 if(control_pipe[1]>=0) { close(control_pipe[1]); control_pipe[1]=-1; }
 if(result_pipe[0]>=0) { close(result_pipe[0]); result_pipe[0]=-1; }
 goto failed_cleanup;
failed:
 saved_errno=errno>0?errno:EIO;
failed_cleanup:
 if(blocked && storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)!=0) {
  restore_errno=errno>0?errno:EIO;
  logmessage("Storage","cannot restore SIGCHLD mask after failed Optware worker launch (status=%d)",restore_errno);
 }
 if(result_pipe[0]>=0) close(result_pipe[0]);
 if(result_pipe[1]>=0) close(result_pipe[1]);
 if(control_pipe[0]>=0) close(control_pipe[0]);
 if(control_pipe[1]>=0) close(control_pipe[1]);
 logmessage("Storage","cannot launch removable Optware revoke worker (status=%d)",saved_errno);
 return saved_errno;
}

static int
storage_optware_revoke_group_presence(pid_t group_id)
{
 if(group_id<=0) return STORAGE_OPTWARE_STOP_UNKNOWN;
 errno=0;
 if(kill(-group_id,0)==0) return STORAGE_OPTWARE_STOP_RUNNING;
 if(errno==ESRCH) return STORAGE_OPTWARE_STOP_ABSENT;
 if(errno==EPERM) return STORAGE_OPTWARE_STOP_RUNNING;
 return STORAGE_OPTWARE_STOP_UNKNOWN;
}

/*
 * SIGKILL only initiates teardown; it does not prove the process group is
 * gone. Keep the PGID reserved until PID 1 has reaped the worker and the
 * kernel reports ESRCH for the whole group. Never signal a PGID after its
 * direct child has been reaped, because that numeric ID may be reused.
 */
static int storage_optware_revoke_finish(int result_status)
{
 sigset_t mask,old_mask;
 pid_t child,waited;
 int wait_status=0,status=0,close_status;
 int worker_presence=STORAGE_OPTWARE_STOP_UNKNOWN;
 int group_presence=STORAGE_OPTWARE_STOP_UNKNOWN;
 unsigned int interruptions=0;
 child=storage_optware_revoke_pid;
 if(child<=0) return result_status;
 if(!storage_optware_revoke_cleanup_pending) {
  storage_optware_revoke_cleanup_pending=1;
  storage_optware_revoke_cleanup_status=result_status;
  storage_optware_revoke_group_signal_sent=0;
  storage_optware_revoke_worker_signal_sent=0;
  storage_optware_revoke_unpinned_logged=0;
 } else if(result_status!=0 && storage_optware_revoke_cleanup_status==0) {
  storage_optware_revoke_cleanup_status=result_status;
 }
 if(sigemptyset(&mask)!=0 || sigaddset(&mask,SIGCHLD)!=0 ||
    sigprocmask(SIG_BLOCK,&mask,&old_mask)!=0) {
  status=errno>0?errno:EIO;
  init_schedule_alarm_earliest(1U);
  return status;
 }
 do { waited=waitpid(child,&wait_status,WNOHANG); }
 while(waited<0 && rc_io_retry_on_eintr(errno,&interruptions));
 if(waited==0) {
  worker_presence=STORAGE_OPTWARE_STOP_RUNNING;
 } else if(waited==child || (waited<0 && errno==ECHILD)) {
  worker_presence=STORAGE_OPTWARE_STOP_ABSENT;
 } else {
  status=waited<0?(errno>0?errno:EIO):EIO;
  logmessage("Storage","cannot confirm removable Optware worker %d exit (wait=%ld status=%d)",(int)child,(long)waited,status);
 }

 if(!storage_optware_revoke_group_signal_sent &&
    storage_optware_revoke_group_signal_allowed((long)waited,
                                                storage_optware_revoke_group_ready)) {
  errno=0;
  if(kill(-child,SIGKILL)==0 || errno==ESRCH) {
   storage_optware_revoke_group_signal_sent=1;
   logmessage("Storage","terminating removable Optware worker process group %d; waiting for complete reaping",(int)child);
  } else {
   status=errno>0?errno:EIO;
   logmessage("Storage","cannot terminate removable Optware worker group %d (status=%d); retaining restart barrier",(int)child,status);
  }
 } else if(!storage_optware_revoke_group_signal_sent &&
           worker_presence==STORAGE_OPTWARE_STOP_ABSENT &&
           !storage_optware_revoke_unpinned_logged) {
  storage_optware_revoke_unpinned_logged=1;
  logmessage("Storage","removable Optware worker %d was reaped before its group could be signaled; waiting for the unowned group to disappear",(int)child);
 }

 group_presence=storage_optware_revoke_group_presence(child);
 /*
  * If the owned direct child unexpectedly left its original process group,
  * its PID is still safe to signal while waitpid confirms it is our child.
  */
 if(worker_presence==STORAGE_OPTWARE_STOP_RUNNING &&
    group_presence==STORAGE_OPTWARE_STOP_ABSENT &&
    !storage_optware_revoke_worker_signal_sent) {
  errno=0;
  if(kill(child,SIGKILL)==0 || errno==ESRCH)
   storage_optware_revoke_worker_signal_sent=1;
  else {
   status=errno>0?errno:EIO;
   logmessage("Storage","cannot terminate removable Optware worker %d outside its original group (status=%d)",(int)child,status);
  }
 }
 if(storage_optware_revoke_group_signal_sent ||
    worker_presence==STORAGE_OPTWARE_STOP_ABSENT) {
  close_status=storage_optware_revoke_close_fd(&storage_optware_revoke_control_fd);
  if(close_status!=0)
   logmessage("Storage","Optware revoke control-pipe close reported status=%d",close_status);
  close_status=storage_optware_revoke_close_fd(&storage_optware_revoke_result_fd);
  if(close_status!=0)
   logmessage("Storage","Optware revoke result-pipe close reported status=%d",close_status);
 }

 if(storage_optware_revoke_cleanup_quiesced(
       worker_presence==STORAGE_OPTWARE_STOP_ABSENT,
       group_presence==STORAGE_OPTWARE_STOP_ABSENT)) {
  if(storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)!=0) {
   status=errno>0?errno:EIO;
   logmessage("Storage","cannot restore SIGCHLD mask after Optware process-group cleanup (status=%d)",status);
   init_schedule_alarm_earliest(1U);
   return status;
  }
  storage_optware_revoke_pid=-1;
  storage_optware_revoke_group_ready=0;
  storage_optware_revoke_deadline=0;
  storage_optware_revoke_cleanup_pending=0;
  storage_optware_revoke_group_signal_sent=0;
  storage_optware_revoke_worker_signal_sent=0;
  storage_optware_revoke_unpinned_logged=0;
  if(storage_optware_revoke_cleanup_complete(1,1,
       storage_optware_revoke_cleanup_status)) {
   storage_optware_started=0;
   storage_optware_revoke_complete=1;
   storage_optware_revoke_contained=1;
   storage_optware_revoke_retry_at=0;
   storage_optware_revoke_cleanup_status=0;
   logmessage("Storage","removable Optware service hooks stopped and worker group fully reaped after firewall authorization revocation");
   /*
    * The firewall refresh which queued this worker deliberately stayed
    * UNVERIFIED. Reconcile only after the process group and stop hooks are
    * confirmed complete; another Optware revoke group may still be pending.
    */
   (void)services_reconcile_protected_listener_boot_mode();
   init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);
   return 0;
  }
  result_status=storage_optware_revoke_cleanup_status;
  storage_optware_revoke_cleanup_status=0;
  if(result_status==0) result_status=EIO;
  if(storage_optware_revoke_attempts<STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS) {
   storage_optware_revoke_retry_at=uptime()+STORAGE_OPTWARE_REVOKE_RETRY_SECONDS;
   logmessage("Storage","Optware revoke hooks failed after process-group cleanup (status=%d); retry %u/%u scheduled",result_status,storage_optware_revoke_attempts,STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS);
  } else {
   logmessage("Storage","Optware revoke hooks failed after process-group cleanup (status=%d); retry budget exhausted, startup blocked",result_status);
  }
  init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);
  return result_status;
 }

 if(storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)!=0) {
  int restore_status=errno>0?errno:EIO;
  if(status==0) status=restore_status;
  logmessage("Storage","cannot restore SIGCHLD mask while waiting for Optware process-group cleanup (status=%d)",restore_status);
 }
 if(worker_presence==STORAGE_OPTWARE_STOP_UNKNOWN ||
    group_presence==STORAGE_OPTWARE_STOP_UNKNOWN) {
  if(status==0) status=EIO;
  logmessage("Storage","removable Optware process-group cleanup remains unknown; startup stays blocked (worker=%d group=%d)",worker_presence,group_presence);
 }
 if(status==0) status=EBUSY;
 init_schedule_alarm_earliest(1U);
 return status;
}

int storage_optware_firewall_revoke_status(void)
{
 int stop_required=storage_optware_revoke_pending ||
   storage_optware_revoke_pid>0 || storage_optware_revoke_cleanup_pending ||
   storage_optware_revoke_result_fd>=0 || storage_optware_revoke_control_fd>=0;
 int stop_complete=storage_optware_revoke_contained &&
   storage_optware_revoke_pid<=0 && !storage_optware_revoke_cleanup_pending &&
   storage_optware_revoke_result_fd<0 && storage_optware_revoke_control_fd<0;
 int status=storage_optware_revoke_listener_stop_status(
   stop_required,stop_complete);

 if(status!=0) errno=status;
 return status;
}

int request_storage_optware_firewall_revoke(void)
{
 if(storage_optware_revoke_contained)
  return storage_optware_revoke_listener_stop_status(1,1);
 if(storage_optware_revoke_pending) {
  errno=EBUSY;
  return storage_optware_revoke_listener_stop_status(1,0);
 }
 if(!storage_optware_revoke_pending) {
  storage_optware_revoke_restart_pending=storage_optware_started ||
    storage_optware_result_fd>=0 || storage_optware_start_ack_pending;
  if(!storage_optware_revoke_restart_pending) return 0;
  storage_optware_revoke_pending=1;
  storage_optware_revoke_complete=0;
  storage_optware_revoke_attempts=0;
  storage_optware_revoke_retry_at=0;
  storage_optware_revoke_cleanup_pending=0;
  storage_optware_revoke_cleanup_status=0;
  storage_optware_revoke_group_signal_sent=0;
  storage_optware_revoke_worker_signal_sent=0;
  storage_optware_revoke_unpinned_logged=0;
  logmessage("Storage","queuing deferred removable Optware stop after protected-listener authorization was revoked");
 }
 init_schedule_alarm_earliest(1U);
 errno=EBUSY;
 return storage_optware_revoke_listener_stop_status(1,0);
}

static void storage_optware_revoke_retry(void)
{
 int auth_status,start_result,read_status;
 unsigned char child_result;
 ssize_t bytes;
 unsigned int interruptions=0,delay;
 long now;
 if(!storage_optware_revoke_pending) return;
 if(storage_optware_revoke_contained)
  (void)services_reconcile_protected_listener_boot_mode();
 auth_status=services_protected_listener_start_status("removable-storage Optware services");
 if(storage_optware_revoke_cleanup_pending) {
  (void)storage_optware_revoke_finish(storage_optware_revoke_cleanup_status);
  if(!storage_optware_revoke_cleanup_pending &&
     storage_optware_revoke_complete && auth_status==0)
   (void)storage_optware_revoke_publish_restart();
  return;
 }
 if(storage_optware_revoke_pid>0) {
  do { bytes=read(storage_optware_revoke_result_fd,&child_result,sizeof(child_result)); }
  while(bytes<0 && rc_io_retry_on_eintr(errno,&interruptions));
  if(bytes==1) {
   (void)storage_optware_revoke_finish(child_result==0?0:EIO);
   if(!storage_optware_revoke_cleanup_pending &&
      storage_optware_revoke_complete && auth_status==0)
    (void)storage_optware_revoke_publish_restart();
   return;
  }
  if(bytes<0) {
   read_status=errno>0?errno:EIO;
   if(read_status!=EAGAIN && read_status!=EWOULDBLOCK && read_status!=EINTR) {
    (void)storage_optware_revoke_finish(read_status);
    if(!storage_optware_revoke_cleanup_pending &&
       storage_optware_revoke_complete && auth_status==0)
     (void)storage_optware_revoke_publish_restart();
    return;
   }
  } else if(bytes==0) {
   (void)storage_optware_revoke_finish(EIO);
   if(!storage_optware_revoke_cleanup_pending &&
      storage_optware_revoke_complete && auth_status==0)
    (void)storage_optware_revoke_publish_restart();
   return;
  }
  now=uptime();
  if(storage_optware_revoke_timed_out(now,storage_optware_revoke_deadline)) {
   logmessage("Storage","Optware stop hooks exceeded %u seconds; terminating private process group",STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS);
   (void)storage_optware_revoke_finish(ETIMEDOUT);
   if(!storage_optware_revoke_cleanup_pending &&
      storage_optware_revoke_complete && auth_status==0)
    (void)storage_optware_revoke_publish_restart();
   return;
  }
  init_schedule_alarm_earliest(1U);
  return;
 }
 if(storage_optware_revoke_resume_allowed(
     storage_optware_revoke_restart_pending,auth_status,
     storage_optware_revoke_pid>0,storage_optware_revoke_complete)) {
  now=uptime();
  if(storage_optware_revoke_retry_wait_required(
       now,storage_optware_revoke_retry_at)) {
   delay=now>=0?
    (unsigned int)(storage_optware_revoke_retry_at-now):
    STORAGE_OPTWARE_REVOKE_RETRY_SECONDS;
   init_schedule_alarm_earliest(delay);
   return;
  }
  (void)storage_optware_revoke_publish_restart();
  return;
 }
 if(!storage_optware_revoke_restart_pending) return;
 /*
  * A successful stop and an exhausted retry budget both still require
  * periodic authorization checks. Without this wakeup a later firewall
  * grant would leave Optware stopped until an unrelated hotplug event.
  */
 if(storage_optware_revoke_complete ||
    !storage_optware_revoke_retry_allowed(storage_optware_revoke_pending,storage_optware_revoke_attempts)) {
  if(storage_optware_revoke_authorization_poll_required(
       storage_optware_revoke_pending,storage_optware_revoke_restart_pending,
       auth_status))
   init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);
  return;
 }
 /* Wait for an outstanding opt-start worker before entering the lifecycle lock. */
 if(storage_optware_result_fd>=0) {
  start_result=storage_optware_start_result_read();
  if(start_result==STORAGE_OPTWARE_START_CHILD_RUNNING ||
     start_result==STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
   init_schedule_alarm_earliest(1U);
   return;
  }
  storage_optware_started=1;
  if(start_result==STORAGE_OPTWARE_START_CHILD_SUCCESS)
   storage_optware_start_ack_pending=1;
 }
 now=uptime();
 if(storage_optware_revoke_retry_at>now) {
  delay=(unsigned int)(storage_optware_revoke_retry_at-now);
  init_schedule_alarm_earliest(delay);
  return;
 }
 if(storage_optware_revoke_start_allowed(storage_optware_revoke_pending,
       storage_optware_revoke_pid>0,storage_optware_revoke_complete,
       storage_optware_revoke_attempts,now,storage_optware_revoke_retry_at)) {
  start_result=storage_optware_revoke_start_worker();
  if(start_result!=0) {
   logmessage("Storage","cannot launch removable Optware revoke worker (status=%d, attempt=%u/%u)",
      start_result,storage_optware_revoke_attempts,STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS);
   storage_optware_revoke_retry_at=uptime()+STORAGE_OPTWARE_REVOKE_RETRY_SECONDS;
   /* Also recheck authorization when this was the final launch attempt. */
   init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);
  }
 }
}


static int create_mp_link_status(char *search_dir, char *link_path,
				 int force_first_valid);
static int storage_rollback_stor_apps_after_stop_failure(
	const char *operation, int stop_status, int *retry_storage_start);
static int storage_queue_rollback_start_retry(const char *operation,
					      int *saved_errno);

static int
is_valid_storage_device(const char *devname)
{
#if defined (USE_MMC_SUPPORT)
	return storage_hotplug_device_path_is_valid(devname, 1);
#else
	return storage_hotplug_device_path_is_valid(devname, 0);
#endif
}

/*
 * A failed mount inventory must never be confused with an empty one.
 * Dependent services stay stopped until /proc/mounts can be read reliably.
 */
static int
storage_has_mounted_devices(const char *operation)
{
	int mount_count;
	int mount_errno;

	errno = 0;
	mount_count = count_stor_mountpoint();
	if (!storage_mount_inventory_is_complete(mount_count)) {
		mount_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot determine mounted storage from %s while %s; refusing storage-dependent service start (errno=%d)",
			   PROC_MOUNTS_FILE, operation, mount_errno);
		rc_service_lifecycle_restore_errno(mount_errno);
		return -1;
	}

	return storage_mount_inventory_has_mounts(mount_count) ? 1 : 0;
}

/*
 * A failed /proc scan is UNKNOWN, not proof that a storage-backed daemon
 * disappeared. Preserve this distinction across eject and restart decisions.
 */
static enum process_presence
storage_daemon_presence(const char *daemon, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error;

	if (!daemon || !*daemon) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	presence = process_inventory_scan(daemon, &snapshot);
	saved_error = snapshot.error > 0 ? snapshot.error : EIO;
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = saved_error;
	return presence;
}

#if defined (APP_FIREFLY)
/*
 * The shared inventory matches comm/argv, which are caller-controlled. Bind
 * Firefly lifecycle decisions to the installed executable inode too.
 */
static enum process_presence
storage_firefly_daemon_presence(int *scan_error)
{
    const char *daemon_path = "/usr/bin/mt-daapd";
    struct process_snapshot snapshot;
    struct stat daemon_status, process_status;
    enum process_presence state;
    size_t i;
    int error = 0;
    int matched = 0;

    state = process_inventory_scan("mt-daapd", &snapshot);
    if (state == PROCESS_PRESENCE_ABSENT) {
        process_snapshot_release(&snapshot);
        if (scan_error)
            *scan_error = 0;
        errno = 0;
        return PROCESS_PRESENCE_ABSENT;
    }
    if (state != PROCESS_PRESENCE_RUNNING) {
        error = snapshot.error > 0 ? snapshot.error : EIO;
        goto unknown;
    }
    if (stat(daemon_path, &daemon_status) != 0) {
        error = errno ? errno : EIO;
        goto unknown;
    }
    if (!S_ISREG(daemon_status.st_mode)) {
        error = EPROTO;
        goto unknown;
    }

    for (i = 0; i < snapshot.count; i++) {
        char process_exe[64];
        int path_length;
        int executable_match;

        state = process_identity_validate("mt-daapd", &snapshot.items[i]);
        if (state == PROCESS_PRESENCE_ABSENT)
            continue;
        if (state != PROCESS_PRESENCE_RUNNING) {
            error = errno ? errno : EIO;
            goto unknown;
        }
        path_length = snprintf(process_exe, sizeof(process_exe),
                               "/proc/%ld/exe", (long)snapshot.items[i].pid);
        if (path_length < 0 || path_length >= (int)sizeof(process_exe)) {
            error = ENAMETOOLONG;
            goto unknown;
        }
        if (stat(process_exe, &process_status) != 0) {
            int stat_error = errno ? errno : EIO;
            state = process_identity_validate("mt-daapd", &snapshot.items[i]);
            if (state == PROCESS_PRESENCE_ABSENT)
                continue;
            error = state == PROCESS_PRESENCE_UNKNOWN ?
                (errno ? errno : EIO) : stat_error;
            goto unknown;
        }

        executable_match = firefly_process_executable_identity_matches(
            &daemon_status, &process_status);
        if (executable_match != 1) {
            int match_error = errno ? errno : ESTALE;
            state = process_identity_validate("mt-daapd", &snapshot.items[i]);
            if (state == PROCESS_PRESENCE_ABSENT)
                continue;
            error = state == PROCESS_PRESENCE_UNKNOWN ?
                (errno ? errno : EIO) : match_error;
            goto unknown;
        }

        /* Recheck the PID generation after resolving /proc/PID/exe. */
        state = process_identity_validate("mt-daapd", &snapshot.items[i]);
        if (state == PROCESS_PRESENCE_ABSENT)
            continue;
        if (state != PROCESS_PRESENCE_RUNNING) {
            error = errno ? errno : EIO;
            goto unknown;
        }
        if (stat(process_exe, &process_status) != 0) {
            error = errno ? errno : EIO;
            goto unknown;
        }
        executable_match = firefly_process_executable_identity_matches(
            &daemon_status, &process_status);
        if (executable_match != 1) {
            error = errno ? errno : ESTALE;
            goto unknown;
        }
        matched = 1;
    }

    process_snapshot_release(&snapshot);
    if (scan_error)
        *scan_error = 0;
    errno = 0;
    return matched ? PROCESS_PRESENCE_RUNNING : PROCESS_PRESENCE_ABSENT;

unknown:
    process_snapshot_release(&snapshot);
    if (error <= 0)
        error = EIO;
    if (scan_error)
        *scan_error = error;
    errno = error;
    return PROCESS_PRESENCE_UNKNOWN;
}

/* Firefly -k validates its PID-file owner executable and start time. */
static int
storage_wait_for_firefly_daemon_absence(void)
{
    unsigned int attempt;

    for (attempt = 0; attempt < 50U; attempt++) {
        enum process_presence presence =
            storage_firefly_daemon_presence(NULL);
        if (presence == PROCESS_PRESENCE_ABSENT)
            return 0;
        if (presence != PROCESS_PRESENCE_RUNNING) {
            if (errno <= 0)
                errno = EIO;
            return -1;
        }
        if (attempt + 1U < 50U &&
            service_wait_microseconds(100000U) != 0) {
            if (errno <= 0)
                errno = EIO;
            return -1;
        }
    }
    errno = ETIMEDOUT;
    return -1;
}
#endif

/*
 * Launcher exit status and daemon presence are separate postconditions:
 * scripts may fail, and a successful launcher can exit before/without a
 * daemon being visible. Report both rather than silently accepting either.
 */
#if defined (APP_MINIDLNA) || defined (APP_FIREFLY) || defined (APP_TRMD) || defined (APP_ARIA)
static int
storage_log_daemon_start_result(const char *apps_name, int launch_status,
				enum process_presence process_state,
				int process_error)
{
	int status = launch_status;
	int process_status;

	if (launch_status != 0)
		logmessage(apps_name, "launch command failed (status=%d)", launch_status);

	if (process_state == PROCESS_PRESENCE_RUNNING) {
		if (launch_status == 0)
			logmessage(apps_name, "daemon is started");
		else
			logmessage(apps_name, "daemon appeared despite a failed launch command; rolling back fresh start");
	} else if (process_state == PROCESS_PRESENCE_ABSENT) {
		logmessage(apps_name, "daemon is absent in post-launch process inventory");
		status = rc_first_service_start_status(status, ENOENT);
	} else {
		process_status = process_error > 0 ? process_error : EIO;
		logmessage(apps_name, "cannot verify daemon startup (scan error=%d)",
			   process_status);
		status = rc_first_service_start_status(status, process_status);
	}

	return status;
}
#endif

#if defined (APP_FTPD) || defined (APP_MINIDLNA) || defined (APP_FIREFLY)
static int
storage_daemon_wait_is_running(void *context, const char *daemon)
{
	(void)context;
#if defined (APP_FIREFLY)
	if (daemon && !strcmp(daemon, "mt-daapd"))
		return storage_firefly_daemon_presence(NULL);
#endif
	return storage_daemon_presence(daemon, NULL);
}

static int
storage_daemon_wait_sleep_us(void *context, unsigned int microseconds)
{
	(void)context;
	return service_wait_microseconds(microseconds);
}

static int
storage_wait_for_daemon(const char *daemon)
{
	static const struct service_daemon_wait_ops ops = {
		storage_daemon_wait_is_running,
		storage_daemon_wait_sleep_us
	};

	return service_daemon_wait_for_stable_presence(daemon, 30, &ops, NULL);
}
#endif

#if defined (APP_FTPD)
int
is_ftp_run(void)
{
	return storage_daemon_presence("vsftpd", NULL);
}

static int
stop_ftp_locked(int *final_presence)
{
	char* svcs[] = { "vsftpd", NULL };
	int status, final_state, stop_errno, probe_errno, result, failure_errno;

	errno = 0;
	status = kill_services(svcs, 3, 1);
	stop_errno = rc_service_stop_failure_errno(status, errno);
	errno = 0;
	final_state = is_ftp_run();
	probe_errno = errno;
	if (final_presence)
		*final_presence = final_state;

	result = ftp_stop_status_result(status, final_state);
	if (result != 0) {
		failure_errno = storage_service_stop_failure_errno(status, stop_errno,
						  final_state, probe_errno);
		logmessage("FTP server",
			   "vsftpd stop incomplete (command status=%d, final state=%d, errno=%d)",
			   status, final_state, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return result;
	}
	return 0;
}

static int
ftp_rollback_stop(void *context)
{
	(void)context;
	return stop_ftp_locked(NULL);
}

static enum process_presence
ftp_rollback_scan(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	(void)context;
	memset(&snapshot, 0, sizeof(snapshot));
	presence = process_inventory_scan("vsftpd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
ftp_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

/* Only a fresh failed start is eligible for rollback; RUNNING was
 * rejected before launch and existing daemons are never torn down here. */
static void
ftp_rollback_failed_start(int start_errno, const char *operation)
{
	int stop_status = 0;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;

	(void)detached_daemon_start_rollback_with_grace_ops(
		-1, start_errno, ftp_rollback_stop, ftp_rollback_scan,
		ftp_rollback_wait, NULL, 1U, 3U, &stop_status, &presence,
		&scan_error);
	if (ftp_failed_start_may_leave_daemon(presence)) {
		logmessage("FTP server",
			   "vsftpd may remain active after failed %s (rollback_status=%d, state=%d, scan_error=%d)",
			   operation, stop_status, presence, scan_error);
	} else if (stop_status != 0) {
		logmessage("FTP server",
			   "vsftpd is absent after failed %s rollback but stop reported status=%d",
			   operation, stop_status);
	}
	errno = start_errno > 0 ? start_errno : EIO;
}

int
stop_ftp(void)
{
	int storage_lock, status, final_presence;
	int firewall_status = 0, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("FTP server", "cannot acquire storage operation lock; refusing standalone FTP stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = stop_ftp_locked(&final_presence);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	if (ftp_stop_should_reconcile_firewall(final_presence)) {
		errno = 0;
		firewall_status = control_ftp_fw();
		if (firewall_status != 0) {
			if (status_errno == 0)
				status_errno = rc_service_start_failure_errno(firewall_status, errno);
			logmessage("FTP server", "firewall/UPnP refresh failed after FTP stop (status=%d)",
				   firewall_status);
		}
	}
	status = rc_first_service_start_status(status, firewall_status);
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

/*
 * Runtime listener revocation already follows a firewall refresh. Stop FTP
 * under the same storage/eject lock, but do not recursively rebuild firewall
 * state from this containment callback.
 */
int
stop_ftp_for_firewall_revoke(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("FTP server",
			   "cannot acquire storage operation lock; refusing firewall-revoked FTP stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = stop_ftp_locked(NULL);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

static int
storage_read_integer_status(const char *name, int missing_value, int *value)
{
	char *text = NULL;
	int api_result, saved_errno;

	if (!name || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_get_checked(name, &text);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(api_result, saved_errno,
					    text, missing_value, value);
}

static int
storage_ack_event_marker_status(const char *name)
{
	int write_status, saved_errno;

	if (!name || !name[0])
		return EINVAL;
	errno = 0;
	write_status = nvram_set_int_temp(name, 0);
	saved_errno = errno;
	if (write_status == 0)
		return 0;
	if (saved_errno > 0)
		return saved_errno;
	return write_status > 0 ? write_status : EIO;
}

static int
storage_read_nvram_string(void *context, const char *name, char **value)
{
	(void)context;
	return nvram_get_checked(name, value);
}


static int
storage_read_transaction_nvram_string(void *context, const char *name,
				      char **value)
{
	if (!context || !name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
storage_read_string_status(const char *name, char *value, size_t value_size)
{
	int status;

	status = rc_wan_nvram_copy_value(storage_read_nvram_string, NULL,
					 name, value, value_size);
	if (status != 0)
		errno = status;
	return status;
}


static int
storage_read_transaction_integer_status(struct nvram_transaction *transaction,
					const char *name, int missing_value,
					int *value)
{
	char *text = NULL;
	int api_result, saved_errno;

	if (!transaction || !name || !value) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &text);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(api_result, saved_errno,
					    text, missing_value, value);
}


static int
storage_read_transaction_string_status(struct nvram_transaction *transaction,
				       const char *name, char *value,
				       size_t value_size)
{
	int status;

	if (!transaction || !name || !value || value_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}
	status = rc_wan_nvram_copy_value(storage_read_transaction_nvram_string,
					 transaction, name, value, value_size);
	if (status != 0)
		errno = status;
	return status;
}



static int
storage_service_enabled_status(const char *key, const char *service,
			       int *enabled)
{
	char configured_value[NVRAM_MAX_VALUE_LEN + 1] = {0};
	int read_status, status;

	if (!enabled)
		return EINVAL;
	*enabled = 0;

	read_status = storage_read_string_status(
		key, configured_value, sizeof(configured_value));
	status = storage_service_enable_value_status(
		read_status, configured_value, enabled);
	if (status != 0) {
		logmessage(service,
			   "cannot read service enable setting %s; refusing startup (status=%d)",
			   key ? key : "(null)", status);
		return status;
	}

	return 0;
}


int
write_vsftpd_conf(void)
{
	FILE *fp = NULL;
	struct nvram_transaction transaction;
	struct ftp_config_file_stage staged;
	char banner_product_value[NVRAM_MAX_VALUE_LEN + 1] = {0};
	int i_maxuser = 0, max_user_value = 0;
	int ftp_mode_value = 0, ftp_log_value = 0;
	int ftp_anon_rate_value = 0, ftp_anon_rate = 0;
	int ftp_min_value = 50000, ftp_max_value = 50100;
	int ftp_min_port = 50000, ftp_max_port = 50100;
	int max_user_status, ftp_mode_status, ftp_log_status;
	int ftp_min_status, ftp_max_status, ftp_passive_port_status;
	int config_status, saved_errno, i_ftp_mode, ftp_anon_rate_status;
	int banner_product_status, transaction_end_status, transaction_end_errno;
#if defined (USE_IPV6)
	char ipv6_service_value[NVRAM_MAX_VALUE_LEN + 1] = {0};
	int ipv6_type, ipv6_type_status, ipv6_service_status;
#endif
	const char *banner_product;

	memset(&staged, 0, sizeof(staged));
	staged.directory_fd = -1;
	memset(&transaction, 0, sizeof(transaction));
	transaction.lock_fd = -1;
	if (nvram_transaction_begin(&transaction) != 0) {
		saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		return -1;
	}

	/*
	 * vsftpd.conf is one publication. Read every setting from one NVRAM
	 * generation so concurrent profile updates cannot create a mixed
	 * configuration assembled from unrelated reads.
	 */
	ftp_mode_status = storage_read_transaction_integer_status(
		&transaction, "st_ftp_mode", 0, &ftp_mode_value);
	i_ftp_mode = ftp_share_mode_normalize(ftp_mode_value);
	ftp_log_status = storage_read_transaction_integer_status(
		&transaction, "st_ftp_log", 0, &ftp_log_value);
	ftp_anon_rate_status = 0;
	if (ftp_transfer_rate_setting_required(i_ftp_mode)) {
		ftp_anon_rate_status = storage_read_transaction_integer_status(
			&transaction, "st_ftp_anmr", 0, &ftp_anon_rate_value);
		ftp_anon_rate_status = ftp_transfer_rate_value_status(
			ftp_anon_rate_status, ftp_anon_rate_value, 10000, &ftp_anon_rate);
	}
	max_user_status = storage_read_transaction_integer_status(
		&transaction, "st_max_user", 0, &max_user_value);
	max_user_status = service_connection_limit_value_status(
		max_user_status, max_user_value, MAX_CLIENTS_NUM, &i_maxuser);
	ftp_min_status = storage_read_transaction_integer_status(
		&transaction, "st_ftp_pmin", 50000, &ftp_min_value);
	ftp_max_status = storage_read_transaction_integer_status(
		&transaction, "st_ftp_pmax", 50100, &ftp_max_value);
	ftp_passive_port_status = ftp_passive_port_range_status(
		ftp_min_status, ftp_min_value, ftp_max_status, ftp_max_value,
		&ftp_min_port, &ftp_max_port);
	banner_product_status = storage_read_transaction_string_status(
		&transaction, "productid", banner_product_value,
		sizeof(banner_product_value));
#if defined (USE_IPV6)
	ipv6_service_status = storage_read_transaction_string_status(
		&transaction, "ip6_service", ipv6_service_value,
		sizeof(ipv6_service_value));
#endif

	config_status = ftp_mode_status != 0 ? ftp_mode_status :
		ftp_log_status != 0 ? ftp_log_status :
		max_user_status != 0 ? max_user_status :
		ftp_passive_port_status != 0 ? ftp_passive_port_status :
		ftp_anon_rate_status != 0 ? ftp_anon_rate_status :
#if defined (USE_IPV6)
		ipv6_service_status;
#else
		0;
#endif

	/* Release the shared snapshot before doing filesystem publication work. */
	errno = 0;
	transaction_end_status = nvram_transaction_end(&transaction);
	transaction_end_errno = errno;
	if (config_status == 0 && transaction_end_status != 0)
		config_status = transaction_end_errno > 0 ? transaction_end_errno : EIO;

	if (config_status != 0) {
		saved_errno = config_status > 0 ? config_status : EIO;
		logmessage("FTP server",
			   "cannot read FTP configuration; preserving active configuration (errno %d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

#if defined (USE_IPV6)
	ipv6_type_status = ipv6_service_type_parse_value_status(
		ipv6_service_value, IPV6_DISABLED, IPV6_NATIVE_STATIC, &ipv6_type);
	if (ipv6_type_status != 0) {
		saved_errno = ipv6_type_status > 0 ? ipv6_type_status : EIO;
		logmessage("FTP server",
			   "cannot determine IPv6 listener mode; preserving active configuration (status=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
#endif

	if (ftp_config_file_open("/etc/vsftpd.conf", &staged, &fp) != 0) {
		saved_errno = errno ? errno : EIO;
		if (staged.directory_fd >= 0 &&
		    ftp_config_file_remove(&staged) != 0)
			logmessage("FTP server",
				   "cannot remove failed staging file '%s' (errno=%d)",
				   staged.stage_name, errno ? errno : EIO);
		errno = saved_errno;
		return -1;
	}

	banner_product = banner_product_value;
	if (banner_product_status != 0 ||
	    !samba_conf_text_is_safe(banner_product) || !*banner_product)
		banner_product = "Padavan";

#if defined (USE_IPV6)
	if (ipv6_type != IPV6_DISABLED) {
		fprintf(fp, "listen_ipv6=%s\n", "YES");
		fprintf(fp, "listen=%s\n", "NO");
	} else
#endif
		fprintf(fp, "listen=%s\n", "YES");

	fprintf(fp, "background=%s\n", "YES");
	fprintf(fp, "connect_from_port_20=%s\n", "NO");
	fprintf(fp, "pasv_enable=%s\n", "YES");
	fprintf(fp, "pasv_min_port=%d\n", ftp_min_port);
	fprintf(fp, "pasv_max_port=%d\n", ftp_max_port);
	fprintf(fp, "use_sendfile=%s\n", "YES");
#if defined (SUPPORT_FTPD_SSL)
	fprintf(fp, "ssl_enable=%s\n", "NO");
#endif

	if (i_ftp_mode == 1 || i_ftp_mode == 3) {
		fprintf(fp, "local_enable=%s\n", "NO");
		fprintf(fp, "anonymous_enable=%s\n", "YES");
		if (i_ftp_mode == 1){
			fprintf(fp, "anon_upload_enable=%s\n", "YES");
			fprintf(fp, "anon_mkdir_write_enable=%s\n", "YES");
			fprintf(fp, "anon_other_write_enable=%s\n", "YES");
			fprintf(fp, "anon_umask=%s\n", "000");
		}
	} else {
		fprintf(fp, "local_enable=%s\n", "YES");
		fprintf(fp, "local_umask=%s\n", "000");
		fprintf(fp, "anonymous_enable=%s\n", (i_ftp_mode == 2) ? "NO" : "YES");
	}

	if (i_ftp_mode == 3 || i_ftp_mode == 4)
		fprintf(fp, "anon_max_rate=%u\n", (unsigned int)ftp_anon_rate * 1024U);

	/* Do not run vsftpd unprivileged workers as root. */
	fprintf(fp, "nopriv_user=%s\n", "nobody");
	fprintf(fp, "write_enable=%s\n", "YES");
	fprintf(fp, "chroot_local_user=%s\n", "YES");
	fprintf(fp, "allow_writable_root=%s\n", "YES");
	fprintf(fp, "check_shell=%s\n", "NO");
	fprintf(fp, "xferlog_enable=%s\n", "NO");
	fprintf(fp, "syslog_enable=%s\n", (ftp_log_value == 0) ? "NO" : "YES");
	fprintf(fp, "force_dot_files=%s\n", "YES");
	fprintf(fp, "dirmessage_enable=%s\n", "YES");
	fprintf(fp, "hide_ids=%s\n", "YES");
	fprintf(fp, "utf8=%s\n", "YES");
	fprintf(fp, "idle_session_timeout=%d\n", 600);

	fprintf(fp, "max_clients=%d\n", i_maxuser);
	fprintf(fp, "max_per_ip=%d\n", i_maxuser);
	fprintf(fp, "ftpd_banner=Welcome to %s FTP service.\n", banner_product);

	if (ftp_config_file_publish(&fp, &staged) != 0) {
		saved_errno = errno ? errno : EIO;
		if (staged.directory_fd >= 0 &&
		    ftp_config_file_remove(&staged) != 0)
			logmessage("FTP server",
				   "cannot remove failed staging file '%s' (errno=%d)",
				   staged.stage_name, errno ? errno : EIO);
		errno = saved_errno;
		return -1;
	}

	return 0;
}
static int
ftp_wait_for_daemon(const char *daemon)
{
	return storage_wait_for_daemon(daemon);
}

static int
ftp_read_enabled_status(int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, read_status, status;
	int parsed = 1;

	if (!enabled) {
		errno = EINVAL;
		return -1;
	}
	*enabled = 0;
	errno = 0;
	api_result = nvram_get_checked("enable_ftp", &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_int_status(api_result, saved_errno,
						   value, 1, &parsed);
	status = ftp_enable_value_status(read_status, parsed, enabled);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}


static int
run_ftp_with_enable_state(int *started, int ftp_enabled)
{
	int saved_errno, command_status;
	int process_state;
	int start_errno;

	if (started)
		*started = 0;

	if (!ftp_enabled)
		return 0;

	/*
	 * vsftpd standalone mode binds INADDR_ANY/IPv6-any unless a listen
	 * address is configured. Serialize the authorization check with storage
	 * removal and firewall-revocation teardown before inspecting or launching
	 * the daemon.
	 */
	if (services_protected_listener_start_status("FTP server") != 0)
		return -1;

	process_state = is_ftp_run();
	if (process_state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		saved_errno = errno ? errno : EIO;
		logmessage("FTP server", "startup skipped because daemon presence is unknown (errno %d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	if (write_vsftpd_conf() != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("FTP server", "configuration publication failed; startup skipped (errno %d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	command_status = eval("/sbin/vsftpd");
	if (command_status != 0) {
		start_errno = errno ? errno : EIO;
		logmessage("FTP server", "vsftpd start command failed (status %d)", command_status);
		ftp_rollback_failed_start(start_errno, "start");
		return -1;
	}
	if (ftp_wait_for_daemon("vsftpd") != 0) {
		start_errno = errno ? errno : ETIMEDOUT;
		logmessage("FTP server", "vsftpd did not remain running after startup (errno %d)",
			   start_errno);
		ftp_rollback_failed_start(start_errno, "start");
		return -1;
	}

	if (started)
		*started = 1;
	logmessage("FTP server", "daemon is started");
	return 0;
}

static int
run_ftp_with_start_state(int *started)
{
	int ftp_enabled;
	int saved_errno;

	if (started)
		*started = 0;
	if (ftp_read_enabled_status(&ftp_enabled) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("FTP server",
			   "cannot determine FTP enable state; refusing startup (errno %d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	return run_ftp_with_enable_state(started, ftp_enabled);
}

int
run_ftp(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("FTP server",
			   "cannot acquire storage operation lock; refusing standalone FTP start");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = run_ftp_with_start_state(NULL);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

int
control_ftp_fw(void)
{
	int final_presence, probe_errno, state_status;

	/*
	 * This is a second sample after stop_ftp_locked(). A daemon may respawn
	 * between the stop result and this firewall/UPnP refresh; UNKNOWN must
	 * likewise fail closed. Neither state may be reported as a successful
	 * stop merely because the broad refresh was skipped.
	 */
	errno = 0;
	final_presence = is_ftp_run();
	probe_errno = errno;
	if (ftp_stop_should_reconcile_firewall(final_presence))
		return restart_firewall();

	state_status = ftp_stop_firewall_state_status(final_presence, probe_errno);
	errno = state_status;
	logmessage("FTP server",
		   "cannot safely refresh firewall/UPnP after stop (process_state=%d, errno=%d)",
		   final_presence, errno);
	return -1;
}

int
restart_ftpd(void)
{
	int storage_lock, final_presence;
	int stop_status, mount_status = 0, start_status = 0, restart_status = -1;
	int firewall_status = 0, ftp_enabled, restart_presence, restart_probe_errno;
	int mount_errno = 0, preflight_status, restart_errno = 0;

	/* Serialize stop/inventory/start with hotplug and safe storage removal. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("FTP server", "cannot acquire storage operation lock; refusing FTP restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	if (ftp_read_enabled_status(&ftp_enabled) != 0) {
		restart_errno = errno > 0 ? errno : EIO;
		logmessage("FTP server",
			   "cannot determine FTP enable state; refusing restart before daemon stop (errno %d)",
			   restart_errno);
		goto out;
	}

	/*
	 * Do not stop a healthy FTP daemon if mounted-storage inventory is
	 * unavailable. Explicitly disabled FTP needs no storage probe to stop.
	 */
	if (ftp_enabled) {
		errno = 0;
		mount_status = storage_has_mounted_devices("restarting FTP");
		mount_errno = errno;
	}
	preflight_status = storage_service_restart_preflight_status(
		0, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		logmessage("FTP server",
			   "restart cannot verify mounted storage; preserving current daemon (status=%d)",
			   preflight_status);
		goto out;
	}

	stop_status = stop_ftp_locked(&final_presence);
	if (!ftp_restart_can_continue(stop_status, final_presence)) {
		restart_errno = errno > 0 ? errno : EIO;
		logmessage("FTP server",
			   "restart aborted because previous daemon absence is unconfirmed (stop_status=%d, state=%d)",
			   stop_status, final_presence);
		restart_status = stop_status != 0 ? stop_status : -1;
		goto out;
	}
	if (stop_status != 0)
		logmessage("FTP server",
			   "stop command reported status=%d, but process inventory confirms absence; continuing restart",
			   stop_status);

	if (mount_status > 0) {
		start_status = run_ftp_with_enable_state(NULL, ftp_enabled);
		if (start_status != 0) {
			int start_errno = rc_service_start_failure_errno(start_status, errno);

			if (restart_errno == 0)
				restart_errno = start_errno;
			logmessage("FTP server", "FTP restart failed (status=%d)",
				   start_status);
		}
	}

	/*
	 * The stop above proved the old daemon absent. After the restart attempt,
	 * refresh firewall/UPnP for either known final state: ABSENT removes stale
	 * rules, while RUNNING publishes rules for the replacement daemon.
	 * UNKNOWN is not permission to flush/rebuild global firewall state.
	 */
	errno = 0;
	restart_presence = is_ftp_run();
	restart_probe_errno = errno;
	if (ftp_restart_firewall_reconcile_needed(stop_status, restart_presence)) {
		firewall_status = restart_firewall();
		if (firewall_status != 0) {
			int firewall_errno = rc_service_start_failure_errno(
				firewall_status, errno);

			if (restart_errno == 0)
				restart_errno = firewall_errno;
			logmessage("FTP server", "firewall/UPnP refresh failed after FTP restart (status=%d)",
				   firewall_status);
		}
	} else {
		if (restart_presence == PROCESS_PRESENCE_UNKNOWN) {
			int probe_status = restart_probe_errno > 0 ?
				restart_probe_errno : EIO;

			if (restart_errno == 0)
				restart_errno = probe_status;
			logmessage("FTP server",
				   "cannot verify daemon after FTP restart; skipping firewall/UPnP refresh (status=%d)",
				   probe_status);
			start_status = rc_first_service_start_status(
				start_status, probe_status);
		} else {
			if (restart_errno == 0)
				restart_errno = EIO;
			logmessage("FTP server",
				   "skipping firewall/UPnP refresh because FTP stop was not confirmed (status=%d)",
				   stop_status);
			start_status = rc_first_service_start_status(
				start_status, EIO);
		}
	}

	restart_status = rc_first_service_start_status(start_status, firewall_status);
out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

#if defined (APP_SMBD)
static int
samba_service_account_is_safe(const char *name,
			      const char *router_username)
{
	return samba_acl_user_is_safe(name) &&
	       !router_account_name_is_reserved(name, router_username);
}

/*
 * Missing ACL records are an explicit deny; storage/read/parse failures are
 * not. Do not turn an incomplete ACL snapshot into a newly published config.
 */
static int
samba_read_acl_permission_status(const char *account,
                                 const char *mount_path,
                                 const char *folder, int *permission)
{
	int lookup_result, lookup_errno, status;

	if (!permission) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	lookup_result = get_permission(account, mount_path, folder, "cifs");
	lookup_errno = errno;
	status = samba_acl_permission_result_status(
		lookup_result, lookup_errno, permission);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

static int
samba_write_all(int fd, const char *data, size_t length)
{
	size_t offset = 0;
	unsigned int interruptions = 0;
	ssize_t written;

	while (offset < length) {
		written = write(fd, data + offset, length - offset);
		if (written < 0 && rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (written <= 0)
			return -1;
		rc_io_retry_progress(&interruptions);
		offset += (size_t)written;
	}

	return 0;
}


static pid_t
samba_smbpasswd_waitpid(pid_t child, int *status, int options, void *context)
{
	(void)context;
	return waitpid(child, status, options);
}

static int
samba_smbpasswd_kill(pid_t child, int signal_number, void *context)
{
	(void)context;
	return kill(child, signal_number);
}

static int
samba_smbpasswd_sigprocmask(int how, const sigset_t *set,
			    sigset_t *old_set, void *context)
{
	(void)context;
	return sigprocmask(how, set, old_set);
}

static int
samba_wait_smbpasswd_child(pid_t child, int *status)
{
	const struct samba_child_wait_ops ops = {
		samba_smbpasswd_waitpid,
		samba_smbpasswd_kill,
		samba_smbpasswd_sigprocmask
	};

	return samba_child_wait_for_exit(child, status, &ops, NULL);
}

/* Pass plaintext credentials only through a private unlinked stdin file. */
static int
samba_run_smbpasswd(const char *passdb_path, const char *username,
		    const char *password)
{
	char input_path[] = "/tmp/.smbpasswd-input.XXXXXX";
	char newline = '\n';
	int input_fd = -1, status, saved_errno, restore_errno;
	int child_mask_blocked = 0;
	pid_t child;
	sigset_t child_mask, old_mask;

	if (!samba_passdb_password_is_safe(password))
		return -1;

	input_fd = mkstemp(input_path);
	if (input_fd < 0)
		return -1;

	if (fchmod(input_fd, 0600) != 0 ||
	    samba_write_all(input_fd, password, strlen(password)) != 0 ||
	    samba_write_all(input_fd, &newline, 1) != 0 ||
	    samba_write_all(input_fd, password, strlen(password)) != 0 ||
	    samba_write_all(input_fd, &newline, 1) != 0 ||
	    lseek(input_fd, 0, SEEK_SET) < 0 ||
	    config_file_unlink_staged(input_path) != 0)
		goto failed;

	/*
	 * PID 1's SIGCHLD handler drains exited children. Block it before fork so
	 * the exact smbpasswd child cannot be consumed before our parent wait.
	 */
	if (sigemptyset(&child_mask) != 0 ||
	    sigaddset(&child_mask, SIGCHLD) != 0 ||
	    sigprocmask(SIG_BLOCK, &child_mask, &old_mask) != 0)
		goto failed;
	child_mask_blocked = 1;

	child = fork();
	if (child < 0)
		goto failed;

	if (child == 0) {
		/* Do not pass the parent's temporary SIGCHLD mask into smbpasswd. */
		if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0)
			_exit(126);
		if (input_fd != STDIN_FILENO) {
			if (dup2(input_fd, STDIN_FILENO) < 0)
				_exit(126);
			close(input_fd);
		}
#if defined (APP_SMBD36)
		if (passdb_path && *passdb_path)
			execl("/bin/smbpasswd", "smbpasswd", "-s", "-f",
			      passdb_path, username, (char *)NULL);
#else
		(void)passdb_path;
#endif
		execl("/bin/smbpasswd", "smbpasswd", "-s",
		      username, (char *)NULL);
		_exit(127);
	}

	close(input_fd);
	input_fd = -1;

	if (samba_wait_smbpasswd_child(child, &status) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		goto wait_failed;
	}

	if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		goto wait_failed;
	}
	child_mask_blocked = 0;

	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		errno = EIO;
		return -1;
	}

	return 0;

wait_failed:
	/*
	 * The exact child wait has completed or failed; restore the caller's
	 * prior mask before returning so pending PID 1 notifications are not
	 * stranded. Preserve the original wait/restore error for the caller.
	 */
	if (child_mask_blocked &&
	    sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		restore_errno = errno > 0 ? errno : EIO;
		if (sigismember(&old_mask, SIGCHLD) == 0 &&
		    sigprocmask(SIG_UNBLOCK, &child_mask, NULL) != 0)
			logmessage("Samba Server",
				   "cannot unblock SIGCHLD after smbpasswd wait failure (errno %d)",
				   errno > 0 ? errno : EIO);
		logmessage("Samba Server",
			   "cannot restore signal mask after smbpasswd wait failure (errno %d)",
			   restore_errno);
	}
	errno = saved_errno;
	return -1;

failed:
	saved_errno = errno > 0 ? errno : EIO;
	if (input_fd >= 0) {
		(void)close(input_fd);
		input_fd = -1;
	}
	if (config_file_unlink_staged(input_path) != 0) {
		int cleanup_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "unable to remove private smbpasswd stdin staging file (errno %d)",
			   cleanup_errno);
		saved_errno = cleanup_errno;
	}
	if (child_mask_blocked &&
	    sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		restore_errno = errno > 0 ? errno : EIO;
		if (sigismember(&old_mask, SIGCHLD) == 0 &&
		    sigprocmask(SIG_UNBLOCK, &child_mask, NULL) != 0)
			logmessage("Samba Server",
				   "cannot unblock SIGCHLD after smbpasswd launch failure (errno %d)",
				   errno > 0 ? errno : EIO);
		logmessage("Samba Server",
			   "cannot restore signal mask after smbpasswd launch failure (errno %d)",
			   restore_errno);
	}
	errno = saved_errno;
	return -1;
}

#if defined (APP_SMBD36)
static int
samba_remove_private_passdb(const char *staged_path)
{
	int saved_errno;

	if (config_file_unlink_staged(staged_path) == 0)
		return 0;
	saved_errno = errno > 0 ? errno : EIO;
	logmessage("Samba Server",
		   "unable to remove private passdb staging file %s (errno %d)",
		   staged_path ? staged_path : "(null)", saved_errno);
	rc_service_lifecycle_restore_errno(saved_errno);
	return -1;
}

static int
samba_prepare_private_passdb(char *staged_path, size_t staged_path_size)
{
	int fd, close_result, path_len;

	path_len = snprintf(staged_path, staged_path_size,
			    "/etc/samba/.smbpasswd.XXXXXX");
	if (path_len < 0 || (size_t)path_len >= staged_path_size)
		return -1;

	fd = mkstemp(staged_path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0600) != 0) {
		int saved_errno = errno ? errno : EIO;
		(void)close(fd);
		if (samba_remove_private_passdb(staged_path) != 0)
			saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		return -1;
	}
	close_result = close(fd);
	if (close_result != 0) {
		int saved_errno = errno ? errno : EIO;
		if (samba_remove_private_passdb(staged_path) != 0)
			saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		return -1;
	}

	return 0;
}

#endif

int
check_existed_share(const char *string, const char *config_path)
{
	FILE *tp;
	char target[258];
	int target_len, result;

	if (!string || !*string || !config_path || !*config_path)
		return -1;

	target_len = snprintf(target, sizeof(target), "[%s]", string);
	if (target_len < 0 || target_len >= (int)sizeof(target))
		return -1;

	tp = fopen(config_path, "r");
	if (!tp)
		return -1;

	result = samba_share_config_stream_has_section(tp, target);
	if (fclose(tp) != 0)
		result = -1;

	return result;
}

static int
samba_read_integer_status(const char *name, int missing_value, int *value)
{
	return storage_read_integer_status(name, missing_value, value);
}


static int
samba_read_boolean_status(const char *name, int missing_value, int *enabled)
{
	int value = 0;
	int read_status, status;

	if (!enabled)
		return EINVAL;
	*enabled = 0;
	read_status = samba_read_integer_status(name, missing_value, &value);
	status = samba_boolean_value_status(read_status, value, enabled);
	if (status != 0)
		errno = status;
	return status == 0 ? 0 : -1;
}


static int
samba_read_mode_status(int missing_value, int *mode)
{
	int status;

	if (!mode) {
		errno = EINVAL;
		return -1;
	}
	status = samba_read_integer_status("st_samba_mode", missing_value, mode);
	if (status != 0) {
		errno = status;
		return -1;
	}
	if (!samba_config_mode_is_valid(*mode)) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}


/* Configuration generation historically treats a missing mode as disabled. */
static int
samba_read_config_mode_status(int *mode)
{
	return samba_read_mode_status(0, mode);
}


/* Runtime startup historically treats missing global/mode flags as enabled. */
static int
samba_read_runtime_enabled_status(int *enabled)
{
	int enable_value = 1, mode_value = 1;
	int enable_read_status, mode_read_status = 0;
	int status;

	if (!enabled) {
		errno = EINVAL;
		return -1;
	}
	*enabled = 0;
	enable_read_status = samba_read_integer_status(
		"enable_samba", 1, &enable_value);
	if (enable_read_status == 0 && enable_value == 1)
		mode_read_status = samba_read_integer_status(
			"st_samba_mode", 1, &mode_value);

	status = samba_runtime_enabled_status(enable_read_status, enable_value,
					      mode_read_status, mode_value,
					      enabled);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}


static int
write_smb_conf_unlocked(const char *router_username,
                        char **snapshot_account_names,
                        int snapshot_account_count)
{
	FILE *fp = NULL;
	char staged_path[64];
	int i_maxuser = 0, i_maxuser_value = 0, i_maxuser_status;
	int i_smb_mode, result = 0, account_status, saved_errno = 0;
	int account_list_use_snapshot = 0;
	char local_router_username[128];
	const char *safe_router_username = router_username;
	disk_info_t *follow_disk, *disks_info = NULL;
	partition_info_t *follow_partition;

	account_status = samba_passdb_account_list_source_status(
		snapshot_account_names != NULL, snapshot_account_count,
		MAX_ACCOUNT_NUM, &account_list_use_snapshot);
	if (account_status != 0) {
		errno = account_status;
		return -1;
	}

	if (samba_read_config_mode_status(&i_smb_mode) != 0) {
		int mode_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot read a valid Samba share mode; preserving active configuration (errno %d)",
			   mode_error);
		errno = mode_error;
		return -1;
	}

	/*
	 * Private per-user shares must exclude the router's administrative account.
	 * run_samba() supplies its preflight snapshot; standalone callers acquire
	 * one checked copy before any staged configuration file is opened.
	 */
	if (i_smb_mode != 0 && i_smb_mode != 1 && i_smb_mode != 3 &&
	    !safe_router_username) {
		account_status = storage_read_string_status(
			"http_username", local_router_username,
			sizeof(local_router_username));
		if (account_status != 0) {
			logmessage("Samba Server",
				   "cannot read router account identity; refusing private share publication (errno %d)",
				   account_status);
			errno = account_status;
			return -1;
		}
		safe_router_username = local_router_username;
	}

	if (samba_config_file_open(SAMBA_CONF, staged_path,
				   sizeof(staged_path), &fp) != 0)
		return -1;
	if (write_smb_conf_header(fp) != 0) {
		result = -1;
		goto confpage;
	}

	/* share mode */
	if (i_smb_mode == 1 || i_smb_mode == 3) {
#if defined (APP_SMBD36)
		fprintf(fp, "map to guest = %s\n", "Bad Password");
#else
		fprintf(fp, "security = %s\n", "SHARE");
#endif
		fprintf(fp, "guest ok = %s\n", "yes");
		fprintf(fp, "guest only = yes\n");
		fprintf(fp, "guest account = %s\n", SAMBA_GUEST_ACCOUNT);
	} else if (i_smb_mode == 4) {
#if !defined (APP_SMBD36)
		fprintf(fp, "security = %s\n", "USER");
#endif
		fprintf(fp, "guest ok = %s\n", "no");
		fprintf(fp, "map to guest = Bad User\n");
		fprintf(fp, "hide unreadable = yes\n");
	} else if (i_smb_mode == 0) {
		/* Disabled mode intentionally publishes a config with no shares. */
		goto confpage;
	} else {
		errno = EINVAL;
		result = -1;
		goto confpage;
	}

	fprintf(fp, "writeable = yes\n");
	fprintf(fp, "directory mode = 0777\n");
	fprintf(fp, "create mask = 0777\n");
	fprintf(fp, "force directory mode = 0777\n");

	/* max users */
	i_maxuser_value = 0;
	i_maxuser_status = storage_read_integer_status(
		"st_max_user", 0, &i_maxuser_value);
	i_maxuser_status = service_connection_limit_value_status(
		i_maxuser_status, i_maxuser_value, MAX_CLIENTS_NUM, &i_maxuser);
	if (i_maxuser_status != 0) {
		int read_error = i_maxuser_status > 0 ? i_maxuser_status : EIO;

		logmessage("Samba Server",
			   "cannot read max-connection limit; preserving active configuration (errno %d)",
			   read_error);
		errno = read_error;
		result = -1;
		goto confpage;
	}

	fprintf(fp, "max connections = %d\n", i_maxuser);
	fprintf(fp, "use spnego = no\n");		// ASUS add
	fprintf(fp, "client use spnego = no\n");	// ASUS add
	fprintf(fp, "null passwords = yes\n");		// ASUS add
	fprintf(fp, "strict allocate = no\n");		// ASUS add
	fprintf(fp, "use sendfile = yes\n");
	fprintf(fp, "dos filemode = yes\n");
	fprintf(fp, "dos filetimes = yes\n");
	fprintf(fp, "dos filetime resolution = yes\n");
	fprintf(fp, "access based share enum = yes\n");
	fprintf(fp, "veto files = /Thumbs.db/.DS_Store/._*/.apdisk/.TemporaryItems/");
	fprintf(fp, "delete veto files = yes\n");
	fprintf(fp, "\n");

	/*
	 * A complete empty inventory is valid when no storage is attached; only
	 * an incomplete/unknown scan must block replacing the active config.
	 */
	if (read_disk_data_checked(&disks_info) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "cannot read complete storage inventory; preserving active configuration (errno %d)",
			   saved_errno);
		result = -1;
		goto confpage;
	}

	/* share */
	if (i_smb_mode == 1) {
		for (follow_disk = disks_info; follow_disk != NULL; follow_disk = follow_disk->next) {
			for (follow_partition = follow_disk->partitions; follow_partition != NULL; follow_partition = follow_partition->next) {
				char *mount_folder;
				char *last_slash;
				const char *disk_tag;

				if (follow_partition->mount_point == NULL)
					continue;

				last_slash = strrchr(follow_partition->mount_point, '/');
				if (last_slash == NULL || last_slash[1] == '\0')
					continue;
				mount_folder = last_slash + 1;
				disk_tag = follow_disk->tag ? follow_disk->tag : "";
				if (!samba_share_name_is_safe(mount_folder) ||
				    !samba_mount_path_is_safe(follow_partition->mount_point) ||
				    !samba_conf_text_is_safe(disk_tag)) {
					logmessage("Samba Server", "skip share with unsafe storage metadata");
					continue;
				}

				fprintf(fp, "[%s]\n", mount_folder);
				fprintf(fp, "comment = %s's %s\n", disk_tag, mount_folder);
				fprintf(fp, "path = %s\n", follow_partition->mount_point);
				fprintf(fp, "guest ok = yes\n");
				fprintf(fp, "writeable = yes\n");
				fprintf(fp, "directory mode = 0777\n");
				fprintf(fp, "create mask = 0777\n");
				fprintf(fp, "map archive = no\n");
				fprintf(fp, "map hidden = no\n");
				fprintf(fp, "map read only = no\n");
				fprintf(fp, "map system = no\n");
				fprintf(fp, "store dos attributes = yes\n\n");
			}
		}
	} else if (i_smb_mode == 3) {
		fprintf(fp, "[%s]\n", "Media");
		fprintf(fp, "comment = %s\n", "Root share for all media");
		fprintf(fp, "path = %s\n", POOL_MOUNT_ROOT);
		fprintf(fp, "guest ok = yes\n");
		fprintf(fp, "writeable = yes\n");
		fprintf(fp, "directory mode = 0777\n");
		fprintf(fp, "create mask = 0777\n");
		fprintf(fp, "map archive = no\n");
		fprintf(fp, "map hidden = no\n");
		fprintf(fp, "map read only = no\n");
		fprintf(fp, "map system = no\n");
		fprintf(fp, "store dos attributes = yes\n\n");
	} else {
		int n, acc_num = 0, sh_num=0, account_list_owned = 0;
		char **account_list = NULL;

		/*
		 * run_samba() supplies the same account generation used for passdb.
		 * Standalone writers fetch their own complete checked account list.
		 */
		if (account_list_use_snapshot) {
			account_list = snapshot_account_names;
			acc_num = snapshot_account_count;
		} else {
			account_list_owned = 1;
			if (get_account_list(&acc_num, &account_list) < 0) {
				if (account_list_owned)
					free_2_dimension_list(&acc_num, &account_list);
				result = -1;
				goto confpage;
			}
		}

		for (follow_disk = disks_info; follow_disk != NULL; follow_disk = follow_disk->next) {
			for (follow_partition = follow_disk->partitions; follow_partition != NULL; follow_partition = follow_partition->next) {
				if (follow_partition->mount_point == NULL)
					continue;
				
				char **folder_list = NULL;

				/*
				 * Validate storage metadata before using it to enumerate a
				 * directory. The per-share check below remains as defense in
				 * depth, but must not be the first path validation.
				 */
				if (!samba_mount_path_is_safe(follow_partition->mount_point)) {
					logmessage("Samba Server",
						   "skip folder scan with unsafe storage mountpoint");
					continue;
				}

				// 1. get the folder list
				if (get_folder_list_in_mount_path(follow_partition->mount_point, &sh_num, &folder_list) < 0) {
					free_2_dimension_list(&sh_num, &folder_list);
					if (account_list_owned)
						free_2_dimension_list(&acc_num, &account_list);
					result = -1;
					goto confpage;
				}
				
				// 2. start to get every share
				for (n = 0; n < sh_num; ++n) {
					int i, right, first, share_exists;
					int guest_right;
					int account_rights[MAX_ACCOUNT_NUM];
					char share[256];

					if (!samba_mount_path_is_safe(follow_partition->mount_point) ||
					    !samba_share_name_is_safe(folder_list[n])) {
						logmessage("Samba Server", "skip share with unsafe storage metadata");
						continue;
					}
					if (samba_read_acl_permission_status(
						    SMB_GUEST_USER, follow_partition->mount_point,
						    folder_list[n], &guest_right) != 0) {
						saved_errno = errno ? errno : EIO;
						logmessage("Samba Server",
							   "cannot read guest share permissions; preserving active configuration (errno %d)",
							   saved_errno);
						free_2_dimension_list(&sh_num, &folder_list);
						if (account_list_owned)
							free_2_dimension_list(&acc_num, &account_list);
						result = -1;
						goto confpage;
					}

					/*
					 * Read each account's ACL exactly once per share. Repeated
					 * lookups while emitting valid/invalid/read/write lists can
					 * observe different ACL generations and publish contradictory
					 * Samba access lists.
					 */
					for (i = 0; i < acc_num; ++i) {
						if (!samba_service_account_is_safe(account_list[i], safe_router_username)) {
							account_rights[i] = 0;
							continue;
						}
						if (samba_read_acl_permission_status(
							    account_list[i], follow_partition->mount_point,
							    folder_list[n], &account_rights[i]) != 0) {
							saved_errno = errno ? errno : EIO;
							logmessage("Samba Server",
								   "cannot read account share permissions; preserving active configuration (errno %d)",
								   saved_errno);
							free_2_dimension_list(&sh_num, &folder_list);
							if (account_list_owned)
								free_2_dimension_list(&acc_num, &account_list);
							result = -1;
							goto confpage;
						}
					}
					snprintf(share, sizeof(share), "%s", folder_list[n]);
					
					if (samba_config_file_close_segment(&fp) != 0) {
						saved_errno = errno ? errno : EIO;
						free_2_dimension_list(&sh_num, &folder_list);
						if (account_list_owned)
							free_2_dimension_list(&acc_num, &account_list);
						result = -1;
						goto confpage;
					}

					share_exists = check_existed_share(share, staged_path);
					if (share_exists < 0) {
						free_2_dimension_list(&sh_num, &folder_list);
						if (account_list_owned)
							free_2_dimension_list(&acc_num, &account_list);
						result = -1;
						goto confpage;
					}
					if (share_exists) {
						i = 1;
						memset(share, 0, sizeof(share));
						snprintf(share, sizeof(share), "%.*s(%d)", (int)sizeof(share) - 13, folder_list[n], i);
						while ((share_exists = check_existed_share(share, staged_path)) > 0) {
							++i;
							snprintf(share, sizeof(share), "%.*s(%d)", (int)sizeof(share) - 13, folder_list[n], i);
						}
						if (share_exists < 0) {
							free_2_dimension_list(&sh_num, &folder_list);
							if (account_list_owned)
								free_2_dimension_list(&acc_num, &account_list);
							result = -1;
							goto confpage;
						}
					}

					fp = fopen(staged_path, "a");
					if (fp == NULL) {
						free_2_dimension_list(&sh_num, &folder_list);
						if (account_list_owned)
							free_2_dimension_list(&acc_num, &account_list);
						result = -1;
						goto confpage;
					}
					fprintf(fp, "[%s]\n", share);
					fprintf(fp, "comment = %s\n", folder_list[n]);
					fprintf(fp, "path = %s/%s\n", follow_partition->mount_point, folder_list[n]);
					fprintf(fp, /*(guest_right == 2) ? "writeable = yes\n" : */"writeable = no\n");
					if (!samba_acl_right_is_denied(guest_right))
						fprintf(fp, "guest ok = yes\n");
					
					fprintf(fp, "valid users = ");
					first = 1;
					if (!samba_acl_right_is_denied(guest_right)) {
						first = 0;
						fprintf(fp, "%s", "nobody");
					}
					for (i = 0; i < acc_num; ++i) {
						if (!samba_service_account_is_safe(account_list[i], safe_router_username))
							continue;
						right = account_rights[i];
						if (first == 1)
							first = 0;
						else
							fprintf(fp, ", ");
						
						fprintf(fp, "%s", account_list[i]);
					}
					fprintf(fp, "\n");
					
					fprintf(fp, "invalid users = ");
					first = 1;
					for (i = 0; i < acc_num; ++i) {
						if (!samba_service_account_is_safe(account_list[i], safe_router_username))
							continue;
						right = account_rights[i];
						/* A write-only grant must not be negated by invalid users. */
						if (!samba_acl_right_is_denied(right))
							continue;
						
						if (first == 1)
							first = 0;
						else
							fprintf(fp, ", ");
						
						fprintf(fp, "%s", account_list[i]);
					}
					fprintf(fp, "\n");
					
					/*
					 * A write-list member may also be in read list: Samba 3.6
					 * gives write-list membership precedence for that user.
					 */
					fprintf(fp, "read list = ");
					first = 1;
					if (samba_acl_right_can_read(guest_right)) {
						first = 0;
						fprintf(fp, "%s", "nobody");
					}
					for (i = 0; i < acc_num; ++i) {
						if (!samba_service_account_is_safe(account_list[i], safe_router_username))
							continue;
						right = account_rights[i];
						if (!samba_acl_right_can_read(right))
							continue;
						
						if (first == 1)
							first = 0;
						else
							fprintf(fp, ", ");
						
						fprintf(fp, "%s", account_list[i]);
					}
					fprintf(fp, "\n");
					
					fprintf(fp, "write list = ");
					first = 1;
					if (samba_acl_right_can_write(guest_right)) {
						first = 0;
						fprintf(fp, "%s", "nobody");
					}
					for (i = 0; i < acc_num; ++i) {
						if (!samba_service_account_is_safe(account_list[i], safe_router_username))
							continue;
						right = account_rights[i];
						if (!samba_acl_right_can_write(right))
							continue;
						
						if (first == 1)
							first = 0;
						else
							fprintf(fp, ", ");
						
						fprintf(fp, "%s", account_list[i]);
					}
					fprintf(fp, "\n");
				}
				
				free_2_dimension_list(&sh_num, &folder_list);
			}
		}
		
		if (account_list_owned)
			free_2_dimension_list(&acc_num, &account_list);
	}

confpage:
	if (result != 0) {
		if (saved_errno == 0)
			saved_errno = errno ? errno : EIO;
		if (samba_config_file_discard(&fp, staged_path) != 0)
			logmessage("Samba Server",
				   "cannot remove incomplete configuration staging file (errno %d)",
				   errno ? errno : EIO);
		free_disk_data(disks_info);
		errno = saved_errno;
		return -1;
	}
	if (samba_config_file_publish(&fp, staged_path, SAMBA_CONF) != 0) {
		saved_errno = errno ? errno : EIO;
		free_disk_data(disks_info);
		errno = saved_errno;
		return -1;
	}
	free_disk_data(disks_info);
	return 0;
}

int
write_smb_conf(void)
{
	int account_lock_fd, lock_fd, result = -1, saved_errno = 0;
	int transaction_active = 0;
	int passdb_had_original = 0, config_had_original = 0;
	int is_committed = 0, state_result;
	int commit_status, operation_errno = 0;
	int release_status = 0, release_errno = 0, final_errno = 0;

	/*
	 * Match run_samba() and start_wins(): account databases are published
	 * under the shared account lock before taking the Samba journal lock.
	 * This keeps standalone private-share ACL generation from overlapping a
	 * passwd/group generation change.
	 */
	account_lock_fd = file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG);
	if (account_lock_fd < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Samba Server",
			   "cannot lock Unix account database for standalone configuration publication (errno %d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	lock_fd = samba_config_transaction_lock_acquire(
		SAMBA_CONFIG_TRANSACTION_LOCK_FILE);
	if (lock_fd < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Samba Server", "cannot lock Samba configuration publication (errno %d)",
			   saved_errno);
		file_unlock(account_lock_fd);
		errno = saved_errno;
		return -1;
	}

	if (samba_config_transaction_prepare_parent_directory(
		SAMBA_CONFIG_BASE_DIRECTORY) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "unsafe or unavailable private Samba state directory; refusing config recovery (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}

	if (samba_config_transaction_recover(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server", "cannot recover interrupted Samba passdb/config publication (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}

	/*
	 * This path republishes smb.conf while smbd is already running. Journal
	 * the candidate too: a failed directory fsync happens after rename(), so
	 * reporting failure without a snapshot would leave an uncommitted config
	 * visible and make power-loss recovery impossible.
	 */
	if (samba_config_transaction_begin(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "cannot journal standalone Samba configuration publication (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}
	transaction_active = 1;

	result = write_smb_conf_unlocked(NULL, NULL, 0);
	if (result != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "standalone Samba configuration publication failed; rollback requested (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}

	commit_status = samba_config_transaction_commit(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG);
	if (commit_status < 0) {
		saved_errno = errno ? errno : EIO;
		result = -1;
		logmessage("Samba Server",
			   "cannot commit standalone Samba configuration publication (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}
	transaction_active = 0;
	if (commit_status > 0)
		logmessage("Samba Server",
			   "standalone Samba configuration committed; transaction snapshot cleanup will be retried");

	result = 0;
out:
	operation_errno = result != 0 ? (errno > 0 ? errno : EIO) : 0;
	if (transaction_active) {
		int transaction_errno = operation_errno > 0 ? operation_errno :
			(errno > 0 ? errno : EIO);

		state_result = samba_config_transaction_read_state(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			&passdb_had_original, &config_had_original, &is_committed);
		if (samba_config_transaction_abort(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			SAMBA_CONFIG_TRANSACTION_PASSDB,
			SAMBA_CONFIG_TRANSACTION_CONFIG) != 0)
			logmessage("Samba Server",
				   "CRITICAL: standalone Samba configuration recovery failed; journal and snapshots remain at %s (errno %d)",
				   SAMBA_CONFIG_TRANSACTION_DIRECTORY, errno ? errno : EIO);
		else if (state_result == 1 && is_committed)
			logmessage("Samba Server",
				   "standalone Samba configuration remains committed; recovery journal cleanup completed");
		else if (state_result == 1)
			logmessage("Samba Server", "standalone Samba configuration publication rolled back");
		else
			logmessage("Samba Server",
				   "standalone Samba configuration recovery completed; prior transaction outcome is unavailable (state=%d)",
				   state_result);
		errno = transaction_errno;
	}

	errno = 0;
	release_status = samba_config_transaction_lock_release(lock_fd);
	release_errno = errno;
	result = samba_config_transaction_merge_cleanup_status(
		result, operation_errno, release_status, release_errno, &final_errno);
	if (release_status != 0)
		logmessage("Samba Server", "cannot release Samba configuration lock (errno %d)",
			   release_errno > 0 ? release_errno : EIO);
	if (result != 0)
		errno = final_errno;
	{
		int result_errno = result != 0 ? final_errno : 0;

		/* Release in reverse acquisition order: Samba journal, then accounts. */
		file_unlock(account_lock_fd);
		if (result != 0)
			errno = result_errno;
	}
	return result;
}

static void
clean_smbd_trash(void)
{
	int i;
	const char *locks[] = {
		"account_policy.tdb",
		"connections.tdb",
		"group_mapping.tdb",
		"brlock.tdb",
		"locking.tdb",
		"sessionid.tdb",
		NULL
	};

	for (i=0; locks[i] && *locks[i]; i++)
		doSystem("rm -f /var/locks/%s", locks[i]);

#if defined (APP_SMBD36)
	doSystem("rm -f %s", "/var/log.*");
#else
	doSystem("rm -f %s", "/var/*.log");
#endif
	doSystem("rm -f %s", "/var/log/*");
}

int
config_smb_fastpath_status(int check_pid)
{
	in_addr_t lan_ip = 0;
	int configured = 0;
	int selector_read_status, selector_status;
	int presence_status = 0, address_status = 0;
	int should_probe_lan_ip = 0, lan_ip_available = 0;
	int lookup_errno = 0;
	int write_status, publish_status;

	selector_read_status = storage_read_integer_status("st_samba_fp", 0,
							   &configured);
	selector_status = samba_fastpath_selector_status(
		selector_read_status, configured, &configured);
	if (selector_status != 0) {
		/* Unknown configuration must disable acceleration but remain visible. */
		logmessage("Samba Server",
			   "cannot read valid SMB fastpath selector; disabling acceleration (status=%d)",
			   selector_status);
	} else if (configured == 1) {
		if (!check_pid) {
			should_probe_lan_ip = 1;
		} else {
			struct process_snapshot snapshot;
			enum process_presence state;
			int scan_error;

			memset(&snapshot, 0, sizeof(snapshot));
			state = process_inventory_scan("smbd", &snapshot);
			scan_error = snapshot.error;
			process_snapshot_release(&snapshot);
			presence_status = samba_fastpath_presence_status(state, scan_error);
			if (presence_status != 0) {
				logmessage("Samba Server",
					   "cannot verify smbd state for fastpath; disabling acceleration (status=%d)",
					   presence_status);
			} else if (samba_fastpath_should_enable(1, state)) {
				should_probe_lan_ip = 1;
			}
		}
	}

	if (should_probe_lan_ip) {
		/* get_lan_ip4() carries checked socket/ioctl errors through errno. */
		errno = 0;
		lan_ip = get_lan_ip4();
		lookup_errno = (lan_ip == INADDR_ANY && errno > 0) ? errno : 0;
		address_status = samba_fastpath_address_status(
			lookup_errno, lan_ip != INADDR_ANY, &lan_ip_available);
		if (address_status != 0) {
			logmessage("Samba Server",
				   "cannot verify LAN address for SMB fastpath; disabling acceleration (status=%d)",
				   address_status);
			lan_ip = 0;
		} else if (!lan_ip_available) {
			lan_ip = 0;
		}
	}

	/* Publish the safe disabled state even when a selector/probe failed. */
	write_status = fput_int("/proc/net/netfilter/nf_fp_smb", ntohl(lan_ip));
	publish_status = samba_fastpath_config_status(write_status);
	if (publish_status != 0)
		logmessage("Samba Server",
			   "failed to update SMB fastpath state (status=%d)",
			   write_status);

	if (selector_status != 0) {
		errno = selector_status;
		return selector_status;
	}
	if (presence_status != 0) {
		errno = presence_status;
		return presence_status;
	}
	if (address_status != 0) {
		errno = address_status;
		return address_status;
	}
	if (publish_status != 0) {
		errno = publish_status;
		return publish_status;
	}
	return 0;
}

void
config_smb_fastpath(int check_pid)
{
	(void)config_smb_fastpath_status(check_pid);
}
static int
samba_require_daemon_absent(const char *daemon, const char *stage)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int scan_error, status, failure_errno = 0;

	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan(daemon, &snapshot);
	scan_error = snapshot.error;
	status = samba_process_require_absent(state, scan_error);
	if (status != 0)
		failure_errno = errno > 0 ? errno : EIO;
	process_snapshot_release(&snapshot);
	if (status != 0) {
		logmessage("Samba Server",
			   "%s is not confirmed ABSENT %s (errno %d)",
			   daemon, stage ? stage : "", failure_errno);
		/* Snapshot cleanup and diagnostics must not replace the probe error. */
		rc_service_lifecycle_restore_errno(failure_errno);
	}
	return status;
}

static int
stop_samba_locked(int force_stop)
{
	char* svcs[] = { "smbd",
#if defined (APP_SMBD36)
	"wsdd2" ,
#endif
	 "nmbd", NULL };

	const int nmbdidx = sizeof(svcs) / sizeof(svcs[0]) - 2;
	int stop_status, stop_errno, fastpath_status, wins_enabled = 0;

	if (!force_stop) {
		if (samba_read_boolean_status("wins_enable", 0,
					      &wins_enabled) != 0) {
			int read_error = errno ? errno : EIO;

			logmessage("Samba Server",
				   "cannot read WINS enable state; refusing selective daemon stop (errno %d)",
				   read_error);
			errno = read_error;
			return -1;
		}
		if (wins_enabled)
			svcs[nmbdidx] = NULL;
	}

	errno = 0;
	stop_status = kill_services(svcs, 5, 1);
	stop_errno = rc_service_stop_failure_errno(stop_status, errno);
	fastpath_status = fput_int("/proc/net/netfilter/nf_fp_smb", 0);

	if (fastpath_status != 0 && fastpath_status != ENOENT)
		logmessage("Samba Server",
			   "failed to clear SMB fastpath state during stop (status=%d)",
			   fastpath_status);

	if (stop_status != 0) {
		logmessage("Samba Server", "one or more requested Samba daemons did not stop");
		rc_service_lifecycle_restore_errno(stop_errno);
		return stop_status;
	}

	/* Never declare a stop successful on a partial or UNKNOWN inventory. */
	if (samba_require_daemon_absent("smbd", "after stop") != 0)
		return -1;
#if defined (APP_SMBD36)
	if (samba_require_daemon_absent("wsdd2", "after stop") != 0)
		return -1;
#endif
	if (!svcs[nmbdidx])
		goto fastpath_result;
	if (samba_require_daemon_absent("nmbd", "after stop") != 0)
		return -1;

	clean_smbd_trash();

fastpath_result:
	stop_status = samba_fastpath_stop_result(stop_status, fastpath_status);
	if (fastpath_status != 0 && fastpath_status != ENOENT)
		errno = fastpath_status > 0 ? fastpath_status : EIO;
	return stop_status;
}

int
stop_samba(int force_stop)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Samba Server", "cannot acquire storage operation lock; refusing standalone Samba stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = stop_samba_locked(force_stop);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

static enum process_presence
samba_daemon_is_running(void *context, const char *daemon)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int scan_error;

	(void)context;
	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan(daemon, &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN)
		errno = scan_error ? scan_error : EIO;
	return state;
}

static int
samba_daemon_sleep(void *context, unsigned int microseconds)
{
	(void)context;
	return service_wait_microseconds(microseconds);
}

static int
samba_wait_for_daemon(const char *daemon)
{
	static const struct samba_daemon_wait_ops ops = {
		samba_daemon_is_running,
		samba_daemon_sleep
	};

	return samba_daemon_wait_for_stable_presence(daemon, 30, &ops, NULL);
}

/* A successful command is not enough: require process presence across a settling interval. */
static enum process_presence
samba_validate_identity(void *context,const struct process_identity *identity)
{
	const char *daemon=(const char *)context;
	if(!daemon||!identity){errno=EINVAL;return PROCESS_PRESENCE_UNKNOWN;}
	return process_identity_validate(daemon,identity);
}
static int samba_send_signal(void *context,pid_t pid,int sig){(void)context;return kill(pid,sig);}
/* Remove only a newly launched daemon when its startup postcondition fails. */
struct samba_stor_rollback_context {
	const char *daemon;
};

static int
samba_stor_rollback_stop(void *context)
{
	struct samba_stor_rollback_context *rollback = context;
	char *services[2];

	if (!rollback || !rollback->daemon) {
		errno = EINVAL;
		return -1;
	}
	services[0] = (char *)rollback->daemon;
	services[1] = NULL;
	return kill_services(services, 5, 1);
}

static enum process_presence
samba_stor_rollback_scan(void *context, int *scan_error)
{
	struct samba_stor_rollback_context *rollback = context;
	struct process_snapshot snapshot;
	enum process_presence presence;

	if (!rollback || !rollback->daemon) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	memset(&snapshot, 0, sizeof(snapshot));
	presence = process_inventory_scan(rollback->daemon, &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
samba_stor_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static void
samba_rollback_failed_daemon_start(const char *daemon, int start_errno)
{
	struct samba_stor_rollback_context rollback;
	int stop_status = 0;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;

	rollback.daemon = daemon;
	(void)detached_daemon_start_rollback_with_grace_ops(
		-1, start_errno, samba_stor_rollback_stop,
		samba_stor_rollback_scan, samba_stor_rollback_wait, &rollback,
		1U, 3U, &stop_status, &presence, &scan_error);
		if (samba_failed_start_may_leave_daemon(presence)) {
			logmessage("Samba Server",
				   "%s may remain active after failed start (rollback_status=%d, state=%d, scan_error=%d)",
				   daemon, stop_status, presence, scan_error);
		} else if (stop_status != 0) {
			logmessage("Samba Server",
				   "%s is absent after failed-start rollback but stop reported status=%d",
				   daemon, stop_status);
		}
	errno = start_errno > 0 ? start_errno : EIO;
}

static int
samba_ensure_daemon(const char *daemon,
		    const struct process_snapshot *initial_snapshot)
{
	const char *daemon_path;
	int command_status;
	int launched_new_daemon = 0;
	int start_errno, failure_errno;
	enum samba_daemon_action action;
	struct process_snapshot current_snapshot;
	enum process_presence current_presence;

	if (!daemon ||
	    (strcmp(daemon, "nmbd") && strcmp(daemon, "smbd") &&
	     strcmp(daemon, "wsdd2")) ||
	    !initial_snapshot) {
		errno = EINVAL;
		return -1;
	}

	action = samba_daemon_action_for_presence(initial_snapshot->state);
	if (action == SAMBA_DAEMON_ACTION_ABORT) {
		failure_errno = EIO;
		errno = failure_errno;
		logmessage("Samba Server",
			   "%s process state UNKNOWN; refusing start/reload (errno=%d)",
			   daemon, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	if (action == SAMBA_DAEMON_ACTION_RELOAD) {
		command_status = samba_daemon_signal_snapshot(
			initial_snapshot, SIGHUP, samba_validate_identity,
			samba_send_signal, (void *)daemon);
	} else {
		memset(&current_snapshot, 0, sizeof(current_snapshot));
		current_presence = process_inventory_scan(daemon, &current_snapshot);
		if (current_presence == PROCESS_PRESENCE_UNKNOWN) {
			failure_errno = current_snapshot.error > 0 ?
				current_snapshot.error : EIO;
			process_snapshot_release(&current_snapshot);
			errno = failure_errno;
			logmessage("Samba Server",
				   "%s inventory UNKNOWN before launch (errno=%d)",
				   daemon, failure_errno);
			rc_service_lifecycle_restore_errno(failure_errno);
			return -1;
		}
		if (current_presence != PROCESS_PRESENCE_ABSENT) {
			process_snapshot_release(&current_snapshot);
			failure_errno = EBUSY;
			errno = failure_errno;
			logmessage("Samba Server",
				   "%s appeared before launch; refusing duplicate (errno=%d)",
				   daemon, failure_errno);
			rc_service_lifecycle_restore_errno(failure_errno);
			return -1;
		}
		process_snapshot_release(&current_snapshot);

		errno = 0;
		launched_new_daemon = 1;
		if (!strcmp(daemon, "nmbd")) {
			daemon_path = "/sbin/nmbd";
			command_status = eval(daemon_path, "-D", "-s", "/etc/smb.conf");
		} else if (!strcmp(daemon, "smbd")) {
			daemon_path = "/sbin/smbd";
			command_status = eval(daemon_path, "-D", "-s", "/etc/smb.conf");
		} else {
			daemon_path = "/sbin/wsdd2";
			command_status = eval(daemon_path, "-d", "-w");
		}
	}

	if (command_status != 0) {
		start_errno = errno ? errno : EIO;
		logmessage("Samba Server",
			   "%s %s command failed (status %d)", daemon,
			   action == SAMBA_DAEMON_ACTION_RELOAD ? "reload" : "start",
			   command_status);
		if (launched_new_daemon)
			samba_rollback_failed_daemon_start(daemon, start_errno);
		else
			errno = start_errno;
		return -1;
	}

	if (samba_wait_for_daemon(daemon) != 0) {
		start_errno = errno ? errno : ETIMEDOUT;
		logmessage("Samba Server", "%s not stable after %s (errno %d)",
			   daemon,
			   action == SAMBA_DAEMON_ACTION_RELOAD ? "reload" : "start",
			   start_errno);
		if (launched_new_daemon)
			samba_rollback_failed_daemon_start(daemon, start_errno);
		else
			errno = start_errno;
		return -1;
	}

	return 0;
}

int run_samba(void)
{
	int lock_fd, account_lock_fd, sh_num = 0, account_count_value = 0;
	int account_count_status, account_value_status, i, j;
	int account_snapshot_status = 0, account_snapshot_end_status;
	int passwd_status, passwd_error;
	int account_snapshot_end_errno;
	int credential_failed = 0, daemon_failed = 0, result = -1;
	int runtime_enabled;
	struct nvram_transaction account_snapshot;
	char tmpuser[40], tmp2[40];
	char router_username[128];
	char account_usernames[MAX_ACCOUNT_NUM][128];
	char account_passwords[MAX_ACCOUNT_NUM][128];
	char *account_list_snapshot[MAX_ACCOUNT_NUM];
	enum process_presence smbd_presence, nmbd_presence;
	struct process_snapshot smbd_snapshot, nmbd_snapshot;
	int saved_errno, transaction_active = 0, fastpath_status;
	int operation_errno = 0, release_errno = 0, release_status = 0;
	int final_errno = 0;
	int state_result, passdb_had_original, config_had_original;
	int passwd_had_original, group_had_original;
	int tracks_accounts, is_committed;
#if defined (APP_SMBD36)
	struct process_snapshot wsdd2_snapshot;
	char staged_passdb[128];
#endif
	if (samba_read_runtime_enabled_status(&runtime_enabled) != 0) {
		int config_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot determine Samba enable state; preserving current daemon/configuration state (errno %d)",
			   config_error);
		errno = config_error;
		return -1;
	}
	if (!runtime_enabled)
		return 0;
	if (samba_require_lan_interface_ready("Samba service startup") != 0)
		return -1;

	/*
	 * Serialize the complete Unix account + Samba publication transaction.
	 * Acquire this before the Samba journal snapshots /etc/passwd and /etc/group.
	 */
	account_lock_fd = file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG);
	if (account_lock_fd < 0) {
		int account_lock_error = errno > 0 ? errno : EIO;

		logmessage("Samba Server",
			   "cannot lock Unix account database publication (errno %d)",
			   account_lock_error);
		errno = account_lock_error;
		return -1;
	}

	memset(&smbd_snapshot, 0, sizeof(smbd_snapshot));
	memset(&nmbd_snapshot, 0, sizeof(nmbd_snapshot));
#if defined (APP_SMBD36)
	memset(&wsdd2_snapshot, 0, sizeof(wsdd2_snapshot));
#endif

	lock_fd = samba_config_transaction_lock_acquire(
		SAMBA_CONFIG_TRANSACTION_LOCK_FILE);
	if (lock_fd < 0) {
		int lock_error = errno > 0 ? errno : EIO;

		logmessage("Samba Server", "cannot lock Samba service publication (errno %d)",
			   lock_error);
		file_unlock(account_lock_fd);
		errno = lock_error;
		return -1;
	}

	memset(router_username, 0, sizeof(router_username));
	memset(account_usernames, 0, sizeof(account_usernames));
	memset(account_passwords, 0, sizeof(account_passwords));

	/*
	 * Read the count and every credential from one NVRAM generation.
	 * Individual checked getters use separate transactions and can otherwise
	 * interleave with a UI update, producing a mixed passdb generation.
	 */
	memset(&account_snapshot, 0, sizeof(account_snapshot));
	account_snapshot.lock_fd = -1;
	if (nvram_transaction_begin(&account_snapshot) != 0) {
		int snapshot_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot begin credential NVRAM snapshot; preserving current passdb and configuration (errno %d)",
			   snapshot_error);
		errno = snapshot_error;
		goto out;
	}

	account_count_status = storage_read_transaction_integer_status(
		&account_snapshot, "acc_num", 0, &account_count_value);
	account_snapshot_status = samba_passdb_account_count_status(
		account_count_status, account_count_value, MAX_ACCOUNT_NUM, &sh_num);
	if (account_snapshot_status != 0) {
		int account_error = account_snapshot_status > 0 ?
			account_snapshot_status : EIO;

		logmessage("Samba Server",
			   "cannot read a valid account count; preserving current passdb and configuration (errno %d)",
			   account_error);
		goto account_snapshot_done;
	}

	/*
	 * Copy cache-backed values before the next transaction read. Any read,
	 * validation or transaction-close failure prevents passdb publication.
	 */
	account_value_status = storage_read_transaction_string_status(
		&account_snapshot, "http_username",
		router_username, sizeof(router_username));
	if (account_value_status != 0) {
		account_snapshot_status = account_value_status;
		logmessage("Samba Server",
			   "cannot read router account identity; preserving passdb and configuration (errno %d)",
			   account_value_status);
		goto account_snapshot_done;
	}

	for (i = 0; i < sh_num; i++) {
		snprintf(tmpuser, sizeof(tmpuser), "acc_username%d", i);
		account_value_status = storage_read_transaction_string_status(
			&account_snapshot, tmpuser,
			account_usernames[i], sizeof(account_usernames[i]));
		if (account_value_status != 0) {
			account_snapshot_status = account_value_status;
			logmessage("Samba Server",
				   "cannot read SMB account identity %s; preserving passdb and configuration (errno %d)",
				   tmpuser, account_value_status);
			goto account_snapshot_done;
		}

		account_list_snapshot[i] = account_usernames[i];
		if (!samba_service_account_is_safe(
			    account_usernames[i], router_username))
			continue;

		/* Preserve the existing duplicate-identity rejection semantics. */
		for (j = 0; j < i; j++) {
			if (!strcmp(account_usernames[i], account_usernames[j])) {
				account_snapshot_status = EEXIST;
				logmessage("Samba Server",
					   "duplicate SMB account identity %s; preserving passdb and configuration",
					   account_usernames[i]);
				goto account_snapshot_done;
			}
		}

		snprintf(tmp2, sizeof(tmp2), "acc_password%d", i);
		account_value_status = storage_read_transaction_string_status(
			&account_snapshot, tmp2,
			account_passwords[i], sizeof(account_passwords[i]));
		if (account_value_status != 0) {
			account_snapshot_status = account_value_status;
			logmessage("Samba Server",
				   "cannot read SMB account password for %s; preserving passdb and configuration (errno %d)",
				   account_usernames[i], account_value_status);
			goto account_snapshot_done;
		}
		if (!samba_passdb_password_is_safe(account_passwords[i])) {
			account_snapshot_status = EINVAL;
			logmessage("Samba Server",
				   "unsafe SMB account password for %s; preserving passdb and configuration",
				   account_usernames[i]);
			goto account_snapshot_done;
		}
	}

account_snapshot_done:
	errno = 0;
	account_snapshot_end_status = nvram_transaction_end(&account_snapshot);
	account_snapshot_end_errno = errno;
	account_snapshot_status = samba_passdb_snapshot_end_status(
		account_snapshot_status, account_snapshot_end_status,
		account_snapshot_end_errno);
	if (account_snapshot_status != 0) {
		int snapshot_error = account_snapshot_status > 0 ?
			account_snapshot_status : EIO;

		logmessage("Samba Server",
			   "credential NVRAM snapshot is incomplete; preserving current passdb and configuration (errno %d)",
			   snapshot_error);
		errno = snapshot_error;
		goto out;
	}

	smbd_presence = process_inventory_scan("smbd", &smbd_snapshot);
	if (smbd_presence == PROCESS_PRESENCE_UNKNOWN) {
		errno = smbd_snapshot.error ? smbd_snapshot.error : EIO;
		logmessage("Samba Server", "smbd inventory UNKNOWN; refusing publication");
		goto out;
	}
	nmbd_presence = process_inventory_scan("nmbd", &nmbd_snapshot);
	if (nmbd_presence == PROCESS_PRESENCE_UNKNOWN) {
		errno = nmbd_snapshot.error ? nmbd_snapshot.error : EIO;
		logmessage("Samba Server", "nmbd inventory UNKNOWN; refusing publication");
		goto out;
	}
#if defined (APP_SMBD36)
	if (process_inventory_scan("wsdd2", &wsdd2_snapshot) == PROCESS_PRESENCE_UNKNOWN) {
		errno = wsdd2_snapshot.error ? wsdd2_snapshot.error : EIO;
		logmessage("WSDD2", "inventory UNKNOWN; refusing publication");
		goto out;
	}
#endif
	if (samba_config_transaction_prepare_parent_directory(
		SAMBA_CONFIG_BASE_DIRECTORY) != 0) {
		int directory_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "unsafe or unavailable private Samba state directory; service was not reloaded (errno %d)",
			   directory_error);
		errno = directory_error;
		goto out;
	}
	if (samba_config_transaction_recover_with_accounts(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG, "/etc/passwd", "/etc/group") != 0) {
		logmessage("Samba Server", "interrupted Samba account/passdb/config transaction could not be recovered (errno %d)",
			   errno ? errno : EIO);
		goto out;
	}
	/*
	 * The PREPARED journal now covers Unix passwd/group before their publisher
	 * runs, and remains active through passdb and smb.conf publication.
	 */
	if (samba_config_transaction_begin_with_accounts(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG,
		"/etc/passwd", "/etc/group") != 0) {
		logmessage("Samba Server", "unable to prepare four-file account/passdb/config transaction (errno %d)",
			   errno ? errno : EIO);
		goto out;
	}
	transaction_active = 1;

	passwd_status = recreate_passwd_unix_snapshot_locked(
		0, router_username, NULL,
		(const char *const *)account_list_snapshot, sh_num);
	if (passwd_status != 0) {
		passwd_error = errno ? errno :
			(passwd_status > 0 ? passwd_status : EIO);
		logmessage("Samba Server",
			   "Unix account database rebuild failed; preserving existing Samba passdb/configuration (status=%d, errno=%d)",
			   passwd_status, passwd_error);
		errno = passwd_error;
		goto out;
	}

	if (nmbd_presence == PROCESS_PRESENCE_ABSENT &&
	    smbd_presence == PROCESS_PRESENCE_ABSENT) {
		/* Preserve the account database; clear only volatile TDB/staging files. */
		doSystem("rm -f %s %s", "/etc/samba/*.tdb", "/etc/samba/.smbpasswd.*");
		clean_smbd_trash();
	}

#if defined (APP_SMBD36)
	if (samba_prepare_private_passdb(staged_passdb, sizeof(staged_passdb)) != 0) {
		logmessage("Samba Server", "unable to prepare private passdb; service was not reloaded");
		goto out;
	}
#endif

	for (i = 0; i < sh_num; i++) {
		if (!samba_service_account_is_safe(
			    account_usernames[i], router_username))
			continue;

		if (samba_run_smbpasswd(
#if defined (APP_SMBD36)
			staged_passdb,
#else
			NULL,
#endif
			account_usernames[i], account_passwords[i]) != 0) {
			credential_failed = 1;
			break;
		}
	}

	if (credential_failed) {
#if defined (APP_SMBD36)
		samba_remove_private_passdb(staged_passdb);
#endif
		logmessage("Samba Server", "credential provisioning failed; four-file account/passdb/config transaction will roll back");
		goto out;
	}

#if defined (APP_SMBD36)
	/* Flush the staged private database before making it visible. */
	if (samba_config_transaction_sync_file(staged_passdb) != 0) {
		saved_errno = errno ? errno : EIO;
		samba_remove_private_passdb(staged_passdb);
		logmessage("Samba Server",
			   "staged passdb could not be durably synchronized (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}
	if (rename(staged_passdb, SAMBA_CONFIG_TRANSACTION_PASSDB) != 0) {
		saved_errno = errno ? errno : EIO;
		samba_remove_private_passdb(staged_passdb);
		logmessage("Samba Server", "unable to publish staged passdb (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}
#endif

	if (write_smb_conf_unlocked(router_username, account_list_snapshot, sh_num) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Samba Server", "configuration publication failed; four-file rollback requested (errno %d)",
			   saved_errno);
		errno = saved_errno;
		goto out;
	}

	{
		int commit_status = samba_config_transaction_commit_with_accounts(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			SAMBA_CONFIG_TRANSACTION_PASSDB,
			SAMBA_CONFIG_TRANSACTION_CONFIG,
			"/etc/passwd", "/etc/group");
		if (commit_status < 0) {
			saved_errno = errno ? errno : EIO;
			logmessage("Samba Server", "unable to commit account/passdb/config publication (errno %d)",
				   saved_errno);
			errno = saved_errno;
			goto out;
		}
		transaction_active = 0;
		if (commit_status > 0)
			logmessage("Samba Server", "account/passdb/config files committed; transaction snapshot cleanup will be retried");
	}


	/*
	 * Clear stale kernel state before daemon transitions. The process-aware
	 * helper enables acceleration only when smbd is already confirmed RUNNING.
	 */
	fastpath_status = config_smb_fastpath_status(1);
	if (fastpath_status != 0) {
		logmessage("Samba Server",
			   "cannot clear stale SMB fastpath state before daemon transition (status=%d)",
			   fastpath_status);
		errno = fastpath_status;
		goto out;
	}

	errno = 0;
	if (samba_ensure_daemon("nmbd", &nmbd_snapshot) != 0) {
		daemon_failed = 1;
		operation_errno = rc_first_service_start_errno(
			operation_errno, -1, errno);
	}
	errno = 0;
	if (samba_ensure_daemon("smbd", &smbd_snapshot) != 0) {
		daemon_failed = 1;
		operation_errno = rc_first_service_start_errno(
			operation_errno, -1, errno);
	}

#if defined (APP_SMBD36)
	if (samba_ensure_daemon("wsdd2", &wsdd2_snapshot) != 0)
		logmessage("WSDD2", "optional discovery daemon reload/start failed");
	else
		logmessage("WSDD2", "daemon is started");
#endif

	/* Recheck actual smbd presence after start/reload before enabling offload. */
	errno = 0;
	fastpath_status = config_smb_fastpath_status(1);
	if (fastpath_status != 0) {
		operation_errno = rc_first_service_start_errno(
			operation_errno, fastpath_status, errno);
		logmessage("Samba Server",
			   "daemon transition completed but SMB fastpath publication failed (status=%d)",
			   fastpath_status);
		daemon_failed = 1;
	}

	if (daemon_failed) {
		logmessage("Samba Server", "one or more required daemons failed reload/start postconditions");
		goto out;
	}
	logmessage("Samba Server", "daemon is started");
	result = 0;

out:
	if (result != 0 && operation_errno == 0)
		operation_errno = errno > 0 ? errno : EIO;
	/* Remove credential material from the stack on every locked exit path. */
	memset(account_passwords, 0, sizeof(account_passwords));
	memset(account_usernames, 0, sizeof(account_usernames));
	memset(router_username, 0, sizeof(router_username));
	process_snapshot_release(&smbd_snapshot);
	process_snapshot_release(&nmbd_snapshot);
#if defined (APP_SMBD36)
	process_snapshot_release(&wsdd2_snapshot);
#endif
	if (transaction_active) {
		saved_errno = operation_errno > 0 ? operation_errno :
			(errno > 0 ? errno : EIO);
		/* A visible COMMITTED marker is authoritative even if the directory
		 * fsync reported failure; recovery must not roll back that generation.
		 */
		state_result = samba_config_transaction_read_state_with_accounts(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			&passdb_had_original, &config_had_original,
			&passwd_had_original, &group_had_original,
			&tracks_accounts, &is_committed);
		if (samba_config_transaction_abort_with_accounts(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			SAMBA_CONFIG_TRANSACTION_PASSDB,
			SAMBA_CONFIG_TRANSACTION_CONFIG,
			"/etc/passwd", "/etc/group") != 0)
			logmessage("Samba Server", "CRITICAL: account/passdb/config recovery failed; journal and snapshots remain at %s (errno %d)",
				   SAMBA_CONFIG_TRANSACTION_DIRECTORY, errno ? errno : EIO);
		else if (state_result == 1 && is_committed)
			logmessage("Samba Server", "account/passdb/config publication remains committed; recovery journal cleanup completed");
		else if (state_result == 1)
			logmessage("Samba Server", "account/passdb/config publication rolled back");
		else
			logmessage("Samba Server", "account/passdb/config recovery completed; prior transaction outcome is unavailable (state=%d)",
				   state_result);
		errno = saved_errno;
	}
	/* Release the Samba lock before the shared account lock. */
	errno = 0;
	release_status = samba_config_transaction_lock_release(lock_fd);
	release_errno = errno;
	result = samba_config_transaction_merge_cleanup_status(
		result, operation_errno, release_status, release_errno, &final_errno);
	if (release_status != 0)
		logmessage("Samba Server", "cannot release Samba service publication lock (errno %d)",
			   release_errno > 0 ? release_errno : EIO);
	if (result != 0)
		errno = final_errno;
	{
		int result_errno = result != 0 ? final_errno : 0;

		file_unlock(account_lock_fd);
		if (result != 0)
			errno = result_errno;
	}
	return result;
}

int restart_smbd(void)
{
	int storage_lock, samba_status = 0;
	int stop_status, stop_errno = 0, fastpath_status;
	int mount_status = 0, restart_status = -1, restart_errno = 0;
	int samba_enabled, wins_enabled = 0, wins_state_known = 0;
	int wins_after_enabled = 0, wins_after_state_known = 0;
	int wins_after_read_errno = 0;
	int restart_attempted = 0, refresh_status = 0, refresh_errno = 0;
	int mount_errno = 0, preflight_status;
	enum samba_storage_restart_action restart_action;

	/* Keep Samba's stop/inventory/start transaction inside the eject barrier. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Samba Server", "cannot acquire storage operation lock; refusing Samba restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	if (samba_read_runtime_enabled_status(&samba_enabled) != 0) {
		int config_error = errno ? errno : EIO;

		restart_errno = config_error;
		logmessage("Samba Server",
			   "cannot determine Samba enable state; refusing restart before daemon stop (errno %d)",
			   config_error);
		goto out;
	}
	if (samba_read_boolean_status("wins_enable", 1, &wins_enabled) != 0) {
		int config_error = errno ? errno : EIO;

		if (!samba_enabled) {
			restart_errno = config_error;
			logmessage("Samba Server",
				   "cannot determine WINS enable state; refusing restart before daemon stop (errno %d)",
				   config_error);
			goto out;
		}
		/*
		 * Samba itself can still be restarted. An unknown WINS selector
		 * makes the later DHCP refresh conservative once the restart runs.
		 */
		logmessage("Samba Server",
			   "cannot determine WINS enable state before Samba restart; DHCP refresh will be conservative (errno %d)",
			   config_error);
	} else {
		wins_state_known = 1;
	}

	/*
	 * Samba/WINS restart action depends on a complete mount snapshot. Acquire
	 * it before stopping either daemon so procfs/mount failures preserve the
	 * last-known-good service state.
	 */
	errno = 0;
	mount_status = storage_has_mounted_devices("restarting Samba");
	mount_errno = errno;
	preflight_status = storage_service_restart_preflight_status(
		0, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		logmessage("Samba Server",
			   "restart aborted before daemon stop because mounted storage state is unknown (status=%d)",
			   preflight_status);
		goto out;
	}

	restart_attempted = 1;
	stop_status = stop_samba_locked(1);
	stop_errno = errno;

	/* A fresh inventory is authoritative even when the stop command errored. */
	if (samba_require_daemon_absent("smbd", "after restart stop") != 0 ||
	    samba_require_daemon_absent("nmbd", "after restart stop") != 0) {
		restart_errno = errno > 0 ? errno : EIO;
		if (stop_status != 0)
			restart_status = stop_status;
		goto out;
	}
#if defined (APP_SMBD36)
	if (samba_require_daemon_absent("wsdd2", "after restart stop") != 0) {
		restart_errno = errno > 0 ? errno : EIO;
		if (stop_status != 0)
			restart_status = stop_status;
		goto out;
	}
#endif

	/*
	 * A bounded stop can report a compensated failure after all requested
	 * daemons have exited. Match restart_nmbd(): only a complete ABSENT
	 * inventory permits replacement, and stale SMB fastpath state must also
	 * be cleared before any new listener is launched.
	 */
	if (stop_status != 0) {
		if (!samba_stop_error_compensated_by_absence(
			    stop_status, PROCESS_PRESENCE_ABSENT)) {
			restart_errno = stop_errno > 0 ? stop_errno : EIO;
			restart_status = stop_status;
			goto out;
		}
		fastpath_status = samba_fastpath_config_status(
			fput_int("/proc/net/netfilter/nf_fp_smb", 0));
		if (fastpath_status != 0) {
			restart_errno = fastpath_status > 0 ? fastpath_status : EIO;
			logmessage("Samba Server",
				   "restart aborted because SMB fastpath could not be cleared after compensated stop (status=%d)",
				   fastpath_status);
			restart_status = fastpath_status;
			goto out;
		}
		clean_smbd_trash();
		logmessage("Samba Server",
			   "Samba stop command reported status=%d (errno=%d), but all daemon inventories confirm absence; continuing restart",
			   stop_status, stop_errno);
	}

	restart_action = samba_storage_restart_action_for(samba_enabled,
						  mount_status);
	if (restart_action == SAMBA_STORAGE_RESTART_ACTION_ABORT) {
		restart_errno = EIO;
		logmessage("Samba Server", "restart aborted because Samba/storage state is invalid");
		goto out;
	}
	if (restart_action == SAMBA_STORAGE_RESTART_ACTION_START_SAMBA) {
		samba_status = run_samba();
	} else if (restart_action == SAMBA_STORAGE_RESTART_ACTION_START_WINS) {
		/* WINS is independent of storage-backed Samba shares. */
		samba_status = start_wins();
	} else {
		restart_errno = EIO;
		goto out;
	}
	if (samba_status != 0) {
		restart_errno = rc_service_start_failure_errno(samba_status, errno);
		restart_status = samba_status;
		goto out;
	}

	restart_status = samba_status;
out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);

	/*
	 * run_samba() and start_wins() take their own checked WINS snapshots
	 * after the preflight read above. Re-read the selector after the daemon
	 * transition as well: a concurrent 0 -> 1 change must not be hidden by
	 * the stale pre-restart value, or DNSMasq can miss DHCP option 44.
	 * The before/after pair also catches 1 -> 0 so stale publication is
	 * removed. An unreadable post-state is treated conservatively.
	 */
	if (restart_attempted) {
		errno = 0;
		if (samba_read_boolean_status("wins_enable", 1,
					      &wins_after_enabled) != 0) {
			wins_after_read_errno = errno > 0 ? errno : EIO;
			logmessage("Samba Server",
				   "cannot read WINS enable state after restart; DHCP refresh is required (errno %d)",
				   wins_after_read_errno);
		} else {
			wins_after_state_known = 1;
		}
	}

	/*
	 * Refresh after an attempted restart whenever either side of the
	 * transition enables WINS or either selector read is unknown. This
	 * keeps DHCP option 44 aligned with the daemon/config transition.
	 */
	if (samba_wins_dhcp_refresh_required_for_restart(
		wins_enabled, wins_state_known, wins_after_enabled,
		wins_after_state_known, restart_attempted)) {
		errno = 0;
		refresh_status = restart_dhcpd();
		refresh_errno = errno;
		if (refresh_status != 0) {
			int refresh_error = refresh_errno > 0 ? refresh_errno :
				(refresh_status > 0 ? refresh_status : EIO);

			logmessage("Samba Server",
				   "WINS DHCP option refresh failed after Samba restart (status=%d, errno=%d)",
				   refresh_status, refresh_error);
			if (restart_status == 0) {
				restart_status = refresh_status;
				restart_errno = refresh_error;
			}
		}
	}
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

#if defined (APP_NFSD)
static int
storage_nfs_export_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}


static int
storage_nfs_export_transaction_get(void *context, const char *param_name,
				   char **value)
{
	if (!context || !param_name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}


static int
storage_nfs_export_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}


static int
write_nfsd_exports(void)
{
	FILE *procpt = NULL, *fp = NULL;
	struct stat exports_link_info, exports_target_info;
	char line[512], devname[32], mpname[256], fstype[32], fsmode[256];
	char exports_mountpoint[STORAGE_NFS_EXPORT_PATH_MAX];
	char exports_link_target[STORAGE_NFS_EXPORT_PATH_MAX];
	char exports_resolved_link[PATH_MAX], exports_resolved_directory[PATH_MAX];
	char exports_resolved_destination[PATH_MAX];
	char acl_lan[32], acl_vpn[32], staged_path[] = "/etc/.exports.XXXXXX";
	char acl_lan_addr[32], acl_lan_mask[32];
	char acl_vpn_addr[32];
	const char *exports_link = "/etc/storage/exports";
	const char *exports_file = "/etc/exports";
	const char *exports_rule = STORAGE_NFS_EXPORT_DEFAULT_OPTIONS;
	const char *nfsmm;
	int fd = -1, read_error, close_error, parse_error = 0;
	int close_status, output_error = 0, saved_errno = 0, mountpoint_error = 0;
	int exports_link_lstat_status, exports_link_stat_status = -1;
	int exports_link_errno = 0, exports_target_errno = 0;
	int exports_override_state, exports_alias_status, exports_alias_matches = 0;
	int exports_destination_length;
	ssize_t exports_link_target_length;
	int acl_ipv4_status, acl_vpn_status = 0, acl_nvram_status;
#if defined (USE_IPV6)
	int ipv6_type, acl_ipv6_status = 0;
	char acl_addr6[INET6_ADDRSTRLEN + 5], acl_len6[8];
	char acl_addr6_export[INET6_ADDRSTRLEN + 4];
#endif

	/*
	 * Only a genuinely absent override permits generated exports. A dangling
	 * symlink, non-regular target or inaccessible path is an operator error;
	 * never silently replace that intent with broader generated exports.
	 */
	exports_link_lstat_status = lstat(exports_link, &exports_link_info);
	if (exports_link_lstat_status != 0) {
		exports_link_errno = errno ? errno : EIO;
	} else if (S_ISLNK(exports_link_info.st_mode)) {
		exports_link_stat_status = stat(exports_link, &exports_target_info);
		if (exports_link_stat_status != 0)
			exports_target_errno = errno ? errno : EIO;
	}

	exports_override_state = storage_nfs_export_override_state(
		exports_link_lstat_status, exports_link_errno,
		exports_link_lstat_status == 0 && S_ISREG(exports_link_info.st_mode),
		exports_link_lstat_status == 0 && S_ISLNK(exports_link_info.st_mode),
		exports_link_stat_status,
		exports_link_stat_status == 0 && S_ISREG(exports_target_info.st_mode));
	if (exports_override_state < 0) {
		if (exports_link_lstat_status != 0)
			saved_errno = exports_link_errno;
		else if (S_ISLNK(exports_link_info.st_mode) &&
			 exports_link_stat_status != 0)
			saved_errno = exports_target_errno;
		else
			saved_errno = EINVAL;
		logmessage("Storage", "refusing invalid custom NFS exports path %s (errno %d)",
			   exports_link, saved_errno);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Preserve a valid operator-provided exports file as a symlink, but
	 * publish the replacement atomically so a failed symlink/rename leaves
	 * the old NFS configuration intact.
	 */
	if (exports_override_state == 1) {
		/*
		 * Resolve the entire path, including symlinked parent directories.
		 * A regular file at /etc/storage/exports can still be /etc/exports
		 * when /etc/storage (or one of its ancestors) aliases /etc.
		 */
		if (realpath(exports_link, exports_resolved_link) == NULL) {
			saved_errno = errno > 0 ? errno : EIO;
		} else if (realpath("/etc", exports_resolved_directory) == NULL) {
			saved_errno = errno > 0 ? errno : EIO;
		} else {
			exports_destination_length = snprintf(
				exports_resolved_destination,
				sizeof(exports_resolved_destination), "%s%s",
				strcmp(exports_resolved_directory, "/") == 0 ? "" :
				exports_resolved_directory,
				strcmp(exports_resolved_directory, "/") == 0 ?
				"exports" : "/exports");
			if (exports_destination_length < 0) {
				saved_errno = EIO;
			} else if ((size_t)exports_destination_length >=
				   sizeof(exports_resolved_destination)) {
				saved_errno = ENAMETOOLONG;
			} else {
				exports_alias_status =
					storage_nfs_export_resolved_path_matches_destination(
						exports_resolved_link,
						exports_resolved_destination,
						&exports_alias_matches);
				saved_errno = exports_alias_status;
				if (saved_errno == 0 && exports_alias_matches)
					saved_errno = ELOOP;
			}
		}
		if (saved_errno != 0) {
			logmessage("Storage",
				   "refusing custom NFS exports path alias to destination %s (errno %d)",
				   exports_file, saved_errno);
			errno = saved_errno;
			return -1;
		}

		/*
		 * A symlink whose text directly names /etc/exports must also be
		 * rejected when /etc/exports is itself a symlink: realpath() follows
		 * that old target, while rename() replaces the directory entry.
		 */
		if (S_ISLNK(exports_link_info.st_mode)) {
			exports_link_target_length = readlink(
				exports_link, exports_link_target,
				sizeof(exports_link_target) - 1);
			if (exports_link_target_length < 0) {
				saved_errno = errno > 0 ? errno : EIO;
			} else if ((size_t)exports_link_target_length >=
				   sizeof(exports_link_target) - 1) {
				saved_errno = ENAMETOOLONG;
			} else {
				exports_link_target[exports_link_target_length] = '\0';
				exports_alias_status =
					storage_nfs_export_link_target_matches_destination(
						exports_link_target, exports_link, exports_file,
						&exports_alias_matches);
				saved_errno = exports_alias_status;
				if (saved_errno == 0 && exports_alias_matches)
					saved_errno = ELOOP;
			}
			if (saved_errno != 0) {
				logmessage("Storage",
					   "refusing custom NFS exports link to destination %s (errno %d)",
					   exports_file, saved_errno);
				errno = saved_errno;
				return -1;
			}
		}

		fd = mkstemp(staged_path);
		if (fd < 0)
			return -1;
		if (close(fd) != 0) {
			saved_errno = errno;
			config_file_unlink_staged(staged_path);
			errno = saved_errno;
			return -1;
		}
		if (config_file_unlink_staged(staged_path) != 0) {
			saved_errno = errno;
			errno = saved_errno;
			return -1;
		}
		if (symlink(exports_link, staged_path) != 0) {
			saved_errno = errno;
			config_file_unlink_staged(staged_path);
			errno = saved_errno;
			return -1;
		}
		if (rename(staged_path, exports_file) != 0) {
			saved_errno = errno ? errno : EIO;
			config_file_unlink_staged(staged_path);
			errno = saved_errno;
			logmessage("Storage", "cannot publish custom NFS exports link (errno %d)", saved_errno);
			rc_service_lifecycle_restore_errno(saved_errno);
			return -1;
		}
		/*
		 * rename() publishes the override symlink, but the directory entry
		 * must also reach stable storage before NFS is allowed to start.
		 */
		if (config_file_sync_parent(exports_file) != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage("Storage", "cannot sync custom NFS exports link (errno %d)", saved_errno);
			errno = saved_errno;
			return -1;
		}
		return 0;
	}

	/*
	 * Read the IPv6 service selector with every ACL address, prefix and VPN
	 * selector under the same NVRAM lock. A separate mode getter could combine
	 * an old service type with a new address/prefix generation.
	 */
	acl_nvram_status = storage_nfs_export_read_acl_snapshot(
		&acl_snapshot, storage_nfs_export_transaction_begin,
		storage_nfs_export_transaction_get,
		storage_nfs_export_transaction_end, &acl_transaction);
	if (acl_nvram_status != 0)
		goto acl_nvram_error;
#if defined (USE_IPV6)
	acl_nvram_status = storage_nfs_export_ipv6_service_type_status(
		&acl_snapshot, IPV6_DISABLED, IPV6_NATIVE_STATIC, &ipv6_type);
	if (acl_nvram_status != 0)
		goto acl_nvram_error;
#endif
	strcpy(acl_lan_addr, acl_snapshot.lan_address);
	strcpy(acl_lan_mask, acl_snapshot.lan_netmask);
	if (!is_valid_ipv4(acl_lan_addr) || !is_valid_ipv4(acl_lan_mask)) {
		strcpy(acl_lan_addr, acl_snapshot.fallback_address);
		strcpy(acl_lan_mask, acl_snapshot.fallback_netmask);
	}
	acl_nvram_status = storage_nfs_export_parse_selector(
		acl_snapshot.vpn_enabled, 1U, &vpn_enabled);
	if (acl_nvram_status != 0)
		goto acl_nvram_error;
	acl_nvram_status = storage_nfs_export_parse_selector(
		acl_snapshot.vpn_use, 2U, &vpn_use);
	if (acl_nvram_status != 0)
		goto acl_nvram_error;
	acl_lan[0] = '\0';
	acl_ipv4_status = storage_nfs_export_format_ipv4_acl(
		acl_lan_addr, acl_lan_mask, acl_lan, sizeof(acl_lan));
	if (acl_ipv4_status < 0) {
		saved_errno = EINVAL;
		logmessage("Storage", "refusing to publish NFS exports with an invalid IPv4 LAN ACL");
		errno = saved_errno;
		return -1;
	}

#if defined (USE_IPV6)
	if (ipv6_type != IPV6_DISABLED) {
		strcpy(acl_addr6, acl_snapshot.ipv6_address);
		strcpy(acl_len6, acl_snapshot.ipv6_prefix);
		acl_ipv6_status = storage_nfs_export_format_ipv6_acl(
			acl_addr6, acl_len6, acl_addr6_export,
			sizeof(acl_addr6_export));
		if (acl_ipv6_status < 0) {
			saved_errno = EINVAL;
			logmessage("Storage", "refusing to publish NFS exports with an invalid IPv6 LAN ACL");
			errno = saved_errno;
			return -1;
		}
	}
#endif

	acl_vpn[0] = '\0';
	if (strcmp(acl_snapshot.router_mode, "3") != 0 &&
	    vpn_enabled && vpn_use) {
		strcpy(acl_vpn_addr, acl_snapshot.vpn_address);
#if defined (APP_OPENVPN)
		acl_nvram_status = storage_nfs_export_parse_selector(
			acl_snapshot.vpn_type, 2U, &vpn_type);
		if (acl_nvram_status != 0)
			goto acl_nvram_error;
		acl_nvram_status = storage_nfs_export_parse_selector(
			acl_snapshot.vpn_openvpn_mode, 1U, &vpn_openvpn_mode);
		if (acl_nvram_status != 0)
			goto acl_nvram_error;
		if (vpn_type == 2) {
			if (vpn_openvpn_mode == 1)
				acl_vpn_status = storage_nfs_export_format_ipv4_acl(
					acl_vpn_addr, VPN_SERVER_SUBNET_MASK,
					acl_vpn, sizeof(acl_vpn));
		} else
#endif
			acl_vpn_status = storage_nfs_export_format_ipv4_acl(
				acl_vpn_addr, VPN_SERVER_SUBNET_MASK,
				acl_vpn, sizeof(acl_vpn));
		if (acl_vpn_status < 0) {
			saved_errno = EINVAL;
			logmessage("Storage", "refusing to publish NFS exports with an invalid IPv4 VPN ACL");
			errno = saved_errno;
			return -1;
		}
		if (strcmp(acl_lan, acl_vpn) == 0)
			acl_vpn[0] = '\0';
	}

	procpt = fopen(PROC_MOUNTS_FILE, "r");
	if (!procpt) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot open %s while generating NFS exports (errno %d)",
			   PROC_MOUNTS_FILE, saved_errno);
		errno = saved_errno;
		return -1;
	}

	fd = mkstemp(staged_path);
	if (fd < 0) {
		saved_errno = errno ? errno : EIO;
		fclose(procpt);
		errno = saved_errno;
		return -1;
	}
	if (fchmod(fd, 0644) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		fclose(procpt);
		config_file_unlink_staged(staged_path);
		errno = saved_errno;
		return -1;
	}
	fp = fdopen(fd, "w");
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		fclose(procpt);
		config_file_unlink_staged(staged_path);
		errno = saved_errno;
		return -1;
	}
	fd = -1;

	fprintf(fp, "# %s\n\n", "auto-created file");

	while (fgets(line, sizeof(line), procpt)) {
		if (storage_nfs_export_parse_mount_line(line,
				devname, sizeof(devname), mpname, sizeof(mpname),
				fstype, sizeof(fstype), fsmode, sizeof(fsmode)) != 0) {
			parse_error = 1;
			break;
		}

		if (strcmp(fstype, "fuseblk") == 0)
			continue;

		if (!is_valid_storage_device(devname))
			continue;

		if (strncmp(mpname, "/media/", 7) == 0) {
			if (storage_nfs_export_mount_access_mode(fsmode, &nfsmm) != 0) {
				logmessage("Storage",
					   "refusing to export storage mount %s with unknown access mode %s",
					   mpname, fsmode);
				parse_error = 1;
				break;
			}
			if (storage_nfs_export_format_mountpoint(
				    mpname, exports_mountpoint,
				    sizeof(exports_mountpoint)) != 0) {
				mountpoint_error = errno ? errno : EINVAL;
				logmessage("Storage",
					   "refusing to export invalid media mountpoint %s (errno %d)",
					   mpname, mountpoint_error);
				parse_error = 1;
				break;
			}
			fprintf(fp, "%s\t", exports_mountpoint);
			fprintf(fp, " %s(%s,%s)", acl_lan, nfsmm, exports_rule);
#if defined (USE_IPV6)
			if ((ipv6_type != IPV6_DISABLED) && acl_ipv6_status > 0)
				fprintf(fp, " %s(%s,%s)", acl_addr6_export, nfsmm, exports_rule);
#endif
			if (acl_vpn[0])
				fprintf(fp, " %s(%s,%s)", acl_vpn, nfsmm, exports_rule);
			fprintf(fp, "\n");
		}
	}

	read_error = ferror(procpt);
	close_status = fclose(procpt);
	procpt = NULL;
	close_error = (close_status != 0);
	if (mountpoint_error != 0)
		errno = mountpoint_error;
	if (!storage_nfs_export_may_publish(1, read_error, close_error, parse_error)) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "refusing to publish incomplete %s while generating NFS exports (read error=%d, close error=%d, malformed/truncated row=%d)",
			   PROC_MOUNTS_FILE, read_error, close_error, parse_error);
		fclose(fp);
		config_file_unlink_staged(staged_path);
		errno = saved_errno;
		return -1;
	}

	if (ferror(fp) || fflush(fp) != 0)
		output_error = 1;
	/* Sync complete staged contents before publishing the generated exports. */
	if (!output_error && config_file_sync_fd(fileno(fp)) != 0)
		output_error = 1;
	if (fclose(fp) != 0)
		output_error = 1;
	fp = NULL;
	if (output_error) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot complete staged NFS exports (errno %d)", saved_errno);
		config_file_unlink_staged(staged_path);
		errno = saved_errno;
		return -1;
	}

	if (rename(staged_path, exports_file) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot publish generated NFS exports (errno %d)", saved_errno);
		config_file_unlink_staged(staged_path);
		errno = saved_errno;
		return -1;
	}

	/* Persist the directory entry installed by rename before allowing nfsd. */
	if (config_file_sync_parent(exports_file) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot sync generated NFS exports directory (errno %d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	return 0;

acl_nvram_error:
	saved_errno = storage_nfs_export_errno_or_eio(acl_nvram_status);
	logmessage("Storage",
		   "refusing to publish NFS exports because ACL NVRAM input cannot be read (status=%d)",
		   saved_errno);
	errno = saved_errno;
	return -1;
}

/*
 * Module refcount and rmmod return values alone are ambiguous: a missing
 * refcnt file can mean either an absent module or an unreadable sysfs entry,
 * while module_smart_unload() reports both "busy" and "removed" as success.
 * Verify sysfs presence and refcount before and after each best-effort request,
 * but never turn a busy/unknown module into a storage-eject failure.
 */
static void
storage_nfs_unload_kernel_module(const char *module_name)
{
	int module_status, refcount, command_status;
	int final_status, final_refcount;
	enum storage_nfs_module_unload_state state;

	module_status = is_module_loaded_status(module_name);
	refcount = module_status > 0 ? get_module_refcount(module_name) : -1;
	state = storage_nfs_module_unload_preflight(module_status, refcount);
	switch (state) {
	case STORAGE_NFS_MODULE_UNLOAD_ABSENT:
		return;
	case STORAGE_NFS_MODULE_UNLOAD_BUSY:
		logmessage("Storage", "NFS kernel module %s remains loaded (refcount=%d)",
			   module_name, refcount);
		return;
	case STORAGE_NFS_MODULE_UNLOAD_UNKNOWN:
		logmessage("Storage", "cannot inspect NFS kernel module %s before unload (module status=%d, refcount=%d); leaving it loaded",
			   module_name, module_status, refcount);
		return;
	case STORAGE_NFS_MODULE_UNLOAD_ATTEMPT:
		break;
	default:
		return;
	}

	command_status = module_smart_unload(module_name, 0);
	final_status = is_module_loaded_status(module_name);
	final_refcount = final_status > 0 ? get_module_refcount(module_name) : -1;
	state = storage_nfs_module_unload_postflight(final_status, final_refcount);
	switch (state) {
	case STORAGE_NFS_MODULE_UNLOAD_REMOVED:
		return;
	case STORAGE_NFS_MODULE_UNLOAD_BUSY:
		logmessage("Storage", "NFS kernel module %s remains loaded because it is in use (refcount=%d, unload status=%d)",
			   module_name, final_refcount, command_status);
		return;
	case STORAGE_NFS_MODULE_UNLOAD_FAILED:
		logmessage("Storage", "NFS kernel module %s unload did not remove the module (status=%d, refcount=%d)",
			   module_name, command_status, final_refcount);
		return;
	case STORAGE_NFS_MODULE_UNLOAD_UNKNOWN:
	default:
		logmessage("Storage", "cannot verify NFS kernel module %s unload (module status=%d, refcount=%d, command status=%d)",
			   module_name, final_status, final_refcount, command_status);
		return;
	}
}

void unload_nfsd(void)
{
	int saved_errno = errno;

	/* Preserve dependency order and keep cleanup best-effort. */
	storage_nfs_unload_kernel_module("nfsd");
	storage_nfs_unload_kernel_module("exportfs");
	storage_nfs_unload_kernel_module("lockd");
	storage_nfs_unload_kernel_module("sunrpc");
	errno = saved_errno;
}

/*
 * The storage lock is also the safe-removal barrier. The *_locked helpers
 * are only for callers which already hold it (hotplug startup/removal and
 * restart_nfsd); public RC applets acquire it themselves. This prevents a
 * standalone run_nfsd/stop_nfsd command from restarting the export server
 * while another process is unmounting its backing device.
 */
static int
stop_nfsd_locked(void)
{
	int status;

	/* eval() may return a shell wait status without setting errno. */
	errno = 0;
	status = eval("/usr/bin/nfsd.sh", "stop");
	errno = rc_service_stop_failure_errno(status, errno);
	return status;
}

int stop_nfsd(void)
{
	int storage_lock, status, status_errno;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Storage", "cannot acquire storage operation lock; refusing NFS stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	errno = 0;
	status = stop_nfsd_locked();
	status_errno = storage_nfs_export_failure_errno(status, errno);
	file_unlock(storage_lock);
	if (status != 0)
		errno = status_errno;
	return status;
}

static int
nfsd_enabled_config_read(int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!enabled)
		return EINVAL;
	errno = 0;
	api_result = nvram_get_checked("nfsd_enable", &value);
	saved_errno = errno;
	status = storage_nfs_enabled_status(api_result, saved_errno,
					    value, enabled);
	if (status != 0) {
		logmessage("Storage",
			   "cannot read NFS enable configuration; preserving current daemon state (errno %d)",
			   status);
		errno = status;
	}
	return status;
}

static int
run_nfsd_enabled_locked(int enabled)
{
	int authorization_status;
	int export_status;
	int command_status = -1;
	int failure_errno;

	if (!enabled)
		return 0;

	authorization_status = services_protected_listener_start_status("NFS");
	if (authorization_status != 0)
		return authorization_status;

	errno = 0;
	export_status = write_nfsd_exports();
	if (!storage_nfs_export_may_start(1, export_status)) {
		failure_errno = storage_nfs_export_failure_errno(export_status, errno);
		logmessage("Storage", "NFS start skipped because exports could not be generated safely");
		errno = failure_errno;
		return storage_nfs_start_status(export_status, command_status);
	}

	errno = 0;
	command_status = eval("/usr/bin/nfsd.sh", "start");
	if (command_status != 0) {
		failure_errno = storage_nfs_export_failure_errno(command_status, errno);
		logmessage("Storage", "NFS daemon start failed (status %d)", command_status);
		errno = failure_errno;
	}
	return storage_nfs_start_status(export_status, command_status);
}

static int
run_nfsd_locked(void)
{
	int enabled, config_status;

	config_status = nfsd_enabled_config_read(&enabled);
	if (config_status != 0)
		return -1;
	return run_nfsd_enabled_locked(enabled);
}

int
run_nfsd(void)
{
	int storage_lock, status, status_errno;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Storage", "cannot acquire storage operation lock; refusing NFS start");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	errno = 0;
	status = run_nfsd_locked();
	status_errno = storage_nfs_export_failure_errno(status, errno);
	file_unlock(storage_lock);
	if (status != 0)
		errno = status_errno;
	return status;
}

static int
reload_nfsd_enabled_locked(int enabled)
{
	int authorization_status;
	int export_status;
	int command_status;
	int failure_errno;

	if (!enabled)
		return 0;

	/*
	 * Reload republishes the kernel export table, so it is a privileged
	 * listener transition just like start. Do not let a stale/manual reload
	 * widen NFS access while live firewall authorization is unverified.
	 */
	authorization_status = services_protected_listener_start_status("NFS");
	if (authorization_status != 0) {
		failure_errno = storage_nfs_export_failure_errno(
			authorization_status, errno);
		logmessage("Storage",
			   "NFS reload skipped because listener authorization is not verified (status=%d)",
			   authorization_status);
		errno = failure_errno;
		return -1;
	}

	errno = 0;
	export_status = write_nfsd_exports();
	if (!storage_nfs_export_may_start(1, export_status)) {
		failure_errno = storage_nfs_export_failure_errno(export_status, errno);
		logmessage("Storage", "NFS reload skipped because exports could not be generated safely");
		errno = failure_errno;
		return -1;
	}

	errno = 0;
	command_status = eval("/usr/bin/nfsd.sh", "reload");
	if (command_status != 0) {
		failure_errno = storage_nfs_export_failure_errno(command_status, errno);
		logmessage("Storage", "NFS daemon reload failed (status %d)", command_status);
		errno = failure_errno;
	}
	return command_status == 0 ? 0 : -1;
}

static int
reload_nfsd_locked(void)
{
	int enabled, config_status;

	config_status = nfsd_enabled_config_read(&enabled);
	if (config_status != 0)
		return -1;
	return reload_nfsd_enabled_locked(enabled);
}

int
reload_nfsd(void)
{
	int storage_lock, status, status_errno;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Storage", "cannot acquire storage operation lock; refusing NFS reload");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	errno = 0;
	status = reload_nfsd_locked();
	status_errno = storage_nfs_export_failure_errno(status, errno);
	file_unlock(storage_lock);
	if (status != 0)
		errno = status_errno;
	return status;
}

int restart_nfsd(void)
{
	int storage_lock, mount_count, status;
	int nfsd_enabled, config_status, operation_errno = 0;

	/* Serialize inventory, stop and restart with safe storage removal. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Storage", "cannot acquire storage operation lock; refusing NFS restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	errno = 0;
	config_status = nfsd_enabled_config_read(&nfsd_enabled);
	if (config_status != 0) {
		operation_errno = storage_nfs_export_failure_errno(-1, errno);
		logmessage("Storage",
			   "NFS restart aborted before stop because enable configuration is unreadable");
		file_unlock(storage_lock);
		errno = operation_errno;
		return -1;
	}

	errno = 0;
	mount_count = count_stor_mountpoint();
	if (mount_count < 0) {
		operation_errno = storage_nfs_export_failure_errno(-1, errno);
		logmessage("Storage", "cannot determine mounted storage from %s during NFS restart; keeping NFS support running",
			   PROC_MOUNTS_FILE);
		file_unlock(storage_lock);
		errno = operation_errno;
		return -1;
	}

	errno = 0;
	status = stop_nfsd_locked();
	if (status != 0) {
		operation_errno = storage_nfs_export_failure_errno(status, errno);
		logmessage("Storage", "NFS server stop failed; refusing restart or module unload");
		file_unlock(storage_lock);
		errno = operation_errno;
		return -1;
	}

	if (nfsd_enabled && storage_mount_inventory_has_mounts(mount_count)) {
		errno = 0;
		if (service_wait_seconds(1) != 0) {
			operation_errno = storage_nfs_export_failure_errno(-1, errno);
			status = operation_errno;
			logmessage("Storage", "NFS restart settling wait failed (status %d); refusing restart",
				   status);
			/* PID 1 only treats negative action_result as failure. */
			status = service_wait_failure_status(status);
		} else {
			errno = 0;
			status = run_nfsd_enabled_locked(nfsd_enabled);
			operation_errno = storage_nfs_export_failure_errno(status, errno);
		}
	} else {
		unload_nfsd();
		status = 0;
	}

	file_unlock(storage_lock);
	if (status != 0)
		errno = operation_errno;
	return status;
}
#endif

static int
create_mp_link_impl(char *search_dir, char *link_path,
                    int link_directory_fd, const char *link_name,
                    int force_first_valid, int *target_directory_fd_out)
{
	FILE *procpt;
	char line[512], devname[32], mpname[256], fstype[32];
	char decoded_mpname[256], mount_options[256], target_path[512];
	int link_created, path_len, link_result;
	int read_error, close_error, parse_error;
	int first_error, operation_error, close_status;
	struct stat mount_stat, target_stat;
	int target_status;
	int media_directory_fd, mount_directory_fd, target_directory_fd;
	int retained_target_fd = -1;
	const char *mount_name;

	if (target_directory_fd_out)
		*target_directory_fd_out = -1;
	if (!search_dir || !search_dir[0] ||
	    (force_first_valid != 0 && force_first_valid != 1) ||
	    link_directory_fd < -1 ||
	    (link_directory_fd >= 0 &&
	     storage_media_link_leaf_name_status(link_name) != 0) ||
	    (link_directory_fd < 0 && (!link_path || !link_path[0]))) {
		errno = EINVAL;
		return 0;
	}

	link_created = 0;
	read_error = 0;
	close_error = 0;
	parse_error = 0;
	first_error = 0;
	media_directory_fd = -1;

	errno = 0;
	procpt = fopen(PROC_MOUNTS_FILE, "r");
	if (!procpt) {
		errno = storage_nfs_export_errno_or_eio(errno);
		return 0;
	}

	while (1) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;

		if (storage_nfs_export_parse_mount_line(
			    line, devname, sizeof(devname), mpname, sizeof(mpname),
			    fstype, sizeof(fstype), mount_options,
			    sizeof(mount_options)) != 0) {
			parse_error = 1;
			first_error = storage_nfs_export_first_error(first_error, EINVAL);
			break;
		}

		/* Continue validating the complete inventory after choosing a target. */
		if (link_created)
			continue;

#if 0
		if (only_ext_xfs) {
			if (strcmp(fstype, "xfs") && strcmp(fstype, "exfat") && strncmp(fstype, "ext", 3))
				continue;
		}
#endif
		if (!is_valid_storage_device(devname))
			continue;

		if (strncmp(mpname, "/media/", 7) == 0) {
			if (storage_nfs_export_decode_mountpoint(
				    mpname, decoded_mpname, sizeof(decoded_mpname)) != 0) {
				first_error = storage_nfs_export_first_error(
					first_error,
					storage_nfs_export_errno_or_eio(errno));
				continue;
			}
			path_len = snprintf(target_path, sizeof(target_path), "%s/%s",
					    decoded_mpname, search_dir);
			if (path_len < 0) {
				first_error = storage_nfs_export_first_error(
					first_error, storage_nfs_export_errno_or_eio(errno));
				continue;
			}
			if (path_len >= (int)sizeof(target_path)) {
				first_error = storage_nfs_export_first_error(first_error, ENAMETOOLONG);
				continue;
			}

			/*
		 * Automount exposes the removable-volume root to untrusted writers.
		 * Open the mount root and target leaf without following symlinks;
		 * retain both descriptors until after the compatibility link has
		 * been published and the leaf name has been revalidated.
		 */
		mount_name = decoded_mpname + 7;
		if (storage_media_link_leaf_name_status(mount_name) != 0 ||
		    storage_media_link_leaf_name_status(search_dir) != 0) {
			first_error = storage_nfs_export_first_error(first_error, EINVAL);
			continue;
		}
		if (media_directory_fd < 0) {
			media_directory_fd = open("/media",
						  O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
			if (media_directory_fd < 0) {
				first_error = storage_nfs_export_first_error(
					first_error, storage_nfs_export_errno_or_eio(errno));
				continue;
			}
		}
		mount_directory_fd = openat(media_directory_fd, mount_name,
					    O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
		if (mount_directory_fd < 0) {
			first_error = storage_nfs_export_first_error(
				first_error, storage_nfs_export_errno_or_eio(errno));
			continue;
		}
		target_directory_fd = -1;
		if (fstat(mount_directory_fd, &mount_stat) != 0)
			target_status = storage_nfs_export_errno_or_eio(errno);
		else if (!S_ISDIR(mount_stat.st_mode))
			target_status = ENOTDIR;
		else
			target_status = storage_media_link_open_target_directory_at(
				mount_directory_fd, search_dir, force_first_valid,
				&target_directory_fd);
		if (target_status == 0 &&
		    fstat(target_directory_fd, &target_stat) != 0)
			target_status = storage_nfs_export_errno_or_eio(errno);
		if (target_status == 0 &&
		    target_stat.st_dev != mount_stat.st_dev)
			target_status = EXDEV;
		if (target_status == 0) {
			errno = 0;
			if (link_directory_fd >= 0)
				link_result = symlinkat(target_path, link_directory_fd,
							link_name);
			else
				link_result = symlink(target_path, link_path);
			if (link_result == 0) {
				link_created = 1;
				target_status = storage_media_link_target_directory_matches_at(
					mount_directory_fd, search_dir, target_directory_fd);
				if (target_status == 0 && target_directory_fd_out) {
					retained_target_fd = dup(target_directory_fd);
					if (retained_target_fd < 0)
						target_status = storage_nfs_export_errno_or_eio(errno);
				}
				if (target_status != 0) {
					/* Remove only the link just staged by this invocation. */
					if (link_directory_fd >= 0) {
						if (config_file_unlink_staged_at(
							    link_directory_fd, link_name) != 0)
							first_error = storage_nfs_export_first_error(
								first_error,
								storage_nfs_export_errno_or_eio(errno));
					} else if (config_file_unlink_staged(link_path) != 0) {
						first_error = storage_nfs_export_first_error(
							first_error,
							storage_nfs_export_errno_or_eio(errno));
					}
					link_created = 0;
					if (retained_target_fd >= 0) {
						close(retained_target_fd);
						retained_target_fd = -1;
					}
				}
			} else {
				first_error = storage_nfs_export_first_error(
					first_error, storage_nfs_export_errno_or_eio(errno));
			}
		} else {
			first_error = storage_nfs_export_first_error(first_error,
							     target_status);
		}
		if (target_directory_fd >= 0)
			close(target_directory_fd);
		if (close(mount_directory_fd) != 0)
			first_error = storage_nfs_export_first_error(
				first_error, storage_nfs_export_errno_or_eio(errno));

		}
	}

	if (media_directory_fd >= 0)
		close(media_directory_fd);

	read_error = ferror(procpt) ? 1 : 0;
	operation_error = read_error ? errno : 0;
	errno = 0;
	close_status = fclose(procpt);
	close_error = close_status != 0;
	if (read_error)
		first_error = storage_nfs_export_first_error(
			first_error, storage_nfs_export_errno_or_eio(operation_error));
	if (close_error)
		first_error = storage_nfs_export_first_error(
			first_error, storage_nfs_export_errno_or_eio(errno));

	if (!storage_nfs_export_inventory_complete(read_error, close_error,
						   parse_error)) {
		if (link_created) {
			/*
			 * Incomplete mount inventory must not leave a selectable media
			 * link behind. Keep rollback pinned to the original parent and
			 * retry transient unlink interruptions before reporting failure.
			 */
			errno = 0;
			if (link_directory_fd >= 0)
				link_result = config_file_unlink_staged_at(
					link_directory_fd, link_name);
			else
				link_result = config_file_unlink_staged(link_path);
			if (link_result != 0)
				first_error = storage_nfs_export_first_error(
					first_error,
					storage_nfs_export_errno_or_eio(errno));
		}
		if (retained_target_fd >= 0) {
			close(retained_target_fd);
			retained_target_fd = -1;
		}
		logmessage("Storage", "incomplete /proc/mounts inventory; refusing storage link");
		errno = storage_nfs_export_errno_or_eio(first_error);
		return 0;
	}

	if (link_created) {
		if (target_directory_fd_out) {
			*target_directory_fd_out = retained_target_fd;
			retained_target_fd = -1;
		}
		errno = 0;
		return 1;
	}

	if (retained_target_fd >= 0)
		close(retained_target_fd);
	errno = storage_nfs_export_errno_or_eio(first_error ? first_error : ENOENT);
	return 0;
}


int
create_mp_link(char *search_dir, char *link_path, int force_first_valid)
{
	return create_mp_link_impl(search_dir, link_path, -1, NULL,
				   force_first_valid, NULL);
}

static int
create_mp_link_at_with_target_fd(char *search_dir, int directory_fd,
				 const char *link_name, int force_first_valid,
				 int *target_directory_fd_out)
{
	int status;

	if (directory_fd < 0 ||
	    storage_media_link_leaf_name_status(link_name) != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	if (create_mp_link_impl(search_dir, NULL, directory_fd, link_name,
				force_first_valid, target_directory_fd_out)) {
		errno = 0;
		return 0;
	}
	status = storage_nfs_export_errno_or_eio(errno);
	errno = status;
	return status;
}

static int
create_mp_link_at(char *search_dir, int directory_fd, const char *link_name,
		  int force_first_valid)
{
	return create_mp_link_at_with_target_fd(
		search_dir, directory_fd, link_name, force_first_valid, NULL);
}

static int
create_mp_link_status(char *search_dir, char *link_path, int force_first_valid)
{
	int status;

	errno = 0;
	if (create_mp_link(search_dir, link_path, force_first_valid)) {
		errno = 0;
		return 0;
	}

	status = storage_nfs_export_errno_or_eio(errno);
	errno = status;
	return status;
}

#if defined (APP_MINIDLNA) || defined (APP_FIREFLY) || defined (APP_TRMD) || defined (APP_ARIA)
static int
storage_daemon_binary_support_status(const char *binary_path, int *supported)
{
	int available = 0;
	int inspect_status, status;

	if (!binary_path || !supported) {
		errno = EINVAL;
		return EINVAL;
	}
	*supported = 0;
	inspect_status = check_if_file_exist_status(binary_path, &available);
	if (inspect_status < 0)
		inspect_status = errno > 0 ? errno : EIO;
	status = storage_daemon_support_policy(
		inspect_status, available, supported);
	if (status != 0)
		errno = status;
	return status;
}


static int
storage_media_link_publish_internal(char *dest_dir, char *link_path,
				     int force_first_valid,
				     int *target_directory_fd_out)
{
	struct stat parent_info, staged_info;
	char target_name[PATH_MAX], staged_name[64];
	int directory_fd = -1;
	int target_directory_fd = -1;
	int status, path_length, attempt;
	int staged_created = 0, staged_identity_valid = 0;

	if (target_directory_fd_out)
		*target_directory_fd_out = -1;
	if (!dest_dir || !dest_dir[0] || !link_path) {
		errno = EINVAL;
		return EINVAL;
	}

	status = storage_media_link_pair_status(dest_dir, link_path);
	if (force_first_valid != 0 && force_first_valid != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	if (status != 0) {
		errno = status;
		return status;
	}

	/*
	 * Open every parent component without following symlinks and keep the
	 * final /mnt directory pinned until publication and cleanup complete.
	 */
	directory_fd = config_file_open_parent_dir(
		link_path, target_name, sizeof(target_name));
	if (directory_fd < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}
	if (fstat(directory_fd, &parent_info) != 0) {
		status = errno > 0 ? errno : EIO;
		goto out;
	}
	status = storage_media_link_parent_status(
		0, 0, S_ISDIR(parent_info.st_mode), 0,
		(unsigned long)parent_info.st_uid,
		(unsigned long)parent_info.st_mode);
	if (status != 0)
		goto out;

	status = storage_media_link_destination_at_status(
		directory_fd, target_name);
	if (status != 0)
		goto out;

	for (attempt = 0; attempt < 8; ++attempt) {
		path_length = snprintf(staged_name, sizeof(staged_name),
				       ".storage-media-link.%ld.%d",
				       (long)getpid(), attempt);
		if (path_length < 0 ||
		    path_length >= (int)sizeof(staged_name)) {
			status = ENAMETOOLONG;
			goto out;
		}
		status = create_mp_link_at_with_target_fd(
			dest_dir, directory_fd, staged_name, force_first_valid,
			target_directory_fd_out ? &target_directory_fd : NULL);
		if (status == 0) {
			staged_created = 1;
			break;
		}
		if (status != EEXIST)
			goto out;
	}
	if (!staged_created) {
		status = EEXIST;
		goto out;
	}

	if (fstatat(directory_fd, staged_name, &staged_info,
		    AT_SYMLINK_NOFOLLOW) != 0) {
		status = errno > 0 ? errno : EIO;
		goto out;
	}
	if (!S_ISLNK(staged_info.st_mode)) {
		status = EIO;
		goto out;
	}
	staged_identity_valid = 1;

	status = storage_media_link_publish_staged_at(
		directory_fd, staged_name, target_name, &staged_info);
	if (status != 0)
		goto out;

	staged_created = 0;
	/*
	 * Persist the directory entry installed by renameat(). Syncing a
	 * symlink target does not make the parent-directory update durable.
	 */
	if (config_file_sync_fd(directory_fd) != 0) {
		status = errno > 0 ? errno : EIO;
		goto out;
	}
	status = 0;

out:
	if (staged_created && staged_identity_valid &&
	    storage_media_link_remove_staged_at(
		    directory_fd, staged_name, &staged_info) != 0)
		logmessage("Storage media",
			   "failed to remove staged storage link %s (status=%d)",
			   staged_name, errno > 0 ? errno : EIO);
	if (directory_fd >= 0 && close(directory_fd) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	if (status == 0 && target_directory_fd_out) {
		*target_directory_fd_out = target_directory_fd;
		target_directory_fd = -1;
	}
	if (target_directory_fd >= 0)
		close(target_directory_fd);
	if (status != 0) {
		errno = status;
		return status;
	}
	errno = 0;
	return 0;
}

static int
storage_media_link_publish(char *dest_dir, char *link_path,
			   int force_first_valid)
{
	return storage_media_link_publish_internal(
		dest_dir, link_path, force_first_valid, NULL);
}

#if defined (APP_MINIDLNA)
static int
storage_media_link_publish_with_target_fd(char *dest_dir, char *link_path,
					  int force_first_valid,
					  int *target_directory_fd_out)
{
	if (!target_directory_fd_out) {
		errno = EINVAL;
		return EINVAL;
	}
	return storage_media_link_publish_internal(
		dest_dir, link_path, force_first_valid, target_directory_fd_out);
}
#endif

struct storage_rollback_context {
	const char *daemon;
	int (*stop_daemon)(void);
};

static int
storage_rollback_stop(void *context)
{
	struct storage_rollback_context *rollback = context;

	if (!rollback || !rollback->stop_daemon) {
		errno = EINVAL;
		return -1;
	}
	return rollback->stop_daemon();
}

static enum process_presence
storage_rollback_scan(void *context, int *scan_error)
{
	struct storage_rollback_context *rollback = context;
	struct process_snapshot snapshot;
	enum process_presence presence;

	if (!rollback || !rollback->daemon) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	memset(&snapshot, 0, sizeof(snapshot));
	presence = process_inventory_scan(rollback->daemon, &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
storage_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

/*
 * Every caller below runs under storage.lock (integrated hotplug startup or
 * a restart wrapper). A failed fresh launch must not leave an untracked
 * daemon behind; the stop callback is service-specific and re-inventory is
 * authoritative. Existing daemons are rejected before the launch point.
 */
static int
storage_rollback_failed_start(const char *apps_name, const char *daemon,
			      int start_status, int start_errno,
			      int (*stop_daemon)(void))
{
	struct storage_rollback_context rollback;
	int stop_status = 0;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;

	rollback.daemon = daemon;
	rollback.stop_daemon = stop_daemon;
	(void)detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno, storage_rollback_stop,
		storage_rollback_scan, storage_rollback_wait, &rollback,
		1U, 3U, &stop_status, &presence, &scan_error);
	if (storage_service_failed_start_may_leave_daemon(presence)) {
		logmessage(apps_name,
			   "%s may remain active after failed start (rollback_status=%d, state=%d, scan_error=%d)",
			   daemon, stop_status, presence, scan_error);
	} else if (stop_status != 0) {
		logmessage(apps_name,
			   "%s is absent after failed-start rollback but stop reported status=%d",
			   daemon, stop_status);
	}
	errno = start_errno > 0 ? start_errno : EIO;
	return start_status;
}

#endif

#if defined (APP_MINIDLNA)
static int
storage_minidlna_prepare_database_directory(int directory_fd)
{
	struct storage_tree_permissions_options options;
	struct passwd *account;
	uid_t owner;
	int status, ownership_error;

	if (directory_fd < 0) {
		errno = EINVAL;
		return EINVAL;
	}
	if (storage_tree_permissions_validate(directory_fd) != 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}
	account = getpwnam("nobody");
	if (!account) {
		errno = ENOENT;
		return ENOENT;
	}
	owner = account->pw_uid;
	memset(&options, 0, sizeof(options));
	options.owner = owner;
	options.set_owner = 1;
	/* The daemon must be able to create and update its database after
	 * dropping privileges; keep directories searchable and files private. */
	options.directory_mode = 0700;
	options.file_mode = 0600;
	options.set_directory_mode = 1;
	options.set_file_mode = 1;
	if (storage_tree_permissions_apply(directory_fd, &options) == 0)
		return 0;

	ownership_error = errno > 0 ? errno : EIO;
	if (storage_tree_permissions_validate_other_writable(directory_fd) == 0) {
		logmessage("MiniDLNA",
			   "database filesystem has fixed ownership; verified all entries are writable by nobody (chown status=%d)",
			   ownership_error);
		return 0;
	}
	errno = ownership_error;
	return ownership_error;
}

int is_dms_support(void)
{
	int supported = 0;

	return storage_daemon_binary_support_status(
		"/usr/bin/minidlnad", &supported) == 0 ? supported : 0;
}

int is_dms_run(void)
{
	return storage_daemon_presence("minidlnad", NULL);
}

static int
stop_dms_locked(void)
{
	char *svcs[] = { "minidlnad", NULL };
	enum process_presence process_state;
	int command_status, command_errno, final_state, probe_errno;
	int failure_errno;

	process_state = is_dms_run();
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state != PROCESS_PRESENCE_RUNNING) {
		failure_errno = errno > 0 ? errno : EIO;
		errno = failure_errno;
		logmessage("MiniDLNA",
			   "refusing name-wide stop because daemon presence is unknown (errno=%d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	errno = 0;
	command_status = kill_services(svcs, 5, 1);
	command_errno = rc_service_stop_failure_errno(command_status, errno);
	errno = 0;
	final_state = is_dms_run();
	probe_errno = errno;
	if (storage_service_stop_complete(command_status, final_state) != 0) {
		failure_errno = storage_service_stop_failure_errno(command_status, command_errno,
							      final_state, probe_errno);
		errno = failure_errno;
		logmessage("MiniDLNA", "daemon did not stop cleanly or process state is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	return 0;
}

int
stop_dms(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("MiniDLNA", "cannot acquire storage operation lock; refusing standalone stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	/* The locked helper owns final inventory; do not re-probe after unlock. */
	status = stop_dms_locked();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

struct storage_minidlna_config_snapshot {
	int notify_interval;
	int root_container;
	int force_sort;
	char media_source1[NVRAM_MAX_VALUE_LEN + 1];
	char media_source2[NVRAM_MAX_VALUE_LEN + 1];
	char media_source3[NVRAM_MAX_VALUE_LEN + 1];
};


static int
storage_read_minidlna_config_status(
	struct storage_minidlna_config_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	int status, end_status, end_errno;

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno ? errno : EIO;
		errno = status;
		return status;
	}

	status = storage_read_transaction_integer_status(
		&transaction, "dlna_disc", 0, &snapshot->notify_interval);
	if (status == 0)
		status = storage_read_transaction_integer_status(
			&transaction, "dlna_root", 0, &snapshot->root_container);
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			storage_read_transaction_nvram_string, &transaction,
			"dlna_src1", snapshot->media_source1,
			sizeof(snapshot->media_source1));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			storage_read_transaction_nvram_string, &transaction,
			"dlna_src2", snapshot->media_source2,
			sizeof(snapshot->media_source2));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			storage_read_transaction_nvram_string, &transaction,
			"dlna_src3", snapshot->media_source3,
			sizeof(snapshot->media_source3));
	if (status == 0)
		status = storage_read_transaction_integer_status(
			&transaction, "dlna_sort", 0, &snapshot->force_sort);

	errno = 0;
	end_status = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (status == 0 && end_status != 0)
		status = end_errno ? end_errno : EIO;
	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		errno = status;
		return status;
	}
	return 0;
}


int update_minidlna_conf(const char *link_path, const char *conf_path)
{
	struct storage_minidlna_config_snapshot snapshot;
	struct minidlna_config_values values;
	const char *computer_name;
	int dlna_disc, status;

	status = storage_read_minidlna_config_status(&snapshot);
	if (status != 0) {
		logmessage("MiniDLNA",
			   "cannot read complete configuration snapshot; preserving active configuration (status=%d)",
			   status);
		return status;
	}
	computer_name = get_our_hostname();
	if (computer_name == NULL)
		return EIO;

	values.media_source1 = snapshot.media_source1;
	values.media_source2 = snapshot.media_source2;
	values.media_source3 = snapshot.media_source3;
	if (!*values.media_source1 && !*values.media_source2 &&
	    !*values.media_source3)
		values.media_source1 = "/media";

	dlna_disc = snapshot.notify_interval;
	if (dlna_disc < 10)
		dlna_disc = 10;
	if (dlna_disc > 10800)
		dlna_disc = 10800;

	values.interface_name = IFNAME_BR;
	values.notify_interval = dlna_disc;
	values.root_container = snapshot.root_container;
	values.force_sort = snapshot.force_sort;
	values.friendly_name = computer_name;
	values.database_dir = link_path;

	status = minidlna_config_publish(conf_path, &values);
	if (status != 0)
		logmessage("MiniDLNA", "configuration publication failed (status=%d)", status);
	return status;
}


static int
run_dms_with_enable_state(int force_rescan, int service_enabled)
{
	int db_rescan_mode = 0;
	int mac_status;
	int process_state;
	int process_error;
	int config_status;
	int launch_status;
	int launch_errno;
	int start_status;
	int start_errno;
	int link_status;
	int database_directory_fd = -1;
	int database_directory_status;
	int database_directory_close_status;
	int bridge_readiness_status;
	int bridge_start_error;
	unsigned char mac_bin[ETHER_ADDR_LEN] = {0};
	char mac_str[16];
	char mac_address[32] = {0};
	char *apps_name = "Media Server";
	char *link_path = "/mnt/minidlna";
	char *conf_path = "/etc/minidlna.conf";
	char *dest_dir = ".dms";
	char *minidlna_argv[] = {
		"/sbin/start-stop-daemon",
		"-S",
		"-c", "nobody",
		"-x", "/usr/bin/minidlnad",
		"--",
		"-f", conf_path,
		"-s", NULL,
		NULL,	/* -R or -U */
		NULL
	};

	if (!service_enabled)
		return 0;

	process_state = is_dms_run();
	if (process_state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		logmessage("minidlna", "startup skipped because process inventory is unknown");
		return errno ? errno : EIO;
	}

	{
		int binary_supported = 0;
		int support_status = storage_daemon_binary_support_status(
			"/usr/bin/minidlnad", &binary_supported);

		if (support_status != 0) {
			logmessage("minidlna", "cannot inspect daemon executable; refusing startup (status=%d)",
				   support_status);
			return support_status;
		}
		if (!binary_supported)
			return 0;
	}
	if (!force_rescan) {
		config_status = storage_read_integer_status(
			"dlna_rescan", 0, &db_rescan_mode);
		if (config_status != 0) {
			logmessage(apps_name,
				   "cannot read database rescan mode; aborting daemon start (status=%d)",
				   config_status);
			return config_status;
		}
	}
	mac_status = storage_read_string_status(
		"il0macaddr", mac_address, sizeof(mac_address));
	if (mac_status != 0) {
		logmessage(apps_name,
			   "cannot read MiniDLNA server identity; aborting daemon start (status=%d)",
			   mac_status);
		return mac_status;
	}
	/* Reject malformed identity text before changing the database link or config. */
	if (!ether_atoe(mac_address, mac_bin)) {
		logmessage(apps_name, "invalid MiniDLNA server identity; aborting daemon start");
		errno = EINVAL;
		return EINVAL;
	}
	minidlna_argv[10] = ether_etoa3(mac_bin, mac_str);

	/* MiniDLNA publishes network_interface=br0 and binds SSDP/HTTP there. */
	bridge_readiness_status = lan_interface_readiness_status();
	if (!rc_lan_interface_bound_services_start_allowed(bridge_readiness_status)) {
		bridge_start_error = bridge_readiness_status > 0 ?
			bridge_readiness_status : EIO;
		errno = bridge_start_error;
		logmessage(apps_name,
			   "refusing MiniDLNA startup because br0 readiness is not confirmed (status=%d)",
			   bridge_start_error);
		return bridge_start_error;
	}

	link_status = storage_media_link_publish_with_target_fd(
		dest_dir, link_path, 0, &database_directory_fd);
	if (link_status != 0) {
		link_status = storage_media_link_publish_with_target_fd(
			dest_dir, link_path, 1, &database_directory_fd);
		if (link_status != 0) {
			logmessage(apps_name, "Cannot start: unable to create DB dir (/%s) on any volumes (status=%d)!",
				   dest_dir, link_status);
			return link_status;
		}
	}

	database_directory_status =
		storage_minidlna_prepare_database_directory(database_directory_fd);
	database_directory_close_status = close(database_directory_fd);
	database_directory_fd = -1;
	if (database_directory_status == 0 && database_directory_close_status != 0)
		database_directory_status = errno > 0 ? errno : EIO;
	if (database_directory_status != 0) {
		logmessage(apps_name,
			   "refusing unprivileged daemon launch because its pinned database directory is unsafe or not writable (status=%d)",
			   database_directory_status);
		errno = database_directory_status;
		return database_directory_status;
	}

	config_status = update_minidlna_conf(link_path, conf_path);
	if (config_status != 0) {
		logmessage(apps_name, "refusing daemon launch after configuration failure");
		return config_status;
	}

	if (force_rescan || db_rescan_mode == 2)
		minidlna_argv[11] = "-R";
	else if (db_rescan_mode == 1)
		minidlna_argv[11] = "-U";

	errno = 0;
	launch_status = _eval(minidlna_argv, NULL, 0, NULL);
	launch_errno = errno;
	process_error = 0;
	if (launch_status == 0) {
		if (storage_wait_for_daemon("minidlnad") == 0)
			process_state = PROCESS_PRESENCE_RUNNING;
		else {
			process_error = errno ? errno : EIO;
			process_state = process_error == ETIMEDOUT ?
				PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
		}
	} else {
		errno = 0;
		process_state = is_dms_run();
		if (process_state == PROCESS_PRESENCE_UNKNOWN)
			process_error = errno ? errno : EIO;
	}
	start_status = storage_log_daemon_start_result(
		apps_name, launch_status, (enum process_presence)process_state,
		process_error);
	if (start_status != 0) {
		start_errno = launch_status != 0 ?
			(launch_errno ? launch_errno : EIO) :
			(process_error ? process_error : (errno ? errno : start_status));
		return storage_rollback_failed_start(
			apps_name, "minidlnad", start_status, start_errno,
			stop_dms_locked);
	}
	return 0;
}

int
run_dms(int force_rescan)
{
	int service_enabled;
	int enable_status = storage_service_enabled_status(
		"apps_dms", "MiniDLNA", &service_enabled);

	if (enable_status != 0) {
		logmessage("minidlna", "cannot read service enable flag; refusing startup (status=%d)",
			   enable_status);
		errno = enable_status;
		return enable_status;
	}
	return run_dms_with_enable_state(force_rescan, service_enabled);
}

int restart_dms(int force_rescan)
{
	int storage_lock, stop_status, stop_errno, stop_probe_errno;
	int mount_status = 0;
	enum process_presence stop_presence;
	int service_enabled = 0, enable_status, mount_errno = 0, preflight_status;
	int bridge_readiness_status, bridge_start_error;
	int restart_status = 0, restart_errno = 0;

	/* Serialize media-server restart with hotplug and safe storage removal. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("MiniDLNA", "cannot acquire storage operation lock; refusing restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return lock_errno;
	}

	/*
	 * Preserve the running DLNA daemon if its enable flag or mounted-storage
	 * inventory cannot be checked before restart side effects.
	 */
	enable_status = storage_service_enabled_status(
		"apps_dms", "MiniDLNA", &service_enabled);
	if (enable_status == 0 && service_enabled) {
		errno = 0;
		mount_status = storage_has_mounted_devices("restarting DLNA");
		mount_errno = errno;
	}
	preflight_status = storage_service_restart_preflight_status(
		enable_status, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		restart_status = preflight_status;
		logmessage("MiniDLNA",
			   "restart preflight failed; preserving current daemon (status=%d)",
			   preflight_status);
		goto out;
	}

	/* Do not stop a live server for a restart that cannot bind to br0. */
	if (service_enabled && mount_status > 0) {
		bridge_readiness_status = lan_interface_readiness_status();
		if (!rc_lan_interface_bound_services_start_allowed(bridge_readiness_status)) {
			bridge_start_error = bridge_readiness_status > 0 ?
				bridge_readiness_status : EIO;
			restart_errno = bridge_start_error;
			restart_status = bridge_start_error;
			logmessage("MiniDLNA",
				   "restart preflight failed because br0 readiness is not confirmed; preserving current daemon (status=%d)",
				   bridge_start_error);
			goto out;
		}
	}

	stop_status = stop_dms_locked();
	if (stop_status != 0) {
		stop_errno = errno;
		errno = 0;
		stop_presence = is_dms_run();
		stop_probe_errno = errno;
		if (!storage_service_restart_stop_compensated_by_absence(
			    stop_status, stop_presence)) {
			if (stop_presence == PROCESS_PRESENCE_UNKNOWN)
				restart_errno = stop_probe_errno > 0 ? stop_probe_errno : EIO;
			else if (stop_presence == PROCESS_PRESENCE_RUNNING)
				restart_errno = EBUSY;
			else
				restart_errno = stop_errno > 0 ? stop_errno : EIO;
			restart_status = stop_status;
			logmessage("MiniDLNA",
				   "restart aborted because daemon absence is not confirmed (stop_status=%d, state=%d)",
				   stop_status, stop_presence);
			goto out;
		}
		logmessage("MiniDLNA",
			   "stop command reported status=%d, but fresh process inventory confirms absence; continuing restart",
			   stop_status);
	}

	if (service_enabled && mount_status > 0) {
		restart_status = run_dms_with_enable_state(force_rescan, service_enabled);
		if (restart_status != 0)
			restart_errno = rc_service_start_failure_errno(restart_status, errno);
	}

out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

#if defined (APP_FIREFLY)
int is_itunes_support(void)
{
	int supported = 0;

	return storage_daemon_binary_support_status(
		"/usr/bin/mt-daapd", &supported) == 0 ? supported : 0;
}

int is_itunes_run(void)
{
	return storage_firefly_daemon_presence(NULL);
}

static int
stop_itunes_locked(void)
{
	enum process_presence process_state;
	int command_status, command_errno, final_state, probe_errno;
	int failure_errno;

	process_state = is_itunes_run();
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state != PROCESS_PRESENCE_RUNNING) {
		failure_errno = errno > 0 ? errno : EIO;
		errno = failure_errno;
		logmessage("Firefly",
			   "refusing PID-file stop because daemon executable identity is unknown (errno=%d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	/*
	 * mt-daapd -k validates the PID-file owner executable and start time
	 * before sending SIGTERM. Never signal by a caller-controlled process name.
	 * A bounded wait allows the database to close without SIGKILL escalation.
	 */
	errno = 0;
	command_status = eval("/usr/bin/mt-daapd", "-k");
	command_errno = errno;
	if (command_status == 0) {
		errno = 0;
		if (storage_wait_for_firefly_daemon_absence() != 0) {
			command_status = -1;
			command_errno = errno ? errno : EIO;
		}
	}
	command_errno = rc_service_stop_failure_errno(command_status, command_errno);
	errno = 0;
	final_state = is_itunes_run();
	probe_errno = errno;
	if (storage_service_stop_complete(command_status, final_state) != 0) {
		failure_errno = storage_service_stop_failure_errno(command_status, command_errno,
							      final_state, probe_errno);
		errno = failure_errno;
		logmessage("Firefly", "daemon did not stop cleanly or process state is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}
	return 0;
}

int
stop_itunes(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Firefly", "cannot acquire storage operation lock; refusing standalone stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	/* The locked helper owns final inventory; do not re-probe after unlock. */
	status = stop_itunes_locked();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

/*
 * Firewall revocation already follows a ruleset refresh. Stop Firefly under
 * the shared storage/eject lock without recursively rebuilding firewall state.
 */
int
stop_itunes_for_firewall_revoke(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Firefly",
			   "cannot acquire storage operation lock; refusing firewall-revoked stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = stop_itunes_locked();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

static int
storage_read_firefly_credentials_status(char *username, size_t username_size,
					char *password, size_t password_size)
{
	struct nvram_transaction transaction;
	int status, end_status, end_errno, saved_errno;

	if (!username || username_size == 0 || !password || password_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}
	username[0] = '\0';
	password[0] = '\0';

	if (nvram_transaction_begin(&transaction) != 0) {
		saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		return saved_errno;
	}

	status = rc_wan_nvram_copy_value(storage_read_transaction_nvram_string,
					 &transaction, "http_username",
					 username, username_size);
	if (status == 0)
		status = rc_wan_nvram_copy_value(storage_read_transaction_nvram_string,
						 &transaction, "http_passwd",
						 password, password_size);
	saved_errno = status;
	errno = 0;
	end_status = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (saved_errno == 0 && end_status != 0)
		saved_errno = end_errno ? end_errno : EIO;
	if (saved_errno != 0) {
		username[0] = '\0';
		password[0] = '\0';
		errno = saved_errno;
		return saved_errno;
	}

	return 0;
}


static int
update_firefly_conf(const char *link_path, const char *conf_path,
		    const char *conf_file, const char *legacy_conf_path)
{
	char conf_full[128];
	char username[256], password[256];
	int path_length, credential_status;

	path_length = snprintf(conf_full, sizeof(conf_full), "%s/%s",
			       conf_path, conf_file);
	if (path_length < 0 || (size_t)path_length >= sizeof(conf_full))
		return ENAMETOOLONG;

	credential_status = storage_read_firefly_credentials_status(
		username, sizeof(username), password, sizeof(password));
	if (credential_status != 0) {
		logmessage("Firefly",
			   "cannot read web credentials; refusing configuration publication (status=%d)",
			   credential_status);
		return credential_status;
	}

	return firefly_config_publish_with_legacy(
		conf_full, legacy_conf_path, link_path, username, password);
}

static int
run_itunes_with_enable_state(int service_enabled)
{
	char *apps_name = "iTunes Server";
	char *link_path = "/mnt/firefly";
	char *conf_path = "/etc/storage/firefly";
	char *conf_file = "mt-daapd.conf";
	char *dest_dir = ".itunes";
	char conf_new[64], conf_old[64];
	int process_state;
	int process_error;
	int launch_status;
	int launch_errno;
	int start_status;
	int start_errno;
	int config_status;
	int path_length;
	int link_status;
	int authorization_status;

	if (!service_enabled)
		return 0;

	/*
	 * mt-daapd's HTTP listener binds INADDR_ANY, while the DAAP plugin
	 * intentionally exempts media-item requests from password checks. Keep
	 * this storage-backed listener behind the protected-listener firewall gate.
	 */
	authorization_status =
		services_protected_listener_start_status("Firefly");
	if (authorization_status != 0)
		return authorization_status;

	process_state = is_itunes_run();
	if (process_state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		logmessage("mt-daapd", "startup skipped because process inventory is unknown");
		return errno ? errno : EIO;
	}

	{
		int binary_supported = 0;
		int support_status = storage_daemon_binary_support_status(
			"/usr/bin/mt-daapd", &binary_supported);

		if (support_status != 0) {
			logmessage("mt-daapd", "cannot inspect daemon executable; refusing startup (status=%d)",
				   support_status);
			return support_status;
		}
		if (!binary_supported)
			return 0;
	}

	link_status = storage_media_link_publish(dest_dir, link_path, 0);
	if (link_status != 0) {
		link_status = storage_media_link_publish(dest_dir, link_path, 1);
		if (link_status != 0) {
			logmessage(apps_name, "Cannot start: unable to create DB dir (/%s) on any volumes (status=%d)!",
				   dest_dir, link_status);
			return link_status;
		}
	}

	/* Validate each existing directory without following symlinks before
	 * creating the Firefly leaf or publishing its INI file. */
	config_status = firefly_config_directory_status("/etc", geteuid());
	if (config_status == 0)
		config_status = firefly_config_directory_status("/etc/storage", geteuid());
	if (config_status == 0)
		config_status = firefly_config_directory_prepare("/etc/storage", conf_path, geteuid());
	if (config_status != 0) {
		logmessage(apps_name,
			   "unsafe or unavailable configuration directory; refusing Firefly startup (status=%d)",
			   config_status);
		errno = config_status;
		return config_status;
	}

	path_length = snprintf(conf_old, sizeof(conf_old), "%s/%s", "/etc/storage", conf_file);
	if (path_length < 0 || (size_t)path_length >= sizeof(conf_old)) {
		logmessage(apps_name, "legacy configuration path is too long");
		return ENAMETOOLONG;
	}
	path_length = snprintf(conf_new, sizeof(conf_new), "%s/%s", conf_path, conf_file);
	if (path_length < 0 || (size_t)path_length >= sizeof(conf_new)) {
		logmessage(apps_name, "configuration path is too long");
		return ENAMETOOLONG;
	}
	/* Legacy config is read-only input. The publisher validates and pins
	 * the destination parent before it opens the selected source or stages
	 * a replacement, so a symlinked conf_path cannot redirect this startup.
	 */
	config_status = update_firefly_conf(
		link_path, conf_path, conf_file, conf_old);
	if (config_status != 0) {
		logmessage(apps_name, "configuration publication failed (status=%d)", config_status);
		return config_status;
	}

	errno = 0;
	launch_status = eval("/usr/bin/mt-daapd", "-c", conf_new);
	launch_errno = errno;
	process_error = 0;
	if (launch_status == 0) {
		if (storage_wait_for_daemon("mt-daapd") == 0)
			process_state = PROCESS_PRESENCE_RUNNING;
		else {
			process_error = errno ? errno : EIO;
			process_state = process_error == ETIMEDOUT ?
				PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
		}
	} else {
		errno = 0;
		process_state = is_itunes_run();
		if (process_state == PROCESS_PRESENCE_UNKNOWN)
			process_error = errno ? errno : EIO;
	}
	start_status = storage_log_daemon_start_result(
		apps_name, launch_status, (enum process_presence)process_state,
		process_error);
	if (start_status != 0) {
		start_errno = launch_status != 0 ?
			(launch_errno ? launch_errno : EIO) :
			(process_error ? process_error : (errno ? errno : start_status));
		return storage_rollback_failed_start(
			apps_name, "mt-daapd", start_status, start_errno,
			stop_itunes_locked);
	}
	return 0;
}

static int
run_itunes_with_start_state(void)
{
	int service_enabled;
	int enable_status = storage_service_enabled_status(
		"apps_itunes", "iTunes Server", &service_enabled);

	if (enable_status != 0)
		return enable_status;
	return run_itunes_with_enable_state(service_enabled);
}

int
run_itunes(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Firefly", "cannot acquire storage operation lock; refusing standalone start");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = run_itunes_with_start_state();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

int restart_itunes(void)
{
	int storage_lock, stop_status, stop_errno, stop_probe_errno;
	int mount_status = 0;
	enum process_presence stop_presence;
	int enable_status, mount_errno = 0, preflight_status;
	int service_enabled = 0;
	int restart_status = 0, restart_errno = 0;

	/* Serialize Firefly's storage-backed database with safe storage removal. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Firefly", "cannot acquire storage operation lock; refusing restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return lock_errno;
	}

	/*
	 * Preserve the existing Firefly daemon if NVRAM or mounted-storage
	 * inventory cannot be read before restart side effects begin.
	 */
	enable_status = storage_service_enabled_status(
		"apps_itunes", "iTunes Server", &service_enabled);
	if (service_enabled) {
		errno = 0;
		mount_status = storage_has_mounted_devices("restarting Firefly");
		mount_errno = errno;
	}
	preflight_status = storage_service_restart_preflight_status(
		enable_status, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		restart_status = preflight_status;
		logmessage("Firefly",
			   "restart preflight failed; preserving current daemon (status=%d)",
			   preflight_status);
		goto out;
	}

	errno = 0;
	stop_status = stop_itunes_locked();
	if (stop_status != 0) {
		stop_errno = errno;
		errno = 0;
		stop_presence = is_itunes_run();
		stop_probe_errno = errno;
		if (!storage_service_restart_stop_compensated_by_absence(
			    stop_status, stop_presence)) {
			if (stop_presence == PROCESS_PRESENCE_UNKNOWN)
				restart_errno = stop_probe_errno > 0 ? stop_probe_errno : EIO;
			else if (stop_presence == PROCESS_PRESENCE_RUNNING)
				restart_errno = EBUSY;
			else
				restart_errno = stop_errno > 0 ? stop_errno : EIO;
			restart_status = stop_status;
			logmessage("Firefly",
				   "restart aborted because daemon absence is not confirmed (stop_status=%d, state=%d)",
				   stop_status, stop_presence);
			goto out;
		}
		logmessage("Firefly",
			   "stop command reported status=%d, but fresh process inventory confirms absence; continuing restart",
			   stop_status);
	}

	if (service_enabled && mount_status > 0) {
		errno = 0;
		restart_status = run_itunes_with_enable_state(service_enabled);
		if (restart_status != 0)
			restart_errno = rc_service_start_failure_errno(restart_status, errno);
	}

out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = rc_service_start_failure_errno(restart_status, errno);
	file_unlock(storage_lock);
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

#if defined (APP_TRMD)
int is_torrent_support(void)
{
	int supported = 0;

	return storage_daemon_binary_support_status(
		"/usr/bin/transmission-daemon", &supported) == 0 ? supported : 0;
}

int is_torrent_run(void)
{
	int command_status, command_errno;

	errno = 0;
	command_status = eval("/usr/bin/transmission.sh", "status");
	command_errno = errno;
	switch (command_status) {
	case 0:
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	case 1:
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	default:
		errno = command_errno > 0 ? command_errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

static int stop_torrent_locked(void)
{
	enum process_presence process_state;
	int command_status, command_errno, final_state, probe_errno;
	int failure_errno;

	process_state = is_torrent_run();
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state != PROCESS_PRESENCE_RUNNING) {
		failure_errno = errno > 0 ? errno : EIO;
		errno = failure_errno;
		logmessage("Transmission",
			   "refusing stop because daemon identity is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	/* The shell controller verifies executable inode, PID generation,
	 * pinned config directory and the complete launch argv before signalling. */
	errno = 0;
	command_status = eval("/usr/bin/transmission.sh", "stop");
	command_errno = rc_service_stop_failure_errno(command_status, errno);
	errno = 0;
	final_state = is_torrent_run();
	probe_errno = errno;
	if (storage_service_stop_complete(command_status, final_state) != 0) {
		failure_errno = storage_service_stop_failure_errno(command_status, command_errno,
							      final_state, probe_errno);
		errno = failure_errno;
		logmessage("Transmission", "daemon did not stop cleanly or process identity is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	return 0;
}

int
stop_torrent(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Transmission", "cannot acquire storage operation lock; refusing standalone stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	/* The locked helper owns final inventory; do not re-probe after unlock. */
	status = stop_torrent_locked();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}


static int
run_torrent_with_enable_state(int *started, int service_enabled)
{
	char *apps_name = "Transmission";
	char *link_path = "/mnt/transmission";
	char *dest_dir = "transmission";
	int process_state;
	int process_error;
	int launch_status;
	int launch_errno;
	int start_status;
	int start_errno;
	int link_status;

	if (started)
		*started = 0;

	if (!service_enabled)
		return 0;

	{
		int binary_supported = 0;
		int support_status = storage_daemon_binary_support_status(
			"/usr/bin/transmission-daemon", &binary_supported);

		if (support_status != 0) {
			logmessage("transmission-daemon", "cannot inspect daemon executable; refusing startup (status=%d)",
				   support_status);
			return support_status;
		}
		/* An optional, uninstalled Transmission binary is a clean no-op.
		 * Once present, identity must be checked before treating a daemon as
		 * already running or attempting a launch. */
		if (!binary_supported)
			return 0;
	}

	/*
	 * Transmission's RPC bind address defaults to 0.0.0.0 and its peer
	 * sockets are wildcard-bound. Existing settings.json is user-persistent,
	 * so its RPC authentication setting can differ from the secure defaults
	 * generated with -t. Treat the daemon as a protected listener and
	 * serialize this gate with storage removal and firewall-revocation stop.
	 */
	{
		int authorization_status =
			services_protected_listener_start_status("Transmission");

		if (authorization_status != 0)
			return authorization_status;
	}

	process_state = is_torrent_run();
	if (process_state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		logmessage("transmission-daemon", "startup skipped because process identity is unknown");
		return errno ? errno : EIO;
	}

	link_status = storage_media_link_publish(dest_dir, link_path, 0);
	if (link_status != 0) {
		logmessage(apps_name, "Cannot start: please create dir \"%s\" on target volume (status=%d)!",
			   dest_dir, link_status);
		return link_status;
	}

	errno = 0;
	launch_status = eval("/usr/bin/transmission.sh", "start");
	launch_errno = errno;
	errno = 0;
	process_state = is_torrent_run();
	process_error = process_state == PROCESS_PRESENCE_UNKNOWN ?
		(errno ? errno : EIO) : 0;
	start_status = storage_log_daemon_start_result(
		apps_name, launch_status, (enum process_presence)process_state,
		process_error);
	if (start_status != 0) {
		start_errno = launch_status != 0 ?
			(launch_errno ? launch_errno : EIO) :
			(process_error ? process_error : (errno ? errno : start_status));
		return storage_rollback_failed_start(
			apps_name, "transmission-daemon", start_status, start_errno,
			stop_torrent_locked);
	}
	if (started && launch_status == 0 &&
	    process_state == PROCESS_PRESENCE_RUNNING)
		*started = 1;
	return 0;
}

static int
run_torrent_with_start_state(int *started)
{
	int service_enabled;
	int enable_status = storage_service_enabled_status(
		"trmd_enable", "Transmission", &service_enabled);

	if (enable_status != 0)
		return enable_status;
	return run_torrent_with_enable_state(started, service_enabled);
}

int
run_torrent(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Transmission",
			   "cannot acquire storage operation lock; refusing standalone start");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = run_torrent_with_start_state(NULL);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

int restart_torrent(void)
{
	int storage_lock, daemon_started = 0;
	enum process_presence is_run_before, is_run_after, stop_presence;
	int stop_status, stop_errno, stop_probe_errno;
	int mount_status = 0, firewall_status;
	int restart_probe_errno, probe_status;
	int enable_status, mount_errno = 0, preflight_status;
	int service_enabled = 0;
	int restart_status = 0, restart_errno = 0;

	/* Hold the storage eject barrier through Transmission and firewall updates. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Transmission", "cannot acquire storage operation lock; refusing restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return lock_errno;
	}

	/*
	 * Do not stop the last-known-good daemon if its enable flag cannot be
	 * read or the storage inventory is incomplete. When the service is
	 * explicitly disabled, stopping it does not require a mount probe.
	 */
	enable_status = storage_service_enabled_status(
		"trmd_enable", "Transmission", &service_enabled);
	if (service_enabled) {
		errno = 0;
		mount_status = storage_has_mounted_devices("restarting Transmission");
		mount_errno = errno;
	}
	preflight_status = storage_service_restart_preflight_status(
		enable_status, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		restart_status = preflight_status;
		logmessage("Transmission",
			   "restart preflight failed; preserving current daemon (status=%d)",
			   preflight_status);
		goto out;
	}

	errno = 0;
	is_run_before = is_torrent_run();
	errno = 0;
	stop_status = stop_torrent_locked();
	if (stop_status != 0) {
		stop_errno = errno;
		errno = 0;
		stop_presence = is_torrent_run();
		stop_probe_errno = errno;
		if (!storage_service_restart_stop_compensated_by_absence(
			    stop_status, stop_presence)) {
			if (stop_presence == PROCESS_PRESENCE_UNKNOWN)
				restart_errno = stop_probe_errno > 0 ? stop_probe_errno : EIO;
			else if (stop_presence == PROCESS_PRESENCE_RUNNING)
				restart_errno = EBUSY;
			else
				restart_errno = stop_errno > 0 ? stop_errno : EIO;
			restart_status = stop_status;
			logmessage("Transmission",
				   "restart aborted because daemon absence is not confirmed (stop_status=%d, state=%d)",
				   stop_status, stop_presence);
			goto out;
		}
		logmessage("Transmission",
			   "stop command reported status=%d, but fresh process inventory confirms absence; continuing restart",
			   stop_status);
	}

	if (service_enabled && mount_status > 0) {
		errno = 0;
		restart_status = run_torrent_with_enable_state(&daemon_started, service_enabled);
		if (restart_status != 0)
			restart_errno = rc_service_start_failure_errno(restart_status, errno);
	}

	errno = 0;
	is_run_after = is_torrent_run();
	restart_probe_errno = errno;
	if (is_run_after != PROCESS_PRESENCE_ABSENT &&
	    is_run_after != PROCESS_PRESENCE_RUNNING) {
		probe_status = restart_probe_errno > 0 ?
			restart_probe_errno : EIO;
		if (restart_errno == 0)
			restart_errno = probe_status;
		logmessage("Transmission",
			   "cannot verify daemon after restart; skipping firewall/UPnP refresh (status=%d)",
			   probe_status);
		restart_status = rc_first_service_start_status(
			restart_status, probe_status);
	} else if (storage_service_start_firewall_refresh_needed(
			   is_run_before, is_run_after, daemon_started)) {
		errno = 0;
		firewall_status = restart_firewall();
		if (firewall_status != 0) {
			int firewall_errno = rc_service_start_failure_errno(firewall_status, errno);

			if (restart_errno == 0)
				restart_errno = firewall_errno;
			logmessage("Transmission", "Transmission firewall/UPnP refresh failed after restart (status=%d)",
				   firewall_status);
		}
		restart_status = rc_first_service_start_status(restart_status, firewall_status);
	}

out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = rc_service_start_failure_errno(restart_status, errno);
	file_unlock(storage_lock);
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

#if defined (APP_ARIA)
int is_aria_support(void)
{
	int supported = 0;

	return storage_daemon_binary_support_status(
		"/usr/bin/aria2c", &supported) == 0 ? supported : 0;
}

int is_aria_run(void)
{
	int command_status, command_errno;

	errno = 0;
	command_status = eval("/usr/bin/aria.sh", "status");
	command_errno = errno;
	switch (command_status) {
	case 0:
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	case 1:
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	default:
		errno = command_errno > 0 ? command_errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

static int stop_aria_locked(void)
{
	enum process_presence process_state;
	int command_status, command_errno, final_state, probe_errno;
	int failure_errno;


	process_state = is_aria_run();
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state != PROCESS_PRESENCE_RUNNING) {
		failure_errno = errno > 0 ? errno : EIO;
		errno = failure_errno;
		logmessage("Aria",
			   "refusing stop because daemon identity is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	/* The shell lifecycle controller validates executable inode, PID
	 * generation, exact launch arguments and the pinned config directory. */
	errno = 0;
	command_status = eval("/usr/bin/aria.sh", "stop");
	command_errno = rc_service_stop_failure_errno(command_status, errno);
	errno = 0;
	final_state = is_aria_run();
	probe_errno = errno;
	if (storage_service_stop_complete(command_status, final_state) != 0) {
		failure_errno = storage_service_stop_failure_errno(command_status, command_errno,
							      final_state, probe_errno);
		errno = failure_errno;
		logmessage("Aria", "daemon did not stop cleanly or process state is unknown (errno=%d)", failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	return 0;
}

int
stop_aria(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Aria", "cannot acquire storage operation lock; refusing standalone stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	/* The locked helper owns final inventory; do not re-probe after unlock. */
	status = stop_aria_locked();
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

static int
run_aria_with_enable_state(int *started, int service_enabled)
{
	char *apps_name = "Aria";
	char *link_path = "/mnt/aria";
	char *dest_dir = "aria";
	int process_state;
	int authorization_status;
	int process_error;
	int launch_status;
	int launch_errno;
	int start_status;
	int start_errno;
	int link_status;

	if (started)
		*started = 0;

	if (!service_enabled)
		return 0;

	{
		int binary_supported = 0;
		int support_status = storage_daemon_binary_support_status(
			"/usr/bin/aria2c", &binary_supported);

		if (support_status != 0) {
			logmessage("aria2c", "cannot inspect daemon executable; refusing startup (status=%d)",
				   support_status);
			return support_status;
		}
		if (!binary_supported)
			return 0;
	}

	/*
	 * Aria2 enables its RPC listener on all interfaces. The launcher ensures
	 * RPC authentication, but that does not replace the firewall readiness
	 * gate used for other wildcard-bound management listeners.
	 */
	authorization_status =
		services_protected_listener_start_status("Aria");
	if (authorization_status != 0)
		return authorization_status;

	process_state = is_aria_run();
	if (process_state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		logmessage("aria2c", "startup skipped because process inventory is unknown");
		return errno ? errno : EIO;
	}

	link_status = storage_media_link_publish(dest_dir, link_path, 0);
	if (link_status != 0) {
		logmessage(apps_name, "Cannot start: please create dir \"%s\" on target volume (status=%d)!",
			   dest_dir, link_status);
		return link_status;
	}

	errno = 0;
	launch_status = eval("/usr/bin/aria.sh", "start");
	launch_errno = errno;
	errno = 0;
	process_state = is_aria_run();
	process_error = process_state == PROCESS_PRESENCE_UNKNOWN ?
		(errno ? errno : EIO) : 0;
	start_status = storage_log_daemon_start_result(
		apps_name, launch_status, (enum process_presence)process_state,
		process_error);
	if (start_status != 0) {
		start_errno = launch_status != 0 ?
			(launch_errno ? launch_errno : EIO) :
			(process_error ? process_error : (errno ? errno : start_status));
		return storage_rollback_failed_start(
			apps_name, "aria2c", start_status, start_errno,
			stop_aria_locked);
	}
	if (started && launch_status == 0 &&
	    process_state == PROCESS_PRESENCE_RUNNING)
		*started = 1;
	return 0;
}

static int
run_aria_with_start_state(int *started)
{
	int service_enabled;
	int enable_status = storage_service_enabled_status(
		"aria_enable", "Aria", &service_enabled);

	if (enable_status != 0)
		return enable_status;
	return run_aria_with_enable_state(started, service_enabled);
}

int
run_aria(void)
{
	int storage_lock, status, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Aria",
			   "cannot acquire storage operation lock; refusing standalone start");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	status = run_aria_with_start_state(NULL);
	if (status != 0)
		status_errno = errno > 0 ? errno : EIO;
	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
}

int restart_aria(void)
{
	int storage_lock, daemon_started = 0;
	enum process_presence is_run_before, is_run_after, stop_presence;
	int stop_status, stop_errno, stop_probe_errno;
	int mount_status = 0, firewall_status;
	int restart_probe_errno, probe_status;
	int enable_status, mount_errno = 0, preflight_status;
	int service_enabled = 0;
	int restart_status = 0, restart_errno = 0;

	/* Hold the storage eject barrier through Aria and firewall updates. */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Aria", "cannot acquire storage operation lock; refusing restart");
		rc_service_lifecycle_restore_errno(lock_errno);
		return lock_errno;
	}

	/*
	 * Do not stop the last-known-good daemon if its enable flag cannot be
	 * read or the storage inventory is incomplete. When the service is
	 * explicitly disabled, stopping it does not require a mount probe.
	 */
	enable_status = storage_service_enabled_status(
		"aria_enable", "Aria", &service_enabled);
	if (service_enabled) {
		errno = 0;
		mount_status = storage_has_mounted_devices("restarting Aria");
		mount_errno = errno;
	}
	preflight_status = storage_service_restart_preflight_status(
		enable_status, mount_status, mount_errno);
	if (preflight_status != 0) {
		restart_errno = preflight_status > 0 ? preflight_status : EIO;
		restart_status = preflight_status;
		logmessage("Aria",
			   "restart preflight failed; preserving current daemon (status=%d)",
			   preflight_status);
		goto out;
	}

	errno = 0;
	is_run_before = is_aria_run();
	errno = 0;
	stop_status = stop_aria_locked();
	if (stop_status != 0) {
		stop_errno = errno;
		errno = 0;
		stop_presence = is_aria_run();
		stop_probe_errno = errno;
		if (!storage_service_restart_stop_compensated_by_absence(
			    stop_status, stop_presence)) {
			if (stop_presence == PROCESS_PRESENCE_UNKNOWN)
				restart_errno = stop_probe_errno > 0 ? stop_probe_errno : EIO;
			else if (stop_presence == PROCESS_PRESENCE_RUNNING)
				restart_errno = EBUSY;
			else
				restart_errno = stop_errno > 0 ? stop_errno : EIO;
			restart_status = stop_status;
			logmessage("Aria",
				   "restart aborted because daemon absence is not confirmed (stop_status=%d, state=%d)",
				   stop_status, stop_presence);
			goto out;
		}
		logmessage("Aria",
			   "stop command reported status=%d, but fresh process inventory confirms absence; continuing restart",
			   stop_status);
	}

	if (service_enabled && mount_status > 0) {
		errno = 0;
		restart_status = run_aria_with_enable_state(&daemon_started, service_enabled);
		if (restart_status != 0)
			restart_errno = rc_service_start_failure_errno(restart_status, errno);
	}

	errno = 0;
	is_run_after = is_aria_run();
	restart_probe_errno = errno;
	if (is_run_after != PROCESS_PRESENCE_ABSENT &&
	    is_run_after != PROCESS_PRESENCE_RUNNING) {
		probe_status = restart_probe_errno > 0 ?
			restart_probe_errno : EIO;
		if (restart_errno == 0)
			restart_errno = probe_status;
		logmessage("Aria",
			   "cannot verify daemon after restart; skipping firewall/UPnP refresh (status=%d)",
			   probe_status);
		restart_status = rc_first_service_start_status(
			restart_status, probe_status);
	} else if (storage_service_start_firewall_refresh_needed(
			   is_run_before, is_run_after, daemon_started)) {
		errno = 0;
		firewall_status = restart_firewall();
		if (firewall_status != 0) {
			int firewall_errno = rc_service_start_failure_errno(firewall_status, errno);

			if (restart_errno == 0)
				restart_errno = firewall_errno;
			logmessage("Aria", "Aria firewall/UPnP refresh failed after restart (status=%d)",
				   firewall_status);
		}
		restart_status = rc_first_service_start_status(restart_status, firewall_status);
	}

out:
	if (restart_status != 0 && restart_errno == 0)
		restart_errno = rc_service_start_failure_errno(restart_status, errno);
	file_unlock(storage_lock);
	if (restart_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}
#endif

int
stop_ftpsamba(void)
{
#if defined (APP_FTPD) || defined (APP_SMBD)
	int storage_lock, status = 0, status_errno = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage("Storage", "cannot acquire storage operation lock; refusing FTP/Samba stop");
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

#if defined (APP_FTPD)
	{
		int final_presence, firewall_status = 0;

		status = stop_ftp_locked(&final_presence);
		if (status != 0)
			status_errno = errno > 0 ? errno : EIO;
		if (ftp_stop_should_reconcile_firewall(final_presence)) {
			errno = 0;
			firewall_status = control_ftp_fw();
			if (firewall_status != 0) {
				if (status_errno == 0)
					status_errno = rc_service_start_failure_errno(firewall_status, errno);
				logmessage("Storage", "firewall/UPnP refresh failed after FTP/Samba stop (status=%d)",
					   firewall_status);
			}
			status = rc_first_service_start_status(status, firewall_status);
		}
	}
#endif
#if defined (APP_SMBD)
	{
		int samba_status = stop_samba_locked(0);
		int samba_errno = rc_service_stop_failure_errno(samba_status, errno);

		if (status == 0 && samba_status != 0)
			status_errno = samba_errno;
		status = storage_service_stop_status_merge(status, samba_status);
	}
#endif

	file_unlock(storage_lock);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status_errno);
	return status;
#else
	return 0;
#endif
}

struct storage_ejected_mount_entry {
	char device[32];
	char mountpoint[256];
	struct storage_ejected_mount_entry *next;
};

static void
free_storage_ejected_mounts(struct storage_ejected_mount_entry *entry)
{
	struct storage_ejected_mount_entry *next;

	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}

struct storage_ejected_partition_entry {
	char device[32];
	struct storage_ejected_partition_entry *next;
};

static void
free_storage_ejected_partitions(struct storage_ejected_partition_entry *entry)
{
	struct storage_ejected_partition_entry *next;
	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}


struct storage_ejected_swap_entry {
	char path[256];
	char device[32];
	struct storage_ejected_swap_entry *next;
};

static void
free_storage_ejected_swaps(struct storage_ejected_swap_entry *entry)
{
	struct storage_ejected_swap_entry *next;

	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}

/* Stage raw removable-device swap entries before deciding that eject is done. */
static int
storage_stage_ejected_swaps(struct storage_ejected_swap_entry **staged)
{
	FILE *procpt;
	char line[512], swap_path[256], device[32];
	int parse_status, parse_error, read_error, close_status, close_error, saved_errno;
	struct storage_ejected_swap_entry *head, *tail, *entry;

	if (!staged) {
		errno = EINVAL;
		return -1;
	}
	*staged = NULL;
	saved_errno = 0;
	errno = 0;
	procpt = fopen(PROC_SWAPS_FILE, "r");
	if (!procpt) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot read %s before ejected-device cleanup (errno %d)",
			   PROC_SWAPS_FILE, saved_errno);
		errno = saved_errno;
		return -1;
	}

	head = tail = NULL;
	parse_error = 0;
	errno = 0;
	if (!fgets(line, sizeof(line), procpt)) {
		parse_error = 1;
		if (!ferror(procpt))
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
	} else if (storage_ejected_parse_swaps_header(line) != 0) {
		parse_error = 1;
		saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
	}
	while (!parse_error) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;
		if (storage_ejected_parse_swap_line(line, swap_path,
						    sizeof(swap_path)) != 0) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		parse_status = storage_ejected_swap_device_name(swap_path, device,
							       sizeof(device));
		if (parse_status < 0) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		/*
		 * Keep absolute swap-file paths too. A swap file under a removable
		 * mount is otherwise invisible to raw-device matching and keeps the
		 * stale mount busy forever after physical unplug. Non-removable
		 * /dev nodes and relative paths are not safe to associate by path.
		 */
		if (parse_status == 0 &&
		    (swap_path[0] != '/' || strncmp(swap_path, "/dev/", 5) == 0))
			continue;

		entry = (struct storage_ejected_swap_entry *)malloc(sizeof(*entry));
		if (!entry) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, ENOMEM);
			break;
		}
		strcpy(entry->path, swap_path);
		if (parse_status == 1)
			strcpy(entry->device, device);
		else
			entry->device[0] = '\0';
		entry->next = NULL;
		if (tail)
			tail->next = entry;
		else
			head = entry;
		tail = entry;
	}
	read_error = ferror(procpt);
	if (read_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	errno = 0;
	close_status = fclose(procpt);
	close_error = (close_status != 0);
	if (close_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	if (!storage_ejected_inventory_complete(read_error, close_error,
						parse_error)) {
		if (saved_errno == 0)
			saved_errno = EIO;
		logmessage("Storage", "incomplete %s before ejected-device cleanup (read error=%d, close error=%d, malformed/truncated row or allocation failure=%d; errno=%d); leaving swap state untouched",
			   PROC_SWAPS_FILE, read_error, close_error, parse_error, saved_errno);
		free_storage_ejected_swaps(head);
		errno = saved_errno;
		return -1;
	}
	*staged = head;
	errno = 0;
	return 0;
}


/* Stage a complete partition inventory before any ejected mount is changed. */
static int
storage_stage_ejected_partitions(struct storage_ejected_partition_entry **staged)
{
	FILE *procpt;
	char line[512], device[32];
	int parse_status, parse_error, read_error, close_status, close_error, saved_errno;
	int header_seen;
	struct storage_ejected_partition_entry *head, *tail, *entry;

	if (!staged) {
		errno = EINVAL;
		return -1;
	}
	*staged = NULL;
	saved_errno = 0;
	errno = 0;
	procpt = fopen(PROC_PARTITIONS_FILE, "r");
	if (!procpt) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot read %s before ejected-device cleanup (errno %d)",
			   PROC_PARTITIONS_FILE, saved_errno);
		errno = saved_errno;
		return -1;
	}

	head = tail = NULL;
	parse_error = 0;
	header_seen = 0;
	while (1) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;
		parse_status = storage_ejected_parse_partition_line(line, device,
								    sizeof(device));
		if (parse_status < 0) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		if (parse_status == 2) {
			if (header_seen) {
				parse_error = 1;
				saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
				break;
			}
			header_seen = 1;
			continue;
		}
		if (parse_status == 0)
			continue;
		if (!header_seen) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		entry = (struct storage_ejected_partition_entry *)malloc(sizeof(*entry));
		if (!entry) {
			parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, ENOMEM);
			break;
		}
		strcpy(entry->device, device);
		entry->next = NULL;
		if (tail)
			tail->next = entry;
		else
			head = entry;
		tail = entry;
	}

	read_error = ferror(procpt);
	if (read_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	errno = 0;
	close_status = fclose(procpt);
	close_error = (close_status != 0);
	if (close_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	if (!storage_ejected_partition_inventory_complete(
			read_error, close_error, parse_error, header_seen)) {
		if (saved_errno == 0)
			saved_errno = header_seen ? EIO : EINVAL;
		logmessage("Storage", "incomplete %s before ejected-device cleanup (read error=%d, close error=%d, malformed/truncated row or allocation failure=%d; errno=%d); leaving mounts untouched",
			   PROC_PARTITIONS_FILE, read_error, close_error, parse_error, saved_errno);
		free_storage_ejected_partitions(head);
		errno = saved_errno;
		return -1;
	}
	*staged = head;
	errno = 0;
	return 0;
}

static int
storage_ejected_partition_is_active(const char *device,
				    const struct storage_ejected_partition_entry *entries)
{
	const struct storage_ejected_partition_entry *entry;
	if (!device || !*device)
		return 0;
	for (entry = entries; entry; entry = entry->next) {
		if (strcmp(entry->device, device) == 0)
			return 1;
	}
	return 0;
}

static int
storage_ejected_swap_file_is_on_ejected_mount(
	const char *swap_path,
	const struct storage_ejected_mount_entry *mounts,
	const struct storage_ejected_partition_entry *partitions)
{
	const struct storage_ejected_mount_entry *mount, *selected_mount = NULL;

	/*
	 * A swap file under a nested mount belongs to that deepest mount, not
	 * to an ejected ancestor whose directory is hidden below the child mount.
	 * Select the deepest matching mount before consulting device presence.
	 */
	for (mount = mounts; mount; mount = mount->next) {
		if (storage_ejected_swap_path_is_on_mount(swap_path, mount->mountpoint) &&
		    (!selected_mount || storage_ejected_mountpoint_is_more_specific(
				    mount->mountpoint, selected_mount->mountpoint)))
			selected_mount = mount;
	}

	if (!selected_mount)
		return 0;

	{
		const char *device_name =
			storage_ejected_mount_device_partition_name(selected_mount->device);

		return device_name &&
		       !storage_ejected_partition_is_active(device_name, partitions);
	}
}

static int
restore_home_dir(void)
{
	int lstat_status, lstat_error, readlink_error = 0;
	int managed_symlink = 0, path_present = 0;
	int symlink_status, symlink_error, status;
	ssize_t home_admin_link_length;
	char home_admin_target[sizeof("/home/root")];
	struct stat home_admin_stat;

	/*
	 * Use lstat before classifying the path. stat() follows symlinks, so an
	 * unrelated symlink to any existing directory would otherwise look like
	 * a legitimate /home/admin directory and bypass the managed-target gate.
	 */
	errno = 0;
	lstat_status = lstat("/home/admin", &home_admin_stat);
	lstat_error = errno;
	if (lstat_status == 0 && S_ISLNK(home_admin_stat.st_mode)) {
		errno = 0;
		home_admin_link_length = readlink(
			"/home/admin", home_admin_target, sizeof(home_admin_target));
		if (home_admin_link_length < 0)
			readlink_error = errno > 0 ? errno : EIO;
		else if ((size_t)home_admin_link_length >=
			 sizeof(home_admin_target))
			readlink_error = ENAMETOOLONG;
		else {
			home_admin_target[home_admin_link_length] = '\0';
			managed_symlink =
				(size_t)home_admin_link_length == sizeof("/home/root") - 1 &&
				strcmp(home_admin_target, "/home/root") == 0;
		}
	}

	status = storage_home_link_inspect_status(
		lstat_status, lstat_error,
		lstat_status == 0 && S_ISDIR(home_admin_stat.st_mode),
		lstat_status == 0 && S_ISLNK(home_admin_stat.st_mode),
		readlink_error, managed_symlink, &path_present);
	if (status != 0) {
		errno = status;
		logmessage("Storage",
			   "refusing to replace unexpected /home/admin entry (not the managed link or a real directory; status=%d)",
			   status);
		return status;
	}
	if (path_present)
		return 0;

	/* lstat confirmed ENOENT; create without unlinking a path that may race in. */
	errno = 0;
	symlink_status = symlink("/home/root", "/home/admin");
	symlink_error = errno;
	status = storage_home_link_create_status(symlink_status, symlink_error);
	if (status != 0) {
		errno = status;
		logmessage("Storage",
			   "failed to restore /home/admin link to /home/root (status=%d)",
			   status);
	}
	return status;
}

/* Retry failed physical-unplug cleanup without entering the app-start path. */
static void
storage_schedule_ejected_cleanup_retry(void)
{
	int marker_status, marker_errno, retry_status, saved_errno;

	saved_errno = errno;
	errno = 0;
	marker_status = nvram_set_int_temp("usb_unplug_ms", 1);
	if (marker_status != 0) {
		marker_errno = errno > 0 ? errno :
			(marker_status > 0 ? marker_status : EIO);
		retry_status = rc_notify_schedule_deferred_hotplug_retry(
			"on_unplug_mass_storage");
		if (retry_status != 0)
			logmessage("Storage",
				   "cannot persist unplug retry marker or queue PID 1 retry (marker_status=%d marker_errno=%d queue_status=%d)",
				   marker_status, marker_errno, retry_status);
		else
			logmessage("Storage",
				   "unplug retry marker write failed (status=%d); PID 1 retry queued",
				   marker_status);
	}
	init_schedule_alarm_earliest(5U);
	errno = saved_errno;
}

/*
 * Optware owns the /opt unmount because it must keep host links intact until
 * detachment is confirmed. Other storage mountpoints are left to this caller.
 * Re-read the complete mount table after the hook: a zero hook status may mean
 * /opt is already gone, while a different filesystem may now own the path.
 *
 * Return 1 when the original device still owns the mountpoint, 0 when it is
 * detached, and -1 when ownership cannot be verified or has changed.
 */
static int
storage_mountpoint_status_after_optware_hook(const char *expected_device,
					     const char *mountpoint)
{
	FILE *procpt;
	char line[512], devname[32], mpname[256];
	int expected_present, foreign_present;
	int mount_read_error, mount_close_error, mount_parse_error, saved_errno;

	if (!expected_device || !*expected_device || !mountpoint || !*mountpoint) {
		errno = EINVAL;
		return -1;
	}

	expected_present = 0;
	foreign_present = 0;
	saved_errno = 0;
	errno = 0;
	procpt = fopen(PROC_MOUNTS_FILE, "r");
	if (!procpt) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}

	mount_parse_error = 0;
	while (1) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;
		if (storage_ejected_parse_mount_line(line, devname, sizeof(devname),
						     mpname, sizeof(mpname)) != 0) {
			mount_parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		if (strcmp(mpname, mountpoint) != 0)
			continue;
		if (strcmp(devname, expected_device) == 0)
			expected_present = 1;
		else
			foreign_present = 1;
	}

	mount_read_error = ferror(procpt);
	if (mount_read_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	errno = 0;
	mount_close_error = (fclose(procpt) != 0);
	if (mount_close_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	if (!storage_ejected_inventory_complete(mount_read_error,
						mount_close_error,
						mount_parse_error)) {
		if (saved_errno == 0)
			saved_errno = EIO;
		errno = saved_errno;
		return -1;
	}

	return storage_ejected_mountpoint_post_hook_status(expected_present,
							 foreign_present);
}

static int
umount_ejected_locked(int storage_apps_stopped, int restart_storage_apps,
			      int *retry_storage_start)
{
	FILE *procpt;
	char line[512], devname[32], mpname[256];
	int active, result, saved_errno, hook_status, mount_status;
	int swapoff_status, swap_status;
	int mount_read_error, mount_close_error, mount_parse_error;
	int has_ejected_mounts, has_ejected_swaps, stop_status, rollback_status;
	int mount_count, start_status, home_status;
	struct storage_ejected_mount_entry *head, *entry;
	struct storage_ejected_mount_entry **insert_position;
	struct storage_ejected_partition_entry *partitions = NULL;
	struct storage_ejected_swap_entry *swaps = NULL, *swap_entry;

	head = NULL;
	saved_errno = 0;
	errno = 0;
	procpt = fopen(PROC_MOUNTS_FILE, "r");
	if (!procpt) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot read %s for ejected-device cleanup (errno %d)",
			   PROC_MOUNTS_FILE, saved_errno);
		(void)restore_home_dir();
		errno = saved_errno;
		return -1;
	}

	/*
	 * Collect and close the complete mount inventory before performing any
	 * unmount. A short/truncated row, read error, close error or allocation
	 * failure must not be mistaken for an absent device.
	 */
	mount_parse_error = 0;
	while (1) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;
		if (storage_ejected_parse_mount_line(line, devname, sizeof(devname),
						     mpname, sizeof(mpname)) != 0) {
			mount_parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		if (!is_valid_storage_device(devname))
			continue;

		entry = (struct storage_ejected_mount_entry *)malloc(sizeof(*entry));
		if (!entry) {
			mount_parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, ENOMEM);
			break;
		}
		strcpy(entry->device, devname);
		strcpy(entry->mountpoint, mpname);
		insert_position = &head;
		while (*insert_position &&
		       !storage_ejected_mountpoint_precedes_unmount(
			       mpname, (*insert_position)->mountpoint))
			insert_position = &(*insert_position)->next;
		entry->next = *insert_position;
		*insert_position = entry;
	}
	mount_read_error = ferror(procpt);
	if (mount_read_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	errno = 0;
	mount_close_error = (fclose(procpt) != 0);
	if (mount_close_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	if (!storage_ejected_inventory_complete(mount_read_error,
						mount_close_error,
						mount_parse_error)) {
		if (saved_errno == 0)
			saved_errno = EIO;
		logmessage("Storage", "incomplete %s during ejected-device cleanup (read error=%d, close error=%d, malformed/truncated row or allocation failure=%d; errno=%d)",
			   PROC_MOUNTS_FILE, mount_read_error, mount_close_error,
			   mount_parse_error, saved_errno);
		free_storage_ejected_mounts(head);
		(void)restore_home_dir();
		errno = saved_errno;
		return -1;
	}

	if (storage_stage_ejected_swaps(&swaps) != 0) {
		saved_errno = errno ? errno : EIO;
		free_storage_ejected_mounts(head);
		(void)restore_home_dir();
		errno = saved_errno;
		return -1;
	}
	if (!head && !swaps) {
		free_storage_ejected_swaps(swaps);
		return restore_home_dir() == 0 ? 0 : -1;
	}
	if (storage_stage_ejected_partitions(&partitions) != 0) {
		saved_errno = errno ? errno : EIO;
		free_storage_ejected_mounts(head);
		free_storage_ejected_swaps(swaps);
		(void)restore_home_dir();
		errno = saved_errno;
		return -1;
	}

	/*
	 * Physical removal is reported after the device has disappeared. Stop
	 * storage-backed daemons before dropping their stale mount paths, then
	 * restart them only after the remaining mount inventory is known.
	 */
	has_ejected_mounts = 0;
	for (entry = head; entry; entry = entry->next) {
		active = storage_ejected_partition_is_active(entry->device + 5,
							     partitions);
		if (!active) {
			has_ejected_mounts = 1;
			break;
		}
	}
	has_ejected_swaps = 0;
	for (swap_entry = swaps; swap_entry; swap_entry = swap_entry->next) {
		if (swap_entry->device[0]) {
			if (!storage_ejected_partition_is_active(swap_entry->device, partitions)) {
				has_ejected_swaps = 1;
				break;
			}
		} else if (storage_ejected_swap_file_is_on_ejected_mount(
				   swap_entry->path, head, partitions)) {
			has_ejected_swaps = 1;
			break;
		}
	}
	if (!head && !has_ejected_swaps) {
		free_storage_ejected_partitions(partitions);
		free_storage_ejected_swaps(swaps);
		return restore_home_dir() == 0 ? 0 : -1;
	}

	/*
	 * A removable disk may back a raw swap partition without any mounted
	 * filesystem. Recheck every swap device absent from /proc/partitions,
	 * including swap-only disks that have no /proc/mounts entry.
	 */
	swapoff_status = 0;
	saved_errno = 0;
	for (swap_entry = swaps; swap_entry; swap_entry = swap_entry->next) {
		if (swap_entry->device[0]) {
			if (storage_ejected_partition_is_active(swap_entry->device, partitions))
				continue;
		} else if (!storage_ejected_swap_file_is_on_ejected_mount(
				   swap_entry->path, head, partitions)) {
			continue;
		}
		errno = 0;
		if (swap_entry->device[0])
			swap_status = try_device_swapoff(swap_entry->device);
		else
			swap_status = swapoff(swap_entry->path);
		if (swap_status != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "refusing ejected-device cleanup because swapoff failed for %s (status %d, errno %d)",
				   swap_entry->path, swap_status, saved_errno);
			swapoff_status = -1;
		}
	}

	if (has_ejected_mounts && !storage_apps_stopped) {
		errno = 0;
		stop_status = stop_stor_apps();
		if (stop_status != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			rollback_status = storage_rollback_stor_apps_after_stop_failure(
				"physical hotplug eject", stop_status, retry_storage_start);
			logmessage("Storage",
				   "ejected-device cleanup aborted because storage services did not stop (stop=%d, rollback=%d)",
				   stop_status, rollback_status);
			free_storage_ejected_mounts(head);
			free_storage_ejected_partitions(partitions);
			free_storage_ejected_swaps(swaps);
			(void)restore_home_dir();
			errno = saved_errno;
			return -1;
		}
	}

	result = 0;
	if (!storage_ejected_may_unmount_device(1, swapoff_status)) {
		logmessage("Storage", "skipping all ejected-device unmounts because swapoff did not complete");
		result = -1;
	} else {
	for (entry = head; entry; entry = entry->next) {
		active = storage_ejected_partition_is_active(entry->device + 5,
							     partitions);
		if (active)
			continue;

		errno = 0;
		hook_status = eval("/usr/bin/opt-umount.sh", entry->device,
				   entry->mountpoint);
		if (hook_status != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "refusing to unmount ejected device %s from %s because Optware teardown failed (status %d)",
				   entry->device, entry->mountpoint, hook_status);
			result = -1;
			continue;
		}

		mount_status = storage_mountpoint_status_after_optware_hook(
			entry->device, entry->mountpoint);
		if (mount_status < 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "refusing to unmount ejected device %s from %s because mountpoint ownership could not be confirmed after Optware teardown (errno %d)",
				   entry->device, entry->mountpoint, saved_errno);
			result = -1;
			continue;
		}
		if (mount_status == 0) {
			(void)rmdir(entry->mountpoint);
			continue;
		}

		errno = 0;
		if (umount(entry->mountpoint) != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "failed to unmount ejected device %s from %s (errno %d)",
				   entry->device, entry->mountpoint, saved_errno);
			result = -1;
		} else {
			(void)rmdir(entry->mountpoint);
		}
	}
	}

	free_storage_ejected_mounts(head);
	free_storage_ejected_partitions(partitions);
	free_storage_ejected_swaps(swaps);

	if (has_ejected_mounts && restart_storage_apps) {
		/*
		 * A failed Optware hook or unmount leaves an ejected mountpoint in
		 * place. Do not relaunch daemons against that stale mount; retry the
		 * cleanup first, then restart only after every ejected mount is gone.
		 */
		if (result != 0) {
			logmessage("Storage", "leaving storage applications stopped because physical eject cleanup was incomplete; scheduling unmount retry");
		} else {
			errno = 0;
			mount_count = count_stor_mountpoint();
			if (mount_count > 0) {
				start_status = start_stor_apps();
				if (start_status != 0) {
					int start_errno = errno;
					int marker_status, marker_errno, queue_status = 0, retry_status;

					if (saved_errno == 0)
						saved_errno = start_errno > 0 ? start_errno :
							(start_status > 0 ? start_status : EIO);
					logmessage("Storage", "storage applications failed to restart after physical eject (status=%d)",
						   start_status);

					errno = 0;
					marker_status = nvram_set_int_temp("usb_hotplug_ms", 1);
					marker_errno = errno;
					if (marker_status != 0) {
						queue_status = rc_notify_schedule_deferred_hotplug_retry(
							"on_hotplug_mass_storage");
						retry_status = storage_deferred_retry_queue_status(
							marker_status, marker_errno, queue_status);
						if (retry_status != 0)
							logmessage("Storage",
								   "cannot persist storage application restart marker or queue PID 1 retry (marker_status=%d marker_errno=%d queue_status=%d)",
								   marker_status, marker_errno, queue_status);
						else
							logmessage("Storage",
								   "storage restart marker write failed (status=%d); PID 1 retry queued",
								   marker_status);
					}
					init_schedule_alarm_earliest(5U);
					result = -1;
				}
			} else if (mount_count == 0) {
#if defined(APP_NFSD)
				unload_nfsd();
#endif
			} else {
				logmessage("Storage", "remaining storage mount inventory is unknown after physical eject; leaving storage applications stopped");
				result = -1;
			}
		}
	}

	if (result != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	home_status = restore_home_dir();
	if (home_status != 0) {
		if (saved_errno == 0)
			saved_errno = home_status;
		result = -1;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

int
umount_ejected(void)
{
	int storage_lock, result, saved_errno = 0;
	int retry_storage_start = 0;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot acquire storage operation lock for ejected-device cleanup (errno %d)",
			   saved_errno);
		storage_schedule_ejected_cleanup_retry();
		errno = saved_errno;
		return -1;
	}

	result = umount_ejected_locked(0, 1, &retry_storage_start);
	if (result != 0)
		saved_errno = storage_ejected_first_errno(0, errno);
	file_unlock(storage_lock);
	if (retry_storage_start)
		(void)storage_queue_rollback_start_retry("physical hotplug eject",
							 &saved_errno);
	if (result != 0) {
		storage_schedule_ejected_cleanup_retry();
		errno = saved_errno;
	}
	return result;
}

struct storage_unmount_mount_entry {
	char device[32];
	char mountpoint[256];
	struct storage_unmount_mount_entry *next;
};

static void
free_storage_unmount_mounts(struct storage_unmount_mount_entry *entry)
{
	struct storage_unmount_mount_entry *next;

	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}

/*
 * Take one complete storage-mount snapshot for the entire safe-removal
 * operation. No per-partition hook/unmount may run until this succeeds.
 */
static int
storage_stage_unmount_mounts(struct storage_unmount_mount_entry **staged)
{
	FILE *procpt;
	char line[512], devname[32], mpname[256];
	int mount_read_error, mount_close_error, mount_parse_error, saved_errno;
	struct storage_unmount_mount_entry *head, *entry;
	struct storage_unmount_mount_entry **insert_position;

	if (!staged) {
		errno = EINVAL;
		return -1;
	}
	*staged = NULL;

	saved_errno = 0;
	errno = 0;
	procpt = fopen(PROC_MOUNTS_FILE, "r");
	if (!procpt) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot read %s before safe removal (errno %d)",
			   PROC_MOUNTS_FILE, saved_errno);
		errno = saved_errno;
		return -1;
	}

	head = NULL;
	mount_parse_error = 0;
	while (1) {
		errno = 0;
		if (!fgets(line, sizeof(line), procpt))
			break;
		if (storage_ejected_parse_mount_line(line, devname, sizeof(devname),
						     mpname, sizeof(mpname)) != 0) {
			mount_parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			break;
		}
		if (!is_valid_storage_device(devname))
			continue;

		entry = (struct storage_unmount_mount_entry *)malloc(sizeof(*entry));
		if (!entry) {
			mount_parse_error = 1;
			saved_errno = storage_ejected_first_errno(saved_errno, ENOMEM);
			break;
		}
		strcpy(entry->device, devname);
		strcpy(entry->mountpoint, mpname);
		insert_position = &head;
		while (*insert_position &&
		       !storage_ejected_mountpoint_precedes_unmount(
			       mpname, (*insert_position)->mountpoint))
			insert_position = &(*insert_position)->next;
		entry->next = *insert_position;
		*insert_position = entry;
	}

	mount_read_error = ferror(procpt);
	if (mount_read_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	errno = 0;
	mount_close_error = (fclose(procpt) != 0);
	if (mount_close_error)
		saved_errno = storage_ejected_first_errno(saved_errno, errno);
	if (!storage_ejected_inventory_complete(mount_read_error,
						mount_close_error,
						mount_parse_error)) {
		if (saved_errno == 0)
			saved_errno = EIO;
		logmessage("Storage", "incomplete %s before safe removal (read error=%d, close error=%d, malformed/truncated row or allocation failure=%d); leaving mounts untouched (errno %d)",
			   PROC_MOUNTS_FILE, mount_read_error,
			   mount_close_error, mount_parse_error, saved_errno);
		free_storage_unmount_mounts(head);
		errno = saved_errno;
		return -1;
	}

	*staged = head;
	errno = 0;
	return 0;
}

static int
storage_unmount_staged_disk_mounts(const char *disk,
				   struct storage_unmount_mount_entry *mounts)
{
	struct storage_unmount_mount_entry *entry;
	int result, hook_status, saved_errno, mount_status;

	if (!disk || !*disk) {
		errno = EINVAL;
		return -1;
	}

	saved_errno = 0;
	result = 0;
	for (entry = mounts; entry; entry = entry->next) {
		if (!storage_ejected_mount_matches_disk(entry->device, disk))
			continue;

		errno = 0;
		hook_status = eval("/usr/bin/opt-umount.sh", entry->device,
				   entry->mountpoint);
		if (hook_status != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "refusing to unmount %s from %s because Optware teardown failed (status %d, errno %d)",
				   entry->device, entry->mountpoint, hook_status, saved_errno);
			result = -1;
			continue;
		}
		mount_status = storage_mountpoint_status_after_optware_hook(
			entry->device, entry->mountpoint);
		if (mount_status < 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "refusing to unmount %s from %s because mountpoint ownership could not be confirmed after Optware teardown (errno %d)",
				   entry->device, entry->mountpoint, saved_errno);
			result = -1;
			continue;
		}
		if (mount_status == 0) {
			(void)rmdir(entry->mountpoint);
			continue;
		}
		errno = 0;
		if (umount(entry->mountpoint) != 0) {
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
			logmessage("Storage", "failed to unmount %s from %s (errno %d)",
				   entry->device, entry->mountpoint, saved_errno);
			result = -1;
		} else {
			(void)rmdir(entry->mountpoint);
		}
	}

	if (result != 0)
		errno = saved_errno > 0 ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

int
count_stor_mountpoint(void)
{
	struct storage_unmount_mount_entry *mounts, *entry;
	int count;

	mounts = NULL;
	if (storage_stage_unmount_mounts(&mounts) != 0)
		return storage_mount_inventory_result(0, 1);

	count = 0;
	for (entry = mounts; entry; entry = entry->next)
		count++;
	free_storage_unmount_mounts(mounts);
	return storage_mount_inventory_result(count, 0);
}

static int
umount_stor_path_range(disk_info_t *disks_info, int port_b, int port_e,
		       int filter_ports, const char *dev_name, int do_spindown)
{
	disk_info_t *follow_disk;
	partition_info_t *follow_partition;
	struct storage_unmount_mount_entry *mounts;
	int result, swapoff_status, swap_status, disk_status, saved_errno;

	if (!disks_info) {
		errno = EINVAL;
		logmessage("Storage", "cannot inspect storage topology before safe removal");
		rc_service_lifecycle_restore_errno(EINVAL);
		return -1;
	}

	/*
	 * Validate one mount inventory for every selected disk before changing
	 * swap or mount state; later partitions must not trigger late reads.
	 */
	if (storage_stage_unmount_mounts(&mounts) != 0)
		return -1;

	/*
	 * Resolve all selected swaps before unmounting any selected disk. A
	 * later unknown/failed swap record must not follow an earlier unmount.
	 */
	saved_errno = 0;
	swapoff_status = 0;
	for (follow_disk = disks_info; follow_disk != NULL; follow_disk = follow_disk->next) {
		if (filter_ports &&
		    ((int)follow_disk->port_root < port_b ||
		     (int)follow_disk->port_root > port_e))
			continue;
		if (dev_name &&
		    (!follow_disk->device || strcmp(follow_disk->device, dev_name) != 0))
			continue;

		for (follow_partition = follow_disk->partitions;
		     follow_partition != NULL; follow_partition = follow_partition->next) {
			if (!follow_partition->swapon)
				continue;

			errno = 0;
			swap_status = try_device_swapoff(follow_partition->device);
			if (swap_status != 0) {
				saved_errno = storage_ejected_first_errno(saved_errno, errno);
				logmessage("Storage", "failed to disable swap on /dev/%s (status %d, errno %d)",
					   follow_partition->device ? follow_partition->device : "(unknown)",
					   swap_status, saved_errno);
				swapoff_status = -1;
			}
		}
	}

	if (!storage_ejected_may_unmount_device(1, swapoff_status)) {
		logmessage("Storage", "skipping all selected unmounts because swapoff did not complete");
		free_storage_unmount_mounts(mounts);
		errno = saved_errno;
		return -1;
	}

	result = 0;
	for (follow_disk = disks_info; follow_disk != NULL; follow_disk = follow_disk->next) {
		if (filter_ports &&
		    ((int)follow_disk->port_root < port_b ||
		     (int)follow_disk->port_root > port_e))
			continue;
		if (dev_name &&
		    (!follow_disk->device || strcmp(follow_disk->device, dev_name) != 0))
			continue;
		if (!follow_disk->device || !*follow_disk->device) {
			saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);
			logmessage("Storage", "cannot safely remove a disk with no device identity (errno %d)",
				   saved_errno);
			result = -1;
			continue;
		}

		errno = 0;
		disk_status = storage_unmount_staged_disk_mounts(follow_disk->device, mounts);
		if (disk_status != 0)
			saved_errno = storage_ejected_first_errno(saved_errno, errno);
		if (do_spindown && follow_disk->port_root != MMC_VIRT_PORT_ID) {
			if (disk_status == 0) {
				spindown_hdd(follow_disk->device);
			} else {
				logmessage("Storage", "skipping spindown for %s because unmount did not complete",
					   follow_disk->device);
			}
		}
		if (disk_status != 0)
			result = -1;
	}

	free_storage_unmount_mounts(mounts);
	if (result != 0)
		errno = saved_errno > 0 ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

int
umount_stor_path(disk_info_t *disks_info, int port, const char *dev_name, int do_spindown)
{
	return umount_stor_path_range(disks_info, port, port, port != 0,
				      dev_name, do_spindown);
}

int
stop_stor_apps(void)
{
	int need_restart_fw = 0;
	int firewall_refresh_blocked = 0;
#if defined (APP_FTPD)
	int ftp_final_presence, ftp_stop_status;
	int ftp_probe_errno, ftp_state_status;
#endif
#if defined (APP_TRMD)
	int torrent_initial_presence, torrent_final_presence;
#endif
#if defined (APP_TRMD) || defined (APP_ARIA)
	int group_stop_errno;
#endif
#if defined (APP_ARIA)
	int aria_initial_presence, aria_final_presence;
#endif
#if defined (APP_NFSD) || defined (APP_SMBD) || defined (APP_MINIDLNA) || \
    defined (APP_FIREFLY) || defined (APP_TRMD) || defined (APP_ARIA)
	int group_stop_status;
#endif
	int stop_status = 0;
	int firewall_status;
	int first_error_errno = 0;

#if defined (APP_NFSD)
	group_stop_status = stop_nfsd_locked();
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "NFS server did not stop cleanly; storage removal must be aborted");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
#endif
#if defined (APP_SMBD)
	group_stop_status = stop_samba_locked(0);
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "Samba server did not stop cleanly; storage removal must be aborted");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
#endif
#if defined (APP_FTPD)
	ftp_stop_status = stop_ftp_locked(&ftp_final_presence);
	if (ftp_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "FTP server did not stop cleanly; storage removal must be aborted");
		stop_status = storage_service_stop_status_merge(stop_status, ftp_stop_status);
	}
	need_restart_fw |= ftp_storage_stop_needs_firewall_refresh(ftp_final_presence);
	firewall_refresh_blocked |=
		!storage_service_stop_firewall_refresh_allowed(ftp_final_presence);
#endif
#if defined (APP_MINIDLNA)
	group_stop_status = stop_dms_locked();
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "storage removal must be aborted because MiniDLNA did not stop");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
#endif
#if defined (APP_FIREFLY)
	group_stop_status = stop_itunes_locked();
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "storage removal must be aborted because Firefly did not stop");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
#endif
#if defined (APP_TRMD)
	torrent_initial_presence = is_torrent_run();
	group_stop_status = stop_torrent_locked();
	group_stop_errno = errno;
	torrent_final_presence = is_torrent_run();
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = group_stop_errno > 0 ? group_stop_errno : EIO;
		logmessage("Storage", "storage removal must be aborted because Transmission did not stop");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
	need_restart_fw |= storage_service_stop_firewall_refresh_needed(
		torrent_initial_presence, torrent_final_presence);
	firewall_refresh_blocked |=
		!storage_service_stop_firewall_refresh_allowed(torrent_final_presence);
#endif
#if defined (APP_ARIA)
	aria_initial_presence = is_aria_run();
	group_stop_status = stop_aria_locked();
	group_stop_errno = errno;
	aria_final_presence = is_aria_run();
	if (group_stop_status != 0) {
		if (first_error_errno == 0)
			first_error_errno = group_stop_errno > 0 ? group_stop_errno : EIO;
		logmessage("Storage", "storage removal must be aborted because Aria did not stop");
	}
	stop_status = storage_service_stop_status_merge(stop_status, group_stop_status);
	need_restart_fw |= storage_service_stop_firewall_refresh_needed(
		aria_initial_presence, aria_final_presence);
	firewall_refresh_blocked |=
		!storage_service_stop_firewall_refresh_allowed(aria_final_presence);
#endif

	if (need_restart_fw && !firewall_refresh_blocked) {
#if defined (APP_FTPD)
		/*
		 * Other storage-daemon stops may take time. Re-sample FTP immediately
		 * before the global firewall/UPnP rebuild so a respawn cannot be
		 * mistaken for a safely absent daemon during USB eject.
		 */
		errno = 0;
		ftp_final_presence = is_ftp_run();
		ftp_probe_errno = errno;
		ftp_state_status = ftp_stop_firewall_state_status(
			ftp_final_presence, ftp_probe_errno);
		if (ftp_state_status != 0) {
			firewall_refresh_blocked = 1;
			if (first_error_errno == 0)
				first_error_errno = ftp_state_status;
			stop_status = storage_service_stop_status_merge(
				stop_status, -1);
			logmessage("Storage",
				   "refusing firewall/UPnP refresh because FTP is not confirmed absent (state=%d, errno=%d)",
				   ftp_final_presence, ftp_state_status);
		}
#endif
		if (!firewall_refresh_blocked) {
			errno = 0;
			firewall_status = restart_firewall();
			if (firewall_status != 0) {
				if (first_error_errno == 0)
					first_error_errno = errno > 0 ? errno : EIO;
				logmessage("Storage", "firewall/UPnP refresh failed after storage stop (status=%d)",
					   firewall_status);
			}
			stop_status = rc_first_service_start_status(stop_status, firewall_status);
		}
	}

	if (stop_status != 0)
		errno = first_error_errno > 0 ? first_error_errno : EIO;
	return stop_status;
}

int
start_stor_apps(void)
{
	int need_restart_fw = 0;
	int start_status = 0;
	int first_error_errno = 0;
	int firewall_status;
#if defined (APP_FTPD) || defined (APP_SMBD) || defined (APP_NFSD) || \
    defined (APP_MINIDLNA) || defined (APP_FIREFLY) || \
    defined (APP_TRMD) || defined (APP_ARIA)
	int service_status;
#endif

#if defined (APP_FTPD)
	{
		int ftp_run_before, ftp_run_after, ftp_run_started = 0;

		ftp_run_before = is_ftp_run();
		errno = 0;
		service_status = run_ftp_with_start_state(&ftp_run_started);
		first_error_errno = rc_first_service_start_errno(
			first_error_errno, service_status, errno);
		if (service_status != 0)
			logmessage("Storage", "FTP startup did not reach its daemon postconditions");
		start_status = rc_first_service_start_status(start_status, service_status);
		ftp_run_after = is_ftp_run();

		/*
		 * A confirmed absence removes stale FTP rules. A newly launched or
		 * known ABSENT->RUNNING daemon needs publication. UNKNOWN is not a
		 * reason to rebuild global firewall/UPnP state: an existing FTP data
		 * session may be active, and run_ftp() deliberately fails closed.
		 */
		if (ftp_start_firewall_reconcile_needed(
			    ftp_run_before, ftp_run_after, ftp_run_started))
			need_restart_fw = 1;
	}
#endif
#if defined (APP_SMBD)
	{
		struct process_snapshot nmbd_before_snapshot, nmbd_after_snapshot;
		enum process_presence nmbd_before_presence, nmbd_after_presence;
		int wins_before_enabled = 0, wins_before_state_known = 0;
		int wins_after_enabled = 0, wins_after_state_known = 0;
		int wins_before_read_status, wins_after_read_status;
		int wins_refresh_status, wins_refresh_errno;

		memset(&nmbd_before_snapshot, 0, sizeof(nmbd_before_snapshot));
		memset(&nmbd_after_snapshot, 0, sizeof(nmbd_after_snapshot));
		errno = 0;
		nmbd_before_presence = process_inventory_scan(
			"nmbd", &nmbd_before_snapshot);

		/*
		 * Keep the selector that governed the pre-hotplug daemon alongside
		 * the post-start selector. A concurrent WINS 1 -> 0 transition must
		 * still reload DNSMasq to withdraw a previously published option 44.
		 */
		errno = 0;
		wins_before_read_status = samba_read_boolean_status(
			"wins_enable", 1, &wins_before_enabled);
		wins_before_state_known = (wins_before_read_status == 0);
		if (!wins_before_state_known)
			logmessage("Storage",
				   "cannot read WINS selector before Samba startup; DHCP refresh will be conservative");

		errno = 0;
		service_status = run_samba();
		first_error_errno = rc_first_service_start_errno(
			first_error_errno, service_status, errno);
		if (service_status != 0)
			logmessage("Storage", "Samba startup did not reach its daemon postconditions");
		start_status = rc_first_service_start_status(start_status, service_status);

		/*
		 * Storage hotplug starts Samba through this shared path rather than
		 * restart_smbd(). Reconcile DNSMasq when nmbd changes presence, and
		 * also when a failed start leaves it absent at both inventory reads:
		 * that unchanged inventory can hide a stale pre-crash WINS option.
		 */
		errno = 0;
		nmbd_after_presence = process_inventory_scan(
			"nmbd", &nmbd_after_snapshot);
		if (samba_nmbd_dhcp_refresh_required(
			    nmbd_before_presence, nmbd_after_presence,
			    service_status)) {
			errno = 0;
			wins_after_read_status = samba_read_boolean_status(
				"wins_enable", 1, &wins_after_enabled);
			wins_after_state_known = (wins_after_read_status == 0);
			if (!wins_after_state_known)
				logmessage("Storage",
					   "cannot read WINS selector after Samba startup; DHCP refresh is required");
			if (samba_wins_dhcp_refresh_required_for_restart(
				    wins_before_enabled, wins_before_state_known,
				    wins_after_enabled, wins_after_state_known, 1)) {
				errno = 0;
				wins_refresh_status = notify_rc_status(RCN_RESTART_DHCPD);
				wins_refresh_errno = errno;
				if (wins_refresh_status != 0) {
					if (wins_refresh_errno <= 0)
						wins_refresh_errno = EIO;
					first_error_errno = rc_first_service_start_errno(
						first_error_errno, wins_refresh_status,
						wins_refresh_errno);
					start_status = rc_first_service_start_status(
						start_status, wins_refresh_status);
					logmessage("Storage",
						   "cannot queue DNSMasq refresh after nmbd startup/presence reconciliation (status=%d, errno=%d)",
						   wins_refresh_status, wins_refresh_errno);
				}
			}
		}
		process_snapshot_release(&nmbd_before_snapshot);
		process_snapshot_release(&nmbd_after_snapshot);
	}
#endif
#if defined (APP_NFSD)
	errno = 0;
	service_status = run_nfsd_locked();
	first_error_errno = rc_first_service_start_errno(
		first_error_errno, service_status, errno);
	if (service_status != 0)
		logmessage("Storage", "NFS startup did not complete successfully");
	start_status = rc_first_service_start_status(start_status, service_status);
#endif
#if defined (APP_MINIDLNA)
	errno = 0;
	service_status = run_dms(0);
	first_error_errno = rc_first_service_start_errno(
		first_error_errno, service_status, errno);
	start_status = rc_first_service_start_status(start_status, service_status);
#endif
#if defined (APP_FIREFLY)
	errno = 0;
	service_status = run_itunes_with_start_state();
	first_error_errno = rc_first_service_start_errno(
		first_error_errno, service_status, errno);
	if (service_status != 0)
		logmessage("Storage", "Firefly startup did not reach its daemon postconditions");
	start_status = rc_first_service_start_status(start_status, service_status);
#endif
#if defined (APP_TRMD)
	{
		enum process_presence torrent_run_before, torrent_run_after;
		int torrent_run_started = 0;

		torrent_run_before = is_torrent_run();
		errno = 0;
		service_status = run_torrent_with_start_state(&torrent_run_started);
		first_error_errno = rc_first_service_start_errno(
			first_error_errno, service_status, errno);
		if (service_status != 0)
			logmessage("Storage", "Transmission startup did not reach its daemon postconditions");
		start_status = rc_first_service_start_status(start_status, service_status);
		torrent_run_after = is_torrent_run();
		if (storage_service_start_firewall_refresh_needed(
			    torrent_run_before, torrent_run_after, torrent_run_started))
			need_restart_fw = 1;
	}
#endif
#if defined (APP_ARIA)
	{
		enum process_presence aria_run_before, aria_run_after;
		int aria_run_started = 0;

		aria_run_before = is_aria_run();
		errno = 0;
		service_status = run_aria_with_start_state(&aria_run_started);
		first_error_errno = rc_first_service_start_errno(
			first_error_errno, service_status, errno);
		if (service_status != 0)
			logmessage("Storage", "Aria startup did not reach its daemon postconditions");
		start_status = rc_first_service_start_status(start_status, service_status);
		aria_run_after = is_aria_run();
		if (storage_service_start_firewall_refresh_needed(
			    aria_run_before, aria_run_after, aria_run_started))
			need_restart_fw = 1;
	}
#endif

	if (need_restart_fw) {
		errno = 0;
		firewall_status = restart_firewall();
		first_error_errno = rc_first_service_start_errno(
			first_error_errno, firewall_status, errno);
		if (firewall_status != 0)
			logmessage("Storage", "firewall/UPnP refresh failed after storage start (status=%d)",
				   firewall_status);
		start_status = rc_first_service_start_status(start_status, firewall_status);
	}

	if (start_status != 0)
		rc_service_lifecycle_restore_errno(first_error_errno);

	return start_status;
}


/* A failed service-stop preflight leaves storage mounted. PID 1 can
 * restore stopped daemons synchronously because it owns authoritative LAN
 * readiness; short-lived RC applets must return a retry request so their
 * caller can queue a PID 1 start after releasing storage_operation_lock.
 * Start routines remain tri-state/idempotent and refuse duplicate launches
 * when a daemon is still RUNNING or UNKNOWN. */
static int
storage_queue_rollback_start_retry(const char *operation, int *saved_errno)
{
	int retry_status, retry_errno;

	errno = 0;
	retry_status = rc_notify_schedule_deferred_hotplug_retry(
		"on_hotplug_mass_storage");
	if (retry_status == 0) {
		logmessage("Storage",
			   "queued storage application restart with PID 1 after %s",
			   operation ? operation : "failed storage-stop rollback");
		return 0;
	}

	retry_errno = retry_status > 0 ? retry_status : (errno > 0 ? errno : EIO);
	logmessage("Storage",
		   "cannot queue storage application restart with PID 1 after %s (status=%d, errno=%d)",
		   operation ? operation : "failed storage-stop rollback",
		   retry_status, retry_errno);
	if (saved_errno && *saved_errno == 0)
		*saved_errno = retry_errno;
	errno = retry_errno;
	return retry_errno;
}


static int
storage_rollback_stor_apps_after_stop_failure(const char *operation,
						      int stop_status,
						      int *retry_storage_start)
{
	int saved_errno, start_status, result;

	if (retry_storage_start)
		*retry_storage_start = 0;
	if (stop_status == 0)
		return 0;

	saved_errno = errno ? errno : EIO;
	if (storage_start_apps_defer_to_pid1((int)getpid())) {
		if (!retry_storage_start) {
			errno = EINVAL;
			return storage_service_stop_status_merge(stop_status, -1);
		}
		*retry_storage_start = 1;
		logmessage("Storage",
			   "storage application rollback after %s deferred to PID 1 because bridge readiness is process-local (stop=%d)",
			   operation ? operation : "failed stop", stop_status);
		errno = saved_errno;
		return stop_status;
	}

	start_status = start_stor_apps();
	if (retry_storage_start)
		*retry_storage_start = storage_stop_failure_rollback_retry_required(
			0, start_status);
	result = storage_service_stop_status_merge(stop_status, start_status);
	if (start_status != 0)
		logmessage("Storage",
			   "storage application rollback after %s was incomplete; requesting a PID 1 retry (stop=%d, restart=%d)",
			   operation ? operation : "failed stop", stop_status,
			   start_status);
	errno = saved_errno;
	return result;
}


static int
storage_optware_start_result_read(void)
{
	unsigned char child_status = 1;
	ssize_t bytes_read;
	unsigned int interruptions = 0;
	int result;

	if (storage_optware_result_fd < 0)
		return STORAGE_OPTWARE_START_CHILD_NONE;

	do {
		bytes_read = read(storage_optware_result_fd, &child_status,
				  sizeof(child_status));
	} while (bytes_read < 0 &&
		 rc_io_retry_on_eintr(errno, &interruptions));

	if (bytes_read < 0) {
		int saved_errno = errno > 0 ? errno : EIO;

		result = storage_optware_start_read_error_result(saved_errno);
		if (result == STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
			logmessage("Storage",
				   "cannot read deferred Optware startup result; retaining worker channel for retry (errno %d)",
				   saved_errno);
			errno = saved_errno;
		}
		/* Close the descriptor only after a terminal result or EOF. */
		return result;
	}

	result = storage_optware_start_decode_result((int)bytes_read,
						     (int)child_status);
	close(storage_optware_result_fd);
	storage_optware_result_fd = -1;

	return result;
}

static int
storage_optware_start_async(void)
{
	int pipe_fd[2], command_status, signal_reset_status;
	int authorization_status, failure_errno;
	unsigned char child_result;
	ssize_t written;
	unsigned int interruptions = 0;
	pid_t child;

	/* A live result channel owns this single startup attempt. */
	if (storage_optware_result_fd >= 0)
		return -1;

	/*
	 * Optware init.d hooks are user-controlled code and may open wildcard
	 * listeners. Apply the same firewall/mode authorization as built-in
	 * protected listeners before forking the removable-storage worker.
	 * Returning failure leaves usb_opt_start pending for a later retry.
	 */
	authorization_status =
		services_protected_listener_start_status("removable-storage Optware services");
	if (authorization_status != 0) {
		failure_errno = authorization_status > 0 ? authorization_status : EIO;
		errno = failure_errno;
		logmessage("Storage",
			   "deferring removable-storage Optware startup until router firewall authorization is verified (status=%d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	if (pipe(pipe_fd) != 0) {
		failure_errno = errno > 0 ? errno : EIO;
		logmessage("Storage",
			   "cannot create deferred Optware startup result pipe (errno %d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	if (storage_optware_configure_result_pipe(pipe_fd[0], pipe_fd[1]) != 0)
		goto failed;

	child = fork();
	if (child < 0)
		goto failed;

	if (child == 0) {
		close(pipe_fd[0]);
		signal_reset_status = rc_child_signal_reset_status();
		if (signal_reset_status != 0) {
			logmessage("Storage",
				   "cannot reset inherited signal state for Optware worker (status %d)",
				   signal_reset_status);
			child_result = 1;
			do {
				written = write(pipe_fd[1], &child_result, sizeof(child_result));
			} while (written < 0 &&
				 rc_io_retry_on_eintr(errno, &interruptions));
			close(pipe_fd[1]);
			(void)kill(1, SIGALRM);
			_exit(1);
		}
		command_status = system("/usr/bin/opt-start.sh");
		child_result = (command_status != -1 &&
				WIFEXITED(command_status) &&
				WEXITSTATUS(command_status) == 0) ? 0 : 1;
		do {
			written = write(pipe_fd[1], &child_result, sizeof(child_result));
		} while (written < 0 &&
			 rc_io_retry_on_eintr(errno, &interruptions));
		close(pipe_fd[1]);
		/* Wake PID 1 after publishing the result; SIGCHLD remains safely reaped there. */
		(void)kill(1, SIGALRM);
		_exit(child_result == 0 ? 0 : 1);
	}

	close(pipe_fd[1]);
	storage_optware_result_fd = pipe_fd[0];
	logmessage("Storage", "started deferred Optware service startup (pid %d)", (int)child);
	return 0;

failed:
	failure_errno = errno > 0 ? errno : EIO;
	logmessage("Storage",
		   "cannot launch deferred Optware startup worker (errno %d)",
		   failure_errno);
	close(pipe_fd[0]);
	close(pipe_fd[1]);
	rc_service_lifecycle_restore_errno(failure_errno);
	return -1;
}

static int
try_start_stor_apps(void)
{
	int storage_lock;
	int mounted_devices;
	int storage_errno;
	int need_optware = 0, hotplug_enabled = 0;
	int optware_status, optware_error;
	int hotplug_status, hotplug_error;
	int marker_status, ack_status;
	int child_result;
	int integrated_start_status = 0;
	int integrated_start_errno = 0;
	int result_status;

	/*
	 * Serialize integrated storage-service startup with safe removal, but do
	 * not run the external Optware hooks under storage.lock. Their worker owns
	 * only the separate Optware lifecycle lock after this lock is released.
	 */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		storage_errno = errno > 0 ? errno : EIO;
		logmessage("Storage", "cannot acquire storage operation lock; deferring storage application startup (errno=%d)",
			   storage_errno);
		rc_service_lifecycle_restore_errno(storage_errno);
		return -1;
	}

	mounted_devices = storage_has_mounted_devices("starting storage applications");
	if (mounted_devices < 0) {
		storage_errno = errno > 0 ? errno : EIO;
		file_unlock(storage_lock);
		rc_service_lifecycle_restore_errno(storage_errno);
		return -1;
	}

	/*
	 * Inspect the asynchronous Optware child before retrying integrated
	 * services. A five-second wakeup must not duplicate FTP/Samba/NFS starts
	 * while the previous Optware attempt is still running.
	 */
	/*
	 * Snapshot the pending Optware request before consuming the asynchronous
	 * worker result. A failed NVRAM read must not look like "not requested",
	 * otherwise the child completion can be discarded and startup stranded.
	 */
	if (mounted_devices > 0) {
		hotplug_status = storage_service_enabled_status(
			"usb_hotplug_ms", "Storage", &hotplug_enabled);
		if (hotplug_status != 0) {
			hotplug_error = hotplug_status > 0 ? hotplug_status : EIO;
			logmessage("Storage",
				   "cannot read USB storage startup event; preserving pending state for retry (status=%d)",
				   hotplug_error);
			file_unlock(storage_lock);
			errno = hotplug_error;
			return -1;
		}
		optware_status = storage_service_enabled_status(
			"usb_opt_start", "Storage", &need_optware);
		if (optware_status != 0) {
			optware_error = optware_status > 0 ? optware_status : EIO;
			logmessage("Storage",
				   "cannot read Optware startup request; preserving pending state for retry (status=%d)",
				   optware_error);
			file_unlock(storage_lock);
			errno = optware_error;
			return -1;
		}
	}

	child_result = storage_optware_start_result_read();
	if (child_result == STORAGE_OPTWARE_START_CHILD_SUCCESS) {
		storage_optware_start_ack_pending = 1;
		storage_optware_started = 1;
	} else if (child_result == STORAGE_OPTWARE_START_CHILD_FAILURE) {
		storage_optware_started = 0;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_RUNNING) {
		file_unlock(storage_lock);
		return 1;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
		optware_error = errno > 0 ? errno : EIO;
		logmessage("Storage",
			   "Optware worker result is unreadable; preserving its channel and pending request (status=%d)",
			   optware_error);
		file_unlock(storage_lock);
		errno = optware_error;
		return -1;
	}

	if (mounted_devices == 0) {
		/* A complete empty inventory makes any old hotplug request stale. */
		ack_status = storage_ack_event_marker_status("usb_hotplug_ms");
		if (ack_status != 0)
			logmessage("Storage",
				   "cannot acknowledge stale USB storage startup event (status=%d)",
				   ack_status);
		marker_status = storage_ack_event_marker_status("usb_opt_start");
		if (marker_status != 0)
			logmessage("Storage",
				   "cannot acknowledge stale Optware startup request (status=%d)",
				   marker_status);
		ack_status = rc_first_service_start_status(ack_status, marker_status);
		marker_status = storage_optware_ack_state(1, marker_status,
							  &storage_optware_start_ack_pending);
		ack_status = rc_first_service_start_status(ack_status, marker_status);
		file_unlock(storage_lock);
		if (ack_status != 0) {
			errno = ack_status > 0 ? ack_status : EIO;
			return -1;
		}
		return 0;
	}

	/*
	 * Keep usb_hotplug_ms pending when a required integrated daemon fails.
	 * The normal deferred alarm will retry it; only a successful start
	 * acknowledges the event. Optware runs after the storage lock is released.
	 */
	if (hotplug_enabled) {
		errno = 0;
		integrated_start_status = start_stor_apps();
		if (rc_service_start_event_is_complete(integrated_start_status)) {
			marker_status = storage_ack_event_marker_status("usb_hotplug_ms");
			if (marker_status != 0) {
				integrated_start_errno = marker_status > 0 ?
					marker_status : EIO;
				logmessage("Storage",
					   "cannot acknowledge USB storage startup event; preserving it for retry (status=%d, errno=%d)",
					   marker_status, integrated_start_errno);
				integrated_start_status = rc_first_service_start_status(
					integrated_start_status, marker_status);
			}
		} else {
			integrated_start_errno = rc_service_start_failure_errno(
				integrated_start_status, errno);
			logmessage("Storage", "integrated storage application startup failed; preserving USB storage startup event for retry (status=%d, errno=%d)",
				   integrated_start_status, integrated_start_errno);
		}
	}

	/* External init scripts must never inherit storage.lock. */
	file_unlock(storage_lock);
	if (integrated_start_errno > 0)
		rc_service_lifecycle_restore_errno(integrated_start_errno);

	if (storage_optware_start_ack_pending) {
		marker_status = need_optware ?
			storage_ack_event_marker_status("usb_opt_start") : 0;
		ack_status = storage_optware_ack_state(need_optware,
						       marker_status,
						       &storage_optware_start_ack_pending);
		if (ack_status != 0)
			logmessage("Storage",
				   "Optware completed but its request marker could not be acknowledged; suppressing duplicate startup and retrying (status=%d)",
				   ack_status);
		result_status = rc_first_service_start_status(
			integrated_start_status, ack_status);
		if (integrated_start_errno > 0)
			rc_service_lifecycle_restore_errno(integrated_start_errno);
		return result_status;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_FAILURE) {
		if (need_optware)
			logmessage("Storage", "deferred Optware startup failed; preserving pending state for retry");
		result_status = rc_first_service_start_status(
			integrated_start_status, need_optware ? -1 : 0);
		if (integrated_start_errno > 0)
			rc_service_lifecycle_restore_errno(integrated_start_errno);
		return result_status;
	}

	if (!need_optware) {
		if (integrated_start_errno > 0)
			rc_service_lifecycle_restore_errno(integrated_start_errno);
		return integrated_start_status;
	}
	if (storage_optware_start_async() != 0) {
		result_status = rc_first_service_start_status(
			integrated_start_status, -1);
		if (integrated_start_errno > 0)
			rc_service_lifecycle_restore_errno(integrated_start_errno);
		return result_status;
	}

	result_status = rc_first_service_start_status(integrated_start_status, 1);
	if (integrated_start_errno > 0)
		rc_service_lifecycle_restore_errno(integrated_start_errno);
	return result_status;
}

void
on_deferred_hotplug_dev(void)
{
	/*
	 * PID 1 calls this after processing shared alarm work. Preserve any
	 * earlier mdev, Optware or notification retry deadline already queued
	 * during the same event-loop pass.
	 */
#if defined (USE_USB_SUPPORT)
	int plug_modem = 0;
	int unplug_modem = 0;
	int printer_start_status;
	int printer_module_status, printer_module_error;
	int printer_unplug_action_status = 0;
	int printer_restart_completed = 0;
	int modem_unplug_status = 0;
	int modem_plug_status = 0;
	int modem_rule_value = 0, modem_rule_status = 0;
	int printer_unplug_value = 0, printer_hotplug_value = 0;
	int printer_unplug_status, printer_hotplug_status, printer_marker_status;
	int printer_unplug_pending = 0, printer_hotplug_pending = 0;
	int modem_unplug_value = 0, modem_hotplug_value = 0;
	int modem_unplug_marker_status, modem_hotplug_marker_status;
	int modem_marker_status, modem_unplug_pending = 0, modem_hotplug_pending = 0;
	int marker_read_error;
	unsigned int modem_retry_mask;
#endif
	int storage_start_result;
#if defined (USE_STORAGE)
	int storage_unplug_status;
	int storage_unplug_value = 0, storage_hotplug_enabled = 0;
	int storage_optware_enabled = 0, storage_unplug_pending = 0;
	int storage_unplug_read_status, storage_hotplug_read_status;
	int storage_optware_read_status, storage_dispatch_status;
	int storage_dispatch_error, storage_should_start = 0;
	static int storage_unplug_action_done;
#else
	char storage_hotplug_text[NVRAM_MAX_VALUE_LEN + 1] = {0};
	char storage_optware_text[NVRAM_MAX_VALUE_LEN + 1] = {0};
	int storage_hotplug_enabled = 0, storage_optware_enabled = 0;
	int storage_hotplug_read_status, storage_optware_read_status;
	int storage_dispatch_status, storage_dispatch_error;
	int storage_should_start = 0;
#endif

	storage_optware_revoke_retry();

#if defined (USE_STORAGE)
	/*
	 * Read event markers with status before acknowledging or dispatching them.
	 * nvram_match() turns a backend error into a false marker and can lose the
	 * only wakeup for a pending Optware/storage start.
	 */
	storage_unplug_read_status = storage_read_integer_status(
		"usb_unplug_ms", 0, &storage_unplug_value);
	if (storage_unplug_read_status != 0) {
		storage_unplug_pending = 1;
	} else if (storage_unplug_value != 1) {
		storage_unplug_action_done = 0;
	} else {
		storage_unplug_status = 0;
		if (storage_deferred_event_action_should_run(1, storage_unplug_action_done))
			storage_unplug_status = umount_ejected();
		storage_dispatch_error = 0;
		if (storage_unplug_status == 0)
			storage_dispatch_error = storage_ack_event_marker_status("usb_unplug_ms");
		storage_unplug_status = storage_deferred_event_ack_status(
			1, storage_unplug_status, storage_dispatch_error,
			&storage_unplug_action_done);
		if (storage_unplug_status != 0) {
			storage_unplug_pending = 1;
			logmessage("Storage", "deferred physical-unplug cleanup/ack retry failed (status=%d)",
				   storage_unplug_status);
			init_schedule_alarm_earliest(5U);
		}
	}

	storage_hotplug_read_status = storage_service_enabled_status(
		"usb_hotplug_ms", "Storage", &storage_hotplug_enabled);
	storage_optware_read_status = storage_service_enabled_status(
		"usb_opt_start", "Storage", &storage_optware_enabled);
	storage_dispatch_status = storage_deferred_start_dispatch_status(
		storage_unplug_read_status, storage_unplug_pending,
		storage_hotplug_read_status, storage_hotplug_enabled,
		storage_optware_read_status, storage_optware_enabled,
		storage_optware_result_fd >= 0, &storage_should_start);
	if (storage_dispatch_status != 0) {
		storage_dispatch_error = storage_dispatch_status > 0 ?
			storage_dispatch_status : EIO;
		logmessage("Storage",
			   "cannot read deferred storage event markers; preserving pending events for retry (status=%d)",
			   storage_dispatch_error);
		init_schedule_alarm_earliest(5U);
	} else if (storage_should_start) {
		storage_start_result = try_start_stor_apps();
		if (storage_start_result != 0)
			init_schedule_alarm_earliest(5U);
	}
#else
	/*
	 * Builds without integrated storage support can still have Optware
	 * startup requests. Read both markers with status so a failed NVRAM
	 * backend cannot silently discard the only deferred-start wakeup.
	 */
	storage_hotplug_read_status = storage_read_string_status(
		"usb_hotplug_ms", storage_hotplug_text, sizeof(storage_hotplug_text));
	storage_hotplug_read_status = storage_service_enable_value_status(
		storage_hotplug_read_status, storage_hotplug_text,
		&storage_hotplug_enabled);
	storage_optware_read_status = storage_read_string_status(
		"usb_opt_start", storage_optware_text, sizeof(storage_optware_text));
	storage_optware_read_status = storage_service_enable_value_status(
		storage_optware_read_status, storage_optware_text,
		&storage_optware_enabled);
	storage_dispatch_status = storage_deferred_start_dispatch_status(
		0, 0,
		storage_hotplug_read_status, storage_hotplug_enabled,
		storage_optware_read_status, storage_optware_enabled,
		storage_optware_result_fd >= 0, &storage_should_start);
	if (storage_dispatch_status != 0) {
		storage_dispatch_error = storage_dispatch_status > 0 ?
			storage_dispatch_status : EIO;
		logmessage("Storage",
			   "cannot read deferred Optware startup markers; preserving pending requests for retry (status=%d)",
			   storage_dispatch_error);
		init_schedule_alarm_earliest(5U);
	} else if (storage_should_start) {
		storage_start_result = try_start_stor_apps();
		if (storage_start_result != 0)
			init_schedule_alarm_earliest(5U);
	}
#endif

#if defined (USE_USB_SUPPORT)
	printer_unplug_status = storage_read_integer_status(
		"usb_unplug_lp", 0, &printer_unplug_value);
	printer_hotplug_status = storage_read_integer_status(
		"usb_hotplug_lp", 0, &printer_hotplug_value);
	printer_marker_status = usb_hotplug_event_pair_status(
		printer_unplug_status, printer_unplug_value,
		printer_hotplug_status, printer_hotplug_value,
		&printer_unplug_pending, &printer_hotplug_pending);
	if (printer_marker_status != 0) {
		marker_read_error = printer_marker_status > 0 ?
			printer_marker_status : EIO;
		logmessage("USB Printer",
			   "cannot read deferred printer event markers; preserving pending events for retry (status=%d)",
			   marker_read_error);
		init_schedule_alarm_earliest(5U);
	} else {
		if (!printer_unplug_pending)
			printer_unplug_action_done = 0;
		if (!printer_hotplug_pending)
			printer_hotplug_action_done = 0;
		if (printer_unplug_pending) {
			printer_unplug_status = 0;
			if (usb_hotplug_event_action_should_run(printer_unplug_pending,
							 printer_unplug_action_done)) {
                printer_module_status = usb_port_module_used("usblp");
                if (printer_module_status < 0) {
                    printer_module_error = errno > 0 ? errno : EIO;
                    printer_unplug_status = printer_module_error;
                    logmessage("USB Printer",
                               "cannot verify remaining usblp bindings; deferring spooler shutdown (errno=%d)",
                               printer_module_error);
                } else if (printer_module_status == 0) {
                    printer_unplug_status = stop_usb_printer_spoolers();
                }
			}
			printer_unplug_action_status = printer_unplug_status;
			printer_marker_status = 0;
			if (printer_unplug_status == 0)
				printer_marker_status = storage_ack_event_marker_status("usb_unplug_lp");
			printer_unplug_status = usb_hotplug_event_ack_status(
				printer_unplug_pending, printer_unplug_status, printer_marker_status,
				&printer_unplug_action_done);
			if (printer_unplug_status == 0)
				printer_unplug_pending = 0;
			if (printer_unplug_status != 0) {
				logmessage("USB Printer",
					   "printer spooler stop or unplug-event acknowledgement failed; keeping event queued for retry (status=%d)",
					   printer_unplug_status);
				init_schedule_alarm_earliest(5U);
			}
		}
		if (printer_hotplug_pending) {
			printer_start_status = 0;
			if (usb_hotplug_event_action_should_run(printer_hotplug_pending,
							 printer_hotplug_action_done)) {
				printer_start_status = try_start_usb_printer_spoolers();
				if (printer_start_status == 0)
					printer_restart_completed = 1;
			}
			if (printer_start_status == 0) {
				printer_marker_status = storage_ack_event_marker_status("usb_hotplug_lp");
				printer_start_status = usb_hotplug_event_ack_status(
					printer_hotplug_pending, 0, printer_marker_status,
					&printer_hotplug_action_done);
			}
			if (printer_start_status != 0) {
				logmessage("USB Printer",
					   "deferred printer startup/acknowledgement failed; keeping event queued for retry (status=%d)",
					   printer_start_status);
				init_schedule_alarm_earliest(5U);
			}
			/* A successful full replug restart already stopped the old group. */
			if (usb_hotplug_event_restart_supersedes_unplug(
				    printer_unplug_pending, printer_hotplug_pending,
				    printer_unplug_action_status != 0, printer_restart_completed)) {
				printer_marker_status = storage_ack_event_marker_status("usb_unplug_lp");
				printer_unplug_status = usb_hotplug_event_ack_status(
					printer_unplug_pending, 0, printer_marker_status,
					&printer_unplug_action_done);
				if (printer_unplug_status == 0)
					printer_unplug_pending = 0;
				else {
					logmessage("USB Printer",
						   "successful replug restart superseded failed unplug stop but its marker acknowledgement failed (status=%d)",
						   printer_unplug_status);
					init_schedule_alarm_earliest(5U);
				}
			}
		}
	}

	modem_unplug_marker_status = storage_read_integer_status(
		"usb_unplug_md", 0, &modem_unplug_value);
	modem_hotplug_marker_status = storage_read_integer_status(
		"usb_hotplug_md", 0, &modem_hotplug_value);
	modem_marker_status = usb_hotplug_event_pair_status(
		modem_unplug_marker_status, modem_unplug_value,
		modem_hotplug_marker_status, modem_hotplug_value,
		&modem_unplug_pending, &modem_hotplug_pending);
	if (modem_marker_status != 0) {
		marker_read_error = modem_marker_status > 0 ?
			modem_marker_status : EIO;
		logmessage("USB hotplug",
			   "cannot read deferred modem event markers; preserving pending events for retry (status=%d)",
			   marker_read_error);
		init_schedule_alarm_earliest(5U);
	} else {
		if (!modem_unplug_pending)
			modem_unplug_action_done = 0;
		if (!modem_hotplug_pending)
			modem_hotplug_action_done = 0;
		if (modem_unplug_pending) {
			modem_rule_status = storage_read_integer_status(
				"modem_rule", 0, &modem_rule_value);
			modem_rule_status = modem_wan_unplug_event_status(
				modem_rule_status, modem_rule_value, &unplug_modem);
			if (modem_rule_status != 0) {
				/* Keep detach queued and block a coalesced replug. */
				unplug_modem = 1;
				modem_unplug_status = modem_rule_status;
				logmessage("USB hotplug",
					   "cannot read modem WAN policy; deferring unplug transition (status=%d)",
					   modem_rule_status);
			}
		}
		if (modem_unplug_pending && modem_rule_status == 0 && unplug_modem) {
			if (usb_hotplug_event_action_should_run(modem_unplug_pending,
							 modem_unplug_action_done))
				modem_unplug_status = try_wan_reconnect(1, 0);
			else
				modem_unplug_status = 0;
			if (modem_unplug_status != 0) {
				modem_unplug_status = usb_hotplug_event_ack_status(
					modem_unplug_pending, modem_unplug_status, 0,
					&modem_unplug_action_done);
				logmessage("USB hotplug",
					   "WAN reconnect after USB modem unplug failed; keeping event queued (status=%d)",
					   modem_unplug_status);
			} else {
				marker_read_error = storage_ack_event_marker_status("usb_unplug_md");
				modem_unplug_status = usb_hotplug_event_ack_status(
					modem_unplug_pending, 0, marker_read_error,
					&modem_unplug_action_done);
				if (modem_unplug_status != 0) {
					logmessage("USB hotplug",
						   "cannot acknowledge modem unplug after reconnect; keeping event queued (status=%d)",
						   modem_unplug_status);
				} else {
					modem_unplug_pending = 0;
				}
			}
		} else if (modem_unplug_pending && modem_rule_status == 0 && !unplug_modem) {
			/* No WAN transition is required; acknowledge the policy no-op. */
			marker_read_error = storage_ack_event_marker_status("usb_unplug_md");
			if (marker_read_error != 0) {
				modem_unplug_status = marker_read_error;
				logmessage("USB hotplug",
					   "cannot acknowledge modem unplug policy no-op (status=%d)",
					   marker_read_error);
			} else {
				modem_unplug_pending = 0;
			}
		}
		if (modem_hotplug_pending)
			plug_modem = 1;
	}

	if (plug_modem && !unplug_modem && !modem_unplug_pending) {
		if (usb_hotplug_event_action_should_run(modem_hotplug_pending,
						 modem_hotplug_action_done))
			modem_plug_status = try_start_usb_modem_to_wan();
		else
			modem_plug_status = 0;
		if (modem_plug_status != 0) {
			modem_plug_status = usb_hotplug_event_ack_status(
				modem_hotplug_pending, modem_plug_status, 0,
				&modem_hotplug_action_done);
			logmessage("USB hotplug",
				   "USB modem WAN startup failed; keeping event queued (status=%d)",
				   modem_plug_status);
		} else {
			marker_read_error = storage_ack_event_marker_status("usb_hotplug_md");
			modem_plug_status = usb_hotplug_event_ack_status(
				modem_hotplug_pending, 0, marker_read_error,
				&modem_hotplug_action_done);
			if (modem_plug_status != 0) {
				logmessage("USB hotplug",
					   "cannot acknowledge modem replug after startup; keeping event queued (status=%d)",
					   modem_plug_status);
			} else {
				modem_hotplug_pending = 0;
			}
		}
	}

	modem_retry_mask = modem_wan_hotplug_retry_mask(
		unplug_modem || modem_unplug_pending, modem_hotplug_pending,
		modem_unplug_status, modem_plug_status);
	if (modem_retry_mask != 0) {
		logmessage("USB hotplug",
			   "deferring modem WAN hotplug transition for retry (mask=%u)",
			   modem_retry_mask);
		init_schedule_alarm_earliest(5U);
	}
#endif
}

int
safe_remove_stor_device(int port_b, int port_e, const char *dev_name, int do_spindown)
{
	int storage_lock;
	int port, has_mounted_port = 0, has_swapon_port = 0;
	int has_requested_disk = 0;
	int unmount_status = 0, ejected_status = 0, mount_count = 0;
	int start_status = 0, retry_storage_start = 0;
	int stop_status, rollback_status, saved_errno = 0;
	int result = -1;
	disk_info_t *disks_info = NULL, *follow_disk;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		saved_errno = errno ? errno : EBUSY;
		logmessage("Storage", "cannot acquire storage operation lock; refusing safe removal");
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	if (read_disk_data_checked(&disks_info) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot obtain a complete disk inventory; refusing targeted safe removal (errno %d)",
			   saved_errno);
		goto out;
	}

	has_requested_disk = (dev_name == NULL);
	for (follow_disk = disks_info; follow_disk != NULL; follow_disk = follow_disk->next) {
		port = (int)follow_disk->port_root;
		if (port < port_b || port > port_e)
			continue;
		if (storage_ejected_disk_matches_request(dev_name, follow_disk->device))
			has_requested_disk = 1;
		if (follow_disk->mounted_number > 0)
			has_mounted_port = 1;
		if (follow_disk->swapon_number > 0)
			has_swapon_port = 1;
	}

	if (!has_requested_disk) {
		saved_errno = ENODEV;
		logmessage("Storage", "requested disk %s is not present in the complete storage inventory; refusing safe removal",
			   dev_name ? dev_name : "(all)");
		goto out;
	}

	if (has_mounted_port || has_swapon_port) {
		if (has_mounted_port) {
			errno = 0;
			stop_status = stop_stor_apps();
			if (stop_status != 0) {
				saved_errno = errno ? errno : EIO;
				rollback_status = storage_rollback_stor_apps_after_stop_failure(
					"targeted safe removal", stop_status, &retry_storage_start);
				logmessage("Storage",
					   "safe removal aborted because storage services did not stop (stop=%d, rollback=%d)",
					   stop_status, rollback_status);
				goto out;
			}
		}

		/* Stage one inventory for the whole requested port range. */
		errno = 0;
		unmount_status = umount_stor_path_range(disks_info, port_b, port_e,
							1, dev_name, do_spindown);
		if (unmount_status != 0 && saved_errno == 0)
			saved_errno = errno ? errno : EIO;

		if (has_mounted_port) {
			errno = 0;
			ejected_status = umount_ejected_locked(1, 0, &retry_storage_start);
			if (ejected_status != 0 && saved_errno == 0)
				saved_errno = errno ? errno : EIO;
			if (unmount_status != 0 || ejected_status != 0)
				logmessage("Storage", "safe removal incomplete; one or more mount/swap releases failed");

			errno = 0;
			mount_count = count_stor_mountpoint();
			if (mount_count < 0 && saved_errno == 0)
				saved_errno = errno ? errno : EIO;
			if (storage_ejected_may_restart_apps(unmount_status, ejected_status, mount_count)) {
				if (storage_start_apps_defer_to_pid1((int)getpid())) {
					retry_storage_start = 1;
					logmessage("Storage",
						   "storage services restart after safe removal deferred to PID 1 because bridge readiness is process-local");
				} else {
					errno = 0;
					start_status = start_stor_apps();
					if (start_status != 0) {
						if (saved_errno == 0)
							saved_errno = errno ? errno : EIO;
						logmessage("Storage", "storage services failed to restart after safe removal (status=%d)", start_status);
						retry_storage_start = storage_ejected_storage_start_retry_required(
							mount_count, start_status);
					}
				}
#if defined(APP_NFSD)
			} else if (mount_count == 0 && unmount_status == 0 && ejected_status == 0) {
				unload_nfsd();
#endif
			} else if (mount_count < 0 || unmount_status != 0 || ejected_status != 0) {
				logmessage("Storage", "storage applications remain stopped because safe removal did not complete (mounts=%d, unmount=%d, ejected=%d)",
					   mount_count, unmount_status, ejected_status);
			}
		} else if (unmount_status != 0) {
			logmessage("Storage", "safe removal incomplete; active swap could not be disabled or mounted data could not be unmounted");
		}
	}

	result = storage_ejected_target_remove_complete(
		unmount_status, ejected_status, mount_count, start_status) ? 0 : -1;
	if (result != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;

out:
	free_disk_data(disks_info);
	file_unlock(storage_lock);
	if (retry_storage_start) {
		if (storage_queue_rollback_start_retry("safe removal", &saved_errno) != 0 &&
		    result == 0)
			result = -1;
	}
	if (result != 0) {
		errno = saved_errno ? saved_errno : EIO;
		return -1;
	}
	errno = 0;
	return 0;
}

int
safe_remove_all_stor_devices_with_snapshot(int do_spindown, int *eject_complete,
					    struct disk_info_t **snapshot_out)
{
	int storage_lock, retry_storage_start = 0;
	disk_info_t *disks_info = NULL;
	int path_status, fallback_status, mount_count;
	int stop_status, rollback_status, home_status;
	int result = -1, saved_errno = 0;
	int eject_status = 0;
	int storage_apps_stopped = 0, storage_eject_attempted = 0;

	if (eject_complete)
		*eject_complete = 0;
	if (snapshot_out)
		*snapshot_out = NULL;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		saved_errno = errno ? errno : EBUSY;
		logmessage("Storage", "cannot acquire storage operation lock; refusing eject-all operation");
		errno = saved_errno;
		return -1;
	}
	errno = 0;
	if (read_disk_data_checked(&disks_info) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "cannot obtain a complete disk inventory; refusing eject-all operation (errno %d)", saved_errno);
		goto out;
	}
	errno = 0;
	stop_status = stop_stor_apps();
	if (stop_status != 0) {
		saved_errno = errno ? errno : EIO;
		rollback_status = storage_rollback_stor_apps_after_stop_failure(
			"eject-all", stop_status, &retry_storage_start);
		logmessage("Storage",
			   "eject-all aborted because storage services did not stop (stop=%d, rollback=%d)",
			   stop_status, rollback_status);
		goto out;
	}
	storage_apps_stopped = 1;
	storage_eject_attempted = 1;

	/* Refuse any removable mount/swap that escaped the rollback snapshot. */
	errno = 0;
	path_status = disks_info ? umount_stor_path(disks_info, 0, NULL, do_spindown) : 0;
	if (path_status != 0)
		saved_errno = errno ? errno : EIO;
	if (path_status == 0) {
		errno = 0;
		fallback_status = umount_all_storage();
		if (fallback_status != 0) {
			if (saved_errno == 0)
				saved_errno = errno ? errno : EIO;
		}
	} else {
		/* Do not bypass a failed Optware stop hook with generic unmount. */
		fallback_status = -1;
		logmessage("Storage", "per-device unmount was incomplete; refusing fallback unmount");
	}

	errno = 0;
	mount_count = count_stor_mountpoint();
	result = storage_safe_remove_complete(path_status, fallback_status, mount_count);
	eject_status = storage_safe_remove_eject_completed(
		path_status, fallback_status, mount_count);
	if (eject_complete)
		*eject_complete = eject_status;
	if (result != 0) {
		if (saved_errno == 0)
			saved_errno = errno ? errno : EIO;
		logmessage("Storage", "eject incomplete/unknown (unmount=%d fallback=%d mounts=%d); refusing storage persistence",
			   path_status, fallback_status, mount_count);
	}
#if defined(APP_NFSD)
	if (result == 0)
		unload_nfsd();
#endif
	/* Home-link restoration failure must not skip independent NFS teardown. */
	home_status = restore_home_dir();
	if (home_status != 0) {
		if (saved_errno == 0)
			saved_errno = home_status;
		if (result == 0)
			result = -1;
	}
out:
	/* Transfer the checked pre-eject snapshot after any eject attempt. A
	 * failed postcondition may follow partial unmounts that need rollback. */
	if (snapshot_out &&
	    storage_safe_remove_snapshot_transfer_allowed(
		    storage_apps_stopped, storage_eject_attempted)) {
		*snapshot_out = disks_info;
		disks_info = NULL;
	}
	free_disk_data(disks_info);
	file_unlock(storage_lock);
	if (retry_storage_start)
		(void)storage_queue_rollback_start_retry("eject-all", &saved_errno);
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

/* Preserve the checked-status API for existing RC callers. */
int
safe_remove_all_stor_devices_with_status(int do_spindown, int *eject_complete)
{
	return safe_remove_all_stor_devices_with_snapshot(do_spindown, eject_complete, NULL);
}

/* Preserve the historical API for shutdown and interactive eject callers. */
int
safe_remove_all_stor_devices(int do_spindown)
{
	return safe_remove_all_stor_devices_with_status(do_spindown, NULL);
}

