#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "disk_inventory_policy.h"

struct usb_port_fixture {
    int invalid_status;
    int fail_errno;
    unsigned int calls;
};

static int
fake_usb_port_for_disk(const char *disk_name, void *opaque)
{
    struct usb_port_fixture *fixture = (struct usb_port_fixture *)opaque;

    fixture->calls++;
    if (fixture->fail_errno) {
        errno = fixture->fail_errno;
        return -1;
    }
    if (!strcmp(disk_name, "sda"))
        return 1;
    if (!strcmp(disk_name, "sdb"))
        return 2;
    if (!strcmp(disk_name, "sdc"))
        return -1;
    return fixture->invalid_status;
}

static int
scan_usb_mount_text(const char *contents, struct usb_port_fixture *fixture)
{
    FILE *stream = tmpfile();
    int result;

    assert(stream != NULL);
    assert(fputs(contents, stream) >= 0);
    rewind(stream);
    result = disk_inventory_scan_usb_mounts(
        stream, fake_usb_port_for_disk, fixture);
    assert(fclose(stream) == 0);
    return result;
}

static void
test_usb_mount_inventory_requires_complete_rows(void)
{
    struct usb_port_fixture fixture;
    const char *two_ports =
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1 /media/AiDisk_sda1 ext4 rw,relatime 0 0\n"
        "/dev/sdb2 /media/AiDisk_sdb2 ext4 rw,relatime 0 0\n";

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(two_ports, &fixture) == 3);
    assert(fixture.calls == 2);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/mmcblk0p1 /media/mmc ext4 rw 0 0\n", &fixture) == 0);
    assert(fixture.calls == 0);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sdc1 /media/sdc ext4 rw 0 0\n", &fixture) == 0);
    assert(fixture.calls == 1);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text("", &fixture) == -1);
    assert(errno == EIO);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1 /media/AiDisk_sda1 ext4 rw 0\n", &fixture) == -1);
    assert(errno == EIO);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1 /media/AiDisk_sda1 ext4 rw 0 0 extra\n", &fixture) == -1);
    assert(errno == EIO);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1x /media/bad ext4 rw 0 0\n", &fixture) == -1);
    assert(errno == EIO);

    memset(&fixture, 0, sizeof(fixture));
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1 /media/AiDisk_sda1 ext4 rw 0 0", &fixture) == -1);
    assert(errno == EIO);

    /* A bad row after both matching ports must still invalidate the snapshot. */
    memset(&fixture, 0, sizeof(fixture));
    {
        char trailing_bad[512];
        snprintf(trailing_bad, sizeof(trailing_bad), "%sbad row\n", two_ports);
        assert(scan_usb_mount_text(trailing_bad, &fixture) == -1);
        assert(fixture.calls == 2);
        assert(errno == EIO);
    }

    memset(&fixture, 0, sizeof(fixture));
    fixture.fail_errno = EACCES;
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sda1 /media/AiDisk_sda1 ext4 rw 0 0\n", &fixture) == -1);
    assert(errno == EACCES);

    memset(&fixture, 0, sizeof(fixture));
    fixture.invalid_status = 3;
    assert(scan_usb_mount_text(
        "rootfs / rootfs rw 0 0\n"
        "/dev/sdx1 /media/sdx ext4 rw 0 0\n", &fixture) == -1);
    assert(errno == EPROTO);
}

static void
test_usb_mount_source_to_whole_disk_name_is_exact(void)
{
    char disk_name[32];
    char source[64];

    assert(disk_inventory_parse_mount_source(NULL, source, sizeof(source)) == -1);
    assert(disk_inventory_parse_mount_source("rootfs / rootfs rw 0 0\n",
                                             NULL, sizeof(source)) == -1);
    assert(disk_inventory_parse_mount_source("rootfs / rootfs rw 0 0\n",
                                             source, 0) == -1);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/sda12", disk_name, sizeof(disk_name)) == 1);
    assert(strcmp(disk_name, "sda") == 0);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/sdaa", disk_name, sizeof(disk_name)) == 1);
    assert(strcmp(disk_name, "sdaa") == 0);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/mmcblk0p1", disk_name, sizeof(disk_name)) == 0);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/sd", disk_name, sizeof(disk_name)) == -1);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/sda0", disk_name, sizeof(disk_name)) == -1);
    assert(disk_inventory_mount_source_sd_disk(
        "/dev/sda1x", disk_name, sizeof(disk_name)) == -1);
}

static void
test_generic_fallback_refuses_untracked_removable_activity(void)
{
    errno = 0;
    assert(disk_inventory_fallback_cleanup_is_safe(0, 0) == 1);
    assert(errno == 0);

    errno = 0;
    assert(disk_inventory_fallback_cleanup_is_safe(1, 0) == 0);
    assert(errno == EBUSY);

    errno = 0;
    assert(disk_inventory_fallback_cleanup_is_safe(0, 1) == 0);
    assert(errno == EBUSY);

    errno = 0;
    assert(disk_inventory_fallback_cleanup_is_safe(2, 3) == 0);
    assert(errno == EBUSY);

    assert(disk_inventory_swap_source_is_removable_block_device("/dev/sda1") == 1);
    assert(disk_inventory_swap_source_is_removable_block_device("/dev/mmcblk0p2") == 1);
    assert(disk_inventory_swap_source_is_removable_block_device("/dev/zram0") == 0);
    assert(disk_inventory_swap_source_is_removable_block_device("/swapfile") == 0);
    errno = 0;
    assert(disk_inventory_swap_source_is_removable_block_device(NULL) == -1);
    assert(errno == EINVAL);
}

static void
test_nested_mountpoints_unmount_before_parents(void)
{
	assert(disk_inventory_mountpoint_depth("/") == 0);
	assert(disk_inventory_mountpoint_depth("/media/usb") == 2);
	assert(disk_inventory_mountpoint_depth("/media/usb/nested") == 3);
	assert(disk_inventory_mountpoint_depth("/media//usb///nested/") == 3);
	assert(disk_inventory_mountpoint_depth("relative/path") == 0);

	assert(disk_inventory_mountpoint_precedes_unmount(
		"/media/usb/nested", "/media/usb"));
	assert(disk_inventory_mountpoint_precedes_unmount(
		"/media/usb/nested/deep", "/media/usb/nested"));
	assert(!disk_inventory_mountpoint_precedes_unmount(
		"/media/usb", "/media/usb/nested"));
	assert(!disk_inventory_mountpoint_precedes_unmount(
		"/media/usb", "/media/other"));
	assert(!disk_inventory_mountpoint_precedes_unmount(
		"/media/usb", "/media/usb"));
}

int
main(void)
{
	unsigned int major, minor;
	unsigned long long blocks;
	char device[32];
	assert(disk_inventory_parse_header_line("major minor  #blocks  name\n") == 0);
	assert(disk_inventory_parse_header_line("major minor #blocks name extra\n") != 0);
	assert(disk_inventory_parse_header_line("major minor #block name\n") != 0);
	assert(disk_inventory_parse_header_line("major minor #blocks name") != 0);
	assert(disk_inventory_line_is_blank(" \t\r\n"));
	assert(!disk_inventory_line_is_blank("unexpected\n"));
	assert(!disk_inventory_line_is_blank("\ntrailing"));
	assert(disk_inventory_parse_partition_line("   8        0  976762584 sda\n", &major, &minor, &blocks, device, sizeof(device)) == 1);
	assert(major == 8 && minor == 0 && blocks == 976762584ULL && strcmp(device, "sda") == 0);
	assert(disk_inventory_parse_partition_line(" 179 1 123456 mmcblk0p1\n", &major, &minor, &blocks, device, sizeof(device)) == 1);
	assert(major == 179 && minor == 1 && strcmp(device, "mmcblk0p1") == 0);
	assert(disk_inventory_parse_partition_line(" 1 0 4096 ram0\n", &major, &minor, &blocks, device, sizeof(device)) == 1);
	assert(disk_inventory_parse_partition_line("\n", &major, &minor, &blocks, device, sizeof(device)) == 0);
	assert(disk_inventory_parse_partition_line(" -8 0 10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line(" +8 0 10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 -1 10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 +10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("4294967296 0 10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 4294967296 10 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 18446744073709551616 sda\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 10 sda extra\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 10\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 10 abcdefghijklmnopqrstuvwxyz123456\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 10 sda", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("8 1 10 sda\nextra\n", &major, &minor, &blocks, device, sizeof(device)) != 0);
	assert(disk_inventory_parse_partition_line("4294967295 4294967295 18446744073709551615 sda\n", &major, &minor, &blocks, device, sizeof(device)) == 1);
	assert(major == UINT_MAX && minor == UINT_MAX && blocks == ULLONG_MAX);
	test_generic_fallback_refuses_untracked_removable_activity();
	test_nested_mountpoints_unmount_before_parents();
	test_usb_mount_inventory_requires_complete_rows();
	test_usb_mount_source_to_whole_disk_name_is_exact();
	puts("Strict /proc inventory parsers and fail-closed USB mount scan: PASS");
	return 0;
}
