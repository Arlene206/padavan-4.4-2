#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include "file_presence_policy.h"
static void test_regular_file_is_reported_present(void)
{
 int exists=0;
 assert(rc_regular_file_presence_status(0,0,1,&exists)==0);
 assert(exists==1);
}
static void test_non_regular_path_retains_legacy_absence_semantics(void)
{
 int exists=1;
 assert(rc_regular_file_presence_status(0,0,0,&exists)==0);
 assert(exists==0);
}
static void test_missing_path_and_parent_are_optional_absence(void)
{
 int exists=1;
 assert(rc_regular_file_presence_status(-1,ENOENT,0,&exists)==0);
 assert(exists==0);
 exists=1;
 assert(rc_regular_file_presence_status(-1,ENOTDIR,0,&exists)==0);
 assert(exists==0);
}
static void test_unexpected_stat_failures_are_propagated(void)
{
 int exists=1;
 assert(rc_regular_file_presence_status(-1,EACCES,0,&exists)==EACCES);
 assert(exists==0);
 exists=1;
 assert(rc_regular_file_presence_status(-1,EIO,0,&exists)==EIO);
 assert(exists==0);
 assert(rc_regular_file_presence_status(-1,0,0,&exists)==EIO);
 assert(exists==0);
}
static void test_invalid_inputs_and_results_fail_closed(void)
{
 int exists=1;
 assert(rc_regular_file_presence_status(0,0,1,NULL)==EINVAL);
 assert(rc_regular_file_presence_status(-2,EACCES,0,&exists)==EIO);
 assert(exists==0);
}
static void
test_character_and_block_device_nodes_are_present(void)
{
 int exists = 0;
 assert(rc_device_node_presence_status(0, 0, 1, &exists) == 0);
 assert(exists == 1);
 exists = 0;
 assert(rc_device_node_presence_status(0, 0, 1, &exists) == 0);
 assert(exists == 1);
}
static void
test_non_device_paths_keep_absence_semantics(void)
{
 int exists = 1;
 assert(rc_device_node_presence_status(0, 0, 0, &exists) == 0);
 assert(exists == 0);
}
static void
test_missing_device_paths_are_optional_absence(void)
{
 int exists = 1;
 assert(rc_device_node_presence_status(-1, ENOENT, 0, &exists) == 0);
 assert(exists == 0);
 exists = 1;
 assert(rc_device_node_presence_status(-1, ENOTDIR, 0, &exists) == 0);
 assert(exists == 0);
}
static void
test_unexpected_device_stat_errors_are_propagated(void)
{
 int exists = 1;
 assert(rc_device_node_presence_status(-1, EACCES, 0, &exists) == EACCES);
 assert(exists == 0);
 exists = 1;
 assert(rc_device_node_presence_status(-1, EIO, 0, &exists) == EIO);
 assert(exists == 0);
 exists = 1;
 assert(rc_device_node_presence_status(-1, 0, 0, &exists) == EIO);
 assert(exists == 0);
}
static void
test_device_presence_rejects_invalid_inputs_and_results(void)
{
 int exists = 1;
 assert(rc_device_node_presence_status(0, 0, 1, NULL) == EINVAL);
 assert(rc_device_node_presence_status(-2, EACCES, 0, &exists) == EIO);
 assert(exists == 0);
}

static void
test_existing_directory_is_reported_present(void)
{
 int exists = 0;
 assert(rc_directory_presence_status(0, 0, 1, &exists) == 0);
 assert(exists == 1);
}
static void
test_non_directory_path_is_reported_absent(void)
{
 int exists = 1;
 assert(rc_directory_presence_status(0, 0, 0, &exists) == 0);
 assert(exists == 0);
}
static void
test_missing_directory_paths_are_optional_absence(void)
{
 int exists = 1;
 assert(rc_directory_presence_status(-1, ENOENT, 0, &exists) == 0);
 assert(exists == 0);
 exists = 1;
 assert(rc_directory_presence_status(-1, ENOTDIR, 0, &exists) == 0);
 assert(exists == 0);
}
static void
test_unexpected_directory_stat_errors_are_propagated(void)
{
 int exists = 1;
 assert(rc_directory_presence_status(-1, EACCES, 0, &exists) == EACCES);
 assert(exists == 0);
 exists = 1;
 assert(rc_directory_presence_status(-1, EIO, 0, &exists) == EIO);
 assert(exists == 0);
 exists = 1;
 assert(rc_directory_presence_status(-1, 0, 0, &exists) == EIO);
 assert(exists == 0);
}
static void
test_directory_presence_rejects_invalid_inputs_and_results(void)
{
 int exists = 1;
 assert(rc_directory_presence_status(0, 0, 1, NULL) == EINVAL);
 assert(rc_directory_presence_status(-2, EACCES, 0, &exists) == EIO);
 assert(exists == 0);
}

int
main(void)
{
 test_regular_file_is_reported_present();
 test_non_regular_path_retains_legacy_absence_semantics();
 test_missing_path_and_parent_are_optional_absence();
 test_unexpected_stat_failures_are_propagated();
 test_invalid_inputs_and_results_fail_closed();
 test_character_and_block_device_nodes_are_present();
 test_non_device_paths_keep_absence_semantics();
 test_missing_device_paths_are_optional_absence();
 test_unexpected_device_stat_errors_are_propagated();
 test_device_presence_rejects_invalid_inputs_and_results();
 test_existing_directory_is_reported_present();
 test_non_directory_path_is_reported_absent();
 test_missing_directory_paths_are_optional_absence();
 test_unexpected_directory_stat_errors_are_propagated();
 test_directory_presence_rejects_invalid_inputs_and_results();
 return 0;
}
