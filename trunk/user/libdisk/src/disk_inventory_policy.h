#ifndef PADAVAN_DISK_INVENTORY_POLICY_H
#define PADAVAN_DISK_INVENTORY_POLICY_H
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
static int
disk_inventory_line_is_complete(const char *line)
{
	size_t length;
	if (!line) return 0;
	length = strlen(line);
	return length > 0 && line[length - 1] == '\n' &&
	       memchr(line, '\n', length) == line + length - 1;
}
static int
disk_inventory_line_is_blank(const char *line)
{
	const char *p;
	if (!disk_inventory_line_is_complete(line)) return 0;
	for (p = line; *p != '\n'; p++)
		if (*p != ' ' && *p != '\t' && *p != '\r') return 0;
	return p[1] == '\0';
}
static int
disk_inventory_next_token(const char **cursor, char *token, size_t token_size)
{
	const char *start, *p;
	size_t length;
	if (!cursor || !*cursor || !token || token_size == 0) return -1;
	p = *cursor;
	while (*p == ' ' || *p == '\t' || *p == '\r') p++;
	if (*p == '\0' || *p == '\n') { *cursor = p; return 0; }
	start = p;
	while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
	length = (size_t)(p - start);
	if (length == 0 || length >= token_size) return -1;
	memcpy(token, start, length);
	token[length] = '\0';
	*cursor = p;
	return 1;
}
static int
disk_inventory_parse_decimal(const char *token, unsigned long long limit,
			     unsigned long long *value)
{
	const unsigned char *p;
	unsigned long long result = 0;
	if (!token || !*token || !value) return -1;

	/* Check the 64-bit ceiling before multiply/add. A constant cutoff
	 * avoids a variable-width division and MIPS libgcc __udivdi3 import. */
	for (p = (const unsigned char *)token; *p; p++) {
		unsigned int digit;
		if (*p < '0' || *p > '9') return -1;
		digit = (unsigned int)(*p - '0');
		if (result > 1844674407370955161ULL ||
		    (result == 1844674407370955161ULL && digit > 5U))
			return -1;
		result = result * 10ULL + digit;
		if (result > limit) return -1;
	}
	*value = result;
	return 0;
}
static int
disk_inventory_parse_header_line(const char *line)
{
	const char *cursor;
	char token[16], extra[2];
	static const char *const expected[] = { "major", "minor", "#blocks", "name" };
	size_t i;
	if (!disk_inventory_line_is_complete(line)) return -1;
	cursor = line;
	for (i = 0; i < sizeof(expected) / sizeof(expected[0]); i++)
		if (disk_inventory_next_token(&cursor, token, sizeof(token)) != 1 ||
		    strcmp(token, expected[i]) != 0) return -1;
	return disk_inventory_next_token(&cursor, extra, sizeof(extra)) == 0 ? 0 : -1;
}
static int
disk_inventory_parse_partition_line(const char *line, unsigned int *major,
				     unsigned int *minor, unsigned long long *blocks,
				     char *device, size_t device_size)
{
	const char *cursor;
	char major_token[16], minor_token[16], blocks_token[32], extra[2];
	unsigned long long parsed_major, parsed_minor, parsed_blocks;
	int status;
	if (!major || !minor || !blocks || !device || device_size == 0 ||
	    !disk_inventory_line_is_complete(line)) return -1;
	device[0] = '\0';
	cursor = line;
	status = disk_inventory_next_token(&cursor, major_token, sizeof(major_token));
	if (status == 0) return 0;
	if (status != 1 ||
	    disk_inventory_parse_decimal(major_token, UINT_MAX, &parsed_major) != 0) return -1;
	if (disk_inventory_next_token(&cursor, minor_token, sizeof(minor_token)) != 1 ||
	    disk_inventory_parse_decimal(minor_token, UINT_MAX, &parsed_minor) != 0) return -1;
	if (disk_inventory_next_token(&cursor, blocks_token, sizeof(blocks_token)) != 1 ||
	    disk_inventory_parse_decimal(blocks_token, ULLONG_MAX, &parsed_blocks) != 0) return -1;
	if (disk_inventory_next_token(&cursor, device, device_size) != 1) {
		device[0] = '\0'; return -1;
	}
	if (disk_inventory_next_token(&cursor, extra, sizeof(extra)) != 0) {
		device[0] = '\0'; return -1;
	}
	*major = (unsigned int)parsed_major;
	*minor = (unsigned int)parsed_minor;
	*blocks = parsed_blocks;
	return 1;
}

/*
 * Parse one complete /proc/mounts row. The kernel escapes whitespace inside
 * fields, so exactly six whitespace-delimited tokens are expected. Only the
 * source is returned; validating the remaining columns prevents malformed
 * unrelated rows from authorizing an empty USB-storage result.
 */
static inline int
disk_inventory_parse_mount_source(const char *line, char *source,
                                  size_t source_size)
{
    const char *cursor;
    char field[512];
    unsigned long long number;

    if (!source || source_size == 0) {
        errno = EINVAL;
        return -1;
    }
    source[0] = '\0';
    if (!line || !disk_inventory_line_is_complete(line))
        return -1;

    cursor = line;
    if (disk_inventory_next_token(&cursor, source, source_size) != 1 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 1 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 1 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 1 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 1 ||
        disk_inventory_parse_decimal(field, ULLONG_MAX, &number) != 0 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 1 ||
        disk_inventory_parse_decimal(field, ULLONG_MAX, &number) != 0 ||
        disk_inventory_next_token(&cursor, field, sizeof(field)) != 0) {
        source[0] = '\0';
        return -1;
    }

    return 0;
}

/*
 * Return 1 and copy the containing SCSI disk for /dev/sdX or /dev/sdXn,
 * 0 for a non-SCSI source, and -1 for a malformed SCSI source.
 */
static inline int
disk_inventory_mount_source_sd_disk(const char *source, char *disk_name,
                                    size_t disk_name_size)
{
    const char *cursor, *disk_end;
    size_t disk_length;
    unsigned long long partition_number;

    if (!source || !disk_name || disk_name_size == 0) {
        errno = EINVAL;
        return -1;
    }
    disk_name[0] = '\0';
    if (strncmp(source, "/dev/sd", 7) != 0)
        return 0;

    cursor = source + 7;
    while (*cursor >= 'a' && *cursor <= 'z')
        ++cursor;
    if (cursor == source + 7)
        return -1;

    disk_end = cursor;
    if (*cursor != '\0') {
        if (disk_inventory_parse_decimal(cursor, ULLONG_MAX,
                                          &partition_number) != 0 ||
            partition_number == 0)
            return -1;
    }

    disk_length = (size_t)(disk_end - (source + 5));
    if (disk_length >= disk_name_size)
        return -1;
    memcpy(disk_name, source + 5, disk_length);
    disk_name[disk_length] = '\0';
    return 1;
}

/*
 * Generic safe-remove fallback is allowed to succeed only after the
 * topology-aware pass has removed every removable mount and block swap.
 * Anything still present is absent from the rollback snapshot and must not
 * be unmounted or swapped off here.
 */
static inline int
disk_inventory_fallback_cleanup_is_safe(size_t removable_mount_count,
                                        size_t removable_swap_count)
{
    if (removable_mount_count == 0 && removable_swap_count == 0) {
        errno = 0;
        return 1;
    }
    errno = EBUSY;
    return 0;
}

/* Internal swap devices and non-device swapfiles are never eject targets. */
static inline int
disk_inventory_swap_source_is_removable_block_device(const char *source)
{
    if (!source) {
        errno = EINVAL;
        return -1;
    }
    return strncmp(source, "/dev/sd", 7) == 0 ||
           strncmp(source, "/dev/mmcblk", 11) == 0;
}

typedef int (*disk_inventory_usb_port_fn)(const char *disk_name,
                                          void *context);

/*
 * Build the USB-port bitmask from a complete mount snapshot.
 * Return -1 when the snapshot is empty, malformed, truncated or unreadable.
 * Continue through EOF even after both ports have been found.
 */
static inline int
disk_inventory_scan_usb_mounts(FILE *mounts,
                               disk_inventory_usb_port_fn port_for_disk,
                               void *context)
{
    char line[512], source[64], disk_name[64];
    unsigned int records = 0;
    int ports = 0;

    if (!mounts || !port_for_disk) {
        errno = EINVAL;
        return -1;
    }

    while (fgets(line, sizeof(line), mounts)) {
        int disk_status, port;

        if (!disk_inventory_line_is_complete(line) ||
            disk_inventory_parse_mount_source(line, source,
                                              sizeof(source)) != 0) {
            errno = EIO;
            return -1;
        }
        ++records;
        disk_status = disk_inventory_mount_source_sd_disk(
            source, disk_name, sizeof(disk_name));
        if (disk_status < 0) {
            errno = EIO;
            return -1;
        }
        if (disk_status == 0)
            continue;

        errno = 0;
        port = port_for_disk(disk_name, context);
        if (port < 0 && errno != 0)
            return -1;
        if (port == 1)
            ports |= 0x1;
        else if (port == 2)
            ports |= 0x2;
        else if (port != -1 && port != 0) {
            errno = EPROTO;
            return -1;
        }
    }

    if (ferror(mounts)) {
        if (!errno)
            errno = EIO;
        return -1;
    }
    if (records == 0) {
        errno = EIO;
        return -1;
    }

    return ports;
}

/*
 * /proc/mounts preserves mount creation order. Unmount nested storage
 * mountpoints before their parents so the parent is not left busy by a
 * child mount that has not yet been released.
 */
static inline unsigned int
disk_inventory_mountpoint_depth(const char *mountpoint)
{
	const char *cursor;
	unsigned int depth = 0;

	if (!mountpoint || mountpoint[0] != '/')
		return 0;

	cursor = mountpoint + 1;
	while (*cursor) {
		while (*cursor == '/')
			++cursor;
		if (!*cursor)
			break;
		++depth;
		while (*cursor && *cursor != '/')
			++cursor;
	}
	return depth;
}

static inline int
disk_inventory_mountpoint_precedes_unmount(const char *candidate,
                                           const char *current)
{
	return disk_inventory_mountpoint_depth(candidate) >
	       disk_inventory_mountpoint_depth(current);
}

#endif
