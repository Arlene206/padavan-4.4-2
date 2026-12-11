#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../process_inventory.h"

struct fake_directory {
	const char **entries;
	size_t count;
	size_t index;
	unsigned int close_calls;
};

struct fake_proc {
	struct fake_directory directory;
	int expose_pid2;
	const char *pid2_comm;
	const char *pid2_argv0;
};

static void *
fake_dir_open(void *opaque, const char *path)
{
	struct fake_proc *proc = (struct fake_proc *)opaque;
	assert(strcmp(path, "/proc") == 0);
	proc->directory.index = 0;
	return &proc->directory;
}

static int
fake_dir_read(void *opaque, void *directory, char *name, size_t capacity)
{
	struct fake_directory *dir = (struct fake_directory *)directory;
	size_t length;
	(void)opaque;

	if (dir->index >= dir->count)
		return 0;
	length = strlen(dir->entries[dir->index]);
	assert(length < capacity);
	memcpy(name, dir->entries[dir->index], length + 1);
	++dir->index;
	return 1;
}

static int
fake_dir_close(void *opaque, void *directory)
{
	struct fake_directory *dir = (struct fake_directory *)directory;
	(void)opaque;
	++dir->close_calls;
	return 0;
}

static int
fake_read_file(void *opaque, const char *path, char *buffer,
		 size_t capacity, size_t *length)
{
	struct fake_proc *proc = (struct fake_proc *)opaque;
	char file[16];
	char comm[32];
	const char *argv0;
	long pid;
	int used, field;

	if (sscanf(path, "/proc/%ld/%15s", &pid, file) != 2) {
		errno = EINVAL;
		return -1;
	}
	if (pid == 4242 && strcmp(file, "stat") == 0) {
		errno = ENOENT;
		return -1;
	}
	if (pid == 1) {
		strcpy(comm, "init");
		argv0 = "/sbin/init";
	} else if (pid == 2 && proc->expose_pid2) {
		strncpy(comm, proc->pid2_comm, sizeof(comm) - 1);
		comm[sizeof(comm) - 1] = '\0';
		argv0 = proc->pid2_argv0;
	} else {
		errno = ENOENT;
		return -1;
	}
	if (strcmp(file, "stat") == 0) {
		used = snprintf(buffer, capacity, "%ld (%s) S", pid, comm);
		if (used < 0 || (size_t)used >= capacity) {
			errno = EOVERFLOW;
			return -1;
		}
		for (field = 2; field <= 20; ++field) {
			int count = snprintf(buffer + used, capacity - (size_t)used,
					     " %u", field == 20 ? 42U : 0U);
			if (count < 0 || (size_t)count >= capacity - (size_t)used) {
				errno = EOVERFLOW;
				return -1;
			}
			used += count;
		}
		*length = (size_t)used;
		return 0;
	}
	if (strcmp(file, "cmdline") == 0) {
		size_t bytes = strlen(argv0) + 1;
		if (bytes > capacity) {
			errno = EOVERFLOW;
			return -1;
		}
		memcpy(buffer, argv0, bytes);
		*length = bytes;
		return 0;
	}
	errno = EINVAL;
	return -1;
}

static void *
fake_allocate(void *opaque, size_t size)
{
	(void)opaque;
	return malloc(size);
}

static void *
fake_reallocate(void *opaque, void *pointer, size_t size)
{
	(void)opaque;
	return realloc(pointer, size);
}

static void
fake_release(void *opaque, void *pointer)
{
	(void)opaque;
	free(pointer);
}

static const struct process_inventory_ops fake_ops = {
	fake_dir_open, fake_dir_read, fake_dir_close, fake_read_file,
	fake_allocate, fake_reallocate, fake_release
};

static void
test_stale_numeric_entry_cannot_prove_absent(void)
{
	static const char *entries[] = { "1", "4242" };
	struct fake_proc proc;
	struct process_snapshot snapshot;
	enum process_presence state;

	memset(&proc, 0, sizeof(proc));
	proc.directory.entries = entries;
	proc.directory.count = sizeof(entries) / sizeof(entries[0]);
	state = process_inventory_scan_with_ops("dnsmasq", &snapshot,
						&fake_ops, &proc);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO);
	assert(snapshot.count == 0 && snapshot.items == NULL);
	assert(proc.directory.close_calls == 1);
	process_snapshot_release(&snapshot);
}

static void
test_verified_unrelated_task_allows_absent_result(void)
{
	static const char *entries[] = { "1", "2", "4242" };
	struct fake_proc proc;
	struct process_snapshot snapshot;
	enum process_presence state;

	memset(&proc, 0, sizeof(proc));
	proc.directory.entries = entries;
	proc.directory.count = sizeof(entries) / sizeof(entries[0]);
	proc.expose_pid2 = 1;
	proc.pid2_comm = "sh";
	proc.pid2_argv0 = "/bin/sh";
	state = process_inventory_scan_with_ops("dnsmasq", &snapshot,
						&fake_ops, &proc);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.state == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.error == 0 && snapshot.count == 0);
	assert(snapshot.items == NULL);
	assert(proc.directory.close_calls == 1);
	process_snapshot_release(&snapshot);
}

static void
test_matching_process_is_reported_running(void)
{
	static const char *entries[] = { "1", "2" };
	struct fake_proc proc;
	struct process_snapshot snapshot;
	enum process_presence state;

	memset(&proc, 0, sizeof(proc));
	proc.directory.entries = entries;
	proc.directory.count = sizeof(entries) / sizeof(entries[0]);
	proc.expose_pid2 = 1;
	proc.pid2_comm = "dnsmasq";
	proc.pid2_argv0 = "/usr/sbin/dnsmasq";
	state = process_inventory_scan_with_ops("dnsmasq", &snapshot,
						&fake_ops, &proc);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(snapshot.state == PROCESS_PRESENCE_RUNNING);
	assert(snapshot.error == 0 && snapshot.count == 1);
	assert(snapshot.items[0].pid == 2);
	assert(proc.directory.close_calls == 1);
	process_snapshot_release(&snapshot);
}

int
main(void)
{
	test_stale_numeric_entry_cannot_prove_absent();
	test_verified_unrelated_task_allows_absent_result();
	test_matching_process_is_reported_running();
	puts("shared process inventory stale-PID absence proof regression: PASS");
	return 0;
}
