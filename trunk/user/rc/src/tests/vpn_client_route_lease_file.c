#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "vpn_client_route_lease_file.h"

static struct vpn_client_route_lease_record
valid_record(void)
{
	struct vpn_client_route_lease_record record;

	memset(&record, 0, sizeof(record));
	strcpy(record.ifname, "ppp10");
	strcpy(record.gateway, "192.0.2.1");
	record.default_route = 1;
	record.remote_route = 1;
	strcpy(record.remote_network, "10.20.0.0");
	strcpy(record.remote_netmask, "255.255.255.0");
	return record;
}

static void
write_raw_file(const char *path, const char *data, mode_t mode)
{
	size_t length = strlen(data), offset = 0;
	ssize_t amount;
	int fd;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
	assert(fd >= 0);
	while (offset < length) {
		amount = write(fd, data + offset, length - offset);
		assert(amount > 0);
		offset += (size_t)amount;
	}
	assert(close(fd) == 0);
}

static void
test_atomic_publish_read_replace_and_remove(const char *directory)
{
	char path[PATH_MAX];
	struct vpn_client_route_lease_record original, replacement, parsed;
	struct stat st;
	int present = 0;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	original = valid_record();
	assert(vpn_client_route_lease_file_publish(path, &original) == 0);
	assert(lstat(path, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert(st.st_uid == geteuid());
	assert(st.st_nlink == 1);
	assert((st.st_mode & 07777) == (S_IRUSR | S_IWUSR));
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present);
	assert(strcmp(parsed.ifname, original.ifname) == 0);
	assert(strcmp(parsed.gateway, original.gateway) == 0);
	assert(parsed.default_route == original.default_route);
	assert(parsed.remote_route == original.remote_route);
	assert(strcmp(parsed.remote_network, original.remote_network) == 0);
	assert(strcmp(parsed.remote_netmask, original.remote_netmask) == 0);

	replacement = original;
	strcpy(replacement.gateway, "198.51.100.7");
	replacement.default_route = 0;
	assert(vpn_client_route_lease_file_publish(path, &replacement) == 0);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present && strcmp(parsed.gateway, "198.51.100.7") == 0);
	assert(parsed.default_route == 0 && parsed.remote_route == 1);

	assert(vpn_client_route_lease_file_remove(path) == 0);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(!present);
}

static void
test_refuse_symlink_and_non_private_state(const char *directory)
{
	char path[PATH_MAX];
	struct vpn_client_route_lease_record record, parsed;
	int present = 0;
	struct stat st;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	assert(symlink("/etc/passwd", path) == 0);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == -1);
	assert(lstat(path, &st) == 0 && S_ISLNK(st.st_mode));
	assert(vpn_client_route_lease_file_remove(path) == -1);
	assert(lstat(path, &st) == 0 && S_ISLNK(st.st_mode));
	assert(unlink(path) == 0);

	record = valid_record();
	assert(vpn_client_route_lease_file_publish(path, &record) == 0);
	assert(chmod(path, 0644) == 0);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == -1);
	assert(vpn_client_route_lease_file_remove(path) == -1);
	assert(chmod(path, 0600) == 0);
	assert(vpn_client_route_lease_file_remove(path) == 0);
}

static void
test_refuse_hardlinked_and_malformed_state(const char *directory)
{
	char path[PATH_MAX], link_path[PATH_MAX];
	struct vpn_client_route_lease_record record, parsed;
	int present = 0;
	struct stat st;
	const char malformed[] = "VCL1 ppp10 192.0.2.1 1 0 0.0.0.0 0.0.0.0 extra\n";

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	assert(snprintf(link_path, sizeof(link_path), "%s/route.link", directory) <
	       (int)sizeof(link_path));
	record = valid_record();
	assert(vpn_client_route_lease_file_publish(path, &record) == 0);
	assert(link(path, link_path) == 0);
	assert(lstat(path, &st) == 0 && st.st_nlink == 2);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == -1);
	assert(vpn_client_route_lease_file_remove(path) == -1);
	assert(unlink(link_path) == 0);
	assert(vpn_client_route_lease_file_remove(path) == 0);

	write_raw_file(path, malformed, 0600);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == -1);
	assert(vpn_client_route_lease_file_remove(path) == -1);
	assert(unlink(path) == 0);
}

static void
test_missing_parent_directory_is_absent_lease(const char *directory)
{
	char parent[PATH_MAX], path[PATH_MAX];
	struct vpn_client_route_lease_record parsed;
	struct stat st;
	int present = 1;

	assert(snprintf(parent, sizeof(parent), "%s/fresh-vpnc", directory) <
	       (int)sizeof(parent));
	assert(snprintf(path, sizeof(path), "%s/route.lease", parent) <
	       (int)sizeof(path));
	errno = 0;
	assert(lstat(parent, &st) == -1 && errno == ENOENT);

	/* A clean boot has no /tmp/vpnc yet and therefore has no saved lease. */
	errno = 0;
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present == 0);
	assert(lstat(parent, &st) == 0 && S_ISDIR(st.st_mode));
	assert(st.st_uid == geteuid());
	assert((st.st_mode & 07777) == S_IRWXU);
	errno = 0;
	assert(lstat(path, &st) == -1 && errno == ENOENT);
	assert(rmdir(parent) == 0);
}

static void
test_route_lease_directory_is_owner_only(const char *directory)
{
	char path[PATH_MAX];
	struct stat st;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	assert(chmod(directory, 0755) == 0);
	assert(vpn_client_route_lease_file_directory_ready(path) == 0);
	assert(lstat(directory, &st) == 0 && S_ISDIR(st.st_mode));
	assert(st.st_uid == geteuid());
	assert((st.st_mode & 07777) == S_IRWXU);
}

int
main(void)
{
	char directory[] = "/tmp/vpn-client-route-lease.XXXXXX";
	char *created;

	created = mkdtemp(directory);
	assert(created != NULL);
	test_missing_parent_directory_is_absent_lease(created);
	test_route_lease_directory_is_owner_only(created);
	test_atomic_publish_read_replace_and_remove(created);
	test_refuse_symlink_and_non_private_state(created);
	test_refuse_hardlinked_and_malformed_state(created);
	assert(rmdir(created) == 0);
	puts("VPN client secure route lease file: PASS");
	return 0;
}
