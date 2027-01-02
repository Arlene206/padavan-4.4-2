#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "start_stop_daemon_readdir_policy.h"

#define MAX_SCRIPT_STEPS 24

struct readdir_step {
	int has_entry;
	int error;
};

struct readdir_context {
	struct readdir_step steps[MAX_SCRIPT_STEPS];
	unsigned int count;
	unsigned int next;
	unsigned int calls;
	struct dirent entry;
};

static void add_step(struct readdir_context *context, int has_entry, int error)
{
	assert(context->count < MAX_SCRIPT_STEPS);
	context->steps[context->count].has_entry = has_entry;
	context->steps[context->count].error = error;
	context->count++;
}

static struct dirent *fake_readdir(DIR *directory, void *opaque)
{
	struct readdir_context *context = (struct readdir_context *)opaque;
	struct readdir_step *step;

	assert(directory == (DIR *)context);
	context->calls++;
	if (context->next >= context->count)
		return NULL;
	step = &context->steps[context->next++];
	if (step->has_entry)
		return &context->entry;
	if (step->error != 0)
		errno = step->error;
	return NULL;
}

static void test_entry_is_returned(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;

	memset(&context, 0, sizeof(context));
	add_step(&context, 1, 0);
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == 1);
	assert(entry == &context.entry);
	assert(context.calls == 1);
}

static void test_clean_eof_clears_stale_errno(void)
{
	struct readdir_context context;
	struct dirent *entry = &context.entry;

	memset(&context, 0, sizeof(context));
	add_step(&context, 0, 0);
	errno = EACCES;
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == 0);
	assert(entry == NULL);
	assert(errno == 0);
	assert(context.calls == 1);
}

static void test_transient_eintr_is_retried(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;

	memset(&context, 0, sizeof(context));
	add_step(&context, 0, EINTR);
	add_step(&context, 0, EINTR);
	add_step(&context, 1, 0);
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == 1);
	assert(entry == &context.entry);
	assert(context.calls == 3);
}

static void test_persistent_eintr_is_bounded(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;
	unsigned int i;

	memset(&context, 0, sizeof(context));
	for (i = 0; i < START_STOP_DAEMON_READDIR_MAX_INTERRUPTS + 1; i++)
		add_step(&context, 0, EINTR);
	errno = 0;
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == -1);
	assert(errno == EINTR);
	assert(context.calls == START_STOP_DAEMON_READDIR_MAX_INTERRUPTS + 1);
}

static void test_hard_readdir_error_is_not_eof(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;

	memset(&context, 0, sizeof(context));
	add_step(&context, 0, EIO);
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == -1);
	assert(errno == EIO);
	assert(context.calls == 1);
}

static void test_permission_error_is_not_eof(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;

	memset(&context, 0, sizeof(context));
	add_step(&context, 0, EACCES);
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, fake_readdir, &context) == -1);
	assert(errno == EACCES);
}

static void test_empty_or_pid1_only_inventory_is_incomplete(void)
{
	assert(start_stop_daemon_inventory_is_complete(0, 1));
	assert(!start_stop_daemon_inventory_is_complete(0, 0));
	assert(!start_stop_daemon_inventory_is_complete(EIO, 1));
	assert(!start_stop_daemon_inventory_is_complete(EACCES, 0));
}

static void test_invalid_arguments_are_rejected(void)
{
	struct readdir_context context;
	struct dirent *entry = NULL;

	memset(&context, 0, sizeof(context));
	assert(start_stop_daemon_readdir_next_with_callback(
		NULL, &entry, fake_readdir, &context) == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_readdir_next_with_callback(
		(DIR *)&context, &entry, NULL, &context) == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_entry_is_returned();
	test_clean_eof_clears_stale_errno();
	test_transient_eintr_is_retried();
	test_persistent_eintr_is_bounded();
	test_hard_readdir_error_is_not_eof();
	test_permission_error_is_not_eof();
	test_empty_or_pid1_only_inventory_is_incomplete();
	test_invalid_arguments_are_rejected();
	puts("BusyBox start-stop-daemon bounded readdir regression: PASS");
	return 0;
}
