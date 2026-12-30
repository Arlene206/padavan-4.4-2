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
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/vfs.h>
#include <sys/swap.h>
#include <sys/mount.h>
#include <limits.h>
#include <errno.h>

#include <shutils.h>

#include "dev_info.h"
#if defined(USE_USB_SUPPORT)
#include "usb_info.h"
#endif
#include "disk_io_tools.h"
#include "disk_initial.h"
#include "disk_inventory_policy.h"
#include "storage_swap_policy.h"

#define SD_DISK_MAJOR		8
#define MMC_DISK_MAJOR		179

static int
is_positive_partition_number(const char *value)
{
	char *endptr;
	long part_order;

	if (!value || !isdigit((unsigned char)*value))
		return 0;

	part_order = strtol(value, &endptr, 10);
	if (endptr == value || *endptr != '\0' || part_order <= 0 || part_order == LONG_MAX)
		return 0;

	return 1;
}

static int
is_disk_name(const char *dev_name, int dev_type)
{
	const char *p;

	if (!dev_name || !*dev_name)
		return 0;

	if (dev_type == DEVICE_TYPE_SCSI_DISK) {
		if (strncmp(dev_name, "sd", 2) != 0 || !dev_name[2])
			return 0;
		for (p = dev_name + 2; *p; ++p) {
			if (*p < 'a' || *p > 'z')
				return 0;
		}
		return 1;
	}
#if defined (USE_MMC_SUPPORT)
	else if (dev_type == DEVICE_TYPE_MMC) {
		if (strncmp(dev_name, "mmcblk", 6) != 0 || !isdigit((unsigned char)dev_name[6]))
			return 0;
		for (p = dev_name + 6; *p; ++p) {
			if (!isdigit((unsigned char)*p))
				return 0;
		}
		return 1;
	}
#endif

	return 0;
}

static int
is_partition_name(const char *dev_name, int dev_type)
{
	const char *p;

	if (!dev_name || !*dev_name)
		return 0;

	if (dev_type == DEVICE_TYPE_SCSI_DISK) {
		if (strncmp(dev_name, "sd", 2) != 0 || !dev_name[2])
			return 0;
		p = dev_name + 2;
		while (*p >= 'a' && *p <= 'z')
			++p;
		return (p > dev_name + 2 && is_positive_partition_number(p));
	}
#if defined (USE_MMC_SUPPORT)
	else if (dev_type == DEVICE_TYPE_MMC) {
		if (strncmp(dev_name, "mmcblk", 6) != 0 || !isdigit((unsigned char)dev_name[6]))
			return 0;
		p = dev_name + 6;
		while (isdigit((unsigned char)*p))
			++p;
		if (*p != 'p')
			return 0;
		return is_positive_partition_number(p + 1);
	}
#endif

	return 0;
}

static int
is_partition_of_disk(const char *dev_name, const char *disk_name, int dev_type)
{
	const char *suffix;
	size_t disk_len;

	if (!dev_name || !disk_name || !*disk_name)
		return 0;

	disk_len = strlen(disk_name);
	if (strncmp(dev_name, disk_name, disk_len) != 0)
		return 0;

	suffix = dev_name + disk_len;
	if (dev_type == DEVICE_TYPE_SCSI_DISK)
		return is_positive_partition_number(suffix);
#if defined (USE_MMC_SUPPORT)
	if (dev_type == DEVICE_TYPE_MMC)
		return (*suffix == 'p' && is_positive_partition_number(suffix + 1));
#endif

	return 0;
}
#if defined (USE_MMC_SUPPORT)
static const char *
get_mmc_vendor(const char *manfid)
{
	int i_manfid;

	if (strlen(manfid) > 2 && manfid[0] == '0' && manfid[1] == 'x')
		manfid += 2;

	i_manfid = strtol(manfid, NULL, 16);
	switch (i_manfid)
	{
	case 0x2:
		return "SanDisk";
	case 0x11:
		return "Toshiba";
	case 0x13:
		return "Micron";
	case 0x15:
		return "Samsung";
	case 0x70:
		return "Kingston";
	}

	/* todo: need more manfid codes */

	return "";
}
#endif

#if defined (USE_ATA_SUPPORT)
static int
get_ata_port_by_sd_device(const char *dev_name)
{
	char ata_path[PATH_MAX];

	if (!get_blk_sd_path_by_device(dev_name, ata_path, sizeof(ata_path)))
		return -1;

	// ../../devices/pci0000:00/0000:00:02.0/0000:03:00.0/ata2/host2/target2:0:0/2:0:0:0

	if (strstr(ata_path, "/ata") && strstr(ata_path, "/host"))
		return ATA_VIRT_PORT_ID;

	return -1;
}
#endif

static int
get_disk_size(disk_info_t *disk_info)
{
	FILE *fp;
	char target_file[64], buf[32] = {0}, *ptr;

	if (!disk_info || !disk_info->device)
		return 0;

	disk_info->size_in_kilobytes = 0;

	snprintf(target_file, sizeof(target_file), "%s/%s/size", SYS_BLOCK, disk_info->device);
	if((fp = fopen(target_file, "r")) == NULL)
		return 0;

	ptr = fgets(buf, sizeof(buf), fp);
	fclose(fp);
	if (!ptr)
		return 0;

	disk_info->size_in_kilobytes = ((u64)strtoll(buf, NULL, 10))/2;

	return 1;
}

static char *
get_disk_dev_attrib(const char *disk_name, const char *attrib, char *buf, size_t buf_size)
{
	FILE *fp;
	char target_file[64], *ptr;
	size_t len;

	if (buf_size < 1)
		return NULL;

	snprintf(target_file, sizeof(target_file), "%s/%s/device/%s", SYS_BLOCK, disk_name, attrib);
	if((fp = fopen(target_file, "r")) == NULL)
		return NULL;

	memset(buf, 0, buf_size);
	ptr = fgets(buf, buf_size, fp);
	fclose(fp);
	if(!ptr)
		return NULL;

	len = strlen(buf);
	while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r'))
		buf[--len] = 0;

	return buf;
}

/*
 * Read an optional sysfs identity attribute. Missing attributes are normal
 * on some storage transports; truncated or unreadable attributes are not.
 * Returns 1 when a non-empty value is read, 0 when absent/empty, and -1 on
 * an incomplete read.
 */
static int
read_disk_identity_attribute(const char *dev_name, const char *attrib,
			     char *buf, size_t buf_size)
{
	FILE *fp;
	char target_file[128], *ptr;
	int path_len, ch, read_error = 0, saved_errno = 0;
	int close_status, close_errno;

	if (!dev_name || !*dev_name || !attrib || !*attrib ||
	    !buf || buf_size < 2) {
		errno = EINVAL;
		return -1;
	}
	buf[0] = '\0';

	path_len = snprintf(target_file, sizeof(target_file),
			    "%s/%s/device/%s", SYS_BLOCK, dev_name, attrib);
	if (path_len < 0 || path_len >= (int)sizeof(target_file)) {
		errno = path_len < 0 ? EIO : ENAMETOOLONG;
		return -1;
	}

	errno = 0;
	fp = fopen(target_file, "r");
	if (!fp) {
		if (errno == ENOENT || errno == ENOTDIR) {
			errno = 0;
			return 0;
		}
		if (!errno)
			errno = EIO;
		return -1;
	}

	errno = 0;
	ptr = fgets(buf, (int)buf_size, fp);
	if (!ptr) {
		if (ferror(fp)) {
			read_error = 1;
			saved_errno = errno ? errno : EIO;
		}
	} else if (!strchr(buf, '\n')) {
		errno = 0;
		ch = fgetc(fp);
		if (ch != EOF) {
			read_error = 1;
			saved_errno = EOVERFLOW;
		} else if (ferror(fp)) {
			read_error = 1;
			saved_errno = errno ? errno : EIO;
		}
	}
	if (ferror(fp) && !read_error) {
		read_error = 1;
		saved_errno = errno ? errno : EIO;
	}

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0 && !read_error) {
		read_error = 1;
		saved_errno = close_errno ? close_errno : EIO;
	}
	if (read_error) {
		buf[0] = '\0';
		errno = saved_errno ? saved_errno : EIO;
		return -1;
	}

	if (ptr)
		strntrim(buf);
	if (!buf[0]) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return 1;
}

/*
 * Prefer the parent USB device serial, then transport-specific sysfs IDs.
 * MMC CID, SCSI serial and WWID are stable across a remove/re-add of the
 * same physical device, unlike /dev names or USB port numbers.
 */
/*
 * Prefer a SCSI disk's own serial/WWID before the parent USB bridge serial.
 * A multi-bay enclosure can have one USB serial for several independent disks;
 * using that value first could mistake a replacement drive for the old one.
 * MMC CID, SCSI serial and WWID are stable across remove/re-add operations.
 */
static int
get_disk_stable_identity(const char *dev_name, int dev_type,
			 char *buf, size_t buf_size)
{
	static const char *const scsi_attributes[] = { "serial", "wwid", NULL };
#if defined(USE_MMC_SUPPORT)
	static const char *const mmc_attributes[] = { "cid", "serial", "wwid", NULL };
#endif
	const char *const *attribute;
	char usb_port[64];
	int status;

	if (!dev_name || !buf || buf_size < 2) {
		errno = EINVAL;
		return -1;
	}
	buf[0] = '\0';

	if (dev_type == DEVICE_TYPE_SCSI_DISK) {
		attribute = scsi_attributes;
		for (; *attribute; ++attribute) {
			status = read_disk_identity_attribute(dev_name, *attribute,
							     buf, buf_size);
			if (status != 0)
				return status;
		}

#if defined(USE_USB_SUPPORT)
		/*
		 * This is a fallback for USB bridges that do not pass through the
		 * disk's own SCSI serial or WWID.
		 */
		errno = 0;
		if (get_usb_port_by_device(dev_name, usb_port, sizeof(usb_port))) {
			errno = 0;
			if (get_usb_serial(usb_port, buf, (int)buf_size)) {
				strntrim(buf);
				if (buf[0]) {
					errno = 0;
					return 1;
				}
			} else if (errno != ENOENT && errno != ENOTDIR &&
				   errno != ENODEV) {
				if (!errno)
					errno = EIO;
				return -1;
			}
			buf[0] = '\0';
		}
#endif
		return 0;
	}

#if defined(USE_MMC_SUPPORT)
	if (dev_type == DEVICE_TYPE_MMC) {
		attribute = mmc_attributes;
		for (; *attribute; ++attribute) {
			status = read_disk_identity_attribute(dev_name, *attribute,
							     buf, buf_size);
			if (status != 0)
				return status;
		}
		return 0;
	}
#endif

	errno = EINVAL;
	return -1;
}

static int
is_device_swapon(const char *dev_name)
{
	FILE *fp;
	char line[512], dev_path[64];
	int found, matched, read_failed, saved_errno, close_status, close_errno;

	if (storage_swap_build_device_path(dev_name, dev_path, sizeof(dev_path)) != 0) {
		errno = EINVAL;
		return STORAGE_SWAP_UNKNOWN;
	}

	errno = 0;
	fp = fopen(PROC_SWAPS_FILE, "r");
	if (!fp)
		return STORAGE_SWAP_UNKNOWN;

	found = 0;
	read_failed = 0;
	saved_errno = 0;
	if (!fgets(line, sizeof(line), fp) || !storage_swap_header_valid(line)) {
		read_failed = 1;
		saved_errno = errno ? errno : EIO;
	}

	while (!read_failed && fgets(line, sizeof(line), fp)) {
		if (!strchr(line, '\n') && !feof(fp)) {
			read_failed = 1;
			saved_errno = EOVERFLOW;
			break;
		}

		matched = storage_swap_line_matches_device(line, dev_path);
		if (matched < 0) {
			read_failed = 1;
			saved_errno = EIO;
			break;
		}
		if (matched == 1)
			found = 1;
	}

	if (!read_failed && ferror(fp)) {
		read_failed = 1;
		saved_errno = errno ? errno : EIO;
	}

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0) {
		read_failed = 1;
		if (saved_errno == 0)
			saved_errno = close_errno ? close_errno : EIO;
	}

	if (read_failed) {
		errno = saved_errno ? saved_errno : EIO;
		return STORAGE_SWAP_UNKNOWN;
	}

	return storage_swap_inventory_result(found, 0);
}

static int
get_partition_mount_data(partition_info_t *part_info)
{
	FILE *fp;
	int ret, path_length, saved_errno, close_status, close_errno;
	char line[512], device_path[64], mount_device[64];
	char mpname[256], fstype[512], mount_options[512];

	if (!part_info || !part_info->device) {
		errno = EINVAL;
		return -1;
	}

	path_length = snprintf(device_path, sizeof(device_path), "/dev/%s",
			       part_info->device);
	if (path_length < 0 || path_length >= (int)sizeof(device_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	errno = 0;
	fp = fopen(PROC_MOUNTS_FILE, "r");
	if (!fp)
		return -1;

	ret = 0;
	saved_errno = 0;
	while (fgets(line, sizeof(line), fp)) {
		if (storage_inventory_parse_mount_line_full(
			line, mount_device, sizeof(mount_device), mpname, sizeof(mpname),
			fstype, sizeof(fstype), mount_options, sizeof(mount_options)) != 0) {
			saved_errno = EIO;
			ret = -1;
			break;
		}

		/* Validate the entire procfs snapshot, but publish only the first
		 * exact source match (never /dev/sda for /dev/sda1). */
		if (ret != 0 || strcmp(mount_device, device_path) != 0)
			continue;

		if (strcmp(mount_options, "ro") == 0 ||
		    strncmp(mount_options, "ro,", 3) == 0)
			part_info->read_only = 1;

		part_info->mount_point = strdup(mpname);
		part_info->file_system = strdup(fstype);
		if (!part_info->mount_point || !part_info->file_system) {
			saved_errno = errno ? errno : ENOMEM;
			free(part_info->mount_point);
			free(part_info->file_system);
			part_info->mount_point = NULL;
			part_info->file_system = NULL;
			part_info->read_only = 0;
			ret = -1;
			break;
		}
		ret = 1;
	}

	if (ret >= 0 && ferror(fp)) {
		saved_errno = errno ? errno : EIO;
		ret = -1;
	}

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0) {
		if (saved_errno == 0)
			saved_errno = close_errno ? close_errno : EIO;
		ret = -1;
	}

	if (ret < 0) {
		free(part_info->mount_point);
		free(part_info->file_system);
		part_info->mount_point = NULL;
		part_info->file_system = NULL;
		part_info->read_only = 0;
		errno = saved_errno ? saved_errno : EIO;
		return -1;
	}

	errno = 0;
	return ret;
}

static int
get_partition_size(const char *dev_name, int dev_type, partition_info_t *part_info)
{
	FILE *fp;
	char disk_name[32] = {0};
	char target_file[64], buf[32], *ptr;
	size_t len;
	int path_len;

	if (!part_info)
		return 0;

	part_info->size_in_kilobytes = 0;

	if (!is_partition_name(dev_name, dev_type))
		return 0;

	/* Derive the parent disk name without reading before the string or
	 * allowing a long sysfs device name to overflow disk_name. */
	len = strlen(dev_name);
	while (len > 0 && isdigit((unsigned char)dev_name[len-1]))
		--len;
#if defined (USE_MMC_SUPPORT)
	if (dev_type == DEVICE_TYPE_MMC && len > 0 && dev_name[len-1] == 'p')
		--len;
#endif
	if (len == 0 || len >= sizeof(disk_name))
		return 0;
	memcpy(disk_name, dev_name, len);
	disk_name[len] = '\0';

	path_len = snprintf(target_file, sizeof(target_file), "%s/%s/%s/size",
			    SYS_BLOCK, disk_name, dev_name);
	if (path_len < 0 || path_len >= (int)sizeof(target_file))
		return 0;
	if ((fp = fopen(target_file, "r")) == NULL)
		return 0;

	memset(buf, 0, sizeof(buf));
	ptr = fgets(buf, sizeof(buf), fp);
	fclose(fp);
	if (!ptr)
		return 0;

	part_info->size_in_kilobytes = ((u64)strtoll(buf, NULL, 10))/2;

	return 1;
}

static int
get_partition_mount_size(partition_info_t *part_info)
{
	u64 total_size, free_size, used_size;
	struct statfs fsbuf;

	if (!part_info || !part_info->mount_point)
		return 0;

	part_info->size_in_kilobytes = 0;
	part_info->used_kilobytes = 0;

	if (statfs(part_info->mount_point, &fsbuf))
		return 0;

	total_size = (u64)((u64)fsbuf.f_blocks*(u64)fsbuf.f_bsize);
	free_size = (u64)((u64)fsbuf.f_bfree*(u64)fsbuf.f_bsize);
	used_size = total_size-free_size;

	part_info->size_in_kilobytes = total_size/1024;
	part_info->used_kilobytes = used_size/1024;

	return 1;
}

static void
free_partition_data(partition_info_t **partition_info_list)
{
	partition_info_t *follow_partition, *old_partition;

	if (!partition_info_list)
		return;

	follow_partition = *partition_info_list;
	while(follow_partition){
		if(follow_partition->device)
			free(follow_partition->device);
		if(follow_partition->mount_point)
			free(follow_partition->mount_point);
		if(follow_partition->file_system)
			free(follow_partition->file_system);
		
		follow_partition->disk = NULL;
		
		old_partition = follow_partition;
		follow_partition = follow_partition->next;
		free(old_partition);
	}
}

static partition_info_t *
create_partition(const char *dev_name, int dev_type, disk_info_t *disk_info, partition_info_t **new_part_info)
{
	partition_info_t *part_info;
	int mount_status, swap_status, saved_errno;

	if (!disk_info || !new_part_info)
		return NULL;

	*new_part_info = NULL;

	part_info = (partition_info_t *)malloc(sizeof(partition_info_t));
	if(!part_info)
		return NULL;

	memset(part_info, 0, sizeof(partition_info_t));

	part_info->disk = disk_info;

	part_info->device = strdup(dev_name);
	if (!part_info->device){
		free_partition_data(&part_info);
		return NULL;
	}

	mount_status = get_partition_mount_data(part_info);
	if (mount_status < 0) {
		free_partition_data(&part_info);
		return NULL;
	}
	if (mount_status > 0) {
		get_partition_mount_size(part_info);
		disk_info->mounted_number++;
	} else {
		if (is_disk_name(dev_name, dev_type)) {
			free_partition_data(&part_info);
			return NULL;
		}
		
		get_partition_size(dev_name, dev_type, part_info);
		
		swap_status = is_device_swapon(dev_name);
		if (swap_status == STORAGE_SWAP_UNKNOWN) {
			saved_errno = errno ? errno : EIO;
			free_partition_data(&part_info);
			errno = saved_errno;
			return NULL;
		}
		if (swap_status == STORAGE_SWAP_ACTIVE) {
			part_info->file_system = strdup("swap");
			if (!part_info->file_system) {
				free_partition_data(&part_info);
				return NULL;
			}
			part_info->swapon = 1;
			disk_info->swapon_number++;
		} else {
			part_info->file_system = strdup(PARTITION_TYPE_UNKNOWN);
			if (!part_info->file_system) {
				free_partition_data(&part_info);
				return NULL;
			}
		}
	}

	disk_info->partition_number++;

	*new_part_info = part_info;

	return part_info;
}

static int
has_dev_mountpoint(const char *mount_path)
{
	FILE *fp;
	int ret, saved_errno, close_status, close_errno;
	char line[512], devname[64], mpname[256];
	char filesystem[512], mount_options[512];

	if (!mount_path || !*mount_path) {
		errno = EINVAL;
		return -1;
	}

	fp = fopen(PROC_MOUNTS_FILE, "r");
	if (!fp)
		return -1;

	ret = 0;
	saved_errno = 0;
	while (fgets(line, sizeof(line), fp)) {
		if (storage_inventory_parse_mount_line_full(
			line, devname, sizeof(devname), mpname, sizeof(mpname),
			filesystem, sizeof(filesystem), mount_options,
			sizeof(mount_options)) != 0) {
			saved_errno = errno ? errno : EIO;
			ret = -1;
			break;
		}

		if (strncmp(devname, "/dev/sd", 7) == 0) {
			if (strcmp(mpname, mount_path) == 0) {
				ret = 1;
			}
		}
#if defined (USE_MMC_SUPPORT)
		else if (strncmp(devname, "/dev/mmcblk", 11) == 0) {
			if (strcmp(mpname, mount_path) == 0) {
				ret = 1;
			}
		}
#endif
	}
	/*
	 * A match is provisional until EOF: a later read error means the
	 * mount inventory is incomplete and cannot authorize pool startup.
	 */
	if (ret >= 0 && ferror(fp)) {
		saved_errno = errno ? errno : EIO;
		ret = -1;
	}

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0) {
		if (saved_errno == 0)
			saved_errno = close_errno ? close_errno : EIO;
		ret = -1;
	}
	if (ret < 0)
		errno = saved_errno ? saved_errno : EIO;

	return ret;
}

static int
disk_inventory_usb_port_for_device(const char *disk_name, void *context)
{
	(void)context;
#if defined(CONFIG_USB_SUPPORT)
	return get_usb_root_port_by_sd_device(disk_name);
#else
	(void)disk_name;
	return 1;
#endif
}

int
is_usb_storage_mounted(void)
{
	FILE *fp;
	int result, saved_errno, close_status, close_errno;

	fp = fopen(PROC_MOUNTS_FILE, "r");
	if (!fp) {
		if (!errno)
			errno = EIO;
		return -1;
	}

	result = disk_inventory_scan_usb_mounts(
		fp, disk_inventory_usb_port_for_device, NULL);
	saved_errno = result < 0 ? (errno ? errno : EIO) : 0;

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0 && result >= 0) {
		result = -1;
		saved_errno = close_errno ? close_errno : EIO;
	}

	if (result < 0)
		errno = saved_errno ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

int
get_mount_path(const char *const pool, char **mount_path)
{
	int len, mount_status;
	char *tmppath;
	const unsigned char *p;

	if (!mount_path)
		return -1;
	*mount_path = NULL;
	if (!pool || !*pool || !strcmp(pool, ".") || !strcmp(pool, "..")) {
		errno = EINVAL;
		return -1;
	}
	for (p = (const unsigned char *)pool; *p; ++p) {
		if (*p < 32 || *p == 127 || *p == '/')
			return -1;
	}
	len = strlen(POOL_MOUNT_ROOT)+strlen("/")+strlen(pool);

	tmppath = (char *)malloc(len+1);
	if (!tmppath)
		return -1;

	sprintf(tmppath, "%s/%s", POOL_MOUNT_ROOT, pool);

	mount_status = has_dev_mountpoint(tmppath);
	if (mount_status != 1) {
		free(tmppath);
		if (mount_status == 0)
			errno = ENOENT;
		return -1;
	}

	*mount_path = tmppath;

	return 0;
}

struct storage_cleanup_swap_entry {
	char path[256];
	struct storage_cleanup_swap_entry *next;
};

struct storage_cleanup_mount_entry {
	char device[32];
	char mountpoint[256];
	struct storage_cleanup_mount_entry *next;
};

static void
free_storage_cleanup_swap_entries(struct storage_cleanup_swap_entry *entry)
{
	struct storage_cleanup_swap_entry *next;

	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}

static void
free_storage_cleanup_mount_entries(struct storage_cleanup_mount_entry *entry)
{
	struct storage_cleanup_mount_entry *next;

	while (entry) {
		next = entry->next;
		free(entry);
		entry = next;
	}
}

int
umount_all_storage(void)
{
	FILE *fp;
	char line[512], swap_path[256], devname[32], mpname[256];
	int swap_read_error, swap_close_error, swap_parse_error;
	int mount_read_error, mount_close_error, mount_parse_error;
	int swapoff_status, result;
	struct storage_cleanup_swap_entry *swap_head, *swap_tail, *swap_entry;
	struct storage_cleanup_mount_entry *mount_head, *mount_entry;
	struct storage_cleanup_mount_entry **insert_position;

	swap_head = swap_tail = NULL;
	mount_head = NULL;

	/* First stage a complete active-swap inventory. */
	fp = fopen(PROC_SWAPS_FILE, "r");
	if (!fp)
		return -1;

	swap_parse_error = 0;
	if (!fgets(line, sizeof(line), fp) ||
	    storage_inventory_parse_swaps_header(line) != 0)
		swap_parse_error = 1;
	while (!swap_parse_error && fgets(line, sizeof(line), fp)) {
		if (storage_inventory_parse_swap_line(line, swap_path,
						      sizeof(swap_path)) != 0) {
			swap_parse_error = 1;
			break;
		}
		swap_entry = (struct storage_cleanup_swap_entry *)malloc(sizeof(*swap_entry));
		if (!swap_entry) {
			swap_parse_error = 1;
			break;
		}
		strcpy(swap_entry->path, swap_path);
		swap_entry->next = NULL;
		if (swap_tail)
			swap_tail->next = swap_entry;
		else
			swap_head = swap_entry;
		swap_tail = swap_entry;
	}
	swap_read_error = ferror(fp);
	swap_close_error = (fclose(fp) != 0);
	if (!storage_inventory_complete(swap_read_error, swap_close_error,
					swap_parse_error)) {
		free_storage_cleanup_swap_entries(swap_head);
		return -1;
	}

	/*
	 * Stage the entire mount inventory too. No swapoff or umount is issued
	 * until both procfs snapshots have passed parse, read and close checks.
	 */
	fp = fopen(PROC_MOUNTS_FILE, "r");
	if (!fp) {
		free_storage_cleanup_swap_entries(swap_head);
		return -1;
	}

	mount_parse_error = 0;
	while (fgets(line, sizeof(line), fp)) {
		if (storage_inventory_parse_mount_line(line, devname, sizeof(devname),
						       mpname, sizeof(mpname)) != 0) {
			mount_parse_error = 1;
			break;
		}
		if (strncmp(devname, "/dev/sd", 7) != 0 &&
		    strncmp(devname, "/dev/mmcblk", 11) != 0)
			continue;

		mount_entry = (struct storage_cleanup_mount_entry *)malloc(sizeof(*mount_entry));
		if (!mount_entry) {
			mount_parse_error = 1;
			break;
		}
		strcpy(mount_entry->device, devname);
		strcpy(mount_entry->mountpoint, mpname);
		/*
		 * Keep the staged inventory in deepest-first order. A parent mount
		 * is commonly listed before its nested mounts in /proc/mounts; trying
		 * the parent first leaves it busy and turns a complete eject into a
		 * partial failure.
		 */
		insert_position = &mount_head;
		while (*insert_position &&
		       !disk_inventory_mountpoint_precedes_unmount(
			       mpname, (*insert_position)->mountpoint))
			insert_position = &(*insert_position)->next;
		mount_entry->next = *insert_position;
		*insert_position = mount_entry;
	}
	mount_read_error = ferror(fp);
	mount_close_error = (fclose(fp) != 0);
	if (!storage_inventory_complete(mount_read_error, mount_close_error,
					mount_parse_error)) {
		free_storage_cleanup_swap_entries(swap_head);
		free_storage_cleanup_mount_entries(mount_head);
		return -1;
	}

	/* Release every swap first. A failed swapoff keeps storage mounted. */
	swapoff_status = 0;
	for (swap_entry = swap_head; swap_entry; swap_entry = swap_entry->next) {
		if (swapoff(swap_entry->path) != 0)
			swapoff_status = -1;
	}
	if (!storage_inventory_may_unmount(swapoff_status)) {
		free_storage_cleanup_swap_entries(swap_head);
		free_storage_cleanup_mount_entries(mount_head);
		return -1;
	}

	result = 0;
	for (mount_entry = mount_head; mount_entry; mount_entry = mount_entry->next) {
		if (umount(mount_entry->mountpoint) != 0) {
			result = -1;
		} else {
			(void)rmdir(mount_entry->mountpoint);
		}
	}

	free_storage_cleanup_swap_entries(swap_head);
	free_storage_cleanup_mount_entries(mount_head);
	return result;
}

int
try_device_swapoff(const char *dev_name)
{
	char dev_dst[64];
	int swap_status, saved_errno;

	if (storage_swap_build_device_path(dev_name, dev_dst, sizeof(dev_dst)) != 0) {
		errno = EINVAL;
		return -1;
	}

	swap_status = is_device_swapon(dev_name);
	if (swap_status == STORAGE_SWAP_UNKNOWN)
		return -1;
	if (swap_status == STORAGE_SWAP_INACTIVE)
		return 0;
	if (swap_status != STORAGE_SWAP_ACTIVE) {
		errno = EIO;
		return -1;
	}

	if (swapoff(dev_dst) == 0)
		return 0;

	saved_errno = errno ? errno : EIO;
	swap_status = is_device_swapon(dev_name);
	if (swap_status == STORAGE_SWAP_INACTIVE)
		return 0;
	if (swap_status == STORAGE_SWAP_UNKNOWN) {
		if (errno == 0)
			errno = saved_errno;
		return -1;
	}

	errno = saved_errno;
	return -1;
}

void
free_disk_data(disk_info_t *disk_info_list)
{
	disk_info_t *follow_disk, *old_disk;

	if(!disk_info_list)
		return;

	follow_disk = disk_info_list;
	while (follow_disk) {
		if(follow_disk->tag)
			free(follow_disk->tag);
		if(follow_disk->vendor)
			free(follow_disk->vendor);
		if(follow_disk->model)
			free(follow_disk->model);
		if(follow_disk->identity)
			free(follow_disk->identity);
		if(follow_disk->device)
			free(follow_disk->device);
		
		free_partition_data(&(follow_disk->partitions));
		
		old_disk = follow_disk;
		follow_disk = follow_disk->next;
		free(old_disk);
	}
}

static disk_info_t *
create_disk(const char *dev_name, int dev_type, u32 major, u32 minor, disk_info_t **new_disk_info)
{
	char buf[128], identity_buf[256];
	disk_info_t *follow_disk_info;
	partition_info_t **follow_partition_list;
	int identity_status;

	if (!new_disk_info)
		return NULL;

	*new_disk_info = NULL;

	follow_disk_info = (disk_info_t *)malloc(sizeof(disk_info_t));
	if (!follow_disk_info)
		return NULL;

	memset(follow_disk_info, 0, sizeof(disk_info_t));

	follow_disk_info->major = (u8)major;
	follow_disk_info->minor = (u8)minor;

	follow_disk_info->device = strdup(dev_name);
	if (!follow_disk_info->device){
		free_disk_data(follow_disk_info);
		return NULL;
	}

	if (!get_disk_size(follow_disk_info)){
		free_disk_data(follow_disk_info);
		return NULL;
	}

	buf[0] = 0;

	if (dev_type == DEVICE_TYPE_SCSI_DISK) {
		int port_num = -1;
#if defined (USE_ATA_SUPPORT)
		port_num = get_ata_port_by_sd_device(dev_name);
#endif
#if defined (USE_USB_SUPPORT)
		if (port_num < 0)
			port_num = get_usb_root_port_by_sd_device(dev_name);
#endif
		if (port_num < 0) {
			free_disk_data(follow_disk_info);
			return NULL;
		}
		
		follow_disk_info->port_root = (u16)port_num;
		
		// get vendor
		if(!get_disk_dev_attrib(dev_name, "vendor", buf, sizeof(buf)))
			buf[0] = 0;
		
		if(strlen(buf) > 0){
			strntrim(buf);
			sanity_name(buf);
		}
		follow_disk_info->vendor = strdup(buf);
		if (!follow_disk_info->vendor) {
			free_disk_data(follow_disk_info);
			return NULL;
		}
		
		// get model
		if(!get_disk_dev_attrib(dev_name, "model", buf, sizeof(buf)))
			buf[0] = 0;
	}
#if defined (USE_MMC_SUPPORT)
	else if (dev_type == DEVICE_TYPE_MMC) {
		// ../devices/platform/mtk_sd/mmc_host/mmc0/mmc0:b368/block/mmcblk0
		follow_disk_info->port_root = MMC_VIRT_PORT_ID;
		
		// get vendor
		if(!get_disk_dev_attrib(dev_name, "manfid", buf, sizeof(buf)))
			buf[0] = 0;
		
		follow_disk_info->vendor = strdup(get_mmc_vendor(buf));
		if (!follow_disk_info->vendor) {
			free_disk_data(follow_disk_info);
			return NULL;
		}
		
		// get name
		if(!get_disk_dev_attrib(dev_name, "name", buf, sizeof(buf)))
			buf[0] = 0;
	}
#endif
	else {
		free_disk_data(follow_disk_info);
		return NULL;
	}

	// create model
	if (strlen(buf) > 0){
		strntrim(buf);
		sanity_name(buf);
	}
	follow_disk_info->model = strdup(buf);
	if (!follow_disk_info->model) {
		free_disk_data(follow_disk_info);
		return NULL;
	}

	identity_status = get_disk_stable_identity(dev_name, dev_type,
						   identity_buf, sizeof(identity_buf));
	if (identity_status < 0) {
		free_disk_data(follow_disk_info);
		return NULL;
	}
	follow_disk_info->identity = strdup(identity_buf);
	if (!follow_disk_info->identity) {
		free_disk_data(follow_disk_info);
		return NULL;
	}

	// create tag
	if (follow_disk_info->vendor && strlen(follow_disk_info->vendor) > 0 && follow_disk_info->model && strlen(follow_disk_info->model) > 0)
		snprintf(buf, sizeof(buf), "%s %s", follow_disk_info->vendor, follow_disk_info->model);
	else if (follow_disk_info->model && strlen(follow_disk_info->model) > 0)
		snprintf(buf, sizeof(buf), "%s", follow_disk_info->model);
	else
		strcpy(buf, "Unknown storage");
	follow_disk_info->tag = strdup(buf);
	if (!follow_disk_info->tag) {
		free_disk_data(follow_disk_info);
		return NULL;
	}

	follow_partition_list = &(follow_disk_info->partitions);
	/*
	 * A disk row is allowed to have no whole-device partition record, so
	 * create_partition() can legitimately return NULL with errno unchanged.
	 * Procfs and allocation failures must not be mistaken for that case.
	 */
	errno = 0;
	if (!create_partition(dev_name, dev_type, follow_disk_info,
			      follow_partition_list) && errno != 0) {
		int saved_errno = errno;
		free_disk_data(follow_disk_info);
		errno = saved_errno;
		return NULL;
	}

	*new_disk_info = follow_disk_info;

	return *new_disk_info;
}

int
read_disk_data_checked(disk_info_t **disk_info_out)
{
	FILE *fp;
	char line[64], dev_name[32];
	disk_info_t *disk_info_list, *parent_disk_info, **follow_disk_info_list;
	partition_info_t **follow_partition_list;
	unsigned long long dev_size;
	u32 major, minor;
	int dev_type, parse_status, read_error, close_status;
	int saved_errno, read_errno, close_errno;

	if (!disk_info_out) { errno = EINVAL; return -1; }
	*disk_info_out = NULL;
	errno = 0;
	fp = fopen(PROC_PARTITIONS_FILE, "r");
	if (!fp) return -1;
	errno = 0;
	if (!fgets(line, sizeof(line), fp)) {
		saved_errno = ferror(fp) && errno ? errno : EIO;
		(void)fclose(fp); errno = saved_errno; return -1;
	}
	if (disk_inventory_parse_header_line(line) != 0) {
		(void)fclose(fp); errno = EIO; return -1;
	}
	errno = 0;
	if (!fgets(line, sizeof(line), fp)) {
		saved_errno = ferror(fp) && errno ? errno : EIO;
		(void)fclose(fp); errno = saved_errno; return -1;
	}
	if (!disk_inventory_line_is_blank(line)) {
		(void)fclose(fp); errno = EIO; return -1;
	}
	disk_info_list = NULL;
	for (;;) {
		errno = 0;
		if (!fgets(line, sizeof(line), fp)) {
			read_error = ferror(fp);
			read_errno = errno;
			break;
		}
		parse_status = disk_inventory_parse_partition_line(
			line, &major, &minor, &dev_size, dev_name, sizeof(dev_name));
		if (parse_status < 0) {
			saved_errno = EIO;
			free_disk_data(disk_info_list);
			(void)fclose(fp); errno = saved_errno; return -1;
		}
		if (parse_status == 0) continue;
		if (major != SD_DISK_MAJOR && major != MMC_DISK_MAJOR) continue;
		if (dev_size < 8) continue;
		dev_type = get_device_type_by_device(dev_name);
		if (is_disk_name(dev_name, dev_type)) {
			follow_disk_info_list = &disk_info_list;
			while (*follow_disk_info_list)
				follow_disk_info_list = &((*follow_disk_info_list)->next);
			errno = 0;
			if (!create_disk(dev_name, dev_type, major, minor, follow_disk_info_list)) {
				saved_errno = errno ? errno : EIO;
				free_disk_data(disk_info_list);
				(void)fclose(fp); errno = saved_errno; return -1;
			}
		} else if (is_partition_name(dev_name, dev_type)) {
			parent_disk_info = disk_info_list;
			while (parent_disk_info) {
				if (is_partition_of_disk(dev_name, parent_disk_info->device, dev_type)) break;
				parent_disk_info = parent_disk_info->next;
			}
			if (!parent_disk_info) {
				saved_errno = EIO;
				free_disk_data(disk_info_list);
				(void)fclose(fp); errno = saved_errno; return -1;
			}
			follow_partition_list = &(parent_disk_info->partitions);
			while (*follow_partition_list)
				follow_partition_list = &((*follow_partition_list)->next);
			errno = 0;
			if (!create_partition(dev_name, dev_type, parent_disk_info, follow_partition_list)) {
				saved_errno = errno ? errno : EIO;
				free_disk_data(disk_info_list);
				(void)fclose(fp); errno = saved_errno; return -1;
			}
		} else {
			saved_errno = EIO;
			free_disk_data(disk_info_list);
			(void)fclose(fp); errno = saved_errno; return -1;
		}
	}
	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (read_error || close_status != 0) {
		saved_errno = read_error && read_errno ? read_errno :
			      (close_status != 0 && close_errno ? close_errno : EIO);
		free_disk_data(disk_info_list);
		errno = saved_errno;
		return -1;
	}
	*disk_info_out = disk_info_list;
	errno = 0;
	return 0;
}

disk_info_t *
read_disk_data(void)
{
	disk_info_t *disk_info_list = NULL;
	if (read_disk_data_checked(&disk_info_list) != 0) return NULL;
	return disk_info_list;
}


