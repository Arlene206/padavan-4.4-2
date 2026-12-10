#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "lsof_fd_path_policy.h"

static void
test_zero_and_one_digit_descriptors(void)
{
	char path[40] = "/proc/42/fd/";

	assert(lsof_fd_path_append(path, sizeof(path), strlen(path), "0"));
	assert(strcmp(path, "/proc/42/fd/0") == 0);
	strcpy(path, "/proc/42/fd/");
	assert(lsof_fd_path_append(path, sizeof(path), strlen(path), "9"));
	assert(strcmp(path, "/proc/42/fd/9") == 0);
}

static void
test_nine_and_ten_digit_descriptors_are_not_truncated(void)
{
	char path[40] = "/proc/42/fd/";
	size_t baseofs = strlen(path);

	assert(lsof_fd_path_append(path, sizeof(path), baseofs, "999999999"));
	assert(strcmp(path, "/proc/42/fd/999999999") == 0);
	strcpy(path, "/proc/42/fd/");
	baseofs = strlen(path);
	assert(lsof_fd_path_append(path, sizeof(path), baseofs, "1234567890"));
	assert(strcmp(path, "/proc/42/fd/1234567890") == 0);
	strcpy(path, "/proc/42/fd/");
	baseofs = strlen(path);
	assert(lsof_fd_path_append(path, sizeof(path), baseofs, "2147483647"));
	assert(strcmp(path, "/proc/42/fd/2147483647") == 0);
}

static void
test_fd_names_outside_int_range_are_rejected(void)
{
	char path[40] = "/proc/42/fd/";

	assert(!lsof_fd_path_append(path, sizeof(path), strlen(path), "2147483648"));
	assert(!lsof_fd_path_append(path, sizeof(path), strlen(path), "9999999999"));
	assert(!lsof_fd_path_append(path, sizeof(path), strlen(path), "12345678901"));
	assert(strcmp(path, "/proc/42/fd/") == 0);
}

static void
test_non_decimal_and_noncanonical_names_are_rejected(void)
{
	static const char *invalid[] = {
		"", ".", "..", "01", "-1", "+1", "1x", "../etc/passwd",
		"socket:[12345]", " 1", "1 "
	};
	char path[40] = "/proc/42/fd/";
	size_t i;

	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		assert(!lsof_fd_path_append(path, sizeof(path), strlen(path), invalid[i]));
		assert(strcmp(path, "/proc/42/fd/") == 0);
	}
}

static void
test_path_capacity_is_checked_before_copy(void)
{
	char path[16] = "unchanged";
	char full[16] = "prefix12345678";

	assert(!lsof_fd_path_append(path, sizeof(path), 10, "123456"));
	assert(strcmp(path, "unchanged") == 0);
	assert(!lsof_fd_path_append(path, sizeof(path), sizeof(path), "1"));
	assert(!lsof_fd_path_append(path, sizeof(path), 15, "12"));
	assert(strcmp(path, "unchanged") == 0);
	assert(!lsof_fd_path_append(NULL, sizeof(path), 0, "1"));
	assert(!lsof_fd_path_append(path, sizeof(path), 0, NULL));
	assert(!lsof_fd_path_append(full, sizeof(full), 6, "1234567890"));
	assert(strcmp(full, "prefix12345678") == 0);
}

int
main(void)
{
	test_zero_and_one_digit_descriptors();
	test_nine_and_ten_digit_descriptors_are_not_truncated();
	test_fd_names_outside_int_range_are_rejected();
	test_non_decimal_and_noncanonical_names_are_rejected();
	test_path_capacity_is_checked_before_copy();
	puts("BusyBox lsof full-width descriptor path regression: PASS");
	return 0;
}
