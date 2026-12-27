#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "service_start_status.h"

static unsigned int xupnpd_test_fsync_calls;
static unsigned int xupnpd_test_fsync_fail_call;

static int
xupnpd_test_fsync(int fd);


enum xupnpd_test_interrupt_operation {
	XUPNPD_TEST_INTERRUPT_NONE = 0,
	XUPNPD_TEST_INTERRUPT_OPENAT,
	XUPNPD_TEST_INTERRUPT_FSTATAT,
	XUPNPD_TEST_INTERRUPT_FSTAT,
	XUPNPD_TEST_INTERRUPT_READDIR
};

static enum xupnpd_test_interrupt_operation xupnpd_test_interrupt_operation;
static unsigned int xupnpd_test_interruptions_remaining;
static unsigned int xupnpd_test_injected_interruptions;

static int xupnpd_test_openat(int directory_fd, const char *path, int flags);
static int xupnpd_test_fstatat(int directory_fd, const char *path,
                               struct stat *st, int flags);
static int xupnpd_test_fstat(int fd, struct stat *st);
static struct dirent *xupnpd_test_readdir(DIR *directory);

#define XUPNPD_CONFIG_DIRECTORY_OPENAT(directory_fd, path, flags) \
	xupnpd_test_openat((directory_fd), (path), (flags))
#define XUPNPD_CONFIG_DIRECTORY_FSTATAT(directory_fd, path, st, flags) \
	xupnpd_test_fstatat((directory_fd), (path), (st), (flags))
#define XUPNPD_CONFIG_DIRECTORY_FSTAT(fd, st) xupnpd_test_fstat((fd), (st))
#define XUPNPD_CONFIG_DIRECTORY_READDIR(directory) xupnpd_test_readdir(directory)

#define CONFIG_FILE_SYNC_FSYNC(fd) xupnpd_test_fsync(fd)
#include "xupnpd_config_directory_copy_policy.h"

static int
xupnpd_test_fsync(int fd)
{
	xupnpd_test_fsync_calls++;
	if (xupnpd_test_fsync_calls == xupnpd_test_fsync_fail_call) {
		errno = EIO;
		return -1;
	}
	return fsync(fd);
}


static int
xupnpd_test_should_interrupt(enum xupnpd_test_interrupt_operation operation)
{
	if (xupnpd_test_interrupt_operation == operation &&
	    xupnpd_test_interruptions_remaining > 0U) {
		--xupnpd_test_interruptions_remaining;
		++xupnpd_test_injected_interruptions;
		errno = EINTR;
		return 1;
	}
	return 0;
}

static int
xupnpd_test_openat(int directory_fd, const char *path, int flags)
{
	if (xupnpd_test_should_interrupt(XUPNPD_TEST_INTERRUPT_OPENAT))
		return -1;
	return openat(directory_fd, path, flags);
}

static int
xupnpd_test_fstatat(int directory_fd, const char *path,
                    struct stat *st, int flags)
{
	if (xupnpd_test_should_interrupt(XUPNPD_TEST_INTERRUPT_FSTATAT))
		return -1;
	return fstatat(directory_fd, path, st, flags);
}

static int
xupnpd_test_fstat(int fd, struct stat *st)
{
	if (xupnpd_test_should_interrupt(XUPNPD_TEST_INTERRUPT_FSTAT))
		return -1;
	return fstat(fd, st);
}

static struct dirent *
xupnpd_test_readdir(DIR *directory)
{
	if (xupnpd_test_should_interrupt(XUPNPD_TEST_INTERRUPT_READDIR))
		return NULL;
	return readdir(directory);
}

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

struct fixture {
	char root[PATH_MAX];
	char source[PATH_MAX];
	char destination[PATH_MAX];
	char stage[PATH_MAX];
	int fail_copy;
	int fail_publish;
	int fail_publish_after_rename;
	int fail_cleanup;
	int include_fifo;
	unsigned int copy_calls;
	unsigned int sync_calls;
	unsigned int publish_calls;
	unsigned int cleanup_calls;
};

static void
join(char *out, size_t size, const char *directory, const char *name)
{
	int length = snprintf(out, size, "%s/%s", directory, name);

	assert(length >= 0 && (size_t)length < size);
}

static void
write_text(const char *path, const char *text)
{
	int fd;
	size_t length = strlen(text), offset = 0;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	assert(fd >= 0);
	while (offset < length) {
		ssize_t written = write(fd, text + offset, length - offset);
		assert(written > 0);
		offset += (size_t)written;
	}
	assert(close(fd) == 0);
}

static void
read_text(const char *path, char *out, size_t size)
{
	FILE *file = fopen(path, "r");
	size_t length;

	assert(file != NULL);
	length = fread(out, 1, size - 1, file);
	assert(!ferror(file));
	out[length] = '\0';
	assert(fclose(file) == 0);
}

static int
path_absent(const char *path)
{
	struct stat st;

	if (lstat(path, &st) == 0)
		return 0;
	return errno == ENOENT;
}

static void
fixture_init(struct fixture *fixture)
{
	char root[] = "/tmp/xupnpd-copy-policy.XXXXXX";
	char payload[PATH_MAX];

	memset(fixture, 0, sizeof(*fixture));
	xupnpd_test_fsync_calls = 0U;
	xupnpd_test_fsync_fail_call = 0U;
	xupnpd_test_interrupt_operation = XUPNPD_TEST_INTERRUPT_NONE;
	xupnpd_test_interruptions_remaining = 0U;
	xupnpd_test_injected_interruptions = 0U;
	assert(mkdtemp(root) != NULL);
	strcpy(fixture->root, root);
	join(fixture->source, sizeof(fixture->source), fixture->root,
	     "source-tree");
	join(fixture->destination, sizeof(fixture->destination), fixture->root,
	     "plugins");
	assert(mkdir(fixture->source, 0750) == 0);
	join(payload, sizeof(payload), fixture->source, "payload.txt");
	write_text(payload, "complete payload\n");
	assert(chmod(fixture->source, 0750) == 0);
}

static int
fixture_create_stage(void *context, const char *destination,
		     char *stage_path, size_t stage_path_size)
{
	struct fixture *fixture = (struct fixture *)context;
	int length;

	length = snprintf(stage_path, stage_path_size, "%s.copy.XXXXXX",
			  destination);
	if (length < 0 || (size_t)length >= stage_path_size)
		return ENAMETOOLONG;
	if (!mkdtemp(stage_path)) {
		int status = errno ? errno : EIO;
		stage_path[0] = '\0';
		return status;
	}
	strcpy(fixture->stage, stage_path);
	return 0;
}

static int
fixture_copy_into_stage(void *context, const char *source,
			const char *stage_path)
{
	struct fixture *fixture = (struct fixture *)context;
	char source_file[PATH_MAX], destination_file[PATH_MAX], contents[128];

	fixture->copy_calls++;
	if (fixture->fail_copy) {
		join(destination_file, sizeof(destination_file), stage_path,
		     "partial.txt");
		write_text(destination_file, "partial tree");
		return EIO;
	}
	char nested_directory[PATH_MAX], nested_file[PATH_MAX];
	char symlink_path[PATH_MAX];

	join(source_file, sizeof(source_file), source, "payload.txt");
	read_text(source_file, contents, sizeof(contents));
	join(destination_file, sizeof(destination_file), stage_path,
	     "payload.txt");
	write_text(destination_file, contents);
	join(nested_directory, sizeof(nested_directory), stage_path, "nested");
	assert(mkdir(nested_directory, 0700) == 0);
	join(nested_file, sizeof(nested_file), nested_directory, "nested.txt");
	write_text(nested_file, "nested payload\\n");
	join(symlink_path, sizeof(symlink_path), stage_path, "payload.link");
	assert(symlink(source_file, symlink_path) == 0);
	if (fixture->include_fifo) {
		join(destination_file, sizeof(destination_file), stage_path,
		     "special.fifo");
		if (mkfifo(destination_file, 0600) != 0)
			return errno ? errno : EIO;
	}
	return 0;
}

static int
fixture_prepare_stage(void *context, const char *source,
		       const char *stage_path)
{
	struct stat source_stat, stage_stat;

	(void)context;
	if (lstat(source, &source_stat) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(source_stat.st_mode) || !S_ISDIR(source_stat.st_mode))
		return ENOTDIR;
	if (lstat(stage_path, &stage_stat) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(stage_stat.st_mode) || !S_ISDIR(stage_stat.st_mode))
		return ENOTDIR;
	if (chmod(stage_path, source_stat.st_mode & 07777) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
fixture_validate_stage(void *context, const char *stage_path)
{
	struct stat st;

	(void)context;
	if (lstat(stage_path, &st) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(st.st_mode) || !S_ISDIR(st.st_mode))
		return ENOTDIR;
	return 0;
}

static int
fixture_sync_stage(void *context, const char *stage_path)
{
	struct fixture *fixture = (struct fixture *)context;

	fixture->sync_calls++;
	if (xupnpd_config_directory_sync_tree(stage_path) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
fixture_publish_stage(void *context, char *stage_path,
		      const char *destination)
{
	struct fixture *fixture = (struct fixture *)context;
	struct stat st;

	fixture->publish_calls++;
	if (fixture->fail_publish)
		return fixture->fail_publish;
	if (lstat(destination, &st) == 0)
		return EEXIST;
	if (errno != ENOENT)
		return errno ? errno : EIO;
	if (rename(stage_path, destination) != 0)
		return errno ? errno : EIO;
	stage_path[0] = '\0';
	if (fixture->fail_publish_after_rename)
		return fixture->fail_publish_after_rename;
	return 0;
}

static int
fixture_discard_stage(void *context, const char *stage_path)
{
	struct fixture *fixture = (struct fixture *)context;
	char file_path[PATH_MAX];

	fixture->cleanup_calls++;
	if (fixture->fail_cleanup)
		return fixture->fail_cleanup;
	join(file_path, sizeof(file_path), stage_path, "special.fifo");
	if (unlink(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	join(file_path, sizeof(file_path), stage_path, "payload.link");
	if (unlink(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	join(file_path, sizeof(file_path), stage_path, "nested/nested.txt");
	if (unlink(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	join(file_path, sizeof(file_path), stage_path, "nested");
	if (rmdir(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	join(file_path, sizeof(file_path), stage_path, "partial.txt");
	if (unlink(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	join(file_path, sizeof(file_path), stage_path, "payload.txt");
	if (unlink(file_path) != 0 && errno != ENOENT)
		return errno ? errno : EIO;
	if (rmdir(stage_path) != 0)
		return errno ? errno : EIO;
	return 0;
}

static const struct xupnpd_config_directory_copy_ops fixture_ops = {
	fixture_create_stage,
	fixture_copy_into_stage,
	fixture_prepare_stage,
	fixture_validate_stage,
	fixture_sync_stage,
	fixture_publish_stage,
	fixture_discard_stage
};

static int
copy_fixture(struct fixture *fixture, int *cleanup_status)
{
	char stage[PATH_MAX];

	stage[0] = '\0';
	return xupnpd_config_directory_copy_publish_with_ops(
		fixture->source, fixture->destination, &fixture_ops, fixture,
		stage, sizeof(stage), cleanup_status);
}

static void
fixture_finish(struct fixture *fixture)
{
	char path[PATH_MAX];

	if (fixture->stage[0] && !path_absent(fixture->stage)) {
		join(path, sizeof(path), fixture->stage, "special.fifo");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->stage, "payload.link");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->stage, "nested/nested.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->stage, "nested");
		if (rmdir(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->stage, "partial.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->stage, "payload.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		assert(rmdir(fixture->stage) == 0);
	}
	if (!path_absent(fixture->destination)) {
		join(path, sizeof(path), fixture->destination, "special.fifo");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "payload.link");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "nested/nested.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "nested");
		if (rmdir(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "payload.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "partial.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		join(path, sizeof(path), fixture->destination, "sentinel.txt");
		if (unlink(path) != 0 && errno != ENOENT)
			assert(0);
		assert(rmdir(fixture->destination) == 0);
	}
	join(path, sizeof(path), fixture->source, "payload.txt");
	assert(unlink(path) == 0);
	assert(rmdir(fixture->source) == 0);
	assert(rmdir(fixture->root) == 0);
}

static void
test_partial_copy_is_never_published_and_is_discarded(void)
{
	struct fixture fixture;
	int cleanup_status = -1;

	fixture_init(&fixture);
	fixture.fail_copy = 1;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EIO);
	assert(errno == EIO);
	assert(cleanup_status == 0);
	assert(fixture.copy_calls == 1);
	assert(fixture.publish_calls == 0);
	assert(fixture.cleanup_calls == 1);
	assert(path_absent(fixture.destination));
	assert(path_absent(fixture.stage));
	fixture_finish(&fixture);
}

static void
test_complete_copy_is_published_with_source_directory_mode(void)
{
	struct fixture fixture;
	char payload[PATH_MAX], contents[128];
	struct stat st;
	int cleanup_status = -1;

	fixture_init(&fixture);
	assert(copy_fixture(&fixture, &cleanup_status) == 0);
	assert(cleanup_status == 0);
	assert(fixture.copy_calls == 1);
	assert(fixture.sync_calls == 1);
	assert(xupnpd_test_fsync_calls == 4U);
	assert(fixture.publish_calls == 1);
	assert(fixture.cleanup_calls == 0);
	assert(path_absent(fixture.stage));
	assert(lstat(fixture.destination, &st) == 0);
	assert(S_ISDIR(st.st_mode));
	assert((st.st_mode & 07777) == 0750);
	join(payload, sizeof(payload), fixture.destination, "payload.txt");
	read_text(payload, contents, sizeof(contents));
	assert(strcmp(contents, "complete payload\n") == 0);
	fixture_finish(&fixture);
}

static void
test_parent_directory_sync_failure_keeps_visible_directory(void)
{
	struct fixture fixture;
	char payload[PATH_MAX], contents[128];
	int cleanup_status = -1;

	fixture_init(&fixture);
	fixture.fail_publish_after_rename = EIO;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EIO);
	assert(errno == EIO);
	assert(cleanup_status == 0);
	assert(fixture.copy_calls == 1);
	assert(fixture.publish_calls == 1);
	assert(fixture.cleanup_calls == 0);
	assert(path_absent(fixture.stage));
	assert(!path_absent(fixture.destination));
	join(payload, sizeof(payload), fixture.destination, "payload.txt");
	read_text(payload, contents, sizeof(contents));
	assert(strcmp(contents, "complete payload\n") == 0);
	fixture_finish(&fixture);
}

static void
test_stage_sync_failure_is_never_published_and_is_discarded(void)
{
	struct fixture fixture;
	int cleanup_status = -1;

	fixture_init(&fixture);
	/* Two regular files and two directories are synced; fail the last fsync. */
	xupnpd_test_fsync_fail_call = 4U;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EIO);
	assert(errno == EIO);
	assert(cleanup_status == 0);
	assert(xupnpd_test_fsync_calls == 4U);
	assert(fixture.copy_calls == 1);
	assert(fixture.sync_calls == 1);
	assert(fixture.publish_calls == 0);
	assert(fixture.cleanup_calls == 1);
	assert(path_absent(fixture.destination));
	assert(path_absent(fixture.stage));
	fixture_finish(&fixture);
}


static void
test_transient_eintr_is_retried_for_tree_walk_calls(void)
{
	static const enum xupnpd_test_interrupt_operation operations[] = {
		XUPNPD_TEST_INTERRUPT_OPENAT,
		XUPNPD_TEST_INTERRUPT_FSTATAT,
		XUPNPD_TEST_INTERRUPT_FSTAT,
		XUPNPD_TEST_INTERRUPT_READDIR
	};
	unsigned int index;

	for (index = 0; index < sizeof(operations) / sizeof(operations[0]);
	     ++index) {
		struct fixture fixture;
		int cleanup_status = -1;

		fixture_init(&fixture);
		xupnpd_test_interrupt_operation = operations[index];
		xupnpd_test_interruptions_remaining = 1U;
		assert(copy_fixture(&fixture, &cleanup_status) == 0);
		assert(cleanup_status == 0);
		assert(xupnpd_test_injected_interruptions == 1U);
		assert(xupnpd_test_interruptions_remaining == 0U);
		assert(fixture.sync_calls == 1U);
		assert(fixture.publish_calls == 1U);
		fixture_finish(&fixture);
	}
}

static void
test_persistent_fstatat_eintr_is_bounded_and_never_publishes(void)
{
	struct fixture fixture;
	int cleanup_status = -1;

	fixture_init(&fixture);
	xupnpd_test_interrupt_operation = XUPNPD_TEST_INTERRUPT_FSTATAT;
	xupnpd_test_interruptions_remaining =
		XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES + 3U;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EINTR);
	assert(errno == EINTR);
	assert(cleanup_status == 0);
	assert(xupnpd_test_injected_interruptions ==
	       XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES + 1U);
	assert(fixture.sync_calls == 1U);
	assert(fixture.publish_calls == 0U);
	assert(fixture.cleanup_calls == 1U);
	assert(path_absent(fixture.destination));
	assert(path_absent(fixture.stage));
	fixture_finish(&fixture);
}

static void
test_special_file_is_never_published_and_stage_is_discarded(void)
{
	struct fixture fixture;
	int cleanup_status = -1;

	fixture_init(&fixture);
	fixture.include_fifo = 1;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EINVAL);
	assert(errno == EINVAL);
	assert(cleanup_status == 0);
	assert(fixture.copy_calls == 1);
	assert(fixture.sync_calls == 1);
	assert(fixture.publish_calls == 0);
	assert(fixture.cleanup_calls == 1);
	assert(path_absent(fixture.destination));
	assert(path_absent(fixture.stage));
	fixture_finish(&fixture);
}

static void
test_existing_destination_is_not_replaced(void)
{
	struct fixture fixture;
	char sentinel[PATH_MAX], contents[128];
	int cleanup_status = -1;

	fixture_init(&fixture);
	assert(mkdir(fixture.destination, 0700) == 0);
	join(sentinel, sizeof(sentinel), fixture.destination, "sentinel.txt");
	write_text(sentinel, "keep existing tree");
	assert(copy_fixture(&fixture, &cleanup_status) == EEXIST);
	assert(errno == EEXIST);
	assert(cleanup_status == 0);
	assert(path_absent(fixture.stage));
	read_text(sentinel, contents, sizeof(contents));
	assert(strcmp(contents, "keep existing tree") == 0);
	fixture_finish(&fixture);
}

static void
test_cleanup_failure_does_not_mask_copy_failure(void)
{
	struct fixture fixture;
	int cleanup_status = 0;

	fixture_init(&fixture);
	fixture.fail_copy = 1;
	fixture.fail_cleanup = EACCES;
	errno = 0;
	assert(copy_fixture(&fixture, &cleanup_status) == EIO);
	assert(errno == EIO);
	assert(cleanup_status == EACCES);
	assert(!path_absent(fixture.stage));
	fixture_finish(&fixture);
}

static void
test_invalid_arguments_fail_closed(void)
{
	int cleanup_status = 0;
	char stage[8];

	assert(xupnpd_config_directory_copy_publish_with_ops(
		NULL, "/tmp/destination", &fixture_ops, NULL,
		stage, sizeof(stage), &cleanup_status) == EINVAL);
	assert(cleanup_status == 0);
	assert(xupnpd_config_directory_copy_publish_with_ops(
		"/tmp/source", "/tmp/destination", NULL, NULL,
		stage, sizeof(stage), &cleanup_status) == EINVAL);
}

static void
test_system_wait_status_is_normalized_to_errno_domain(void)
{
	static const int child_wait_statuses[] = { 256, 32512, 9 };
	unsigned int index;

	assert(rc_service_system_command_status(0, 0) == 0);
	for (index = 0; index < sizeof(child_wait_statuses) /
				 sizeof(child_wait_statuses[0]); ++index)
		assert(rc_service_system_command_status(child_wait_statuses[index], 0) == EIO);

	assert(rc_service_system_command_status(-1, ENOENT) == ENOENT);
	assert(rc_service_system_command_status(-1, 0) == EIO);
}


int
main(void)
{
	test_partial_copy_is_never_published_and_is_discarded();
	test_complete_copy_is_published_with_source_directory_mode();
	test_stage_sync_failure_is_never_published_and_is_discarded();
	test_transient_eintr_is_retried_for_tree_walk_calls();
	test_persistent_fstatat_eintr_is_bounded_and_never_publishes();
	test_parent_directory_sync_failure_keeps_visible_directory();
	test_special_file_is_never_published_and_stage_is_discarded();
	test_existing_destination_is_not_replaced();
	test_cleanup_failure_does_not_mask_copy_failure();
	test_invalid_arguments_fail_closed();
	test_system_wait_status_is_normalized_to_errno_domain();
	puts("XUPnPD staged directory-copy/publish policy regression: PASS");
	return 0;
}
