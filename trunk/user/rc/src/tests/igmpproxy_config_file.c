#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

static int config_test_fsync(int fd);
static int config_test_unlink(const char *path);
static int config_test_mkstemp(char *path);
static const char *config_test_mkstemp_failure_path;
static int config_test_mkstemp_fail;
static unsigned int config_test_unlink_calls;
static unsigned int config_test_unlink_eintr_remaining;
static int config_test_unlink_error;
#define CONFIG_FILE_SYNC_FSYNC(fd) config_test_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINK(path) config_test_unlink(path)
#define IGMPPROXY_CONFIG_MKSTEMP(path) config_test_mkstemp(path)

static int
config_test_mkstemp(char *path)
{
	if (config_test_mkstemp_fail) {
		assert(config_test_mkstemp_failure_path != NULL);
		strcpy(path, config_test_mkstemp_failure_path);
		config_test_mkstemp_fail = 0;
		errno = EEXIST;
		return -1;
	}
	return mkstemp(path);
}

#include "igmpproxy_config_file.h"
static unsigned int config_test_fsync_calls;
static unsigned int config_test_fsync_eintr_remaining;
static int config_test_fsync_always_eintr;

static int
config_test_fsync(int fd)
{
	++config_test_fsync_calls;
	if (config_test_fsync_always_eintr ||
	    config_test_fsync_eintr_remaining > 0U) {
		if (config_test_fsync_eintr_remaining > 0U)
			--config_test_fsync_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

static int
config_test_unlink(const char *path)
{
	++config_test_unlink_calls;
	if (config_test_unlink_eintr_remaining > 0U) {
		--config_test_unlink_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (config_test_unlink_error != 0) {
		errno = config_test_unlink_error;
		return -1;
	}
	return unlink(path);
}


static void
write_file(const char *path, const char *contents)
{
	FILE *stream = fopen(path, "w");
	size_t length = strlen(contents);

	assert(stream != NULL);
	assert(fwrite(contents, 1, length, stream) == length);
	assert(fclose(stream) == 0);
}

static void
assert_file_equals(const char *path, const char *expected)
{
	char buffer[2048];
	FILE *stream;
	size_t length;

	stream = fopen(path, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(feof(stream));
	buffer[length] = '\0';
	assert(fclose(stream) == 0);
	assert(strcmp(buffer, expected) == 0);
}

static void
assert_no_temporary_files(const char *directory, const char *prefix)
{
	DIR *stream;
	struct dirent *entry;
	size_t prefix_length = strlen(prefix);

	stream = opendir(directory);
	assert(stream != NULL);
	while ((entry = readdir(stream)) != NULL)
		assert(strncmp(entry->d_name, prefix, prefix_length) != 0);
	assert(closedir(stream) == 0);
}

static int
test_publish_config(const char *path,
		    const struct igmpproxy_config_values *values)
{
	char *retained_stage_path = NULL;
	int cleanup_status = 0;
	int status;

	status = igmpproxy_config_publish(path, values, &retained_stage_path,
					  &cleanup_status);
	assert(retained_stage_path == NULL);
	assert(cleanup_status == 0);
	return status;
}

int
main(void)
{
	char directory_template[] = "/tmp/igmpproxy-config.XXXXXX";
	char *directory;
	char config_path[512];
	char collision_path[512];
	char missing_path[512];
	char directory_path[512];
	char linked_parent[512];
	char linked_path[512];
	struct igmpproxy_config_values values;
	struct stat st;
	struct rlimit saved_limit;
	struct rlimit constrained_limit;
	void (*old_sigxfsz)(int);
	int status;
	unsigned int i;
	static const char *const invalid_altnets[] = {
		"bad", "192.0.2.256/24", "256.0.2.1/24",
		"192.0.2.1/33", "192.0.2/24", "192.0.2.1",
		"192.0.2.1/24/8", "192.0.2.1/",
		"010.0.0.0/8", "192.168.001.1/24",
		"255.255.255.255/32"
	};

	directory = mkdtemp(directory_template);
	assert(directory != NULL);
	assert(snprintf(config_path, sizeof(config_path), "%s/igmpproxy.conf",
			directory) > 0);
	assert(snprintf(collision_path, sizeof(collision_path),
			"%s/mkstemp-collision", directory) > 0);
	assert(snprintf(missing_path, sizeof(missing_path),
			"%s/missing/igmpproxy.conf", directory) > 0);
	assert(snprintf(directory_path, sizeof(directory_path),
			"%s/target.conf", directory) > 0);

	values.upstream_interface = "eth0.2";
	values.altnet = "192.0.2.0/24";
	values.downstream_interface = "br0";
	values.quickleave = 1;
	status = test_publish_config(config_path, &values);
	assert(status == 0);

	/*
	 * A failed mkstemp() may mutate its template to a pre-existing pathname.
	 * Cleanup must not unlink a sentinel that this invocation never created.
	 */
	write_file(collision_path, "keep-mkstemp-collision-target\n");
	config_test_mkstemp_failure_path = collision_path;
	config_test_mkstemp_fail = 1;
	config_test_unlink_calls = 0U;
	errno = 0;
	status = test_publish_config(config_path, &values);
	assert(status == EEXIST);
	assert(errno == EEXIST);
	assert(config_test_mkstemp_fail == 0);
	assert(config_test_unlink_calls == 0U);
	assert_file_equals(collision_path, "keep-mkstemp-collision-target\n");
	assert_file_equals(config_path,
		"# automatically generated\n"
		"quickleave\n"
		"\n"
		"phyint eth0.2 upstream ratelimit 0  threshold 1\n"
		"\taltnet 192.0.2.0/24\n"
		"\nphyint br0 downstream ratelimit 0  threshold 1\n"
		"\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");
	config_test_mkstemp_failure_path = NULL;

	/* Two transient EINTRs recover; staged-file and parent fsync both run. */
	config_test_fsync_calls = 0U;
	config_test_fsync_eintr_remaining = 2U;
	status = test_publish_config(config_path, &values);
	assert(status == 0);
	assert(config_test_fsync_eintr_remaining == 0U);
	assert(config_test_fsync_calls == 4U);
	assert_file_equals(config_path,
		"# automatically generated\n"
		"quickleave\n"
		"\n"
		"phyint eth0.2 upstream ratelimit 0  threshold 1\n"
		"\taltnet 192.0.2.0/24\n"
		"\nphyint br0 downstream ratelimit 0  threshold 1\n"
		"\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	/* Persistent EINTR exhausts the shared budget before rename. */
	write_file(config_path, "last-good-after-fsync-interruption\n");
	config_test_fsync_calls = 0U;
	config_test_fsync_always_eintr = 1;
	status = test_publish_config(config_path, &values);
	config_test_fsync_always_eintr = 0;
	assert(status == EINTR);
	assert(config_test_fsync_calls == CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
	assert_file_equals(config_path, "last-good-after-fsync-interruption\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	/*
	 * A transient unlink EINTR is retried, then the failed stage is removed.
	 * The original fsync error and last-good live configuration are retained.
	 */
	write_file(config_path, "last-good-after-unlink-eintr\\n");
	config_test_fsync_always_eintr = 1;
	config_test_unlink_calls = 0U;
	config_test_unlink_eintr_remaining = 2U;
	config_test_unlink_error = 0;
	{
		char *retained_stage_path = NULL;
		int cleanup_status = -1;

		errno = 0;
		status = igmpproxy_config_publish(config_path, &values,
					  &retained_stage_path, &cleanup_status);
		assert(status == EINTR);
		assert(errno == EINTR);
		assert(cleanup_status == 0);
		assert(retained_stage_path == NULL);
		assert(config_test_unlink_calls == 3U);
	}
	config_test_fsync_always_eintr = 0;
	assert_file_equals(config_path, "last-good-after-unlink-eintr\\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	/*
	 * A persistent cleanup error must not mask the primary write/fsync
	 * failure. Return the still-existing stage path for caller recovery/logging.
	 */
	write_file(config_path, "last-good-after-unlink-failure\\n");
	config_test_fsync_always_eintr = 1;
	config_test_unlink_calls = 0U;
	config_test_unlink_eintr_remaining = 0U;
	config_test_unlink_error = EACCES;
	{
		char *retained_stage_path = NULL;
		int cleanup_status = 0;

		errno = 0;
		status = igmpproxy_config_publish(config_path, &values,
					  &retained_stage_path, &cleanup_status);
		assert(status == EINTR);
		assert(errno == EINTR);
		assert(cleanup_status == EACCES);
		assert(retained_stage_path != NULL);
		assert(strstr(retained_stage_path, "igmpproxy.conf.tmp.") != NULL);
		assert(access(retained_stage_path, F_OK) == 0);
		assert(config_test_unlink_calls == 1U);
		assert_file_equals(config_path, "last-good-after-unlink-failure\\n");

		config_test_unlink_error = 0;
		assert(igmpproxy_config_remove_staged(retained_stage_path) == 0);
		assert(retained_stage_path[0] == '\0');
		free(retained_stage_path);
	}
	config_test_fsync_always_eintr = 0;
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	/* Restore the known-good configuration for the directory barrier checks. */
	values.quickleave = 1;
	status = test_publish_config(config_path, &values);
	assert(status == 0);
	assert(config_file_sync_parent(config_path) == 0);
	errno = 0;
	assert(config_file_sync_parent(missing_path) != 0);
	assert(errno == ENOENT);
	assert(snprintf(linked_parent, sizeof(linked_parent),
			"%s/linked-parent", directory) > 0);
	assert(symlink(directory, linked_parent) == 0);
	assert(snprintf(linked_path, sizeof(linked_path),
			"%s/igmpproxy.conf", linked_parent) > 0);
	errno = 0;
	assert(config_file_sync_parent(linked_path) != 0);
	assert(unlink(linked_parent) == 0);
	assert_file_equals(config_path,
		"# automatically generated\n"
		"quickleave\n"
		"\n"
		"phyint eth0.2 upstream ratelimit 0  threshold 1\n"
		"\taltnet 192.0.2.0/24\n"
		"\nphyint br0 downstream ratelimit 0  threshold 1\n"
		"\n");
	assert(stat(config_path, &st) == 0);
	assert((st.st_mode & 0777) == 0600);
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	/* Preserve legacy default altnet and disabled quickleave output. */
	values.altnet = (char *)igmpproxy_config_altnet_or_default("");
	values.quickleave = 0;
	status = test_publish_config(config_path, &values);
	assert(status == 0);
	assert_file_equals(config_path,
		"# automatically generated\n"
		"\n"
		"phyint eth0.2 upstream ratelimit 0  threshold 1\n"
		"\taltnet 0.0.0.0/0\n"
		"\nphyint br0 downstream ratelimit 0  threshold 1\n"
		"\n");

	/* Empty settings keep the legacy default, but malformed short values
	 * must not silently widen the accepted multicast source network.
	 */
	assert(strcmp(igmpproxy_config_altnet_or_default(""),
		      "0.0.0.0/0") == 0);
	assert(strcmp(igmpproxy_config_altnet_or_default("bad"), "bad") == 0);
	assert(igmpproxy_config_altnet_token("0.0.0.0/0"));
	assert(igmpproxy_config_altnet_token("255.255.255.254/32"));
	assert(igmpproxy_config_altnet_token("192.168.1.1/24"));
	assert(igmpproxy_config_altnet_token("192.0.2.1/9"));
	write_file(config_path, "last-good-altnet-validation\n");
	for (i = 0; i < sizeof(invalid_altnets) / sizeof(invalid_altnets[0]); ++i) {
		values.altnet = (char *)invalid_altnets[i];
		assert(!igmpproxy_config_altnet_token(values.altnet));
		assert(test_publish_config(config_path, &values) == EINVAL);
		assert_file_equals(config_path, "last-good-altnet-validation\n");
	}
	values.altnet = "192.0.2.0/24";
	values.quickleave = 1;

	/* Reject line injection and leave the live configuration untouched. */
	write_file(config_path, "last-good-configuration\n");
	values.altnet = "192.0.2.0/24\nquickleave";
	assert(test_publish_config(config_path, &values) == EINVAL);
	assert_file_equals(config_path, "last-good-configuration\n");
	values.altnet = "192.0.2.0/24";
	values.quickleave = 1;

	/* Reject whitespace/comment token injection even without a newline. */
	write_file(config_path, "last-good-token-validation\n");
	values.altnet = "192.0.2.0/24 quickleave";
	assert(test_publish_config(config_path, &values) == EINVAL);
	assert_file_equals(config_path, "last-good-token-validation\n");
	values.altnet = "192.0.2.0/24";

	values.upstream_interface = "eth0.2 #comment";
	assert(test_publish_config(config_path, &values) == EINVAL);
	assert_file_equals(config_path, "last-good-token-validation\n");
	values.upstream_interface = "eth0.2";

	values.downstream_interface = "br0\tphyint";
	assert(test_publish_config(config_path, &values) == EINVAL);
	assert_file_equals(config_path, "last-good-token-validation\n");
	values.downstream_interface = "br0";
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");
	write_file(config_path, "last-good-configuration\n");

	/* Missing-parent and rename failures never replace the previous config. */
	status = test_publish_config(missing_path, &values);
	assert(status != 0);
	assert_file_equals(config_path, "last-good-configuration\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	assert(mkdir(directory_path, 0700) == 0);
	status = test_publish_config(directory_path, &values);
	assert(status != 0);
	assert(stat(directory_path, &st) == 0 && S_ISDIR(st.st_mode));
	assert_no_temporary_files(directory, "target.conf.tmp.");

	/* A small RLIMIT_FSIZE injects a buffered write/flush failure. */
	write_file(config_path, "last-good-after-write-failure\n");
	assert(getrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
	assert(saved_limit.rlim_max == RLIM_INFINITY || saved_limit.rlim_max >= 1);
	constrained_limit = saved_limit;
	constrained_limit.rlim_cur = 1;
	old_sigxfsz = signal(SIGXFSZ, SIG_IGN);
	assert(old_sigxfsz != SIG_ERR);
	assert(setrlimit(RLIMIT_FSIZE, &constrained_limit) == 0);
	status = test_publish_config(config_path, &values);
	assert(setrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
	assert(signal(SIGXFSZ, old_sigxfsz) != SIG_ERR);
	assert(status != 0);
	assert_file_equals(config_path, "last-good-after-write-failure\n");
	assert_no_temporary_files(directory, "igmpproxy.conf.tmp.");

	assert(unlink(config_path) == 0);
	assert(unlink(collision_path) == 0);
	assert(rmdir(directory_path) == 0);
	assert(rmdir(directory) == 0);
	puts("IGMP proxy atomic configuration publication: PASS");
	return 0;
}
