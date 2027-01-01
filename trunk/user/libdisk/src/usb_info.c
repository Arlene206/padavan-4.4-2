#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>

#include <shutils.h>
#include <netutils.h>

#include "dev_info.h"
#include "usb_info.h"
#include "usb_inventory_policy.h"
#include "disk_io_tools.h"

static int is_valid_sysfs_component(const char *value);
static const char *find_usb_root_port(const char *target_string, const char *port);

int get_usb_root_port_by_sd_device(const char *device_name)
{
	char usb_path[PATH_MAX] = {0};

	if (!get_blk_sd_path_by_device(device_name, usb_path, sizeof(usb_path)))
		return -1;

	// Match a complete USB port component (e.g. "1-1"), not prefixes such
	// as "1-10" or port numbers embedded in deeper path components.
	if (find_usb_root_port(usb_path, USB_EHCI_PORT_1) ||
	    find_usb_root_port(usb_path, USB_OHCI_PORT_1))
		return 1;

	if (find_usb_root_port(usb_path, USB_EHCI_PORT_2) ||
	    find_usb_root_port(usb_path, USB_OHCI_PORT_2))
		return 2;

	return -1;
}

char *get_usb_path_by_device(const char *device_name, char *buf, const int buf_size)
{
	int device_type;
	char device_path[128];
	char resolved_path[PATH_MAX];
	size_t resolved_len;
	int path_len;

	if (!buf || buf_size < 2)
		return NULL;
	buf[0] = '\0';
	if (!is_valid_sysfs_component(device_name))
		return NULL;

	device_type = get_device_type_by_device(device_name);
	if(device_type == DEVICE_TYPE_UNKNOWN ||
	   device_type == DEVICE_TYPE_MMC)
		return NULL;


	if(device_type == DEVICE_TYPE_SCSI_DISK){
		return get_blk_sd_path_by_device(device_name, buf, buf_size);
	}
	else
	if(device_type == DEVICE_TYPE_PRINTER){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_PRINTER, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			usb_dbg("(%s): Fail to get link: %s.\n", device_name, device_path);
			return NULL;
		}
	}
	else
	if(device_type == DEVICE_TYPE_SG){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_SG, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			usb_dbg("(%s): Fail to get link: %s.\n", device_name, device_path);
			return NULL;
		}
	}
	else
	if(device_type == DEVICE_TYPE_CD){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_BLOCK, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			usb_dbg("(%s): Fail to get link: %s.\n", device_name, device_path);
			return NULL;
		}
	}
	else
	if(device_type == DEVICE_TYPE_MODEM_TTY){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_TTY, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			sleep(1); // Sometimes link would be built slowly, so try again.
			if(realpath(device_path, resolved_path) == NULL){
				usb_dbg("(%s)(2/2): Fail to get link: %s.\n", device_name, device_path);
				return NULL;
			}
		}
	}
	else
	if(device_type == DEVICE_TYPE_MODEM_ETH){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_NET, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			sleep(1); // Sometimes link would be built slowly, so try again.
			if(realpath(device_path, resolved_path) == NULL){
				usb_dbg("(%s)(2/2): Fail to get link: %s.\n", device_name, device_path);
				return NULL;
			}
		}
	}
	else
	if(device_type == DEVICE_TYPE_MODEM_WDM){
		path_len = snprintf(device_path, sizeof(device_path), "%s/%s/device", SYS_PRINTER, device_name);
		if (path_len < 0 || path_len >= (int)sizeof(device_path))
			return NULL;
		if(realpath(device_path, resolved_path) == NULL){
			sleep(1); // WDM class links can appear after the mdev event.
			if(realpath(device_path, resolved_path) == NULL){
				usb_dbg("(%s)(2/2): Fail to get WDM link: %s.\n", device_name, device_path);
				return NULL;
			}
		}
	}
	else
		return NULL;

	resolved_len = strlen(resolved_path);
	if (resolved_len >= (size_t)buf_size)
		return NULL;
	memcpy(buf, resolved_path, resolved_len + 1);
	return buf;
}

char *get_usb_port_by_interface_string(const char *target_string, char *buf, const int buf_size)
{
	char *ptr;
	int len;

	if (!target_string || !buf || buf_size < 2)
		return NULL;
	buf[0] = '\0';

	len = snprintf(buf, (size_t)buf_size, "%s", target_string);
	if (len < 0 || len >= buf_size) {
		buf[0] = '\0';
		return NULL;
	}

	ptr = strchr(buf, ':');
	if (ptr) {
		*ptr = '\0';
		return buf;
	}

	return NULL;
}

char *get_usb_port_by_string(const char *target_string, char *buf, const int buf_size)
{
	// example 1: device in root port
	// ../usb1/1-1/1-1:1.0/net/usb0

	// example 2: device in external hub port
	// ../usb1/1-2/1-2.4/1-2.4:1.0/net/usb0
	
	// example 3: device in second external hub port
	// ../usb1/1-2/1-2.3/1-2.3.1/1-2.3.1:1.2/net/usb0

	if (get_usb_interface_by_string(target_string, buf, buf_size)) {
		char *ptr = strchr(buf, ':');
		if (ptr) {
			*ptr = '\0';
			return buf;
		}
	}

	return NULL;
}

char *get_usb_port_by_device(const char *device_name, char *buf, const int buf_size)
{
	char usb_path[PATH_MAX];

	if (!get_usb_path_by_device(device_name, usb_path, sizeof(usb_path)))
		return NULL;

	if (!get_usb_port_by_string(usb_path, buf, buf_size)) {
		usb_dbg("(%s): Fail to get usb port: %s.\n", device_name, usb_path);
		return NULL;
	}

	return buf;
}

static const char *
find_usb_root_port(const char *target_string, const char *port)
{
	const char *ptr;
	size_t port_len;

	port_len = strlen(port);
	ptr = target_string;
	while ((ptr = strstr(ptr, port)) != NULL) {
		if ((ptr == target_string || ptr[-1] == '/') &&
		    (ptr[port_len] == '/' || ptr[port_len] == ':' ||
		     ptr[port_len] == '\0'))
			return ptr;
		ptr++;
	}

	return NULL;
}

char *get_usb_interface_by_string(const char *target_string, char *buf, const int buf_size)
{
	char *ptr, *ptr2, *ptr_start = NULL, *ptr_end;
	const char *port;
	int len;

	if (!target_string || !buf || buf_size < 2)
		return NULL;
	buf[0] = '\0';

	port = find_usb_root_port(target_string, USB_EHCI_PORT_1);
	if (!port)
		port = find_usb_root_port(target_string, USB_EHCI_PORT_2);
	if (!port)
		port = find_usb_root_port(target_string, USB_OHCI_PORT_1);
	if (!port)
		port = find_usb_root_port(target_string, USB_OHCI_PORT_2);
	if (!port)
		return NULL;

	ptr = (char *)port;
	if (port == find_usb_root_port(target_string, USB_EHCI_PORT_1))
		ptr += strlen(USB_EHCI_PORT_1);
	else if (port == find_usb_root_port(target_string, USB_EHCI_PORT_2))
		ptr += strlen(USB_EHCI_PORT_2);
	else if (port == find_usb_root_port(target_string, USB_OHCI_PORT_1))
		ptr += strlen(USB_OHCI_PORT_1);
	else
		ptr += strlen(USB_OHCI_PORT_2);

	if (*ptr != '/')
		return NULL;
	ptr++;
	ptr2 = ptr;

	while (*ptr && *ptr != ':')
		ptr++;
	if (*ptr != ':')
		return NULL;

	while ((ptr_start = strchr(ptr2, '/')) && ((ptr_start + 1) < ptr)) {
		ptr_start++;
		ptr2 = ptr_start;
	}
	if (!ptr_start || (ptr_start + 1) >= ptr)
		ptr_start = ptr2;

	if ((ptr_end = strchr(ptr, '/')) == NULL)
		ptr_end = ptr + strlen(ptr);

	len = (int)(ptr_end - ptr_start);
	if (len < 2 || len >= buf_size)
		return NULL;

	memcpy(buf, ptr_start, (size_t)len);
	buf[len] = '\0';
	return buf;
}

char *get_usb_interface_by_device(const char *device_name, char *buf, const int buf_size)
{
	char usb_path[PATH_MAX];

	if (!get_usb_path_by_device(device_name, usb_path, sizeof(usb_path)))
		return NULL;

	if (!get_usb_interface_by_string(usb_path, buf, buf_size)) {
		usb_dbg("(%s): Fail to get interface: %s.\n", device_name, usb_path);
		return NULL;
	}

	return buf;
}

static int
is_valid_sysfs_component(const char *value)
{
	const unsigned char *p;

	if (!value || !*value || !strcmp(value, ".") || !strcmp(value, ".."))
		return 0;
	for (p = (const unsigned char *)value; *p; ++p) {
		if (*p < 32 || *p == 127 || *p == '/' || *p == '\\')
			return 0;
	}
	return 1;
}

char *get_usb_param(const char *usb_string, const char *param, char *buf, const int buf_size)
{
	FILE *fp;
	char target_file[128], *ptr;
	size_t len;
	int ch, path_len;
	int read_error = 0, truncated_line = 0, close_error = 0;
	int saved_errno = 0, close_errno, close_status;

	if (!is_valid_sysfs_component(usb_string) ||
	    !is_valid_sysfs_component(param) || !buf || buf_size < 2) {
		errno = EINVAL;
		return NULL;
	}
	buf[0] = '\0';

	path_len = snprintf(target_file, sizeof(target_file), "%s/%s/%s", USB_DEVICE_PATH, usb_string, param);
	if (path_len < 0) {
		errno = EIO;
		return NULL;
	}
	if (path_len >= (int)sizeof(target_file)) {
		errno = ENAMETOOLONG;
		return NULL;
	}
	if ((fp = fopen(target_file, "r")) == NULL)
		return NULL;

	ptr = fgets(buf, buf_size, fp);
	if (ptr == NULL) {
		read_error = 1;
		saved_errno = (ferror(fp) && errno) ? errno : EIO;
	} else {
		len = strlen(buf);
		if (!strchr(buf, '\n')) {
			errno = 0;
			ch = fgetc(fp);
			if (ch != EOF) {
				truncated_line = 1;
				saved_errno = EOVERFLOW;
			} else if (ferror(fp)) {
				read_error = 1;
				saved_errno = errno ? errno : EIO;
			}
		}
		if (ferror(fp)) {
			read_error = 1;
			if (!saved_errno)
				saved_errno = errno ? errno : EIO;
		}
	}

	errno = 0;
	close_status = fclose(fp);
	close_errno = errno;
	if (close_status != 0) {
		close_error = 1;
		if (!saved_errno)
			saved_errno = close_errno ? close_errno : EIO;
	}
	if (!usb_inventory_snapshot_is_complete(read_error, truncated_line,
						 0, close_error)) {
		buf[0] = '\0';
		errno = saved_errno ? saved_errno : EIO;
		return NULL;
	}

	len = strlen(buf);
	while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		buf[--len] = '\0';

	return buf;
}

char *get_usb_vid(const char *usb_port_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_port_id, "idVendor", buf, buf_size);
}

char *get_usb_pid(const char *usb_port_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_port_id, "idProduct", buf, buf_size);
}

char *get_usb_manufact(const char *usb_port_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_port_id, "manufacturer", buf, buf_size);
}

char *get_usb_product(const char *usb_port_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_port_id, "product", buf, buf_size);
}

char *get_usb_serial(const char *usb_port_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_port_id, "serial", buf, buf_size);
}

int get_usb_devnum(const char *usb_port_id)
{
	char buf[32];
	unsigned long value;

	if (!get_usb_param(usb_port_id, "devnum", buf, sizeof(buf)) ||
	    usb_inventory_parse_decimal_attribute(buf, 127, &value) != 0)
		return 0;

	return (int)value;
}

int get_usb_interface_number(const char *usb_port_id)
{
	char buf[16];
	unsigned long value;

	if (!get_usb_param(usb_port_id, "bNumInterfaces", buf, sizeof(buf)) ||
	    usb_inventory_parse_decimal_attribute(buf, 255, &value) != 0)
		return 0;

	return (int)value;
}

int get_usb_interface_numendpoints(const char *usb_interface_id)
{
	char buf[16];
	unsigned long value;

	if (!get_usb_param(usb_interface_id, "bNumEndpoints", buf, sizeof(buf))) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	if (usb_inventory_parse_decimal_attribute(buf, 255, &value) != 0)
		return -1;

	errno = 0;
	return (int)value;
}

char *get_usb_interface_class(const char *usb_interface_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_interface_id, "bInterfaceClass", buf, buf_size);
}

char *get_usb_interface_subclass(const char *usb_interface_id, char *buf, const int buf_size)
{
	return get_usb_param(usb_interface_id, "bInterfaceSubClass", buf, buf_size);
}

int get_usb_interface_Int_endpoint(const char *usb_interface_id)
{
	FILE *fp = NULL;
	char interface_path[128], attributes_path[270];
	char endpoint_count_text[16], buf[16], *ptr;
	DIR *interface_dir = NULL;
	struct dirent *end_name;
	unsigned long endpoint_count, attributes;
	int path_len, actual_endpoints = 0, got_int = 0;
	int result = -1, saved_errno = 0, close_errno, close_status;
	int ch;

	if (!is_valid_sysfs_component(usb_interface_id)) {
		errno = EINVAL;
		return -1;
	}
	if (!get_usb_param(usb_interface_id, "bNumEndpoints",
			   endpoint_count_text, sizeof(endpoint_count_text)))
		return -1;
	if (usb_inventory_parse_decimal_attribute(
		    endpoint_count_text, 255, &endpoint_count) != 0)
		return -1;
	if (endpoint_count == 0) {
		errno = 0;
		return 0;
	}

	path_len = snprintf(interface_path, sizeof(interface_path),
			    "%s/%s", USB_DEVICE_PATH, usb_interface_id);
	if (path_len < 0) {
		errno = EIO;
		return -1;
	}
	if (path_len >= (int)sizeof(interface_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	interface_dir = opendir(interface_path);
	if (!interface_dir) {
		if (!errno)
			errno = EIO;
		return -1;
	}

	for (;;) {
		errno = 0;
		end_name = readdir(interface_dir);
		if (!end_name) {
			if (errno)
				saved_errno = errno;
			break;
		}
		if (strncmp(end_name->d_name, "ep_", 3) != 0)
			continue;
		if (!usb_inventory_endpoint_name_is_valid(end_name->d_name) ||
		    !is_valid_sysfs_component(end_name->d_name)) {
			saved_errno = EPROTO;
			break;
		}

		++actual_endpoints;
		if ((unsigned long)actual_endpoints > endpoint_count) {
			saved_errno = EPROTO;
			break;
		}
		path_len = snprintf(attributes_path, sizeof(attributes_path),
				    "%s/%s/bmAttributes", interface_path,
				    end_name->d_name);
		if (path_len < 0) {
			saved_errno = EIO;
			break;
		}
		if (path_len >= (int)sizeof(attributes_path)) {
			saved_errno = ENAMETOOLONG;
			break;
		}
		fp = fopen(attributes_path, "r");
		if (!fp) {
			saved_errno = errno ? errno : EIO;
			break;
		}

		memset(buf, 0, sizeof(buf));
		errno = 0;
		ptr = fgets(buf, sizeof(buf), fp);
		if (!ptr) {
			saved_errno = (ferror(fp) && errno) ? errno : EIO;
		} else {
			if (!strchr(buf, '\n')) {
				errno = 0;
				ch = fgetc(fp);
				if (ch != EOF)
					saved_errno = EOVERFLOW;
				else if (ferror(fp))
					saved_errno = errno ? errno : EIO;
			}
			if (ferror(fp) && !saved_errno)
				saved_errno = errno ? errno : EIO;
			if (!saved_errno &&
			    usb_inventory_parse_endpoint_attributes(buf, &attributes) != 0)
				saved_errno = errno ? errno : EPROTO;
		}

		errno = 0;
		close_status = fclose(fp);
		close_errno = errno;
		fp = NULL;
		if (close_status != 0 && !saved_errno)
			saved_errno = close_errno ? close_errno : EIO;
		if (saved_errno)
			break;

		if ((attributes & 0x03UL) == 0x03UL)
			got_int = 1;
	}

	if (!saved_errno && (unsigned long)actual_endpoints != endpoint_count)
		saved_errno = EIO;
	if (fp) {
		errno = 0;
		close_status = fclose(fp);
		close_errno = errno;
		fp = NULL;
		if (close_status != 0 && !saved_errno)
			saved_errno = close_errno ? close_errno : EIO;
	}
	errno = 0;
	close_status = closedir(interface_dir);
	close_errno = errno;
	interface_dir = NULL;
	if (close_status != 0 && !saved_errno)
		saved_errno = close_errno ? close_errno : EIO;

	if (saved_errno) {
		errno = saved_errno;
		return -1;
	}
	result = got_int;
	errno = 0;
	return result;
}

int isSerialNode(const char *device_name)
{
	if (!device_name || strncmp(device_name, "ttyUSB", 6))
		return 0;

	return 1;
}

int isACMNode(const char *device_name)
{
	if (!device_name || strncmp(device_name, "ttyACM", 6))
		return 0;

	return 1;
}

int isWDMNode(const char *device_name)
{
	if (!device_name || strncmp(device_name, "cdc-wdm", 7))
		return 0;

	return 1;
}

int isSerialInterface(const char *interface_class)
{
	if(strcmp(interface_class, "ff") == 0)
		return 1;

	return 0;
}

int isACMInterface(const char *interface_class, const char *interface_subclass)
{
	if(strcmp(interface_class, "02") == 0 && strcmp(interface_subclass, "02") == 0)
		return 1;

	return 0;
}

int isStorageInterface(const char *interface_class)
{
	if(strcmp(interface_class, "08") == 0)
		return 1;

	return 0;
}

int has_usb_devices(void)
{
	FILE *fp;
	int result, saved_errno, close_status, close_errno;

	fp = fopen(USB_BUS_PATH, "r");
	if (!fp) {
		if (!errno)
			errno = EIO;
		return -1;
	}

#if defined(CONFIG_USB_SUPPORT)
#if defined(BOARD_USB_PORT_SWAP) && BOARD_USB_PORT_SWAP
	result = usb_inventory_scan_bus_presence(fp, 1, 1);
#else
	result = usb_inventory_scan_bus_presence(fp, 1, 0);
#endif
#else
	result = usb_inventory_scan_bus_presence(fp, 0, 0);
#endif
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

usb_info_t *get_usb_info(void)
{
	FILE *fp;
	char line[256];
	int skip;
	int read_error = 0, truncated_line = 0;
	int allocation_error = 0, close_error = 0;
	int snapshot_errno = 0;
	usb_info_t *usb_info_list, *new_dev, *old_dev;

	usb_info_list = NULL;
	old_dev = NULL;
	new_dev = NULL;
	fp = fopen(USB_BUS_PATH, "r");
	if (!fp)
		return NULL;

	if (!fgets(line, sizeof(line), fp)) {
		read_error = 1;
		snapshot_errno = EIO;
		goto usb_info_finalize;
	}
	if (!strchr(line, '\n') && !feof(fp)) {
		truncated_line = 1;
		snapshot_errno = EOVERFLOW;
		goto usb_info_finalize;
	}

	skip = 0;
	while (fgets(line, sizeof(line), fp)) {
		char *ptr;
		int id_parent;
		unsigned long parent_value, port_value, devnum_value;
		unsigned long class_value, subclass_value, protocol_value;
		unsigned long vendor_value, product_value;

		/* A full buffer without a record terminator is not a complete row. */
		if (!strchr(line, '\n') && !feof(fp)) {
			truncated_line = 1;
			snapshot_errno = EOVERFLOW;
			break;
		}

		if ((ptr = strchr(line, '\n')))
			*ptr = 0;

		if (skip && line[0] != 'I' && line[0] != 'E')
			continue;
		else
			skip = 0;

		if (!new_dev && line[0] != 'T')
			continue;

		switch (line[0])
		{
		case 'T':
			if (usb_inventory_parse_unsigned_field(
				    line, "Prnt=", 10, 127, 0, &parent_value) != 0 ||
			    usb_inventory_parse_unsigned_field(
				    line, "Port=", 10, 127, 0, &port_value) != 0 ||
				    usb_inventory_parse_unsigned_field(
				    line, "Dev#=", 10, 127, 0, &devnum_value) != 0) {
				read_error = 1;
				snapshot_errno = errno ? errno : EPROTO;
				break;
			}
			id_parent = (int)parent_value;
			/* Only root-hub ports 0 and 1 map to the board's two USB ports. */
			if (id_parent == 1 && port_value > 1) {
				read_error = 1;
				snapshot_errno = EPROTO;
				break;
			}
			/* Skip internal hubs after validating their topology fields. */
			if (id_parent == 0) {
				new_dev = NULL;
				continue;
			}
			new_dev = malloc(sizeof(usb_info_t));
			if (!new_dev) {
				allocation_error = 1;
				snapshot_errno = ENOMEM;
				break;
			}

			memset(new_dev, 0, sizeof(usb_info_t));
			new_dev->dev_type = DEVICE_TYPE_UNKNOWN;
			new_dev->id_parent = id_parent;
			new_dev->id_port = (int)port_value;
			new_dev->id_devnum = (int)devnum_value;
			new_dev->port_speed = get_param_int(line, "Spd=", 10, 0);
			if (id_parent == 1) {
#if BOARD_USB_PORT_SWAP
				new_dev->id_port = (new_dev->id_port) ? 0 : 1;
#endif
				new_dev->port_root = (new_dev->id_port + 1);
			}
			if (!usb_info_list)
				usb_info_list = new_dev;
			else {
				old_dev->next = new_dev;
				new_dev->prev = old_dev;
			}
			old_dev = new_dev;
			break;
		case 'D':
			if (usb_inventory_parse_unsigned_field(
				    line, "Cls=", 16, 255, 1, &class_value) != 0 ||
			    usb_inventory_parse_unsigned_field(
				    line, "Sub=", 16, 255, 0, &subclass_value) != 0 ||
			    usb_inventory_parse_unsigned_field(
				    line, "Prot=", 16, 255, 0, &protocol_value) != 0) {
				read_error = 1;
				snapshot_errno = errno ? errno : EPROTO;
				break;
			}
			new_dev->dev_cls = (int)class_value;
			new_dev->dev_sub = (int)subclass_value;
			new_dev->dev_prt = (int)protocol_value;
			if (new_dev->dev_cls == 0x09 && new_dev->dev_sub == 0)
				new_dev->dev_type = DEVICE_TYPE_USB_HUB;
			else if (new_dev->dev_cls == 0x07)
				new_dev->dev_type = DEVICE_TYPE_PRINTER;
			break;
		case 'P':
			if (usb_inventory_parse_unsigned_field(
				    line, "Vendor=", 16, 65535, 0, &vendor_value) != 0 ||
			    usb_inventory_parse_unsigned_field(
				    line, "ProdID=", 16, 65535, 0, &product_value) != 0) {
				read_error = 1;
				snapshot_errno = errno ? errno : EPROTO;
				break;
			}
			new_dev->dev_vid = (int)vendor_value;
			new_dev->dev_pid = (int)product_value;
			break;
		case 'S':
			if (!new_dev->manuf)
				new_dev->manuf = get_param_str(line, "Manufacturer=", 1);
			if (!new_dev->product)
				new_dev->product = get_param_str(line, "Product=", 1);
			if (new_dev->manuf) {
				strntrim(new_dev->manuf);
				sanity_name(new_dev->manuf);
			}
			if (new_dev->product) {
				strntrim(new_dev->product);
				sanity_name(new_dev->product);
			}
			break;
		case 'C':
			if (line[2] != '*')
				skip = 1;
			break;
		case 'I':
			if (new_dev->dev_type != DEVICE_TYPE_UNKNOWN &&
			    new_dev->dev_type != DEVICE_TYPE_MODEM_TTY &&
			    new_dev->dev_type != DEVICE_TYPE_SCSI_DISK)
				continue;
			ptr = get_param_str(line, "Driver=", 0);
			if (!ptr)
				break;
			if (strcmp(ptr, "usb-storage") == 0) {
				/* for combined devices (modem+storage) use modem as primary */
				if (new_dev->dev_type != DEVICE_TYPE_MODEM_TTY)
					new_dev->dev_type = DEVICE_TYPE_SCSI_DISK;
			}
			else if (strcmp(ptr, "usblp") == 0)
				new_dev->dev_type = DEVICE_TYPE_PRINTER;
			else if (strcmp(ptr, "option") == 0 ||
				 strcmp(ptr, "sierra") == 0 ||
				 strcmp(ptr, "qcserial") == 0 ||
				 strcmp(ptr, "cdc_acm") == 0 ||
				 strcmp(ptr, "cdc-acm") == 0)
				new_dev->dev_type = DEVICE_TYPE_MODEM_TTY;
			else if (strcmp(ptr, "rndis_host") == 0 ||
				 strcmp(ptr, "qmi_wwan") == 0 ||
				 strcmp(ptr, "cdc_mbim") == 0 ||
				 strcmp(ptr, "huawei_cdc_ncm") == 0 ||
				 strcmp(ptr, "cdc_ncm") == 0 ||
				 strcmp(ptr, "sierra_net") == 0 ||
				 strcmp(ptr, "cdc_ether") == 0)
				new_dev->dev_type = DEVICE_TYPE_MODEM_ETH;
			break;
		default:
			break;
		}
		if (allocation_error)
			break;
	}

usb_info_finalize:
	if (ferror(fp)) {
		read_error = 1;
		if (!snapshot_errno)
			snapshot_errno = EIO;
	}
	if (fclose(fp) != 0) {
		close_error = 1;
		if (!snapshot_errno)
			snapshot_errno = EIO;
	}
	if (!usb_inventory_snapshot_is_complete(read_error, truncated_line,
					 allocation_error, close_error)) {
		/* Never return an apparently valid prefix of the USB inventory. */
		free_usb_info(usb_info_list);
		errno = snapshot_errno ? snapshot_errno : EIO;
		return NULL;
	}

	for (new_dev = usb_info_list; new_dev != NULL; new_dev = new_dev->next) {
		if (!new_dev->port_root) {
			usb_info_t *tmp = new_dev->prev;
			while (tmp && tmp->id_devnum != new_dev->id_parent)
				tmp = tmp->prev;
			if (tmp && tmp->port_root)
				new_dev->port_root = tmp->port_root;
		}
	}

	return usb_info_list;
}

void free_usb_info(usb_info_t *usb_info_list)
{
	usb_info_t *follow_dev, *old_dev;

	if(!usb_info_list)
		return;

	follow_dev = usb_info_list;
	while (follow_dev) {
		if(follow_dev->manuf)
			free(follow_dev->manuf);
		if(follow_dev->product)
			free(follow_dev->product);
		old_dev = follow_dev;
		follow_dev = follow_dev->next;
		free(old_dev);
	}
}

