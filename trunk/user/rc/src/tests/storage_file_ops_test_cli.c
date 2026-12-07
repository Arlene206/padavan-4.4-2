#define _GNU_SOURCE 1
#define STORAGE_FILE_OPS_TEST 1
#include "storage_file_ops.h"

#include <dirent.h>
#include <stdio.h>

static int
storage_file_ops_test_count_names(const char *directory, const char *prefix)
{
	DIR *stream;
	struct dirent *entry;
	int count = 0;
	size_t prefix_length;

	if (!directory || !prefix)
		return -1;
	prefix_length = strlen(prefix);
	stream = opendir(directory);
	if (!stream)
		return -1;
	while ((entry = readdir(stream)) != NULL) {
		if (strncmp(entry->d_name, prefix, prefix_length) == 0)
			++count;
	}
	if (closedir(stream) != 0)
		return -1;
	return count;
}

static int
storage_file_ops_test_count_staging(int parent_fd)
{
	DIR *stream;
	struct dirent *entry;
	int duplicate;
	int count = 0;

	duplicate = fcntl(parent_fd, F_DUPFD_CLOEXEC, 10);
	if (duplicate < 0)
		return -1;
	stream = fdopendir(duplicate);
	if (!stream) {
		close(duplicate);
		return -1;
	}
	while ((entry = readdir(stream)) != NULL) {
		size_t length = strlen(entry->d_name);
		if (strncmp(entry->d_name, ".storage-file-",
			    sizeof(".storage-file-") - 1) == 0 &&
		    length >= sizeof(".tmp") - 1 &&
		    strcmp(entry->d_name + length - (sizeof(".tmp") - 1),
			   ".tmp") == 0)
			++count;
	}
	if (closedir(stream) != 0)
		return -1;
	return count;
}

static void
storage_file_ops_test_wait_for_markers(const char *directory,
				       const char *prefix, int failure_status)
{
	int attempt;
	for (attempt = 0; attempt < 30; ++attempt) {
		int count = storage_file_ops_test_count_names(directory, prefix);
		if (count >= 2)
			return;
		if (count < 0)
			_exit(failure_status);
		(void)sleep(1);
	}
	_exit(failure_status);
}

void
storage_file_ops_test_before_open(int parent_fd, const char *name)
{
	(void)parent_fd;
	(void)name;
}

void
storage_file_ops_test_before_publish(int parent_fd, const char *name)
{
	const char *barrier;
	const char *count_path;
	char marker[PATH_MAX];
	char count_text[32];
	int marker_fd;
	int count_fd;
	int count;
	int length;
	ssize_t written;

	if (!name || strcmp(name, "aria2.conf") != 0)
		return;
	barrier = getenv("STORAGE_TEST_CAT_BARRIER");
	if (!barrier || !barrier[0])
		return;
	length = snprintf(marker, sizeof(marker), "%s/entered.%ld",
			  barrier, (long)getpid());
	if (length < 0 || (size_t)length >= sizeof(marker))
		_exit(93);
	marker_fd = open(marker, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (marker_fd < 0 || close(marker_fd) != 0)
		_exit(93);

	storage_file_ops_test_wait_for_markers(barrier, "entered.", 91);
	count = storage_file_ops_test_count_staging(parent_fd);
	count_path = getenv("STORAGE_TEST_TEMP_COUNT");
	if (count < 0 || !count_path || !count_path[0])
		_exit(94);
	length = snprintf(count_text, sizeof(count_text), "%d\n", count);
	if (length < 0 || (size_t)length >= sizeof(count_text))
		_exit(94);
	count_fd = open(count_path, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (count_fd < 0)
		_exit(94);
	written = write(count_fd, count_text, (size_t)length);
	if (written != length || close(count_fd) != 0)
		_exit(94);

	length = snprintf(marker, sizeof(marker), "%s/checked.%ld",
			  barrier, (long)getpid());
	if (length < 0 || (size_t)length >= sizeof(marker))
		_exit(95);
	marker_fd = open(marker, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (marker_fd < 0 || close(marker_fd) != 0)
		_exit(95);
	storage_file_ops_test_wait_for_markers(barrier, "checked.", 92);
}

static int
storage_file_ops_test_fd(const char *text)
{
	if (!text || text[1] != '\0' || text[0] < '5' || text[0] > '9')
		return -1;
	return text[0] - '0';
}

static int
storage_file_ops_test_mode(const char *text, mode_t *mode)
{
	unsigned long parsed = 0;
	size_t length;
	size_t index;
	char *end;

	if (!text || !mode)
		return EINVAL;
	length = strlen(text);
	if (length == 0 || length > 4)
		return EINVAL;
	for (index = 0; index < length; ++index) {
		if (text[index] < '0' || text[index] > '7')
			return EINVAL;
	}
	errno = 0;
	parsed = strtoul(text, &end, 8);
	if (errno || !end || *end || parsed > 07777UL)
		return EINVAL;
	*mode = (mode_t)parsed;
	return 0;
}

static int
storage_file_ops_test_environment_status(const char *name)
{
	const char *value = getenv(name);
	char *end;
	long status;

	if (!value || !value[0])
		return 0;
	errno = 0;
	status = strtol(value, &end, 10);
	if (errno || !end || *end || status < 0 || status > 255)
		return 0;
	return (int)status;
}

static int
storage_file_ops_test_injected_status(const char *operation, const char *name)
{
	int status;

	if (!name || strcmp(name, "aria2.conf") != 0)
		return 0;
	if (strcmp(operation, "create") == 0) {
		/* The old fixture separated stream-write and final-publication
		 * failures. Preserve both cases around the applet's staged create. */
		status = storage_file_ops_test_environment_status("STORAGE_TEST_CAT_STATUS");
		if (status)
			return status;
		return storage_file_ops_test_environment_status("STORAGE_TEST_MV_STATUS");
	}
	if (strcmp(operation, "publish") == 0)
		return storage_file_ops_test_environment_status("STORAGE_TEST_MV_STATUS");
	return 0;
}

static int
storage_file_ops_test_trace_exec(const char *log_name, const char *owner_mode)
{
	const char *path = getenv("STORAGE_TEST_TRACE_FILE");
	char line[PATH_MAX + 96];
	int fd;
	int length;
	ssize_t written;

	if (!path || !path[0])
		return 0;
	length = snprintf(line, sizeof(line),
			  "storage-file-exec log=%s owner=%s\n",
			  log_name ? log_name : "(null)",
			  owner_mode ? owner_mode : "(null)");
	if (length < 0 || (size_t)length >= sizeof(line))
		return EOVERFLOW;
	fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
	if (fd < 0)
		return errno ? errno : EIO;
	written = write(fd, line, (size_t)length);
	if (close(fd) != 0 && written == length)
		return errno ? errno : EIO;
	return written == length ? 0 : (errno ? errno : EIO);
}

static void
storage_file_ops_test_trace_exists(int parent_fd, const char *name,
				   int status, int saved_errno)
{
	const char *trace_path = getenv("STORAGE_TEST_TRACE_FILE");
	char parent_path[PATH_MAX];
	char line[PATH_MAX + 256];
	struct stat parent_status;
	struct stat leaf_status;
	ssize_t path_length = -1;
	int leaf_status_code;
	int trace_fd;
	int length;

	if (!trace_path || !trace_path[0])
		return;
	parent_path[0] = '\0';
	path_length = readlink("/proc/self/fd/5", parent_path,
			       sizeof(parent_path) - 1);
	if (path_length >= 0)
		parent_path[path_length] = '\0';
	leaf_status_code = fstatat(parent_fd, name, &leaf_status,
				   AT_SYMLINK_NOFOLLOW);
	if (fstat(parent_fd, &parent_status) != 0) {
		parent_status.st_dev = 0;
		parent_status.st_ino = 0;
	}
	length = snprintf(line, sizeof(line),
			  "storage-file-exists fd=%d name=%s status=%d errno=%d parent=%s dev=%llu ino=%llu leaf_lstat=%d leaf_mode=%o leaf_nlink=%llu\n",
			  parent_fd, name, status, saved_errno,
			  parent_path[0] ? parent_path : "(unresolved)",
			  (unsigned long long)parent_status.st_dev,
			  (unsigned long long)parent_status.st_ino,
			  leaf_status_code,
			  leaf_status_code == 0 ? (unsigned int)(leaf_status.st_mode & 07777) : 0,
			  (unsigned long long)(leaf_status_code == 0 ? leaf_status.st_nlink : 0));
	if (length < 0 || (size_t)length >= sizeof(line))
		return;
	trace_fd = open(trace_path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
	if (trace_fd < 0)
		return;
	(void)write(trace_fd, line, (size_t)length);
	(void)close(trace_fd);
	errno = saved_errno;
}

int
main(int argc, char **argv)
{
	int parent_fd;
	int status;
	mode_t mode = 0;

	if (!argv || argc < 4 || !argv[1] || !argv[2] || !argv[3])
		return EINVAL;
	parent_fd = storage_file_ops_test_fd(argv[2]);
	if (parent_fd < 0)
		return EINVAL;

	if (strcmp(argv[1], "exists") == 0 && argc == 4) {
		status = storage_file_ops_exists(parent_fd, argv[3]);
		{
			int saved_errno = errno;
			storage_file_ops_test_trace_exists(parent_fd, argv[3],
						   status, saved_errno);
			errno = saved_errno;
		}
		return status == 0 || status == 1 ? status : (errno ? errno : EIO);
	}
	if (strcmp(argv[1], "read") == 0 && (argc == 4 || argc == 5)) {
		if (argc == 5 && storage_file_ops_test_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_read(parent_fd, argv[3], STDOUT_FILENO,
					  argc == 5, mode) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "ensure") == 0 && argc == 5) {
		if (storage_file_ops_test_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_ensure(parent_fd, argv[3], mode) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if ((strcmp(argv[1], "create") == 0 ||
	     strcmp(argv[1], "publish") == 0) && argc == 5) {
		int injected = storage_file_ops_test_injected_status(argv[1], argv[3]);
		int publish = strcmp(argv[1], "publish") == 0;
		if (storage_file_ops_test_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (injected)
			return injected;
		if (storage_file_ops_stage(parent_fd, argv[3], mode, publish) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "exec-leaf") == 0 && argc >= 7 &&
	    (strcmp(argv[4], "nobody") == 0 ||
	     strcmp(argv[4], "current") == 0) &&
	    strcmp(argv[5], "--") == 0) {
		int chown_to_nobody = strcmp(argv[4], "nobody") == 0;
		status = storage_file_ops_test_trace_exec(argv[3], argv[4]);
		if (status != 0)
			return status;
		if (storage_file_ops_exec_leaf(parent_fd, argv[3],
					       chown_to_nobody, &argv[6]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "exec") == 0 && argc >= 9 &&
	    (strcmp(argv[6], "nobody") == 0 ||
	     strcmp(argv[6], "current") == 0) &&
	    strcmp(argv[7], "--") == 0) {
		int chown_to_nobody = strcmp(argv[6], "nobody") == 0;
		status = storage_file_ops_test_trace_exec(argv[5], argv[6]);
		if (status != 0)
			return status;
		if (storage_file_ops_exec(parent_fd, argv[3], argv[4], argv[5],
					  chown_to_nobody, &argv[8]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	return EINVAL;
}
