#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "storage_home_link_policy.h"

static void
test_real_directory_is_preserved(void)
{
	int present = 0;

	assert(storage_home_link_inspect_status(
		0, 0, 1, 0, 0, 0, &present) == 0);
	assert(present == 1);
}

static void
test_only_the_exact_managed_symlink_is_accepted(void)
{
	int present = 0;

	assert(storage_home_link_inspect_status(
		0, 0, 0, 1, 0, 1, &present) == 0);
	assert(present == 1);

	present = 1;
	assert(storage_home_link_inspect_status(
		0, 0, 0, 1, 0, 0, &present) == EEXIST);
	assert(present == 0);
}

static void
test_unrelated_symlink_to_directory_is_not_mistaken_for_a_directory(void)
{
	int present = 1;

	/* lstat sees a link, even when stat of its target would report a directory. */
	assert(storage_home_link_inspect_status(
		0, 0, 0, 1, 0, 0, &present) == EEXIST);
	assert(present == 0);
}

static void
test_missing_path_is_distinct_from_inspection_errors(void)
{
	int present = 1;

	assert(storage_home_link_inspect_status(
		-1, ENOENT, 0, 0, 0, 0, &present) == 0);
	assert(present == 0);

	assert(storage_home_link_inspect_status(
		-1, EACCES, 0, 0, 0, 0, &present) == EACCES);
	assert(present == 0);

	assert(storage_home_link_inspect_status(
		-1, 0, 0, 0, 0, 0, &present) == EIO);
	assert(present == 0);
}

static void
test_non_directory_nodes_and_readlink_failures_are_rejected(void)
{
	int present = 1;

	assert(storage_home_link_inspect_status(
		0, 0, 0, 0, 0, 0, &present) == EEXIST);
	assert(present == 0);

	assert(storage_home_link_inspect_status(
		0, 0, 0, 1, EACCES, 0, &present) == EACCES);
	assert(present == 0);

	assert(storage_home_link_inspect_status(
		0, 0, 0, 1, ENAMETOOLONG, 0, &present) == ENAMETOOLONG);
	assert(present == 0);
}

static void
test_create_result_preserves_the_symlink_error(void)
{
	assert(storage_home_link_create_status(0, 0) == 0);
	assert(storage_home_link_create_status(-1, EACCES) == EACCES);
	assert(storage_home_link_create_status(-1, ENOSPC) == ENOSPC);
	assert(storage_home_link_create_status(-1, 0) == EIO);
	assert(storage_home_link_create_status(1, 0) == EIO);
}

static void
test_inspection_rejects_invalid_inputs_and_results(void)
{
	int present = 1;

	assert(storage_home_link_inspect_status(
		0, 0, 1, 0, 0, 0, NULL) == EINVAL);
	assert(storage_home_link_inspect_status(
		-2, EACCES, 0, 0, 0, 0, &present) == EIO);
	assert(present == 0);
}

int
main(void)
{
	test_real_directory_is_preserved();
	test_only_the_exact_managed_symlink_is_accepted();
	test_unrelated_symlink_to_directory_is_not_mistaken_for_a_directory();
	test_missing_path_is_distinct_from_inspection_errors();
	test_non_directory_nodes_and_readlink_failures_are_rejected();
	test_create_result_preserves_the_symlink_error();
	test_inspection_rejects_invalid_inputs_and_results();

	puts("storage home-directory link restoration status: PASS");
	return 0;
}
