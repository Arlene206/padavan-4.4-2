#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ppp_wan_executable_preflight_policy.h"

#define REQUIRE(condition, message) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL: %s\n", message); \
		goto cleanup; \
	} \
} while (0)

int
main(void)
{
	char directory[] = "/tmp/pppd-preflight.XXXXXX";
	char executable[256] = "";
	char non_regular[256] = "";
	char missing[256] = "";
	char link_path[256] = "";
	int fd = -1, result = 1;
	int length;

	if (!mkdtemp(directory)) {
		perror("mkdtemp");
		return 1;
	}

	length = snprintf(executable, sizeof(executable), "%s/pppd", directory);
	REQUIRE(length > 0 && (size_t)length < sizeof(executable),
		"executable path overflow");
	length = snprintf(non_regular, sizeof(non_regular), "%s/directory", directory);
	REQUIRE(length > 0 && (size_t)length < sizeof(non_regular),
		"directory path overflow");
	length = snprintf(missing, sizeof(missing), "%s/missing", directory);
	REQUIRE(length > 0 && (size_t)length < sizeof(missing),
		"missing path overflow");
	length = snprintf(link_path, sizeof(link_path), "%s/pppd-link", directory);
	REQUIRE(length > 0 && (size_t)length < sizeof(link_path),
		"symlink path overflow");

	fd = open(executable, O_CREAT | O_EXCL | O_WRONLY, 0700);
	REQUIRE(fd >= 0, "cannot create executable fixture");
	REQUIRE(close(fd) == 0, "cannot close executable fixture");
	fd = -1;
	REQUIRE(ppp_wan_executable_preflight_status(executable) == 0,
		"regular executable was rejected");

	REQUIRE(chmod(executable, 0600) == 0, "cannot remove execute bits");
	REQUIRE(ppp_wan_executable_preflight_status(executable) == EACCES,
		"non-executable regular file was accepted");
	REQUIRE(chmod(executable, 0700) == 0, "cannot restore execute bits");

	REQUIRE(mkdir(non_regular, 0700) == 0, "cannot create directory fixture");
	REQUIRE(ppp_wan_executable_preflight_status(non_regular) == EACCES,
		"directory was accepted as the PPPD executable");
	REQUIRE(ppp_wan_executable_preflight_status(missing) == ENOENT,
		"missing executable did not preserve ENOENT");
	REQUIRE(symlink(executable, link_path) == 0, "cannot create executable symlink");
	REQUIRE(ppp_wan_executable_preflight_status(link_path) == 0,
		"symlink to a regular executable was rejected");
	REQUIRE(ppp_wan_executable_preflight_status(NULL) == EINVAL,
		"NULL path was accepted");
	REQUIRE(ppp_wan_executable_preflight_status("") == EINVAL,
		"empty path was accepted");

	printf("WAN PPP launcher preflight rejects missing, non-regular and non-executable paths: PASS\n");
	result = 0;

cleanup:
	if (fd >= 0)
		close(fd);
	if (link_path[0])
		unlink(link_path);
	if (executable[0])
		unlink(executable);
	if (non_regular[0])
		rmdir(non_regular);
	rmdir(directory);
	return result;
}
