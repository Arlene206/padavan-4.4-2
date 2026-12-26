#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned int dhcp_ownership_flock_eintr_remaining;
static unsigned int dhcp_ownership_flock_calls;
static unsigned int dhcp_ownership_file_fsync_calls;
static unsigned int dhcp_ownership_directory_fsync_calls;
static int dhcp_ownership_directory_fsync_error;
static int dhcp_ownership_file_fsync_error;
static int dhcp_ownership_fgets_fail_after = -1;
static int dhcp_ownership_ferror_forced;

static char *
dhcp_ownership_test_fgets(char *buffer, int size, FILE *stream)
{
	if (dhcp_ownership_fgets_fail_after == 0) {
		dhcp_ownership_fgets_fail_after = -1;
		dhcp_ownership_ferror_forced = 1;
		errno = EIO;
		return NULL;
	}
	if (dhcp_ownership_fgets_fail_after > 0)
		--dhcp_ownership_fgets_fail_after;
	return fgets(buffer, size, stream);
}

static int
dhcp_ownership_test_ferror(FILE *stream)
{
	return dhcp_ownership_ferror_forced || ferror(stream);
}

static int
dhcp_ownership_test_flock(int fd, int operation)
{
	++dhcp_ownership_flock_calls;
	if (operation == LOCK_EX && dhcp_ownership_flock_eintr_remaining != 0) {
		--dhcp_ownership_flock_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return flock(fd, operation);
}

static int
dhcp_ownership_test_fsync(int fd)
{
	struct stat st;

	if (fstat(fd, &st) != 0)
		return -1;
	if (S_ISDIR(st.st_mode)) {
		++dhcp_ownership_directory_fsync_calls;
		if (dhcp_ownership_directory_fsync_error != 0) {
			errno = dhcp_ownership_directory_fsync_error;
			return -1;
		}
	} else {
		++dhcp_ownership_file_fsync_calls;
		if (dhcp_ownership_file_fsync_error != 0) {
			errno = dhcp_ownership_file_fsync_error;
			return -1;
		}
	}
	return fsync(fd);
}

#define CONFIG_FILE_SYNC_FSYNC dhcp_ownership_test_fsync
#define DHCP_ROUTE_OWNERSHIP_FLOCK dhcp_ownership_test_flock
#define DHCP_ROUTE_OWNERSHIP_FGETS dhcp_ownership_test_fgets
#define DHCP_ROUTE_OWNERSHIP_FERROR dhcp_ownership_test_ferror
#include "dhcp_route_ownership.h"

struct fake_routes {
	int add_status;
	int delete_status;
	unsigned int add_count;
	unsigned int delete_count;
	const char *create_manifest_directory;
};

static int
fake_add(void *opaque, const struct dhcp_route_ownership_entry *entry)
{
	struct fake_routes *fake = (struct fake_routes *)opaque;

	assert(dhcp_route_ownership_entry_is_valid(entry));
	fake->add_count++;
	if (fake->create_manifest_directory) {
		if (mkdir(fake->create_manifest_directory, 0700) != 0)
			return errno ? errno : EIO;
		fake->create_manifest_directory = NULL;
	}
	return fake->add_status;
}

static int
fake_delete(void *opaque, const struct dhcp_route_ownership_entry *entry)
{
	struct fake_routes *fake = (struct fake_routes *)opaque;

	assert(dhcp_route_ownership_entry_is_valid(entry));
	fake->delete_count++;
	return fake->delete_status;
}

struct snapshot_failure_routes {
	struct fake_routes routes;
	const char *missing_destination;
	const char *failed_destination;
};

static int
snapshot_failure_add(void *opaque,
		     const struct dhcp_route_ownership_entry *entry)
{
	struct snapshot_failure_routes *fake =
		(struct snapshot_failure_routes *)opaque;

	return fake_add(&fake->routes, entry);
}

static int
snapshot_failure_delete(void *opaque,
			const struct dhcp_route_ownership_entry *entry)
{
	struct snapshot_failure_routes *fake =
		(struct snapshot_failure_routes *)opaque;

	assert(dhcp_route_ownership_entry_is_valid(entry));
	fake->routes.delete_count++;
	if (fake->missing_destination &&
	    strcmp(entry->destination, fake->missing_destination) == 0)
		return ENOENT;
	if (fake->failed_destination &&
	    strcmp(entry->destination, fake->failed_destination) == 0)
		return EIO;
	return fake->routes.delete_status;
}

static void
make_entry(struct dhcp_route_ownership_entry *entry,
	   const char *owner, const char *ifname, int metric, const char *destination,
	   const char *gateway, const char *netmask)
{
	memset(entry, 0, sizeof(*entry));
	strncpy(entry->ifname, ifname, sizeof(entry->ifname) - 1);
	strncpy(entry->owner, owner, sizeof(entry->owner) - 1);
	entry->metric = metric;
	strncpy(entry->destination, destination, sizeof(entry->destination) - 1);
	strncpy(entry->gateway, gateway, sizeof(entry->gateway) - 1);
	strncpy(entry->netmask, netmask, sizeof(entry->netmask) - 1);
}

static void
test_cleanup_snapshot_captures_actual_owned_routes(const char *directory)
{
	char path[PATH_MAX], lock_path[PATH_MAX];
	struct dhcp_route_ownership_entry route;
	struct dhcp_route_ownership_entry loaded[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry *snapshot = NULL;
	struct fake_routes fake;
	struct stat st;
	size_t count = 99, loaded_count = 0;
	int rollback_status = 0;

	assert(snprintf(path, sizeof(path), "%s/route-snapshot.routes",
			directory) > 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	memset(&fake, 0, sizeof(fake));

	/* Empty manifest cannot infer route installation from NVRAM options. */
	assert(dhcp_route_ownership_cleanup_snapshot_ex(
		path, "wan0_", fake_add, fake_delete, &fake,
		&snapshot, &count, &rollback_status) == 0);
	assert(snapshot == NULL && count == 0);
	assert(fake.add_count == 0 && fake.delete_count == 0);

	/* Capture a real direct/on-link default before kernel route deletion. */
	make_entry(&route, "wan0_", "eth2", 0, "0.0.0.0",
		   "0.0.0.0", "0.0.0.0");
	assert(dhcp_route_ownership_add(
		path, &route, fake_add, fake_delete, &fake) == 0);
	assert(dhcp_route_ownership_cleanup_snapshot_ex(
		path, "wan0_", fake_add, fake_delete, &fake,
		&snapshot, &count, &rollback_status) == 0);
	assert(snapshot != NULL && count == 1U);
	assert(dhcp_route_ownership_entry_matches(&snapshot[0], &route));
	assert(fake.delete_count == 1U);

	/* Restore only the exact route previously recorded for this owner. */
	assert(dhcp_route_ownership_add_ex(
		path, &snapshot[0], fake_add, fake_delete, &fake,
		&rollback_status) == 0);
	assert(rollback_status == 0);
	assert(dhcp_route_ownership_load(
		path, loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
		&loaded_count) == 0);
	assert(loaded_count == 1U);
	assert(dhcp_route_ownership_entry_matches(&loaded[0], &route));
	free(snapshot);
	snapshot = NULL;
	count = 0;
	assert(dhcp_route_ownership_cleanup(
		path, "wan0_", fake_delete, &fake) == 0);
	assert(fake.delete_count == 2U);

	/* Invalid output-pointer pairs fail before manifest mutation. */
	assert(dhcp_route_ownership_cleanup_snapshot_ex(
		path, "wan0_", fake_add, fake_delete, &fake,
		&snapshot, NULL, &rollback_status) == EINVAL);
	assert(snapshot == NULL);
	assert(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
	assert(unlink(path) == 0);
	assert(unlink(lock_path) == 0);
}

static void
test_cleanup_snapshot_omits_already_missing_routes(const char *directory)
{
	char path[PATH_MAX], lock_path[PATH_MAX];
	struct dhcp_route_ownership_entry missing, retained;
	struct dhcp_route_ownership_entry loaded[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry *snapshot = NULL;
	struct snapshot_failure_routes fake;
	size_t snapshot_count = 0, loaded_count = 0, i;
	int rollback_status = 0;

	assert(snprintf(path, sizeof(path), "%s/missing-route-snapshot.routes",
			directory) > 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	memset(&fake, 0, sizeof(fake));
	make_entry(&missing, "wan0_", "eth2", 1, "198.51.100.0",
		   "192.0.2.1", "255.255.255.0");
	make_entry(&retained, "wan0_", "eth2", 1, "203.0.113.0",
		   "192.0.2.1", "255.255.255.0");
	assert(dhcp_route_ownership_add(
		path, &missing, snapshot_failure_add,
		snapshot_failure_delete, &fake) == 0);
	assert(dhcp_route_ownership_add(
		path, &retained, snapshot_failure_add,
		snapshot_failure_delete, &fake) == 0);

	/* The first manifest row is already absent; the next delete fails. */
	fake.missing_destination = "198.51.100.0";
	fake.failed_destination = "203.0.113.0";
	assert(dhcp_route_ownership_cleanup_snapshot_ex(
		path, "wan0_", snapshot_failure_add, snapshot_failure_delete,
		&fake, &snapshot, &snapshot_count, &rollback_status) == EIO);
	assert(snapshot != NULL && snapshot_count == 1U);
	assert(dhcp_route_ownership_entry_matches(&snapshot[0], &retained));

	/* Model the WAN/IPTV rollback loop over the captured entries. */
	for (i = 0; i < snapshot_count; ++i) {
		rollback_status = 0;
		assert(dhcp_route_ownership_add_ex(
			path, &snapshot[i], snapshot_failure_add,
			snapshot_failure_delete, &fake, &rollback_status) == 0);
		assert(rollback_status == 0);
	}
	assert(dhcp_route_ownership_load(
		path, loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
		&loaded_count) == 0);
	assert(loaded_count == 1U);
	assert(dhcp_route_ownership_entry_matches(&loaded[0], &retained));
	free(snapshot);

	/* The retained failed-delete route can be retried normally. */
	fake.missing_destination = NULL;
	fake.failed_destination = NULL;
	assert(dhcp_route_ownership_cleanup(
		path, "wan0_", snapshot_failure_delete, &fake) == 0);
	assert(fake.routes.delete_count == 3U);
	assert(unlink(path) == 0);
	assert(unlink(lock_path) == 0);
}

static void
test_manifest_directory_fsync_after_rename(
	const char *path, const struct dhcp_route_ownership_entry *entry)
{
	struct dhcp_route_ownership_entry loaded[1];
	struct stat st;
	size_t count = 0;

	dhcp_ownership_file_fsync_calls = 0;
	dhcp_ownership_directory_fsync_calls = 0;
	dhcp_ownership_directory_fsync_error = EIO;
	errno = 0;
	assert(dhcp_route_ownership_save(path, entry, 1U) == EIO);
	assert(errno == EIO);
	assert(dhcp_ownership_file_fsync_calls == 1U);
	assert(dhcp_ownership_directory_fsync_calls == 1U);

	/* rename has published the complete manifest, but failed directory
	 * fsync must be reported rather than claiming crash durability. */
	assert(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
	assert(dhcp_route_ownership_load(path, loaded, 1U, &count) == 0);
	assert(count == 1U);
	assert(dhcp_route_ownership_entry_matches(&loaded[0], entry));
	assert(unlink(path) == 0);

	dhcp_ownership_file_fsync_calls = 0;
	dhcp_ownership_directory_fsync_calls = 0;
	dhcp_ownership_directory_fsync_error = 0;
	assert(dhcp_route_ownership_save(path, entry, 1U) == 0);
	assert(dhcp_ownership_file_fsync_calls == 1U);
	assert(dhcp_ownership_directory_fsync_calls == 1U);
	assert(unlink(path) == 0);
}

static void
test_cleanup_restores_routes_when_manifest_save_fails_before_publish(
	const char *path, const struct dhcp_route_ownership_entry *entry)
{
	struct dhcp_route_ownership_entry loaded[1];
	struct fake_routes fake;
	char lock_path[360];
	int rollback_status = 0;
	size_t count = 0;

	memset(&fake, 0, sizeof(fake));
	dhcp_ownership_file_fsync_error = 0;
	assert(dhcp_route_ownership_add(
		path, entry, fake_add, fake_delete, &fake) == 0);
	assert(fake.add_count == 1U);

	dhcp_ownership_file_fsync_calls = 0;
	dhcp_ownership_directory_fsync_calls = 0;
	dhcp_ownership_file_fsync_error = EIO;
	assert(dhcp_route_ownership_cleanup_ex(
		path, entry->owner, fake_add, fake_delete, &fake,
		&rollback_status) == EIO);
	assert(fake.delete_count == 1U);
	assert(fake.add_count == 2U);
	assert(rollback_status == 0);
	assert(dhcp_ownership_file_fsync_calls == 1U);
	assert(dhcp_ownership_directory_fsync_calls == 0U);

	/* The failed staged save left the old manifest in place and the route restored. */
	dhcp_ownership_file_fsync_error = 0;
	assert(dhcp_route_ownership_load(path, loaded, 1U, &count) == 0);
	assert(count == 1U);
	assert(dhcp_route_ownership_entry_matches(&loaded[0], entry));

	/* A retry can now delete the restored route and publish an empty manifest. */
	assert(dhcp_route_ownership_cleanup_ex(
		path, entry->owner, fake_add, fake_delete, &fake,
		&rollback_status) == 0);
	assert(fake.delete_count == 2U);
	count = 0;
	assert(dhcp_route_ownership_load(path, loaded, 1U, &count) == 0);
	assert(count == 0U);

	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	assert(unlink(path) == 0);
	assert(unlink(lock_path) == 0);
}

static void
test_add_keeps_route_when_directory_sync_fails_after_manifest_publish(
	const char *path, const struct dhcp_route_ownership_entry *entry)
{
	struct dhcp_route_ownership_entry loaded[1];
	struct fake_routes fake;
	char lock_path[360];
	int rollback_status = 0;
	size_t count = 0;

	memset(&fake, 0, sizeof(fake));
	dhcp_ownership_file_fsync_calls = 0;
	dhcp_ownership_directory_fsync_calls = 0;
	dhcp_ownership_directory_fsync_error = EIO;

	assert(dhcp_route_ownership_add_ex(
		path, entry, fake_add, fake_delete, &fake,
		&rollback_status) == EIO);
	assert(fake.add_count == 1U);
	/* The manifest rename completed: do not remove its newly-owned route. */
	assert(fake.delete_count == 0U);
	assert(rollback_status == 0);
	assert(dhcp_ownership_file_fsync_calls == 1U);
	assert(dhcp_ownership_directory_fsync_calls == 1U);
	assert(dhcp_route_ownership_load(path, loaded, 1U, &count) == 0);
	assert(count == 1U);
	assert(dhcp_route_ownership_entry_matches(&loaded[0], entry));

	/* A later teardown can still see and remove the route exactly once. */
	dhcp_ownership_directory_fsync_error = 0;
	assert(dhcp_route_ownership_cleanup(
		path, entry->owner, fake_delete, &fake) == 0);
	assert(fake.delete_count == 1U);
	count = 0;
	assert(dhcp_route_ownership_load(path, loaded, 1U, &count) == 0);
	assert(count == 0U);

	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	assert(unlink(path) == 0);
	assert(unlink(lock_path) == 0);
}


static void
write_metric_manifest(const char *path, const char *metric)
{
	FILE *stream = fopen(path, "w");

	assert(stream != NULL);
	assert(fprintf(stream, "%s\neth2 wan0_ %s 198.51.100.0 192.0.2.1 255.255.255.0\n",
		       DHCP_ROUTE_OWNERSHIP_MAGIC, metric) > 0);
	assert(fclose(stream) == 0);
}

static void
test_lock_eintr_retry_budget(const char *directory)
{
	char direct_lock[320], manifest[320], manifest_lock[340];
	struct dhcp_route_ownership_entry entry;
	struct fake_routes fake;
	int fd;

	assert(snprintf(direct_lock, sizeof(direct_lock), "%s/direct.lock",
			directory) > 0);
	assert(snprintf(manifest, sizeof(manifest), "%s/retry.routes",
			directory) > 0);
	assert(snprintf(manifest_lock, sizeof(manifest_lock), "%s.lock",
			manifest) > 0);

	dhcp_ownership_flock_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
	dhcp_ownership_flock_calls = 0;
	fd = dhcp_route_ownership_lock(direct_lock);
	assert(fd >= 0);
	assert(dhcp_ownership_flock_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(dhcp_route_ownership_unlock(fd) == 0);

	/* Repeated interruption beyond the shared budget must fail and close. */
	dhcp_ownership_flock_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	dhcp_ownership_flock_calls = 0;
	errno = 0;
	assert(dhcp_route_ownership_lock(direct_lock) == -1);
	assert(errno == EINTR);
	assert(dhcp_ownership_flock_calls == RC_IO_MAX_EINTR_RETRIES + 1U);

	/* A failed lock must not reach the route-add callback or create a route. */
	memset(&fake, 0, sizeof(fake));
	make_entry(&entry, "wan0_", "eth2", 0, "198.51.100.0",
		   "192.0.2.1", "255.255.255.0");
	dhcp_ownership_flock_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	dhcp_ownership_flock_calls = 0;
	assert(dhcp_route_ownership_add(manifest, &entry, fake_add, fake_delete,
					&fake) == EINTR);
	assert(dhcp_ownership_flock_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(fake.add_count == 0 && fake.delete_count == 0);

	assert(unlink(direct_lock) == 0);
	assert(unlink(manifest_lock) == 0);
}

static void
test_manifest_parent_directory_security(const char *trusted_target,
					const struct dhcp_route_ownership_entry *entry)
{
	char untrusted[] = "/tmp/dhcp-route-untrusted.XXXXXX";
	char symlink_path[] = "/tmp/dhcp-route-parent-link.XXXXXX";
	char created_path[] = "/tmp/dhcp-route-private.XXXXXX";
	char manifest[PATH_MAX], lock_path[PATH_MAX];
	struct fake_routes fake;
	struct stat st;
	int fd;

	/* A world-writable, non-sticky state directory cannot own the manifest. */
	assert(mkdtemp(untrusted) != NULL);
	assert(chmod(untrusted, 0777) == 0);
	assert(snprintf(manifest, sizeof(manifest), "%s/owned.state",
			untrusted) > 0);
	memset(&fake, 0, sizeof(fake));
	assert(dhcp_route_ownership_add(manifest, entry, fake_add, fake_delete,
					&fake) == EACCES);
	assert(fake.add_count == 0 && fake.delete_count == 0);
	assert(lstat(manifest, &st) != 0 && errno == ENOENT);
	assert(chmod(untrusted, 0700) == 0);
	assert(rmdir(untrusted) == 0);

	/* A symlinked immediate parent is rejected before lock-file creation. */
	fd = mkstemp(symlink_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(symlink_path) == 0);
	assert(symlink(trusted_target, symlink_path) == 0);
	assert(snprintf(manifest, sizeof(manifest), "%s/owned.state",
			symlink_path) > 0);
	memset(&fake, 0, sizeof(fake));
	assert(dhcp_route_ownership_add(manifest, entry, fake_add, fake_delete,
					&fake) == ELOOP);
	assert(fake.add_count == 0 && fake.delete_count == 0);
	assert(unlink(symlink_path) == 0);

	/* A missing child of sticky /tmp is safely created as owner-only 0700. */
	fd = mkstemp(created_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(created_path) == 0);
	assert(snprintf(manifest, sizeof(manifest), "%s/owned.state",
			created_path) > 0);
	memset(&fake, 0, sizeof(fake));
	assert(dhcp_route_ownership_add(manifest, entry, fake_add, fake_delete,
					&fake) == 0);
	assert(lstat(created_path, &st) == 0 && S_ISDIR(st.st_mode));
	assert(st.st_uid == geteuid());
	assert((st.st_mode & 0777) == 0700);
	assert(dhcp_route_ownership_cleanup(manifest, entry->owner,
					    fake_delete, &fake) == 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", manifest) > 0);
	assert(unlink(manifest) == 0);
	assert(unlink(lock_path) == 0);
	assert(rmdir(created_path) == 0);
}

static void
test_manifest_read_errors(const char *path,
			  const struct dhcp_route_ownership_entry *route)
{
	struct dhcp_route_ownership_entry loaded[2];
	size_t count;
	int fd;

	assert(dhcp_route_ownership_save(path, route, 1U) == 0);

	/* An I/O error while reading the magic header must not become EINVAL. */
	dhcp_ownership_fgets_fail_after = 0;
	dhcp_ownership_ferror_forced = 0;
	count = 99U;
	errno = 0;
	assert(dhcp_route_ownership_load(path, loaded, 2U, &count) == EIO);
	assert(errno == EIO);
	assert(count == 0U);

	/* The header succeeds; an I/O error on the first route row is also EIO. */
	dhcp_ownership_fgets_fail_after = 1;
	dhcp_ownership_ferror_forced = 0;
	count = 99U;
	errno = 0;
	assert(dhcp_route_ownership_load(path, loaded, 2U, &count) == EIO);
	assert(errno == EIO);
	assert(count == 0U);

	/* A clean EOF before the magic header remains a format error, not I/O. */
	dhcp_ownership_fgets_fail_after = -1;
	dhcp_ownership_ferror_forced = 0;
	fd = open(path, O_WRONLY | O_TRUNC);
	assert(fd >= 0);
	assert(close(fd) == 0);
	count = 99U;
	errno = 0;
	assert(dhcp_route_ownership_load(path, loaded, 2U, &count) == EINVAL);
	assert(errno == EINVAL);
	assert(count == 0U);

	dhcp_ownership_fgets_fail_after = -1;
	dhcp_ownership_ferror_forced = 0;
}

int
main(void)
{
	char directory[] = "/tmp/dhcp-route-ownership.XXXXXX";
	char path[320], read_error_path[320], read_error_lock_path[340];
	char directory_sync_path[320], victim[320], link_path[320];
	char lock_state[320], lock_state_lock[340];
	char full_path[320], full_lock_path[340];
	char rollback_path[320], rollback_lock_path[340];
	char shared_path[320], shared_lock_path[340];
	struct dhcp_route_ownership_entry route, other, stale_route, malformed;
	struct dhcp_route_ownership_entry on_link_route;
	struct dhcp_route_ownership_entry shared_owner_a, shared_owner_b;
	struct dhcp_route_ownership_entry different_metric;
	struct dhcp_route_ownership_entry shared_loaded[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry full_entries[DHCP_ROUTE_OWNERSHIP_MAX_RECORDS];
	struct dhcp_route_ownership_entry full_new_route;
	struct fake_routes capacity_fake, rollback_fake, shared_fake;
	char unterminated_ifname[IFNAMSIZ], unterminated_owner[16];
	struct fake_routes fake;
	struct stat st;
	int fd, rollback_status;
	size_t i, shared_count;
	unsigned int add_before;
	unsigned int delete_before;

	assert(mkdtemp(directory) != NULL);
	test_cleanup_snapshot_captures_actual_owned_routes(directory);
	test_cleanup_snapshot_omits_already_missing_routes(directory);
	test_lock_eintr_retry_budget(directory);
	assert(snprintf(path, sizeof(path), "%s/owned.routes", directory) > 0);
	assert(snprintf(read_error_path, sizeof(read_error_path),
			"%s/read-error.routes", directory) > 0);
	assert(snprintf(read_error_lock_path, sizeof(read_error_lock_path),
			"%s.lock", read_error_path) > 0);
	assert(snprintf(directory_sync_path, sizeof(directory_sync_path),
			"%s/directory-sync.routes", directory) > 0);
	assert(snprintf(victim, sizeof(victim), "%s/victim", directory) > 0);
	assert(snprintf(link_path, sizeof(link_path), "%s/routes-link", directory) > 0);
	assert(snprintf(full_path, sizeof(full_path), "%s/full.routes", directory) > 0);
	assert(snprintf(full_lock_path, sizeof(full_lock_path), "%s.lock", full_path) > 0);
	assert(snprintf(rollback_path, sizeof(rollback_path), "%s/rollback.routes", directory) > 0);
	assert(snprintf(rollback_lock_path, sizeof(rollback_lock_path), "%s.lock", rollback_path) > 0);
	assert(snprintf(shared_path, sizeof(shared_path), "%s/shared.routes", directory) > 0);
	assert(snprintf(shared_lock_path, sizeof(shared_lock_path), "%s.lock", shared_path) > 0);
	make_entry(&route, "wan0_", "eth2", 0, "198.51.100.0", "192.0.2.1", "255.255.255.0");
	test_manifest_read_errors(read_error_path, &route);
	/* A zero next hop represents an on-link classless route, not a gateway. */
	make_entry(&on_link_route, "wan0_", "eth2", 0, "192.0.2.0",
		   "0.0.0.0", "255.255.255.0");
	assert(dhcp_route_ownership_entry_is_valid(&on_link_route));
	test_manifest_directory_fsync_after_rename(directory_sync_path, &route);
	test_add_keeps_route_when_directory_sync_fails_after_manifest_publish(
		directory_sync_path, &route);
	test_cleanup_restores_routes_when_manifest_save_fails_before_publish(
		directory_sync_path, &route);
	test_manifest_parent_directory_security(directory, &route);
	make_entry(&other, "manv_", "eth2", 0, "203.0.113.0", "192.0.2.2", "255.255.255.0");
	make_entry(&stale_route, "wan0_", "ppp0", 7, "198.51.100.0", "192.0.2.3", "255.255.255.0");
	/* Shared ownership must also work for an RFC3442 on-link route. */
	make_entry(&shared_owner_a, "wan0_", "eth2", 42, "192.0.2.0", "0.0.0.0", "255.255.255.0");
	make_entry(&shared_owner_b, "manv_", "eth2", 42, "192.0.2.0", "0.0.0.0", "255.255.255.0");
	different_metric = shared_owner_b;
	different_metric.metric++;

	/* Fixed-size fields without a terminator must fail validation without over-read. */
	memset(unterminated_ifname, 'e', sizeof(unterminated_ifname));
	memset(unterminated_owner, 'x', sizeof(unterminated_owner));
	assert(!dhcp_route_ownership_ifname_is_valid(unterminated_ifname));
	assert(!dhcp_route_ownership_owner_is_valid(unterminated_owner));
	malformed = route;
	memset(malformed.ifname, 'e', sizeof(malformed.ifname));
	assert(!dhcp_route_ownership_entry_is_valid(&malformed));
	malformed = route;
	memset(malformed.owner, 'x', sizeof(malformed.owner));
	assert(!dhcp_route_ownership_entry_is_valid(&malformed));
	malformed = route;
	memset(malformed.destination, '1', sizeof(malformed.destination));
	assert(!dhcp_route_ownership_entry_is_valid(&malformed));
	malformed = route;
	memset(malformed.gateway, '1', sizeof(malformed.gateway));
	assert(!dhcp_route_ownership_entry_is_valid(&malformed));
	malformed = route;
	memset(malformed.netmask, '1', sizeof(malformed.netmask));
	assert(!dhcp_route_ownership_entry_is_valid(&malformed));

	/*
	 * An untracked pre-existing route (EEXIST) is never claimed: only a
	 * different owner already present in this manifest proves shared ownership.
	 */
	memset(&fake, 0, sizeof(fake));
	fake.add_status = EEXIST;
	assert(dhcp_route_ownership_add(path, &route, fake_add, fake_delete, &fake) == 0);
	assert(fake.add_count == 1 && fake.delete_count == 0);
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == 0);
	assert(fake.delete_count == 0);

	/*
	 * Two DHCP services can legitimately share one kernel route, including
	 * a direct/on-link route whose next hop is 0.0.0.0. EEXIST from the second
	 * add must create a second owner reference; cleaning either owner first
	 * must not remove the route out from under the other.
	 */
	memset(&shared_fake, 0, sizeof(shared_fake));
	assert(dhcp_route_ownership_kernel_route_matches(
		&shared_owner_a, &shared_owner_b));
	assert(!dhcp_route_ownership_entry_matches(
		&shared_owner_a, &shared_owner_b));
	assert(!dhcp_route_ownership_kernel_route_matches(
		&shared_owner_a, &different_metric));

	shared_fake.add_status = 0;
	assert(dhcp_route_ownership_add(
		shared_path, &shared_owner_a, fake_add, fake_delete, &shared_fake) == 0);
	shared_fake.add_status = EEXIST;
	assert(dhcp_route_ownership_add(
		shared_path, &shared_owner_b, fake_add, fake_delete, &shared_fake) == 0);
	assert(shared_fake.add_count == 2 && shared_fake.delete_count == 0);
	assert(dhcp_route_ownership_load(
		shared_path, shared_loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
		&shared_count) == 0);
	assert(shared_count == 2);
	assert(strcmp(shared_loaded[0].owner, "wan0_") == 0);
	assert(strcmp(shared_loaded[1].owner, "manv_") == 0);

	/* The first owner relinquishes its record without deleting the route. */
	assert(dhcp_route_ownership_cleanup(
		shared_path, "wan0_", fake_delete, &shared_fake) == 0);
	assert(shared_fake.delete_count == 0);
	assert(dhcp_route_ownership_load(
		shared_path, shared_loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
		&shared_count) == 0);
	assert(shared_count == 1);
	assert(strcmp(shared_loaded[0].owner, "manv_") == 0);

	/* The final owner performs exactly one kernel delete. */
	assert(dhcp_route_ownership_cleanup(
		shared_path, "manv_", fake_delete, &shared_fake) == 0);
	assert(shared_fake.delete_count == 1);
	assert(dhcp_route_ownership_load(
		shared_path, shared_loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
		&shared_count) == 0);
	assert(shared_count == 0);

	/* Also preserve the reference when the second add callback returns success. */
	shared_fake.add_status = 0;
	assert(dhcp_route_ownership_add(
		shared_path, &shared_owner_a, fake_add, fake_delete, &shared_fake) == 0);
	assert(dhcp_route_ownership_add(
		shared_path, &shared_owner_b, fake_add, fake_delete, &shared_fake) == 0);
	assert(dhcp_route_ownership_cleanup(
		shared_path, "manv_", fake_delete, &shared_fake) == 0);
	assert(shared_fake.delete_count == 1);
	assert(dhcp_route_ownership_cleanup(
		shared_path, "wan0_", fake_delete, &shared_fake) == 0);
	assert(shared_fake.delete_count == 2);

	/*
	 * The transition snapshot must preserve shared kernel state. Cleaning the
	 * first owner captures its exact row but does not delete a route still
	 * referenced by the other service; rollback reattaches the first owner.
	 */
	{
		struct dhcp_route_ownership_entry *shared_snapshot = NULL;
		size_t shared_snapshot_count = 0;
		int shared_rollback_status = 0;

		shared_fake.add_count = 0;
		shared_fake.delete_count = 0;
		shared_fake.add_status = 0;
		assert(dhcp_route_ownership_add(
			shared_path, &shared_owner_a, fake_add, fake_delete,
			&shared_fake) == 0);
		shared_fake.add_status = EEXIST;
		assert(dhcp_route_ownership_add(
			shared_path, &shared_owner_b, fake_add, fake_delete,
			&shared_fake) == 0);
		assert(dhcp_route_ownership_cleanup_snapshot_ex(
			shared_path, "wan0_", fake_add, fake_delete, &shared_fake,
			&shared_snapshot, &shared_snapshot_count,
			&shared_rollback_status) == 0);
		assert(shared_snapshot != NULL && shared_snapshot_count == 1U);
		assert(dhcp_route_ownership_entry_matches(
			&shared_snapshot[0], &shared_owner_a));
		assert(shared_fake.delete_count == 0U);
		assert(dhcp_route_ownership_load(
			shared_path, shared_loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
			&shared_count) == 0);
		assert(shared_count == 1U);
		assert(dhcp_route_ownership_entry_matches(
			&shared_loaded[0], &shared_owner_b));

		assert(dhcp_route_ownership_add_ex(
			shared_path, &shared_snapshot[0], fake_add, fake_delete,
			&shared_fake, &shared_rollback_status) == 0);
		assert(shared_rollback_status == 0);
		assert(shared_fake.delete_count == 0U);
		assert(dhcp_route_ownership_load(
			shared_path, shared_loaded, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS,
			&shared_count) == 0);
		assert(shared_count == 2U);
		free(shared_snapshot);

		assert(dhcp_route_ownership_cleanup(
			shared_path, "manv_", fake_delete, &shared_fake) == 0);
		assert(shared_fake.delete_count == 0U);
		assert(dhcp_route_ownership_cleanup(
			shared_path, "wan0_", fake_delete, &shared_fake) == 0);
		assert(shared_fake.delete_count == 1U);
	}

	/* A successful add survives callback/process boundaries in the manifest. */
	fake.add_status = 0;
	assert(dhcp_route_ownership_add(path, &route, fake_add, fake_delete, &fake) == 0);
	assert(fake.add_count == 2 && fake.delete_count == 0);
	assert(stat(path, &st) == 0 && (st.st_mode & 0777) == 0600);

	/* A second DHCP callback observes its record; EEXIST does not lose ownership. */
	fake.add_status = EEXIST;
	assert(dhcp_route_ownership_add(path, &route, fake_add, fake_delete, &fake) == 0);
	assert(fake.add_count == 3 && fake.delete_count == 0);

	/* A failed delete retains ownership for a later retry. */
	fake.delete_status = EIO;
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EIO);
	assert(fake.delete_count == 1);
	fake.delete_status = 0;
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == 0);
	assert(fake.delete_count == 2);
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == 0);
	assert(fake.delete_count == 2);

	/* Service ownership survives changes to interface and metric. */
	fake.add_status = 0;
	assert(dhcp_route_ownership_add(path, &route, fake_add, fake_delete, &fake) == 0);
	assert(dhcp_route_ownership_add(path, &other, fake_add, fake_delete, &fake) == 0);
	assert(dhcp_route_ownership_add(path, &stale_route, fake_add, fake_delete, &fake) == 0);
	delete_before = fake.delete_count;
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == 0);
	assert(fake.delete_count == delete_before + 2U);
	/* A later callback reloads the manifest and retains the other service. */
	fake.add_status = EEXIST;
	assert(dhcp_route_ownership_add(path, &other, fake_add, fake_delete, &fake) == 0);
	assert(dhcp_route_ownership_cleanup(path, "manv_",
					    fake_delete, &fake) == 0);
	assert(fake.delete_count == delete_before + 3U);

	/*
	 * A full manifest must be detected before the route-add callback. Adding
	 * first and deleting after ENOSPC can leak an untracked route if rollback
	 * fails.
	 */
	for (i = 0; i < DHCP_ROUTE_OWNERSHIP_MAX_RECORDS; ++i)
		make_entry(&full_entries[i], "wan0_", "eth2", (int)i,
			   "198.51.100.0", "192.0.2.1", "255.255.255.0");
	make_entry(&full_new_route, "wan0_", "eth2",
		   (int)DHCP_ROUTE_OWNERSHIP_MAX_RECORDS + 1,
		   "203.0.113.0", "192.0.2.1", "255.255.255.0");
	assert(dhcp_route_ownership_save(
		full_path, full_entries, DHCP_ROUTE_OWNERSHIP_MAX_RECORDS) == 0);
	memset(&capacity_fake, 0, sizeof(capacity_fake));
	assert(dhcp_route_ownership_add(
		full_path, &full_new_route, fake_add, fake_delete,
		&capacity_fake) == ENOSPC);
	assert(capacity_fake.add_count == 0 && capacity_fake.delete_count == 0);

	/*
	 * A manifest save failure followed by a failed kernel rollback is
	 * separately surfaced so the caller can report that the route may remain.
	 * The fake add creates a directory at the manifest path after load.
	 */
	memset(&rollback_fake, 0, sizeof(rollback_fake));
	rollback_fake.create_manifest_directory = rollback_path;
	rollback_fake.delete_status = EIO;
	rollback_status = 0;
	assert(dhcp_route_ownership_add_ex(
		rollback_path, &route, fake_add, fake_delete,
		&rollback_fake, &rollback_status) == EINVAL);
	assert(rollback_fake.add_count == 1 && rollback_fake.delete_count == 1);
	assert(rollback_status == EIO);
	assert(stat(rollback_path, &st) == 0 && S_ISDIR(st.st_mode));
	assert(rmdir(rollback_path) == 0);

	/* Owner prefixes are strict service identifiers. */
	assert(dhcp_route_ownership_owner_is_valid("wan0_"));
	assert(dhcp_route_ownership_owner_is_valid("manv_"));
	assert(!dhcp_route_ownership_owner_is_valid(""));
	assert(!dhcp_route_ownership_owner_is_valid("wan0"));
	assert(!dhcp_route_ownership_owner_is_valid("wan0-x_"));
	assert(!dhcp_route_ownership_owner_is_valid("abcdefghijklmnop_"));
	assert(dhcp_route_ownership_cleanup(path, "invalid",
					    fake_delete, &fake) == EINVAL);

	/* A symlinked lock file must fail closed before any route add operation. */
	assert(snprintf(lock_state, sizeof(lock_state), "%s/locked.routes", directory) > 0);
	assert(snprintf(lock_state_lock, sizeof(lock_state_lock), "%s.lock", lock_state) > 0);
	assert(symlink(victim, lock_state_lock) == 0);
	add_before = fake.add_count;
	assert(dhcp_route_ownership_add(lock_state, &route,
					fake_add, fake_delete, &fake) != 0);
	assert(fake.add_count == add_before);
	unlink(lock_state_lock);

	/* Malformed/symlink state fails closed without invoking route deletion. */
	fd = open(victim, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "do-not-touch", 12) == 12);
	assert(close(fd) == 0);
	assert(symlink(victim, link_path) == 0);
	fake.delete_count = 0;
	assert(dhcp_route_ownership_cleanup(link_path, "wan0_",
					    fake_delete, &fake) != 0);
	assert(fake.delete_count == 0);

	fd = open(path, O_WRONLY | O_TRUNC);
	assert(fd >= 0);
	assert(write(fd, "corrupt\n", 8) == 8);
	assert(close(fd) == 0);
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);

	/* Numeric route metrics must be range-checked before conversion to int. */
	write_metric_manifest(path, "2147483648");
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);
	write_metric_manifest(path, "2147483647");
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);
	write_metric_manifest(path, "999999999999999");
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);
	write_metric_manifest(path, "-1");
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);
	write_metric_manifest(path, "7junk");
	assert(dhcp_route_ownership_cleanup(path, "wan0_",
					    fake_delete, &fake) == EINVAL);
	assert(fake.delete_count == 0);

	unlink(path);
	unlink(read_error_path);
	unlink(read_error_lock_path);
	unlink(full_path);
	unlink(full_lock_path);
	unlink(rollback_lock_path);
	unlink(shared_path);
	unlink(shared_lock_path);
	unlink(victim);
	unlink(link_path);
	{
		char lock_path[340];
		assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
		unlink(lock_path);
	}
	rmdir(directory);
	return 0;
}
