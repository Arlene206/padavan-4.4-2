#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#include "miniupnpd_lease_file_policy.h"

static void
test_single_line_description(void)
{
	char record[128];
	const char description[] = "camera\nTCP:9999:192.168.1.2:22:0:injected\rdisplay";
	const char *newline;
	int length;

	length = miniupnpd_lease_record_format(record, sizeof(record), "TCP",
	                                       1234, "192.168.1.10", 8080,
	                                       1700000000U, description);
	assert(length > 0 && (size_t)length == strlen(record));
	newline = strchr(record, '\n');
	assert(newline != NULL && newline == record + length - 1);
	assert(strchr(newline + 1, '\n') == NULL);
	assert(strchr(record, '\r') == NULL);
	assert(strstr(record, ":camera TCP:9999:192.168.1.2:22:0:injected display\n") != NULL);
}

static void
test_description_is_bounded(void)
{
	char record[128];
	char description[256];
	const char *last_colon;
	size_t i;
	int length;

	for (i = 0; i < sizeof(description) - 1; ++i)
		description[i] = 'x';
	description[sizeof(description) - 1] = '\0';

	length = miniupnpd_lease_record_format(record, sizeof(record), "UDPLITE",
	                                       65535, "255.255.255.255", 65535,
	                                       4294967295U, description);
	assert(length > 0 && length < (int)sizeof(record));
	last_colon = strrchr(record, ':');
	assert(last_colon != NULL);
	assert(strlen(last_colon + 1) == MINIUPNPD_LEASE_RECORD_DESCRIPTION_MAX + 1);
	assert(record[length - 1] == '\n');
}

static void
test_invalid_output_buffer(void)
{
	char buffer[8] = "stale";

	errno = 0;
	assert(miniupnpd_lease_record_format(buffer, sizeof(buffer), "TCP", 1,
	                                     "192.168.1.1", 1, 0, "x") == -1);
	assert(errno == ENOSPC);
	assert(buffer[0] == '\0');
	errno = 0;
	assert(miniupnpd_lease_record_format(buffer, 0, "TCP", 1,
	                                     "192.168.1.1", 1, 0, "x") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_lease_record_format(NULL, sizeof(buffer), "TCP", 1,
	                                     "192.168.1.1", 1, 0, "x") == -1);
	assert(errno == EINVAL);
}

static void
test_exact_record_key_matching(void)
{
	const char *key = "TCP:1234";
	const char *matching = "TCP:1234:192.168.1.2:80:0:camera\n";
	const char *longer_port = "TCP:12345:192.168.1.2:80:0:camera\n";
	const char *different_protocol = "UDP:1234:192.168.1.2:80:0:camera\n";
	const char *missing_separator = "TCP:1234x:192.168.1.2:80:0:camera\n";
	const char *short_record = "TCP:123";

	assert(miniupnpd_lease_record_key_matches(
		matching, strlen(matching), key, strlen(key)) == 1);
	assert(miniupnpd_lease_record_key_matches(
		longer_port, strlen(longer_port), key, strlen(key)) == 0);
	assert(miniupnpd_lease_record_key_matches(
		different_protocol, strlen(different_protocol), key, strlen(key)) == 0);
	assert(miniupnpd_lease_record_key_matches(
		missing_separator, strlen(missing_separator), key, strlen(key)) == 0);
	assert(miniupnpd_lease_record_key_matches(
		short_record, strlen(short_record), key, strlen(key)) == 0);
	assert(miniupnpd_lease_record_key_matches(NULL, 0, key, strlen(key)) == 0);
}

static int simulated_write_calls;

static ssize_t
partial_then_enospc_write(int fd, const void *buffer, size_t length)
{
	if (simulated_write_calls++ == 0 && length > 3)
		return write(fd, buffer, 3);
	errno = ENOSPC;
	return -1;
}

static void
test_lease_append_rolls_back_partial_write(void)
{
	char path[] = "/tmp/miniupnpd-lease-append-XXXXXX";
	const char original[] = "old-record\n";
	const char appended[] = "new-record\n";
	char actual[64];
	struct miniupnpd_lease_append_ops failing_ops = {
		lseek, partial_then_enospc_write, ftruncate, fsync
	};
	struct miniupnpd_lease_append_ops working_ops = {
		lseek, write, ftruncate, fsync
	};
	int fd;
	int rollback_failed = 0;
	ssize_t length;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(write(fd, original, sizeof(original) - 1) ==
	       (ssize_t)(sizeof(original) - 1));

	simulated_write_calls = 0;
	errno = 0;
	assert(miniupnpd_lease_append_transaction(
		fd, appended, sizeof(appended) - 1, &failing_ops,
		&rollback_failed) == -1);
	assert(errno == ENOSPC);
	assert(rollback_failed == 0);

	assert(lseek(fd, 0, SEEK_SET) == 0);
	length = read(fd, actual, sizeof(actual));
	assert(length == (ssize_t)(sizeof(original) - 1));
	assert(memcmp(actual, original, sizeof(original) - 1) == 0);

	rollback_failed = 0;
	assert(miniupnpd_lease_append_transaction(
		fd, appended, sizeof(appended) - 1, &working_ops,
		&rollback_failed) == 0);
	assert(rollback_failed == 0);
	assert(lseek(fd, 0, SEEK_SET) == 0);
	length = read(fd, actual, sizeof(actual));
	assert(length == (ssize_t)((sizeof(original) - 1) +
	                            (sizeof(appended) - 1)));
	assert(memcmp(actual, original, sizeof(original) - 1) == 0);
	assert(memcmp(actual + sizeof(original) - 1, appended,
	              sizeof(appended) - 1) == 0);

	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}


static void
read_stream(FILE *stream, char *buffer, size_t capacity)
{
	size_t length;

	assert(stream != NULL);
	assert(capacity > 0);
	assert(fflush(stream) == 0);
	rewind(stream);
	length = fread(buffer, 1, capacity - 1, stream);
	assert(!ferror(stream));
	buffer[length] = '\0';
}

static void
test_atomic_rewrite_replaces_all_matching_keys(void)
{
	static const char input[] =
		"TCP:1234:192.168.1.2:80:10:old-one\n"
		"UDP:1234:192.168.1.3:81:20:udp\n"
		"TCP:12345:192.168.1.4:82:30:longer-port\n"
		"TCP:1234:192.168.1.5:83:40:old-two\n";
	static const char replacement[] =
		"TCP:1234:192.168.1.9:8080:99:new-record\n";
	static const char expected[] =
		"UDP:1234:192.168.1.3:81:20:udp\n"
		"TCP:12345:192.168.1.4:82:30:longer-port\n"
		"TCP:1234:192.168.1.9:8080:99:new-record\n";
	FILE *source;
	FILE *destination;
	char output[512];

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fwrite(input, 1, sizeof(input) - 1, source) == sizeof(input) - 1);
	rewind(source);
	assert(miniupnpd_lease_file_rewrite(
		source, destination, "TCP:1234", 8,
		replacement, sizeof(replacement) - 1) == 0);
	read_stream(destination, output, sizeof(output));
	assert(strcmp(output, expected) == 0);
	assert(fclose(source) == 0);
	assert(fclose(destination) == 0);
}

static void
test_atomic_rewrite_remove_preserves_other_keys(void)
{
	static const char input[] =
		"TCP:1234:192.168.1.2:80:10:camera\n"
		"UDP:1234:192.168.1.3:81:20:other\n";
	FILE *source;
	FILE *destination;
	char output[256];

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fwrite(input, 1, sizeof(input) - 1, source) == sizeof(input) - 1);
	rewind(source);
	assert(miniupnpd_lease_file_rewrite(
		source, destination, "TCP:1234", 8, NULL, 0) == 0);
	read_stream(destination, output, sizeof(output));
	assert(strcmp(output, "UDP:1234:192.168.1.3:81:20:other\n") == 0);
	assert(fclose(source) == 0);
	assert(fclose(destination) == 0);
}

static void
test_atomic_rewrite_creates_missing_file_content(void)
{
	static const char replacement[] =
		"UDP:4321:192.168.1.7:443:0:router\n";
	FILE *destination;
	char output[128];

	destination = tmpfile();
	assert(destination != NULL);
	assert(miniupnpd_lease_file_rewrite(
		NULL, destination, "UDP:4321", 8,
		replacement, sizeof(replacement) - 1) == 0);
	read_stream(destination, output, sizeof(output));
	assert(strcmp(output, replacement) == 0);
	assert(fclose(destination) == 0);
}

static void
test_atomic_rewrite_rejects_invalid_arguments(void)
{
	FILE *destination;

	destination = tmpfile();
	assert(destination != NULL);
	errno = 0;
	assert(miniupnpd_lease_file_rewrite(
		NULL, destination, NULL, 0, NULL, 0) == -1);
	assert(errno == EINVAL);
	assert(fclose(destination) == 0);
}

static void
test_atomic_rewrite_rejects_embedded_nul_records(void)
{
	static const char valid[] =
		"UDP:2345:192.168.1.3:81:20:preserved\n";
	static const char malformed[] =
		"UDP:3456:192.168.1.4:82:30:visible\0hidden-suffix\n";
	FILE *source;
	FILE *destination;
	char output[256];

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fwrite(valid, 1, sizeof(valid) - 1, source) == sizeof(valid) - 1);
	assert(fwrite(malformed, 1, sizeof(malformed) - 1, source) ==
	       sizeof(malformed) - 1);
	rewind(source);
	errno = 0;
	assert(miniupnpd_lease_file_rewrite(
		source, destination, "TCP:1234", 8, NULL, 0) == -1);
	assert(errno == EILSEQ);
	read_stream(destination, output, sizeof(output));
	assert(strcmp(output, valid) == 0);
	assert(fclose(source) == 0);
	assert(fclose(destination) == 0);
}


static void
test_atomic_rewrite_rejects_overlong_records(void)
{
	FILE *source;
	FILE *destination;
	char record[700];
	char output[32];
	size_t length;

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	memcpy(record, "TCP:1234:", 9);
	memset(record + 9, 'x', sizeof(record) - 10);
	record[sizeof(record) - 1] = '\n';
	assert(fwrite(record, 1, sizeof(record), source) == sizeof(record));
	rewind(source);
	errno = 0;
	assert(miniupnpd_lease_file_rewrite(
		source, destination, "TCP:1234", 8, NULL, 0) == -1);
	assert(errno == EOVERFLOW);
	assert(fflush(destination) == 0);
	rewind(destination);
	length = fread(output, 1, sizeof(output), destination);
	assert(length == 0);
	assert(!ferror(destination));
	assert(fclose(source) == 0);
	assert(fclose(destination) == 0);
}



static void
read_path_contents(const char *path, char *buffer, size_t capacity)
{
	FILE *stream;
	size_t length;
	int extra;

	assert(path != NULL);
	assert(buffer != NULL && capacity > 0);
	stream = fopen(path, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, capacity - 1, stream);
	assert(!ferror(stream));
	extra = fgetc(stream);
	assert(extra == EOF);
	buffer[length] = '\0';
	assert(fclose(stream) == 0);
}

static void
test_lease_replay_stage_abort_preserves_original(void)
{
	char directory[] = "/tmp/miniupnpd-lease-stage-XXXXXX";
	char lease_path[256];
	char staging_path[256];
	char missing_target[256];
	char actual[128];
	const char original[] = "TCP:1234:192.168.1.2:80:0:old\n";
	const char replacement[] = "UDP:2345:192.168.1.3:81:0:new\n";
	char *created_directory;
	int fd;
	int length;

	created_directory = mkdtemp(directory);
	assert(created_directory != NULL);
	length = snprintf(lease_path, sizeof(lease_path), "%s/leases", directory);
	assert(length > 0 && (size_t)length < sizeof(lease_path));
	length = snprintf(missing_target, sizeof(missing_target),
	                  "%s/missing/leases", directory);
	assert(length > 0 && (size_t)length < sizeof(missing_target));
	fd = open(lease_path, O_WRONLY | O_CREAT | O_EXCL, 0644);
	assert(fd >= 0);
	assert(write(fd, original, sizeof(original) - 1) ==
	       (ssize_t)(sizeof(original) - 1));
	assert(close(fd) == 0);

	fd = miniupnpd_lease_replay_stage_create(
		lease_path, staging_path, sizeof(staging_path));
	assert(fd >= 0);
	assert(write(fd, replacement, sizeof(replacement) - 1) ==
	       (ssize_t)(sizeof(replacement) - 1));
	assert(miniupnpd_lease_replay_stage_discard(staging_path, fd) == 0);
	read_path_contents(lease_path, actual, sizeof(actual));
	assert(strcmp(actual, original) == 0);

	fd = miniupnpd_lease_replay_stage_create(
		lease_path, staging_path, sizeof(staging_path));
	assert(fd >= 0);
	assert(write(fd, replacement, sizeof(replacement) - 1) ==
	       (ssize_t)(sizeof(replacement) - 1));
	assert(miniupnpd_lease_replay_stage_publish(
		staging_path, lease_path, fd) == 0);
	read_path_contents(lease_path, actual, sizeof(actual));
	assert(strcmp(actual, replacement) == 0);

	fd = miniupnpd_lease_replay_stage_create(
		lease_path, staging_path, sizeof(staging_path));
	assert(fd >= 0);
	assert(write(fd, original, sizeof(original) - 1) ==
	       (ssize_t)(sizeof(original) - 1));
	errno = 0;
	assert(miniupnpd_lease_replay_stage_publish(
		staging_path, missing_target, fd) == -1);
	assert(errno == ENOENT);
	assert(access(staging_path, F_OK) == -1 && errno == ENOENT);
	read_path_contents(lease_path, actual, sizeof(actual));
	assert(strcmp(actual, replacement) == 0);

	assert(unlink(lease_path) == 0);
	assert(rmdir(directory) == 0);
}

static void
test_lease_replay_stage_rejects_invalid_paths(void)
{
	char staging_path[32];
	char too_small[8];

	errno = 0;
	assert(miniupnpd_lease_replay_stage_create(
		NULL, staging_path, sizeof(staging_path)) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(miniupnpd_lease_replay_stage_create(
		"abc", too_small, sizeof(too_small)) == -1);
	assert(errno == ENAMETOOLONG);
}


static void
test_active_lease_path_prefers_replay_snapshot(void)
{
	const char *persistent = "/var/run/miniupnpd.leases";
	const char *staging = "/var/run/miniupnpd.leasesXXXXXX";

	assert(strcmp(miniupnpd_lease_active_path(persistent, staging),
	              staging) == 0);
	assert(strcmp(miniupnpd_lease_active_path(persistent, NULL),
	              persistent) == 0);
	assert(strcmp(miniupnpd_lease_active_path(NULL, staging),
	              staging) == 0);
	assert(miniupnpd_lease_active_path(NULL, NULL) == NULL);
}


static void
test_lease_replay_publish_syncs_rewritten_stage_path(void)
{
	char directory[] = "/tmp/miniupnpd-lease-publish-XXXXXX";
	char lease_path[256];
	char staging_path[256];
	char replacement_path[300];
	char actual[128];
	const char replacement[] = "UDP:2345:192.168.1.3:81:0:replacement\n";
	char *created_directory;
	int stage_fd;
	int replacement_fd;
	int length;

	created_directory = mkdtemp(directory);
	assert(created_directory != NULL);
	length = snprintf(lease_path, sizeof(lease_path), "%s/leases", directory);
	assert(length > 0 && (size_t)length < sizeof(lease_path));
	stage_fd = miniupnpd_lease_replay_stage_create(
		lease_path, staging_path, sizeof(staging_path));
	assert(stage_fd >= 0);

	length = snprintf(replacement_path, sizeof(replacement_path),
	                  "%s.next", staging_path);
	assert(length > 0 && (size_t)length < sizeof(replacement_path));
	replacement_fd = open(replacement_path, O_WRONLY | O_CREAT | O_EXCL, 0644);
	assert(replacement_fd >= 0);
	assert(write(replacement_fd, replacement, sizeof(replacement) - 1) ==
	       (ssize_t)(sizeof(replacement) - 1));
	assert(fsync(replacement_fd) == 0);
	assert(close(replacement_fd) == 0);
	/* Simulate lease_file_rewrite_entry() replacing the staged pathname. */
	assert(rename(replacement_path, staging_path) == 0);

	assert(miniupnpd_lease_replay_stage_publish(
		staging_path, lease_path, stage_fd) == 0);
	read_path_contents(lease_path, actual, sizeof(actual));
	assert(strcmp(actual, replacement) == 0);

	assert(unlink(lease_path) == 0);
	assert(rmdir(directory) == 0);
}


static void
test_lease_replay_aborts_only_on_backend_failure(void)
{
	assert(miniupnpd_lease_replay_should_abort(-1));
	assert(!miniupnpd_lease_replay_should_abort(0));
	assert(!miniupnpd_lease_replay_should_abort(-2));
	assert(!miniupnpd_lease_replay_should_abort(-3));
	assert(!miniupnpd_lease_replay_should_abort(-4));
}

int
main(void)
{
	test_active_lease_path_prefers_replay_snapshot();
	test_single_line_description();
	test_description_is_bounded();
	test_invalid_output_buffer();
	test_exact_record_key_matching();
	test_atomic_rewrite_replaces_all_matching_keys();
	test_atomic_rewrite_remove_preserves_other_keys();
	test_atomic_rewrite_creates_missing_file_content();
	test_atomic_rewrite_rejects_invalid_arguments();
	test_atomic_rewrite_rejects_embedded_nul_records();
	test_atomic_rewrite_rejects_overlong_records();
	test_lease_append_rolls_back_partial_write();
	test_lease_replay_stage_abort_preserves_original();
	test_lease_replay_publish_syncs_rewritten_stage_path();
	test_lease_replay_stage_rejects_invalid_paths();
	test_lease_replay_aborts_only_on_backend_failure();
	puts("MiniUPnP lease-file record serialization policy: PASS");
	return 0;
}
