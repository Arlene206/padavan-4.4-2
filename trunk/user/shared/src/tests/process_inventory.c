#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../process_inventory.h"
#include "../process_io_retry_policy.h"

struct fake_file_open_context {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int error;
	int result_fd;
};

static int
fake_file_open(const char *path, int flags, void *opaque)
{
	struct fake_file_open_context *context =
		(struct fake_file_open_context *)opaque;

	assert(strcmp(path, "/proc/123/stat") == 0);
	assert(flags == O_RDONLY);
	context->calls++;
	if (context->interruptions_remaining > 0) {
		context->interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (context->error) {
		errno = context->error;
		return -1;
	}
	return context->result_fd;
}

struct fake_file_read_context {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int error;
	const char *payload;
	size_t payload_length;
};

static ssize_t
fake_file_read(int fd, void *buffer, size_t length, void *opaque)
{
	struct fake_file_read_context *context =
		(struct fake_file_read_context *)opaque;

	assert(fd == 17);
	context->calls++;
	if (context->interruptions_remaining > 0) {
		context->interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (context->error) {
		errno = context->error;
		return -1;
	}
	if (context->payload_length > length) {
		errno = EOVERFLOW;
		return -1;
	}
	memcpy(buffer, context->payload, context->payload_length);
	return (ssize_t)context->payload_length;
}

struct fake_process {
	pid_t pid;
	char stat_text[256];
	char cmdline[128];
	size_t cmdline_length;
	int stat_error;
	int cmdline_error;
	int disappear_on_cmdline;
	int reuse_on_cmdline;
	int reuse_on_third_cmdline;
	int reuse_stat_on_cmdline;
	int reuse_stat_on_second_stat;
	char reuse_stat_comm[64];
	int change_cmdline_on_second_read;
	int change_cmdline_on_third_read;
	int stat_error_on_second_read;
	int stat_error_on_third_read;
	int cmdline_error_on_second_read;
	int cmdline_error_on_third_read;
	unsigned int stat_reads;
	unsigned int cmdline_reads;
};

struct fake_context {
	const char **entries;
	size_t entry_count;
	size_t entry_index;
	int open_error;
	int readdir_error_at;
	int close_error;
	unsigned int close_calls;
	unsigned int open_interruptions_remaining;
	unsigned int readdir_interruptions_remaining;
	unsigned int open_calls;
	unsigned int readdir_calls;
	int allocate_calls;
	int fail_allocate_at;
	int reallocate_calls;
	int fail_reallocate_at;
	unsigned int release_calls;
	struct fake_process processes[8];
	size_t process_count;
};

static struct fake_process *
fake_find(struct fake_context *context, pid_t pid)
{
	size_t i;
	for (i = 0; i < context->process_count; i++) {
		if (context->processes[i].pid == pid)
			return &context->processes[i];
	}
	return NULL;
}

static void *
fake_dir_open(void *opaque, const char *path)
{
	struct fake_context *context = (struct fake_context *)opaque;
	assert(strcmp(path, "/proc") == 0);
	context->open_calls++;
	if (context->open_interruptions_remaining > 0) {
		context->open_interruptions_remaining--;
		errno = EINTR;
		return NULL;
	}
	if (context->open_error) {
		errno = context->open_error;
		return NULL;
	}
	context->entry_index = 0;
	return context;
}

static int
fake_dir_read(void *opaque, void *directory, char *name, size_t capacity)
{
	struct fake_context *context = (struct fake_context *)opaque;
	size_t length;

	assert(directory == context);
	context->readdir_calls++;
	if (context->readdir_interruptions_remaining > 0) {
		context->readdir_interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (context->readdir_error_at >= 0 &&
	    (int)context->entry_index == context->readdir_error_at) {
		errno = EIO;
		return -1;
	}
	if (context->entry_index >= context->entry_count)
		return 0;
	length = strlen(context->entries[context->entry_index]);
	assert(length < capacity);
	memcpy(name, context->entries[context->entry_index], length + 1);
	context->entry_index++;
	return 1;
}

static int
fake_dir_close(void *opaque, void *directory)
{
	struct fake_context *context = (struct fake_context *)opaque;

	assert(directory == context);
	context->close_calls++;
	if (context->close_error) {
		errno = context->close_error;
		return -1;
	}
	return 0;
}

static int
fake_read_file(void *opaque, const char *path, char *buffer,
		   size_t capacity, size_t *length)
{
	struct fake_context *context = (struct fake_context *)opaque;
	long pid;
	char kind[16];
	struct fake_process *process;
	const char *value;
	size_t value_length;
	int error;
	const char *replacement_comm;

	if (sscanf(path, "/proc/%ld/%15s", &pid, kind) != 2) {
		errno = EINVAL;
		return -1;
	}
	if (strcmp(kind, "stat") != 0 && strcmp(kind, "cmdline") != 0) {
		errno = EINVAL;
		return -1;
	}
	process = fake_find(context, (pid_t)pid);
	if (!process) {
		errno = ENOENT;
		return -1;
	}
	error = strcmp(kind, "stat") == 0 ?
		process->stat_error : process->cmdline_error;
	if (strcmp(kind, "stat") == 0) {
		process->stat_reads++;
		if (process->stat_error_on_second_read &&
		    process->stat_reads == 2)
			error = process->stat_error_on_second_read;
		if (process->stat_error_on_third_read &&
		    process->stat_reads == 3)
			error = process->stat_error_on_third_read;
		if (process->reuse_stat_on_second_stat &&
		    process->stat_reads == 2) {
			process->reuse_stat_on_second_stat = 0;
			replacement_comm = process->reuse_stat_comm[0] ?
				process->reuse_stat_comm : "dnsmasq";
			snprintf(process->stat_text, sizeof(process->stat_text),
				 "%ld (%s) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 98766 1024 1",
				 (long)process->pid, replacement_comm);
		}
	}
	if (strcmp(kind, "cmdline") == 0) {
		process->cmdline_reads++;
		if (process->cmdline_error_on_second_read &&
		    process->cmdline_reads == 2)
			error = process->cmdline_error_on_second_read;
		if (process->cmdline_error_on_third_read &&
		    process->cmdline_reads == 3)
			error = process->cmdline_error_on_third_read;
		if (process->change_cmdline_on_second_read &&
		    process->cmdline_reads == 2) {
			strcpy(process->cmdline, "/usr/bin/unrelated");
			process->cmdline_length = strlen(process->cmdline) + 1;
		}
		if (process->change_cmdline_on_third_read &&
		    process->cmdline_reads == 3) {
			strcpy(process->cmdline, "/usr/bin/unrelated");
			process->cmdline_length = strlen(process->cmdline) + 1;
		}
		if (process->reuse_stat_on_cmdline) {
			process->reuse_stat_on_cmdline = 0;
			replacement_comm = process->reuse_stat_comm[0] ?
				process->reuse_stat_comm : "dnsmasq";
			snprintf(process->stat_text, sizeof(process->stat_text),
				 "%ld (%s) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 98766 1024 1",
				 (long)process->pid, replacement_comm);
		}
	}
	if (strcmp(kind, "cmdline") == 0 &&
	    process->reuse_on_third_cmdline &&
	    process->cmdline_reads == 3) {
		process->reuse_on_third_cmdline = 0;
		snprintf(process->stat_text, sizeof(process->stat_text),
			 "%ld (dnsmasq) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 98766 1024 1",
			 (long)process->pid);
		/* Keep the replacement's comm and cmdline byte-for-byte identical. */
	}
	if (strcmp(kind, "cmdline") == 0 && process->disappear_on_cmdline) {
		process->stat_error = ENOENT;
		errno = ENOENT;
		return -1;
	}
	if (strcmp(kind, "cmdline") == 0 && process->reuse_on_cmdline) {
		process->reuse_on_cmdline = 0;
		snprintf(process->stat_text, sizeof(process->stat_text),
			 "%ld (unrelated) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 98766 1024 1",
			 (long)process->pid);
		strcpy(process->cmdline, "/usr/bin/unrelated");
		process->cmdline_length = strlen(process->cmdline) + 1;
	}
	if (error) {
		errno = error;
		return -1;
	}
	value = strcmp(kind, "stat") == 0 ? process->stat_text :
		process->cmdline;
	value_length = strcmp(kind, "stat") == 0 ? strlen(value) :
		process->cmdline_length;
	if (value_length >= capacity) {
		errno = EOVERFLOW;
		return -1;
	}
	memcpy(buffer, value, value_length);
	buffer[value_length] = '\0';
	*length = value_length;
	return 0;
}

static void *
fake_allocate(void *opaque, size_t size)
{
	struct fake_context *context = (struct fake_context *)opaque;
	context->allocate_calls++;
	if (context->fail_allocate_at == context->allocate_calls)
		return NULL;
	return malloc(size);
}

static void *
fake_reallocate(void *opaque, void *pointer, size_t size)
{
	struct fake_context *context = (struct fake_context *)opaque;
	context->reallocate_calls++;
	if (context->fail_reallocate_at == context->reallocate_calls)
		return NULL;
	return realloc(pointer, size);
}

static void
fake_release(void *opaque, void *pointer)
{
	struct fake_context *context = (struct fake_context *)opaque;
	context->release_calls++;
	free(pointer);
}

static const struct process_inventory_ops fake_ops = {
	fake_dir_open, fake_dir_read, fake_dir_close, fake_read_file,
	fake_allocate, fake_reallocate, fake_release
};

static void
fake_init(struct fake_context *context, const char **entries, size_t count)
{
	memset(context, 0, sizeof(*context));
	context->entries = entries;
	context->entry_count = count;
	context->readdir_error_at = -1;
}

static void
fake_add(struct fake_context *context, pid_t pid, const char *comm,
	 const char *argv0)
{
	struct fake_process *process =
		&context->processes[context->process_count++];
	size_t length;

	process->pid = pid;
	snprintf(process->stat_text, sizeof(process->stat_text),
		 "%ld (%s) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 98765 1024 1",
		 (long)pid, comm);
	length = strlen(argv0);
	memcpy(process->cmdline, argv0, length);
	process->cmdline[length] = '\0';
	process->cmdline_length = length + 1;
}

static void
fake_set_argv(struct fake_context *context, pid_t pid,
	      const char *const argv[], size_t argc)
{
	struct fake_process *process = fake_find(context, pid);
	size_t i, used = 0;

	assert(process != NULL);
	for (i = 0; i < argc; i++) {
		size_t length = strlen(argv[i]);
		assert(used + length + 1 <= sizeof(process->cmdline));
		memcpy(process->cmdline + used, argv[i], length);
		used += length;
		process->cmdline[used++] = '\0';
	}
	process->cmdline_length = used;
}

static enum process_presence
run_scan_for(struct fake_context *context, struct process_snapshot *snapshot,
	     const char *process_name)
{
	return process_inventory_scan_with_ops(process_name, snapshot, &fake_ops,
					       context);
}

static enum process_presence
run_scan(struct fake_context *context, struct process_snapshot *snapshot)
{
	return run_scan_for(context, snapshot, "dnsmasq");
}

static void
test_proc_directory_open_retries_eintr(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.open_interruptions_remaining = 3;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
	assert(context.open_calls == 4);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 123);
	process_snapshot_release(&snapshot);
}

static void
test_proc_directory_read_retries_eintr(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.readdir_interruptions_remaining = 3;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
	assert(context.readdir_calls == 5); /* three EINTRs, entry, EOF */
	assert(snapshot.count == 1 && snapshot.items[0].pid == 123);
	process_snapshot_release(&snapshot);
}

static void
test_proc_directory_eintr_retry_budget_is_bounded(void)
{
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, NULL, 0);
	context.open_interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.open_calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	assert(snapshot.error == EINTR);

	fake_init(&context, NULL, 0);
	context.readdir_interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.readdir_calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	assert(snapshot.error == EINTR);
}

static void
test_context_allocation_failure(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.fail_allocate_at = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(snapshot.error == ENOMEM);
}

static void
test_proc_open_failure(void)
{
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, NULL, 0);
	context.open_error = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
}

static void
test_empty_procfs_inventory_is_unknown(void)
{
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, NULL, 0);
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.close_calls == 1);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_pid_one_only_procfs_inventory_is_unknown(void)
{
	const char *entries[] = { "1" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 1, "init", "/sbin/init");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.close_calls == 1);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_current_process_only_procfs_inventory_is_unknown(void)
{
	char pid_entry[32];
	const char *entries[1];
	struct fake_context context;
	struct process_snapshot snapshot;
	pid_t current_pid = getpid();

	if (current_pid <= 1)
		return;
	snprintf(pid_entry, sizeof(pid_entry), "%ld", (long)current_pid);
	entries[0] = pid_entry;
	fake_init(&context, entries, 1);
	fake_add(&context, current_pid, "other-service", "/usr/sbin/other-service");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.close_calls == 1);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_proc_directory_close_failure_is_unknown(void)
{
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, NULL, 0);
	context.close_error = EIO;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(context.close_calls == 1);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(snapshot.error == EIO);
}

static void
test_readdir_error_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	context.readdir_error_at = 0;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO && snapshot.count == 0);
}

static void
test_disappeared_pid_is_skipped(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].stat_error = ENOENT;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0);
}

static void
test_pid_disappearing_between_stat_and_cmdline_is_skipped(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].disappear_on_cmdline = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_pid_reuse_between_stat_and_cmdline_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].reuse_on_cmdline = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_exec_between_cmdline_reads_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	/* Keep PID, comm and starttime stable while exec changes argv. */
	context.processes[0].change_cmdline_on_second_read = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(context.processes[0].cmdline_reads == 2);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_final_stat_error_releases_cmdline_snapshot(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].stat_error_on_second_read = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
	/* argv0, cmdline snapshot and scan context must all be released. */
	assert(context.release_calls == 3);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_exec_between_final_stat_and_cmdline_recheck_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	/* Keep PID, comm and starttime stable while argv changes after stat recheck. */
	context.processes[0].change_cmdline_on_third_read = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(context.processes[0].cmdline_reads == 3);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_pid_reuse_during_final_cmdline_read_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	/* Reuse the PID on the third cmdline read but preserve the comm and argv.
	 * The final stat generation check is the only way to reject this case. */
	context.processes[0].reuse_on_third_cmdline = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(context.processes[0].cmdline_reads == 3);
	assert(context.processes[0].stat_reads == 3);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_cmdline_missing_fallback_preserves_stat_read_error(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	/* Initial cmdline disappearance followed by a denied stat recheck. */
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].cmdline_error = ENOENT;
	context.processes[0].stat_error_on_second_read = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);

	/* The second cmdline read can fail independently of the first. */
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].cmdline_error_on_second_read = ENOENT;
	context.processes[0].stat_error_on_second_read = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
	assert(context.release_calls == 3);

	/* The final argv recheck uses the same fail-closed error precedence. */
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].cmdline_error_on_third_read = ENOENT;
	context.processes[0].stat_error_on_third_read = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
	assert(context.release_calls == 3);
}

static void
test_permission_and_io_failures_are_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].stat_error = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].stat_error = EIO;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
}

static void
test_identity_validation_preserves_procfs_errno(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	struct process_identity identity;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1);
	identity = snapshot.items[0];

	/* Validation failures must retain the precise underlying procfs error. */
	context.processes[0].stat_error = EACCES;
	errno = EBADF;
	assert(process_identity_validate_with_ops("dnsmasq", &identity,
						  &fake_ops, &context) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);

	/* Known results must clear errno instead of leaking the previous error. */
	context.processes[0].stat_error = 0;
	errno = EBUSY;
	assert(process_identity_validate_with_ops("dnsmasq", &identity,
						  &fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(errno == 0);

	context.processes[0].stat_error = ENOENT;
	errno = EBUSY;
	assert(process_identity_validate_with_ops("dnsmasq", &identity,
						  &fake_ops, &context) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
	process_snapshot_release(&snapshot);
}

static void
test_malformed_stat_and_missing_cmdline_are_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	strcpy(context.processes[0].stat_text, "not a stat record");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].cmdline_error = EACCES;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
}

static void
test_empty_cmdline_with_matching_comm_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.processes[0].cmdline_length = 0;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EPROTO);
	assert(snapshot.count == 0 && snapshot.items == NULL);

	/* Empty metadata on a differently named task is a definite non-match. */
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "");
	assert(process_inventory_scan_with_ops("dnsmasq", &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_empty_argv0_with_matching_comm_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EPROTO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_empty_argv0_with_nonmatching_comm_is_absent_after_revalidation(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_empty_cmdline_pid_reuse_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "/usr/bin/unrelated");
	context.processes[0].cmdline_length = 0;
	context.processes[0].reuse_stat_on_second_stat = 1;
	strcpy(context.processes[0].reuse_stat_comm, "dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_empty_argv0_pid_reuse_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "");
	context.processes[0].reuse_stat_on_second_stat = 1;
	strcpy(context.processes[0].reuse_stat_comm, "dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_nonmatching_comm_pid_reuse_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "/usr/sbin/dnsmasq");
	context.processes[0].reuse_stat_on_second_stat = 1;
	strcpy(context.processes[0].reuse_stat_comm, "dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_truncated_comm_negative_pid_reuse_is_unknown(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	const char *argv[] = { "/usr/bin/worker", "different-service-name" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "long-service-pr", "/usr/bin/worker");
	fake_set_argv(&context, 123, argv, 2);
	context.processes[0].reuse_stat_on_cmdline = 1;
	strcpy(context.processes[0].reuse_stat_comm, "long-service-pr");
	assert(run_scan_for(&context, &snapshot, process_name) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 2);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_negative_identity_cmdline_change_is_unknown(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "long-service-pr", "/usr/bin/worker");
	context.processes[0].change_cmdline_on_second_read = 1;
	assert(run_scan_for(&context, &snapshot, process_name) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 2);
	assert(context.processes[0].stat_reads == 1);
}


static void
test_nonmatching_comm_cmdline_overflow_does_not_poison_inventory(void)
{
	const char *entries[] = { "123", "456" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 2);
	fake_add(&context, 123, "unrelated", "/usr/bin/unrelated");
	context.processes[0].cmdline_error = EOVERFLOW;
	fake_add(&context, 456, "dnsmasq", "/usr/sbin/dnsmasq");

	assert(process_inventory_scan_with_ops("dnsmasq", &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 456);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
	process_snapshot_release(&snapshot);
}

static void
test_nonmatching_comm_stat_recheck_detects_pid_reuse(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "/usr/bin/unrelated");
	context.processes[0].reuse_stat_on_second_stat = 1;
	strcpy(context.processes[0].reuse_stat_comm, "dnsmasq");

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_nonmatching_comm_stat_recheck_failure_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated", "/usr/bin/unrelated");
	context.processes[0].stat_error_on_second_read = EACCES;

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}


static void
test_dead_state_recheck_detects_pid_reuse(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	char *state;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	state = strstr(context.processes[0].stat_text, ") ");
	assert(state != NULL);
	state[2] = 'Z';
	context.processes[0].reuse_stat_on_second_stat = 1;
	strcpy(context.processes[0].reuse_stat_comm, "dnsmasq");

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EAGAIN);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_dead_state_recheck_disappearance_confirms_absent(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	char *state;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	state = strstr(context.processes[0].stat_text, ") ");
	assert(state != NULL);
	state[2] = 'Z';
	context.processes[0].stat_error_on_second_read = ENOENT;

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_dead_state_recheck_failure_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	char *state;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	state = strstr(context.processes[0].stat_text, ") ");
	assert(state != NULL);
	state[2] = 'Z';
	context.processes[0].stat_error_on_second_read = EACCES;

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_proc_state_codes_are_validated(void)
{
	const char *entries[] = { "123" };
	const char *running_states = "RSDTtKWPI";
	const char *dead_states = "ZXx";
	struct fake_context context;
	struct process_snapshot snapshot;
	char *state;
	size_t i;

	for (i = 0; running_states[i] != '\0'; i++) {
		fake_init(&context, entries, 1);
		fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
		state = strstr(context.processes[0].stat_text, ") ");
		assert(state != NULL);
		state[2] = running_states[i];
		assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
		assert(snapshot.count == 1);
		process_snapshot_release(&snapshot);
	}

	for (i = 0; dead_states[i] != '\0'; i++) {
		fake_init(&context, entries, 1);
		fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
		state = strstr(context.processes[0].stat_text, ") ");
		assert(state != NULL);
		state[2] = dead_states[i];
		assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
		assert(snapshot.count == 0 && snapshot.items == NULL);
		assert(context.processes[0].cmdline_reads == 0);
		assert(context.processes[0].stat_reads == 2);
	}

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	state = strstr(context.processes[0].stat_text, ") ");
	assert(state != NULL);
	state[2] = '?';
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EPROTO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_argv0_allocation_failure_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.fail_allocate_at = 2; /* context succeeds; argv0 copy fails */
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == ENOMEM && snapshot.count == 0);
}

static void
test_first_pid_vector_allocation_failure_is_unknown(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	context.fail_allocate_at = 4; /* context, argv0, cmdline copy, first PID slot */
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == ENOMEM && snapshot.count == 0);
}

static void
test_pid_vector_growth_failure_discards_partial_inventory(void)
{
	const char *entries[] = { "123", "456" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 2);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	fake_add(&context, 456, "dnsmasq", "/usr/sbin/dnsmasq");
	context.fail_reallocate_at = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == ENOMEM && snapshot.count == 0);
	assert(snapshot.items == NULL);
}

static void
test_proc_stat_pid_requires_separator_before_comm(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	char *comm;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	comm = strchr(context.processes[0].stat_text, '(');
	assert(comm != NULL && comm > context.processes[0].stat_text);
	memmove(comm - 1, comm, strlen(comm) + 1);

	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EPROTO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].stat_reads == 1);
	assert(context.processes[0].cmdline_reads == 0);
}

static void
test_proc_stat_pid_requires_unsigned_decimal(void)
{
	const char *entries[] = { "123" };
	const char *invalid_pids[] = { "+123", " 123", "-123" };
	struct fake_context context;
	struct process_snapshot snapshot;
	size_t i;

	for (i = 0; i < sizeof(invalid_pids) / sizeof(invalid_pids[0]); i++) {
		fake_init(&context, entries, 1);
		fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
		snprintf(context.processes[0].stat_text,
			 sizeof(context.processes[0].stat_text),
			 "%s (dnsmasq) S 1 123 123 0 0 0 0 0 0 0 10 20 "
			 "0 0 20 0 1 0 98765 1024 1",
			 invalid_pids[i]);
		assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
		assert(snapshot.error == EPROTO);
		assert(snapshot.count == 0 && snapshot.items == NULL);
	}
}


static void
test_proc_start_time_requires_unsigned_decimal(void)
{
	const char *entries[] = { "123" };
	const char *invalid_values[] = {
		"-1 1024 1", "+1 1024 1", "0 1024 1", "0000 1024 1"
	};
	struct fake_context context;
	struct process_snapshot snapshot;
	char *start_time;
	size_t i;

	for (i = 0; i < sizeof(invalid_values) / sizeof(invalid_values[0]); i++) {
		fake_init(&context, entries, 1);
		fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
		start_time = strstr(context.processes[0].stat_text, " 98765");
		assert(start_time != NULL);
		strcpy(start_time + 1, invalid_values[i]);
		assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
		assert(snapshot.error == EPROTO);
		assert(snapshot.count == 0 && snapshot.items == NULL);
	}
}

static void
test_one_and_multiple_matches(void)
{
	const char *one_entries[] = { "123" };
	const char *many_entries[] = { "123", "456" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, one_entries, 1);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 123);
	process_snapshot_release(&snapshot);

	fake_init(&context, many_entries, 2);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	fake_add(&context, 456, "dnsmasq", "/usr/sbin/dnsmasq");
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 2);
	process_snapshot_release(&snapshot);
}

static void
test_zcip_process_names_keep_wan_and_iptv_instances_separate(void)
{
	const char *entries[] = { "123", "456" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 2);
	fake_add(&context, 123, "zcip", "/sbin/zcip");
	fake_add(&context, 456, "zcip-viptv", "/sbin/zcip-viptv");

	assert(run_scan_for(&context, &snapshot, "zcip") ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 123);
	process_snapshot_release(&snapshot);

	assert(run_scan_for(&context, &snapshot, "zcip-viptv") ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 456);
	process_snapshot_release(&snapshot);
}


static void
test_partial_match_then_readdir_error_is_unknown(void)
{
	const char *entries[] = { "123", "456" };
	struct fake_context context;
	struct process_snapshot snapshot;
	fake_init(&context, entries, 2);
	fake_add(&context, 123, "dnsmasq", "/usr/sbin/dnsmasq");
	fake_add(&context, 456, "dnsmasq", "/usr/sbin/dnsmasq");
	context.readdir_error_at = 1;
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.items == NULL && snapshot.count == 0);
	assert(snapshot.error == EIO);
}


static void
test_argv0_basename_does_not_spoof_unrelated_comm(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "worker", "/usr/sbin/dnsmasq");
	assert(run_scan_for(&context, &snapshot, "dnsmasq") ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);

	/* The same argv[0]-only spoof must not bypass a truncated comm either. */
	fake_init(&context, entries, 1);
	fake_add(&context, 123, "unrelated-worke", "/usr/sbin/dnsmasq");
	assert(run_scan_for(&context, &snapshot, "dnsmasq") ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}


static void
test_argv1_argument_does_not_spoof_truncated_comm(void)
{
	const char *entries[] = { "123" };
	const char cmdline[] = "/usr/bin/worker\0dnsmasq";
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	/* /proc/PID/stat exposes at most 15 visible comm bytes. */
	fake_add(&context, 123, "unrelated-worke", "/usr/bin/worker");
	memcpy(context.processes[0].cmdline, cmdline, sizeof(cmdline));
	context.processes[0].cmdline_length = sizeof(cmdline);
	assert(run_scan(&context, &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
}

static void
test_proc_stat_comm_accepts_full_task_comm_buffer_with_argv_evidence(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	const char argv0[] = "/usr/bin/worker";
	char comm[17];
	char cmdline[128];
	struct fake_context context;
	struct process_snapshot snapshot;
	size_t length;

	memcpy(comm, process_name, sizeof(comm) - 1);
	/* Expose exactly the fixed 16-byte task comm buffer without a NUL. */
	comm[sizeof(comm) - 1] = '\0';
	fake_init(&context, entries, 1);
	fake_add(&context, 123, comm, argv0);
	memcpy(cmdline, argv0, sizeof(argv0));
	length = sizeof(argv0);
	memcpy(cmdline + length, process_name, sizeof(process_name));
	length += sizeof(process_name);
	memcpy(context.processes[0].cmdline, cmdline, length);
	context.processes[0].cmdline_length = length;

	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1);
	assert(snapshot.items[0].comm_truncated == 1);
	assert(!strcmp(snapshot.items[0].comm, "long-service-pr"));
	process_snapshot_release(&snapshot);
}


static void
test_proc_stat_comm_truncates_names_longer_than_task_comm_buffer(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	const char argv0[] = "/usr/bin/worker";
	const char comm[] = "long-service-proc";
	char cmdline[128];
	struct fake_context context;
	struct process_snapshot snapshot;
	size_t length;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, comm, argv0);
	memcpy(cmdline, argv0, sizeof(argv0));
	length = sizeof(argv0);
	memcpy(cmdline + length, process_name, sizeof(process_name));
	length += sizeof(process_name);
	memcpy(context.processes[0].cmdline, cmdline, length);
	context.processes[0].cmdline_length = length;

	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1);
	assert(snapshot.items[0].comm_truncated == 1);
	assert(!strcmp(snapshot.items[0].comm, "long-service-pr"));
	process_snapshot_release(&snapshot);
}


static void
test_long_kernel_comm_without_matching_identity_does_not_abort_scan(void)
{
	const char *entries[] = { "123" };
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "pool_workqueue_release", "/usr/bin/worker");
	context.processes[0].cmdline_length = 0;
	assert(run_scan_for(&context, &snapshot, "dnsmasq") ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(snapshot.error == 0);
	assert(context.processes[0].cmdline_reads == 0);
	assert(context.processes[0].stat_reads == 2);
}


static void
test_long_truncated_comm_requires_matching_argv1(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	const char argv0[] = "/usr/bin/worker";
	char cmdline[128];
	struct fake_context context;
	struct process_snapshot snapshot;
	size_t length;

	fake_init(&context, entries, 1);
	/* Simulate the kernel's 15-byte comm truncation, not a long stat field. */
	fake_add(&context, 123, "long-service-pr", argv0);
	memcpy(cmdline, argv0, sizeof(argv0));
	length = sizeof(argv0);
	memcpy(cmdline + length, process_name, sizeof(process_name));
	length += sizeof(process_name);
	memcpy(context.processes[0].cmdline, cmdline, length);
	context.processes[0].cmdline_length = length;
	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1 && snapshot.items[0].pid == 123);
	process_snapshot_release(&snapshot);
}

static void
test_long_truncated_comm_rejects_unmatched_argv1(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "long-service-process-name";
	const char argv0[] = "/usr/bin/worker";
	const char wrong_argv1[] = "different-service-name";
	char cmdline[128];
	struct fake_context context;
	struct process_snapshot snapshot;
	size_t length;

	fake_init(&context, entries, 1);
	fake_add(&context, 123, "long-service-pr", argv0);
	memcpy(cmdline, argv0, sizeof(argv0));
	length = sizeof(argv0);
	memcpy(cmdline + length, wrong_argv1, sizeof(wrong_argv1));
	length += sizeof(wrong_argv1);
	memcpy(context.processes[0].cmdline, cmdline, length);
	context.processes[0].cmdline_length = length;
	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 2);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_exact_max_length_comm_requires_argv_identity(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "123456789012345";
	struct fake_context context;
	struct process_snapshot snapshot;

	fake_init(&context, entries, 1);
	/* A full-width comm is ambiguous without a matching argv identity. */
	fake_add(&context, 123, process_name, "/usr/bin/worker");
	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(context.processes[0].cmdline_reads == 2);
	assert(context.processes[0].stat_reads == 2);
}

static void
test_exact_max_length_comm_matches_argv0(void)
{
	const char *entries[] = { "123" };
	const char process_name[] = "123456789012345";
	char executable[64];
	struct fake_context context;
	struct process_snapshot snapshot;

	snprintf(executable, sizeof(executable), "/usr/bin/%s", process_name);
	fake_init(&context, entries, 1);
	fake_add(&context, 123, process_name, executable);
	assert(process_inventory_scan_with_ops(process_name, &snapshot,
						&fake_ops, &context) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1);
	assert(snapshot.items[0].comm_truncated == 1);
	process_snapshot_release(&snapshot);
}

static void
test_procfs_open_eintr_retries_are_bounded(void)
{
	struct fake_file_open_context context;
	int fd;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = 3;
	context.result_fd = 17;
	fd = process_io_open_with_retry("/proc/123/stat", O_RDONLY,
					fake_file_open, &context);
	assert(fd == 17);
	assert(context.calls == 4);

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 1;
	errno = 0;
	assert(process_io_open_with_retry("/proc/123/stat", O_RDONLY,
					  fake_file_open, &context) == -1);
	assert(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	assert(errno == EINTR);

	memset(&context, 0, sizeof(context));
	context.error = EACCES;
	errno = 0;
	assert(process_io_open_with_retry("/proc/123/stat", O_RDONLY,
					  fake_file_open, &context) == -1);
	assert(context.calls == 1);
	assert(errno == EACCES);

	errno = 0;
	assert(process_io_open_with_retry("/proc/123/stat", O_RDONLY,
					  NULL, &context) == -1);
	assert(errno == EINVAL);
}

static void
test_procfs_read_eintr_retries_are_bounded(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < PROCESS_IO_MAX_INTERRUPTS; i++)
		assert(process_io_retry_interrupted(&interruptions) == 0);
	assert(interruptions == PROCESS_IO_MAX_INTERRUPTS);

	errno = 0;
	assert(process_io_retry_interrupted(&interruptions) == -1);
	assert(errno == EINTR);

	errno = 0;
	assert(process_io_retry_interrupted(NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_process_io_read_eintr_retries_are_bounded(void)
{
	struct fake_file_read_context context;
	char buffer[8];
	ssize_t bytes;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = 3;
	context.payload = "42\n";
	context.payload_length = 3;
	errno = 0;
	bytes = process_io_read_with_retry(17, buffer, sizeof(buffer),
					   fake_file_read, &context);
	assert(bytes == 3);
	assert(context.calls == 4);
	assert(memcmp(buffer, "42\n", 3) == 0);

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 1;
	errno = 0;
	assert(process_io_read_with_retry(17, buffer, sizeof(buffer),
					  fake_file_read, &context) == -1);
	assert(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	assert(errno == EINTR);

	memset(&context, 0, sizeof(context));
	context.error = EACCES;
	errno = 0;
	assert(process_io_read_with_retry(17, buffer, sizeof(buffer),
					  fake_file_read, &context) == -1);
	assert(context.calls == 1);
	assert(errno == EACCES);

	errno = 0;
	assert(process_io_read_with_retry(17, buffer, sizeof(buffer),
					  NULL, &context) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(process_io_read_with_retry(17, NULL, sizeof(buffer),
					  fake_file_read, &context) == -1);
	assert(errno == EINVAL);
}

static void
test_process_io_close_preserves_operation_error(void)
{
	/* A successful close may leave an unrelated errno behind. */
	errno = EBADF;
	assert(process_io_finish_close(-1, EACCES, 0, EBADF) == -1);
	assert(errno == EACCES);

	/* The read-side EINTR budget remains authoritative if close also fails. */
	errno = 0;
	assert(process_io_finish_close(-1, EINTR, -1, EBADF) == -1);
	assert(errno == EINTR);

	/* A close failure is reported when the read operation succeeded. */
	errno = 0;
	assert(process_io_finish_close(0, 0, -1, ENOSPC) == -1);
	assert(errno == ENOSPC);
	assert(process_io_finish_close(0, 0, -1, 0) == -1);
	assert(errno == EIO);

	/* Success never fabricates a close error from stale errno. */
	errno = EACCES;
	assert(process_io_finish_close(0, 0, 0, EACCES) == 0);
}



static void
test_argv2_role_argument_is_captured_and_revalidated(void)
{
	const char *entries[] = { "4242" };
	const char *server_argv[] = {
		"/usr/sbin/openvpn", "--daemon", "openvpn-srv",
		"--cd", "/etc/openvpn/server", "--config", "server.conf"
	};
	const char *client_argv[] = {
		"/usr/sbin/openvpn", "--daemon", "openvpn-cli",
		"--cd", "/etc/openvpn/client", "--config", "client.conf"
	};
	struct fake_context context;
	struct process_snapshot snapshot;
	const struct process_identity *identity;

	fake_init(&context, entries, 1);
	fake_add(&context, 4242, "openvpn", "/usr/sbin/openvpn");
	fake_set_argv(&context, 4242, server_argv,
		      sizeof(server_argv) / sizeof(server_argv[0]));
	assert(run_scan_for(&context, &snapshot, "openvpn") ==
	       PROCESS_PRESENCE_RUNNING);
	assert(snapshot.count == 1);
	identity = &snapshot.items[0];
	assert(process_identity_argv2_matches(identity, "openvpn-srv"));
	assert(!process_identity_argv2_matches(identity, "openvpn-cli"));

	/* A same-PID, same-comm role change invalidates the original identity. */
	fake_set_argv(&context, 4242, client_argv,
		      sizeof(client_argv) / sizeof(client_argv[0]));
	assert(process_identity_validate_with_ops(
		"openvpn", identity, &fake_ops, &context) ==
	       PROCESS_PRESENCE_ABSENT);
	process_snapshot_release(&snapshot);
}

static void
test_process_inventory_presence_errno(void)
{
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_RUNNING, EACCES, EPERM) == 0);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_ABSENT, EACCES, EPERM) == 0);

	/* The snapshot's explicit error wins over a possibly stale errno. */
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, EACCES, EPERM) == EACCES);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, 0, EACCES) == EACCES);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, 0, 0) == EIO);
	assert(process_inventory_presence_errno(
		(enum process_presence)7, 0, 0) == EIO);
}


static void
test_process_inventory_null_snapshot_sets_einval(void)
{
	/* No snapshot.error channel exists, so errno must carry this failure. */
	errno = EACCES;
	assert(process_inventory_scan_with_ops("test-daemon", NULL, NULL, NULL) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EINVAL);

	errno = EBUSY;
	assert(process_inventory_scan("test-daemon", NULL) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_process_io_close_preserves_operation_error();
	test_process_inventory_null_snapshot_sets_einval();
	test_process_inventory_presence_errno();
	test_argv2_role_argument_is_captured_and_revalidated();
	test_argv0_basename_does_not_spoof_unrelated_comm();
	test_argv1_argument_does_not_spoof_truncated_comm();
	test_proc_stat_comm_accepts_full_task_comm_buffer_with_argv_evidence();
	test_proc_stat_comm_truncates_names_longer_than_task_comm_buffer();
	test_long_kernel_comm_without_matching_identity_does_not_abort_scan();
	test_long_truncated_comm_requires_matching_argv1();
	test_long_truncated_comm_rejects_unmatched_argv1();
	test_exact_max_length_comm_requires_argv_identity();
	test_exact_max_length_comm_matches_argv0();
	test_procfs_read_eintr_retries_are_bounded();
	test_process_io_read_eintr_retries_are_bounded();
	test_procfs_open_eintr_retries_are_bounded();
	test_proc_directory_open_retries_eintr();
	test_proc_directory_read_retries_eintr();
	test_proc_directory_eintr_retry_budget_is_bounded();
	test_context_allocation_failure();
	test_proc_open_failure();
	test_empty_procfs_inventory_is_unknown();
	test_pid_one_only_procfs_inventory_is_unknown();
	test_current_process_only_procfs_inventory_is_unknown();
	test_proc_directory_close_failure_is_unknown();
	test_readdir_error_is_unknown();
	test_disappeared_pid_is_skipped();
	test_pid_disappearing_between_stat_and_cmdline_is_skipped();
	test_pid_reuse_between_stat_and_cmdline_is_unknown();
	test_exec_between_cmdline_reads_is_unknown();
	test_final_stat_error_releases_cmdline_snapshot();
	test_exec_between_final_stat_and_cmdline_recheck_is_unknown();
	test_pid_reuse_during_final_cmdline_read_is_unknown();
	test_cmdline_missing_fallback_preserves_stat_read_error();
	test_permission_and_io_failures_are_unknown();
	test_identity_validation_preserves_procfs_errno();
	test_malformed_stat_and_missing_cmdline_are_unknown();
	test_empty_cmdline_with_matching_comm_is_unknown();
	test_empty_argv0_with_matching_comm_is_unknown();
	test_empty_argv0_with_nonmatching_comm_is_absent_after_revalidation();
	test_empty_cmdline_pid_reuse_is_unknown();
	test_empty_argv0_pid_reuse_is_unknown();
	test_nonmatching_comm_pid_reuse_is_unknown();
	test_truncated_comm_negative_pid_reuse_is_unknown();
	test_negative_identity_cmdline_change_is_unknown();
	test_nonmatching_comm_cmdline_overflow_does_not_poison_inventory();
	test_nonmatching_comm_stat_recheck_detects_pid_reuse();
	test_nonmatching_comm_stat_recheck_failure_is_unknown();
	test_dead_state_recheck_detects_pid_reuse();
	test_dead_state_recheck_disappearance_confirms_absent();
	test_dead_state_recheck_failure_is_unknown();
	test_proc_state_codes_are_validated();
	test_proc_stat_pid_requires_unsigned_decimal();
	test_proc_stat_pid_requires_separator_before_comm();
	test_proc_start_time_requires_unsigned_decimal();
	test_argv0_allocation_failure_is_unknown();
	test_first_pid_vector_allocation_failure_is_unknown();
	test_pid_vector_growth_failure_discards_partial_inventory();
	test_one_and_multiple_matches();
	test_zcip_process_names_keep_wan_and_iptv_instances_separate();
	test_partial_match_then_readdir_error_is_unknown();
	return 0;
}
