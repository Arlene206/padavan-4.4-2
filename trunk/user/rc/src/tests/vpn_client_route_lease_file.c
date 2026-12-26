#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned int route_lease_test_fsync_calls;
static unsigned int route_lease_test_fsync_fail_call;
static int route_lease_test_fsync_error;

static int
route_lease_test_fsync(int fd)
{
	++route_lease_test_fsync_calls;
	if (route_lease_test_fsync_fail_call > 0U &&
	    route_lease_test_fsync_calls == route_lease_test_fsync_fail_call) {
		errno = route_lease_test_fsync_error ?
			route_lease_test_fsync_error : EIO;
		return -1;
	}
	return fsync(fd);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) route_lease_test_fsync(fd)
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

struct route_lease_read_fixture {
	unsigned int interruptions_per_success;
	unsigned int interruptions_remaining;
	unsigned int calls;
};

static ssize_t
route_lease_fixture_read(void *context, int fd, void *buffer, size_t length)
{
	struct route_lease_read_fixture *fixture =
		(struct route_lease_read_fixture *)context;
	ssize_t amount;

	assert(fixture != NULL);
	fixture->calls++;
	if (fixture->interruptions_remaining > 0) {
		fixture->interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	amount = read(fd, buffer, length);
	if (amount >= 0)
		fixture->interruptions_remaining =
			fixture->interruptions_per_success;
	return amount;
}

static void
test_publish_reports_post_rename_directory_sync_failure(const char *directory)
{
	char path[PATH_MAX];
	struct vpn_client_route_lease_record record, parsed;
	int published = 0, present = 0;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	record = valid_record();

	/* File data and mode sync succeed; the third fsync is the parent directory. */
	route_lease_test_fsync_calls = 0U;
	route_lease_test_fsync_fail_call = 3U;
	route_lease_test_fsync_error = EIO;
	published = 0;
	errno = 0;
	assert(vpn_client_route_lease_file_publish_ex(
		path, &record, &published) == -1);
	assert(errno == EIO);
	assert(route_lease_test_fsync_calls == 3U);
	assert(published == 1);
	route_lease_test_fsync_fail_call = 0U;
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present);
	assert(strcmp(parsed.ifname, record.ifname) == 0);
	assert(strcmp(parsed.gateway, record.gateway) == 0);
	assert(vpn_client_route_lease_file_remove(path) == 0);

	/* A file-data sync failure occurs before rename and is not published. */
	route_lease_test_fsync_calls = 0U;
	route_lease_test_fsync_fail_call = 1U;
	published = 1;
	errno = 0;
	assert(vpn_client_route_lease_file_publish_ex(
		path, &record, &published) == -1);
	assert(errno == EIO);
	assert(published == 0);
	route_lease_test_fsync_fail_call = 0U;
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(!present);
}

static void
test_route_lease_file_read_bounds_eintr_retries(const char *directory)
{
	char path[PATH_MAX];
	struct vpn_client_route_lease_record record, parsed;
	struct route_lease_read_fixture fixture;
	int present = 0;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	record = valid_record();
	assert(vpn_client_route_lease_file_publish(path, &record) == 0);

	/* A successful data read resets the budget before the trailing EOF probe. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.interruptions_per_success = 2U;
	fixture.interruptions_remaining = 2U;
	assert(vpn_client_route_lease_file_read_with_ops(
		path, &parsed, &present, route_lease_fixture_read, &fixture) == 0);
	assert(present);
	assert(fixture.calls == 6U);
	assert(strcmp(parsed.gateway, record.gateway) == 0);

	/* Nine consecutive interruptions exhaust the shared eight-retry budget. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.interruptions_per_success =
		RC_IO_MAX_EINTR_RETRIES + 1U;
	fixture.interruptions_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	present = 0;
	errno = 0;
	assert(vpn_client_route_lease_file_read_with_ops(
		path, &parsed, &present, route_lease_fixture_read, &fixture) == -1);
	assert(errno == EINTR);
	assert(!present);
	assert(fixture.calls == RC_IO_MAX_EINTR_RETRIES + 1U);

	/* The failed read leaves the canonical lease intact and retryable. */
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present);
	assert(vpn_client_route_lease_file_remove(path) == 0);
}

static void
test_route_less_session_marker_round_trips_and_removes(const char *directory)
{
	char path[PATH_MAX];
	struct vpn_client_route_lease_record record, parsed;
	int present = 0;

	assert(snprintf(path, sizeof(path), "%s/route.lease", directory) <
	       (int)sizeof(path));
	memset(&record, 0, sizeof(record));
	strcpy(record.ifname, "ppp10");
	strcpy(record.gateway, "192.0.2.1");
	strcpy(record.remote_network, "0.0.0.0");
	strcpy(record.remote_netmask, "0.0.0.0");
	assert(vpn_client_route_lease_record_valid(&record));
	assert(!vpn_client_route_lease_has_routes(&record));

	assert(vpn_client_route_lease_file_publish(path, &record) == 0);
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(present);
	assert(parsed.default_route == 0U && parsed.remote_route == 0U);
	assert(strcmp(parsed.ifname, record.ifname) == 0);
	assert(strcmp(parsed.gateway, record.gateway) == 0);
	assert(!vpn_client_route_lease_has_routes(&parsed));

	assert(vpn_client_route_lease_file_remove(path) == 0);
	present = 1;
	assert(vpn_client_route_lease_file_read(path, &parsed, &present) == 0);
	assert(!present);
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
	test_publish_reports_post_rename_directory_sync_failure(created);
	test_route_lease_file_read_bounds_eintr_retries(created);
	test_atomic_publish_read_replace_and_remove(created);
	test_route_less_session_marker_round_trips_and_removes(created);
	test_refuse_symlink_and_non_private_state(created);
	test_refuse_hardlinked_and_malformed_state(created);
	assert(rmdir(created) == 0);
	puts("VPN client secure route lease file: PASS");
	return 0;
}
