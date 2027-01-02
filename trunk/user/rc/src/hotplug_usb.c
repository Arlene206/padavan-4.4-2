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
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>

#include <dev_info.h>
#include <usb_info.h>

#include "rc.h"
#include "usb_port_module_usage_policy.h"
#include "hotplug_action_policy.h"
#include "modem_node_file.h"
#include "modem_sr_status_policy.h"
#include "modem_sg_module_policy.h"
#include "modem_wan_start_policy.h"
#include "service_wait_policy.h"
#include "modem_qmi_status_file.h"
#include "config_file_sync.h"
#include "modem_qmi_owner_file.h"
#include "storage_hotplug_notify_policy.h"

static int
usb_hotplug_notify_once(const char *event_name, void *context)
{
	(void)context;
	errno = 0;
	return notify_rc_status(event_name);
}


static int
usb_hotplug_schedule_retry(const char *event_name, void *context)
{
	(void)context;
	errno = 0;
	return rc_notify_schedule_deferred_hotplug_retry(event_name);
}


static int
notify_usb_hotplug_event(const char *event_name, const char *device_name)
{
	storage_hotplug_notification_result_t result;
	int status, saved_errno;

	result.initial_status = 0;
	result.retry_status = 0;
	result.retry_attempted = 0;
	status = storage_hotplug_notify_with_retry(
		event_name, usb_hotplug_notify_once,
		usb_hotplug_schedule_retry, NULL, &result);
	if (result.retry_attempted) {
		if (result.retry_status == 0) {
			logmessage("USB",
				   "initial %s notification queue failed for %s (status %d); deferred retry accepted",
				   event_name, device_name ? device_name : "(unknown)",
				   result.initial_status);
		} else {
			saved_errno = errno > 0 ? errno :
				(status > 0 ? status : EIO);
			logmessage("USB",
				   "cannot queue %s notification for %s (initial status %d, retry status %d, errno %d)",
				   event_name, device_name ? device_name : "(unknown)",
				   result.initial_status, result.retry_status, saved_errno);
			errno = saved_errno;
		}
	}
	if (status == 0)
		errno = 0;
	return status;
}

static int
modem_wan_unplug_notification_required_for_node(const char *device_name)
{
	int metadata_status, identity_status, is_selected = 0, devnum = 0;
	int fallback_status, is_modem_wan = 0;

	metadata_status = modem_node_file_read_devnum(MODEM_NODE_DIR, device_name, &devnum);
	if (metadata_status == 0) {
		identity_status = get_usb_modem_dev_wan_status(0, devnum, &is_selected);
		if (identity_status != 0)
			logmessage("USB",
				   "cannot read selected modem identity for %s (devnum=%d, status=%d); queueing conservative cleanup",
				   device_name, devnum, identity_status);
		return modem_wan_device_unplug_notification_required(
			metadata_status, identity_status, is_selected, 0, 0);
	}

	logmessage("USB",
		   "cannot read modem node identity for %s (status=%d); falling back to global WAN modem state",
		   device_name, metadata_status);
	fallback_status = get_usb_modem_wan_status(0, &is_modem_wan);
	if (fallback_status != 0)
		logmessage("USB",
			   "cannot read global modem WAN identity during unplug of %s (status=%d); queueing conservative cleanup",
			   device_name, fallback_status);
	return modem_wan_device_unplug_notification_required(
		metadata_status, 0, 0, fallback_status, is_modem_wan);
}

static char *
_basename(char *name)
{
	char *cp = strrchr(name, '/');
	if (cp)
		return cp + 1;
	return name;
}

static DIR *
usb_module_usage_opendir(const char *path)
{
    return opendir(path);
}

static struct dirent *
usb_module_usage_readdir(DIR *dir)
{
    return readdir(dir);
}

static int
usb_module_usage_closedir(DIR *dir)
{
    return closedir(dir);
}

int
usb_port_module_used(const char *mod_usb)
{
    static const char *const port_prefixes[] = {
        USB_EHCI_PORT_1,
        USB_OHCI_PORT_1,
        USB_EHCI_PORT_2,
        USB_OHCI_PORT_2
    };
    static const usb_port_module_usage_ops_t operations = {
        usb_module_usage_opendir,
        usb_module_usage_readdir,
        usb_module_usage_closedir
    };
    int used = 0;
    int status;

    status = usb_port_module_usage_status(mod_usb, port_prefixes,
                                          sizeof(port_prefixes) / sizeof(port_prefixes[0]),
                                          &operations, &used);
    if (status != 0) {
        logmessage("USB", "cannot determine whether module %s is still bound to a USB port (status=%d)",
                   mod_usb ? mod_usb : "(null)", status);
        errno = status;
        return -1;
    }

    return used;
}
int mdev_lp_main(int argc, char **argv)
{
	int isLock, notification_status;
	int hotplug_action;
	char *device_name, *action;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = _basename(argv[1]);
	action = argv[2];

	usb_dbg("(%s): action=%s.\n", device_name, action);

	if (get_device_type_by_device(device_name) != DEVICE_TYPE_PRINTER){
		usb_dbg("(%s): The device is not a printer.\n", device_name);
		return 1;
	}

	// Check Lock.
	if ((isLock = file_lock(device_name)) == -1){
		usb_dbg("(%s): Can't set the file lock!\n", device_name);
		return 1;
	}
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		notification_status = 1;
		goto out_unlock;
	}

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		notification_status = notify_usb_hotplug_event("on_unplug_usb_printer", device_name);
		goto out_unlock;
	}

	notification_status = notify_usb_hotplug_event("on_hotplug_usb_printer", device_name);

	usb_dbg("(%s): Success!\n", device_name);

out_unlock:
	file_unlock(isLock);

	return notification_status == 0 ? 0 : 1;
}

int mdev_sg_main(int argc, char **argv)
{
	int isLock, module_load_status, module_presence, wait_status, wait_errno;
	int hotplug_action;
	int modem_zcd_api_result, modem_zcd_read_errno, modem_zcd_status, use_sr_mod;
	char *modem_zcd_value = NULL;
	char *device_name, *action;

	if (argc < 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		return 1;
	}

	usb_dbg("(%s): action=%s.\n", device_name, action);

	if(get_device_type_by_device(device_name) != DEVICE_TYPE_SG)
		return 1;

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		usb_dbg("(%s): Remove sg device.\n", device_name);
		return 1;
	}

	// Check Lock.
	if((isLock = file_lock(device_name)) == -1){
		usb_dbg("(%s): Can't set the file lock!\n", device_name);
		return 1;
	}

	errno = 0;
	modem_zcd_api_result = nvram_get_checked("modem_zcd", &modem_zcd_value);
	modem_zcd_read_errno = errno;
	modem_zcd_status = modem_sg_zero_cd_mode_status(
		modem_zcd_api_result, modem_zcd_read_errno,
		modem_zcd_value, &use_sr_mod);
	if (modem_zcd_status != 0) {
		logmessage("USB",
			   "cannot read modem ZeroCD mode for %s; refusing mode switch (status=%d)",
			   device_name, modem_zcd_status);
		file_unlock(isLock);
		return 1;
	}

	if (use_sr_mod) {
		module_load_status = module_smart_load("sr_mod", NULL);
		if (module_load_status != 0) {
			wait_status = service_wait_seconds(1);
			if (wait_status != 0) {
				wait_errno = errno > 0 ? errno : EIO;
				logmessage("USB",
					   "cannot complete SCSI generic module settle wait for %s (errno=%d)",
					   device_name, wait_errno);
				file_unlock(isLock);
				return 1;
			}
		}

		module_presence = is_module_loaded_status("sr_mod");
		if (modem_sg_module_ready_status(module_presence) != 0) {
			logmessage("USB",
				   "SCSI generic module unavailable for %s (load=%d, presence=%d)",
				   device_name, module_load_status, module_presence);
			file_unlock(isLock);
			return 1;
		}
	} else {
		char vid[8] = {0}, pid[8] = {0};
		char usb_port_id[64] = {0};
		if (get_usb_port_by_device(device_name, usb_port_id, sizeof(usb_port_id))) {
			if (get_usb_vid(usb_port_id, vid, sizeof(vid)) && get_usb_pid(usb_port_id, pid, sizeof(pid))) {
				char *zerocd_argv[] = { "/sbin/zerocd", vid, pid, NULL };
				int zerocd_status = _eval(zerocd_argv, NULL, 0, NULL);

				if (modem_sg_zerocd_command_status(zerocd_status) != 0) {
					logmessage("USB",
						   "ZeroCD mode switch failed for %s (status=%d)",
						   device_name, zerocd_status);
					file_unlock(isLock);
					return 1;
				}
			}
		}
	}

	usb_dbg("(%s): Success!\n", device_name);
	file_unlock(isLock);

	return 0;
}

int mdev_sr_main(int argc, char **argv)
{
	int isLock, path_len, eject_status, unload_status, module_status;
	int wait_status, wait_errno;
	int hotplug_action;
	char *device_name, *action;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		return 1;
	}

	usb_dbg("(%s): action=%s.\n", device_name, action);

	if (get_device_type_by_device(device_name) != DEVICE_TYPE_CD){
		usb_dbg("(%s): The device is not a CD one.\n", device_name);
		return 1;
	}

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		usb_dbg("(%s): Remove CD device.\n", device_name);
		return 1;
	}

	// Check Lock.
	if ((isLock = file_lock(device_name)) == -1){
		usb_dbg("(%s): Can't set the file lock!\n", device_name);
		return 1;
	}

	{
		char dev_path[64];
		char *eject_argv[] = { "eject", "-s", dev_path, NULL };
		path_len = snprintf(dev_path, sizeof(dev_path), "/dev/%s", device_name);
		if (path_len < 0 || path_len >= (int)sizeof(dev_path)) {
			file_unlock(isLock);
			return 1;
		}
		eject_status = _eval(eject_argv, NULL, 0, NULL);
	}
	if (eject_status != 0)
		logmessage("USB", "SCSI CD eject failed for %s (status=%d)",
			   device_name, eject_status);

	wait_status = service_wait_seconds(1);
	wait_errno = (wait_status != 0) ? (errno > 0 ? errno : EIO) : 0;
	if (wait_status != 0)
		logmessage("USB",
			   "SCSI CD eject settle wait incomplete for %s (errno=%d)",
			   device_name, wait_errno);
	/* Always attempt safe unload. A helper success includes the in-use no-op;
	 * if it reports failure, distinguish an already-absent module from an
	 * unknown or still-present module before deciding whether to fail. */
	unload_status = module_smart_unload("sr_mod", 1);
	module_status = (unload_status != 0) ? 1 : is_module_loaded_status("sr_mod");
	if (unload_status == 0 && module_status != 0)
		logmessage("USB",
			   "sr_mod unload incomplete for %s (helper=%d, presence=%d)",
			   device_name, unload_status, module_status);

	if (wait_status != 0) {
		usb_dbg("(%s): SCSI CD settle wait incomplete; safe unload was attempted.\n",
			device_name);
		file_unlock(isLock);
		return 1;
	}

	if (modem_sr_completion_status(eject_status, unload_status,
				       module_status) != 0) {
		usb_dbg("(%s): SCSI CD handling incomplete.\n", device_name);
		file_unlock(isLock);
		return 1;
	}

	usb_dbg("(%s): Success!\n", device_name);
	file_unlock(isLock);

	return 0;
}

int
mdev_wdm_main(int argc, char **argv)
{
	int isLock, qmi_lock = -1, devnum = 0, data_len, publish_status;
	int metadata_status = 0, hotplug_action, identity_status;
	int client_id = -1, client_id_status, pdh_handle = -1, pdh_status;
	int owner_devnum = 0, owner_status, owner_preflight_status;
	int session_state_present = 0, unlink_status, unlink_errno, cleanup_status;
	int verify_client_id = -1, verify_pdh_handle = -1;
	int verify_client_status, verify_pdh_status, lock_release_status;
	char usb_port_id[64] = {0}, owner_port_id[64] = {0}, node_data[128];
	char *device_name, *action;

	if (argc != 3) {
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}
	device_name = argv[1];
	action = argv[2];
	usb_dbg("(%s): action=%s.\n", device_name, action);
	if (!isWDMNode(device_name) || !modem_node_name_is_safe(device_name))
		return 1;
	if ((isLock = file_lock(device_name)) == -1)
		return 1;

	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		metadata_status = 1;
		goto out_unlock;
	}
	if (modem_node_dir_prepare(MODEM_NODE_DIR) != 0) {
		usb_dbg("(%s): Cannot prepare QMI owner directory.\n", device_name);
		metadata_status = 1;
		goto out_unlock;
	}
	qmi_lock = modem_qmi_session_lock_acquire(MODEM_QMI_SESSION_LOCK_PATH);
	if (qmi_lock < 0) {
		usb_dbg("(%s): Cannot acquire global QMI session lock.\n", device_name);
		metadata_status = 1;
		goto out_unlock;
	}

	/* REMOVE may run after sysfs vanished; trust only that node's old metadata. */
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		identity_status = modem_node_file_read_identity(
			MODEM_NODE_DIR, device_name, &devnum, usb_port_id, sizeof(usb_port_id));
		if (identity_status != 0) {
			usb_dbg("(%s): Cannot verify removed WDM identity (status=%d); preserve QMI state.\n",
				device_name, identity_status);
			metadata_status = 1;
			goto remove_metadata;
		}
	} else {
		if (!get_usb_port_by_device(device_name, usb_port_id, sizeof(usb_port_id))) {
			usb_dbg("(%s): USB parent topology is not ready; refusing WDM metadata.\n",
				device_name);
			metadata_status = 1;
			goto remove_metadata;
		}
		usb_port_id[sizeof(usb_port_id) - 1] = '\0';
		devnum = get_usb_devnum(usb_port_id);
		if (!modem_node_usb_identity_is_valid(usb_port_id, devnum)) {
			usb_dbg("(%s): USB physical identity is invalid; refusing WDM metadata.\n",
				device_name);
			metadata_status = 1;
			goto remove_metadata;
		}
	}

	/* CID, PDH and physical owner form one global state tuple under this lock. */
	client_id_status = modem_qmi_status_file_read(QMI_CLIENT_ID, &client_id);
	pdh_status = modem_qmi_status_file_read(QMI_HANDLE_PDH, &pdh_handle);
	owner_status = modem_qmi_owner_file_read(
		MODEM_NODE_DIR, &owner_devnum, owner_port_id, sizeof(owner_port_id));
	owner_preflight_status = modem_qmi_owner_session_preflight(
		client_id_status, pdh_status, owner_status, owner_port_id,
		owner_devnum, usb_port_id, devnum, &session_state_present);
	if (owner_preflight_status != 0) {
		usb_dbg("(%s): QMI state is not owned by this physical modem (status=%d); preserving CID/PDH/owner.\n",
			device_name, owner_preflight_status);
		if (hotplug_action != HOTPLUG_ACTION_REMOVE ||
		    owner_preflight_status != EXDEV)
			metadata_status = 1;
		goto remove_metadata;
	}

	if (!session_state_present) {
		/* Both markers are absent; remove only a stale owner record. */
		if (owner_status == 0 &&
		    modem_qmi_owner_file_remove(MODEM_NODE_DIR) != 0) {
			usb_dbg("(%s): Cannot remove orphaned QMI owner record.\n", device_name);
			metadata_status = 1;
			goto remove_metadata;
		}
	} else if (modem_qmi_owner_hotplug_cleanup_allowed(
			   hotplug_action == HOTPLUG_ACTION_REMOVE,
			   owner_preflight_status, client_id, client_id_status, pdh_status)) {
		/* ADD never discards a CID; exact-owner REMOVE may reconcile absent-PDH state. */
		cleanup_status = 0;
		if (client_id_status == 0) {
			errno = 0;
			unlink_status = config_file_unlink_staged(QMI_CLIENT_ID);
			unlink_errno = errno;
			cleanup_status = modem_qmi_handle_file_unlink_status(
				unlink_status, unlink_errno);
		}
		if (cleanup_status == 0) {
			verify_client_status = modem_qmi_status_file_read(
				QMI_CLIENT_ID, &verify_client_id);
			verify_pdh_status = modem_qmi_status_file_read(
				QMI_HANDLE_PDH, &verify_pdh_handle);
			if (!modem_qmi_owner_markers_absent(
					verify_client_status, verify_pdh_status))
				cleanup_status = EIO;
			else if (modem_qmi_owner_file_remove(MODEM_NODE_DIR) != 0)
				cleanup_status = errno > 0 ? errno : EIO;
		}
		if (cleanup_status != 0) {
			usb_dbg("(%s): Cannot safely retire WDS state (status=%d); retain recovery state.\n",
				device_name, cleanup_status);
			metadata_status = 1;
		}
	}

	if (hotplug_action == HOTPLUG_ACTION_REMOVE)
		goto remove_metadata;

	data_len = snprintf(node_data, sizeof(node_data),
			    "pref=%d\ndevnum=%d\nportid=%s\n",
			    1, devnum, usb_port_id);
	publish_status = modem_node_file_publish_identity(
		MODEM_NODE_DIR, device_name, node_data,
		data_len >= 0 && data_len < (int)sizeof(node_data));
	if (publish_status != 0) {
		if (publish_status == -2)
			usb_dbg("(%s): Failed to publish and remove stale WDM metadata.\n",
				device_name);
		else
			usb_dbg("(%s): Failed to publish WDM metadata; stale metadata removed.\n",
				device_name);
		metadata_status = 1;
		goto out_unlock;
	}
	usb_dbg("(%s): Success!\n", device_name);
	goto out_unlock;

remove_metadata:
	if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
		usb_dbg("(%s): Failed to remove WDM metadata.\n", device_name);
		metadata_status = 1;
	}
out_unlock:
	if (qmi_lock >= 0) {
		lock_release_status = modem_qmi_session_lock_release(qmi_lock);
		if (lock_release_status != 0) {
			usb_dbg("(%s): Failed to release global QMI lock (status=%d).\n",
				device_name, lock_release_status);
			metadata_status = 1;
		}
	}
	file_unlock(isLock);
	return metadata_status;
}

int mdev_net_main(int argc, char **argv)
{
	int isLock, devnum, data_len, publish_status, metadata_status = 0;
	int hotplug_action;
	int interface_down_status, interface_down_errno;
	int interface_flags, interface_error, interface_cleanup_status;
	int notify_modem_unplug;
	int modem_hotplug_policy_status, notify_modem;
	char usb_port_id[64], node_data[128];
	char *device_name, *action;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];

	usb_dbg("(%s): action=%s.\n", device_name, action);

	if (!is_usbnet_interface(device_name) || !modem_node_name_is_safe(device_name))
		return 1;

	// Check Lock.
	if ((isLock = file_lock(device_name)) == -1)
		return 1;
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		metadata_status = 1;
		goto out_unlock;
	}

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		/* Snapshot the exact USB devnum before deleting the node metadata. */
		notify_modem_unplug = modem_wan_unplug_notification_required_for_node(device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove NDIS metadata.\n", device_name);
			metadata_status = 1;
		}

		errno = 0;
		interface_down_status = ifconfig(device_name, 0, "0.0.0.0", NULL);
		interface_down_errno = errno;
		if (interface_down_status != 0) {
			errno = 0;
			interface_flags = get_interface_flags(device_name);
			interface_error = interface_flags < 0 ? errno : 0;
			interface_cleanup_status = modem_wan_unplug_interface_down_result(
				interface_down_status, interface_flags, interface_error, ENODEV);
			if (interface_cleanup_status != 0) {
				if (interface_flags >= 0) {
					errno = interface_down_status > 0 ? interface_down_status :
						(interface_down_errno > 0 ? interface_down_errno : EIO);
				} else {
					errno = interface_error > 0 ? interface_error : EIO;
				}
				logmessage("USB",
					   "NDIS interface shutdown incomplete for %s (ifconfig=%d, probe=%d, errno=%d)",
					   device_name, interface_down_status, interface_flags, errno);
				metadata_status = metadata_status != 0 ? metadata_status : 1;
			}
		}

		/*
		 * Preserve mandatory WAN cleanup on physical unplug. Exact per-device
		 * identity avoids restarting WAN for a different USB modem; UNKNOWN
		 * identity deliberately retains the conservative global fallback.
		 */
		if (notify_modem_unplug)
			metadata_status = modem_wan_hotplug_notification_result(
				metadata_status,
				notify_usb_hotplug_event("on_unplug_usb_modem", device_name));

		goto out_unlock;
	}

	/* Resolve the physical USB identity before publishing a preferred NDIS node. */
	usb_port_id[0] = '\0';
	if (!get_usb_port_by_device(device_name, usb_port_id, sizeof(usb_port_id))) {
		metadata_status = 1;
		usb_dbg("(%s): USB parent topology is not ready; refusing modem metadata.\n", device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove stale NDIS metadata.\n", device_name);
			metadata_status = 1;
		}
		goto out_unlock;
	}
	usb_port_id[sizeof(usb_port_id) - 1] = '\0';
	devnum = get_usb_devnum(usb_port_id);
	if (!modem_node_usb_identity_is_valid(usb_port_id, devnum)) {
		metadata_status = 1;
		usb_dbg("(%s): USB device number is invalid; refusing modem metadata.\n", device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove stale NDIS metadata.\n", device_name);
			metadata_status = 1;
		}
		goto out_unlock;
	}

	// Publish root-managed metadata through atomic replacement and stale-file cleanup.
	data_len = snprintf(node_data, sizeof(node_data),
			    "pref=%d\ndevnum=%d\nportid=%s\n",
			    1, devnum, usb_port_id);
	publish_status = modem_node_file_publish_identity(
		MODEM_NODE_DIR, device_name, node_data,
		data_len >= 0 && data_len < (int)sizeof(node_data));
	if (publish_status != 0) {
		if (publish_status == -2)
			usb_dbg("(%s): Failed to publish and remove stale NDIS metadata.\n", device_name);
		else
			usb_dbg("(%s): Failed to publish NDIS metadata; stale metadata removed.\n", device_name);
		metadata_status = 1;
		goto out_unlock;
	}

	modem_hotplug_policy_status = get_modem_hotplug_notification_status(1, &notify_modem);
	if (modem_hotplug_policy_status != 0) {
		logmessage("USB",
			   "cannot read NDIS modem hotplug policy; queueing event for deferred retry (status=%d)",
			   modem_hotplug_policy_status);
		notify_modem = 1;
	}
	if (notify_modem)
		metadata_status = modem_wan_hotplug_notification_result(
			metadata_status,
			notify_usb_hotplug_event("on_hotplug_usb_modem", device_name));

	usb_dbg("(%s): Success!\n", device_name);

out_unlock:
	file_unlock(isLock);

	return metadata_status;
}

int mdev_tty_main(int argc, char **argv)
{
	int isLock, devnum, has_int_pipe, data_len, publish_status, metadata_status = 0;
	int hotplug_action;
	int notify_modem_unplug;
	int modem_hotplug_policy_status, notify_modem;
	char usb_port_id[64], usb_interface_id[64], node_data[128];
	char *device_name, *action;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];
	usb_dbg("(%s): action=%s.\n", device_name, action);

	if ((!isSerialNode(device_name) && !isACMNode(device_name)) ||
	    !modem_node_name_is_safe(device_name))
		return 1;

	// Check Lock.
	if((isLock = file_lock(device_name)) == -1)
		return 1;
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		usb_dbg("(%s): Ignoring invalid hotplug action '%s'.\n", device_name, action);
		metadata_status = 1;
		goto out_unlock;
	}

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		/* Snapshot the exact USB devnum before deleting the node metadata. */
		notify_modem_unplug = modem_wan_unplug_notification_required_for_node(device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove TTY metadata.\n", device_name);
			metadata_status = 1;
		}
		
		/* Unknown per-device identity still takes the conservative fallback. */
		if (notify_modem_unplug)
			metadata_status = modem_wan_hotplug_notification_result(
				metadata_status,
				notify_usb_hotplug_event("on_unplug_usb_modem", device_name));
		
		usb_dbg("(%s): Remove the modem node\n", device_name);
		
		goto out_unlock;
	}

	/* A control TTY must carry the same physical USB identity as its NDIS peer. */
	usb_port_id[0] = '\0';
	usb_interface_id[0] = '\0';
	if (!get_usb_interface_by_device(device_name, usb_interface_id, sizeof(usb_interface_id))) {
		metadata_status = 1;
		usb_dbg("(%s): USB interface topology is not ready; refusing modem metadata.\n", device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove stale TTY metadata.\n", device_name);
			metadata_status = 1;
		}
		goto out_unlock;
	}
	usb_interface_id[sizeof(usb_interface_id) - 1] = '\0';
	if (!get_usb_port_by_interface_string(usb_interface_id, usb_port_id, sizeof(usb_port_id))) {
		metadata_status = 1;
		usb_dbg("(%s): USB parent topology is not ready; refusing modem metadata.\n", device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove stale TTY metadata.\n", device_name);
			metadata_status = 1;
		}
		goto out_unlock;
	}
	usb_port_id[sizeof(usb_port_id) - 1] = '\0';
	devnum = get_usb_devnum(usb_port_id);
	if (!modem_node_usb_identity_is_valid(usb_port_id, devnum)) {
		metadata_status = 1;
		usb_dbg("(%s): USB device number is invalid; refusing modem metadata.\n", device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0) {
			usb_dbg("(%s): Failed to remove stale TTY metadata.\n", device_name);
			metadata_status = 1;
		}
		goto out_unlock;
	}
	has_int_pipe = get_usb_interface_Int_endpoint(usb_interface_id);
	if (has_int_pipe < 0) {
		usb_dbg("(%s): USB endpoint inventory is incomplete; refusing modem metadata.\n",
			device_name);
		if (modem_node_file_remove(MODEM_NODE_DIR, device_name) != 0)
			usb_dbg("(%s): Failed to remove stale TTY metadata.\n", device_name);
		metadata_status = 1;
		goto out_unlock;
	}

	// Publish root-managed metadata through atomic replacement.
	data_len = snprintf(node_data, sizeof(node_data),
			    "pref=%d\ndevnum=%d\nportid=%s\n",
			    (has_int_pipe == 1) ? 1 : 0, devnum, usb_port_id);
	publish_status = modem_node_file_publish_identity(
		MODEM_NODE_DIR, device_name, node_data,
		data_len >= 0 && data_len < (int)sizeof(node_data));
	if (publish_status != 0) {
		if (publish_status == -2)
			usb_dbg("(%s): Failed to publish and remove stale TTY metadata.\n", device_name);
		else
			usb_dbg("(%s): Failed to publish TTY metadata; stale metadata removed.\n", device_name);
		metadata_status = 1;
		goto out_unlock;
	}

	modem_hotplug_policy_status = get_modem_hotplug_notification_status(0, &notify_modem);
	if (modem_hotplug_policy_status != 0) {
		logmessage("USB",
			   "cannot read RAS modem hotplug policy; queueing event for deferred retry (status=%d)",
			   modem_hotplug_policy_status);
		notify_modem = 1;
	}
	if (notify_modem)
		metadata_status = modem_wan_hotplug_notification_result(
			metadata_status,
			notify_usb_hotplug_event("on_hotplug_usb_modem", device_name));

	usb_dbg("(%s): Success!\n", device_name);

out_unlock:
	file_unlock(isLock);

	return metadata_status;
}

