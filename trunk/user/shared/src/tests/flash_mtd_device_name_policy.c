#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "flash_mtd_device_name_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
check_index_format(int index)
{
	char path[FLASH_MTD_DEVICE_PATH_SIZE];
	char name[FLASH_MTD_DEVICE_NAME_SIZE];
	int path_length;
	int name_length;

	path_length = snprintf(path, sizeof(path), "/dev/mtd%d", index);
	name_length = snprintf(name, sizeof(name), "mtd%d", index);
	CHECK(path_length >= 0 && (size_t)path_length < sizeof(path));
	CHECK(name_length >= 0 && (size_t)name_length < sizeof(name));
	CHECK(strlen(path) == (size_t)path_length);
	CHECK(strlen(name) == (size_t)name_length);
	return 0;
}

int
main(void)
{
	CHECK(check_index_format(0) == 0);
	CHECK(check_index_format(INT_MAX) == 0);
	CHECK(check_index_format(INT_MIN) == 0);
	puts("flash MTD device-name buffer policy: PASS");
	return 0;
}
