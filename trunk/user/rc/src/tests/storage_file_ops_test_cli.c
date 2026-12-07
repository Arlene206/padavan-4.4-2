#define _GNU_SOURCE 1
#include "storage_file_ops.h"

#include <stdio.h>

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
	if (strcmp(argv[1], "exec") == 0 && argc >= 8 &&
	    strcmp(argv[6], "--") == 0) {
		if (storage_file_ops_exec(parent_fd, argv[3], argv[4], argv[5],
					  &argv[7]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	return EINVAL;
}
