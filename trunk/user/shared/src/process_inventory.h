#ifndef PROCESS_INVENTORY_H
#define PROCESS_INVENTORY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

/* This is not a Boolean: callers must compare the state explicitly. */
enum process_presence {
	PROCESS_PRESENCE_UNKNOWN = -1,
	PROCESS_PRESENCE_ABSENT = 0,
	PROCESS_PRESENCE_RUNNING = 1
};

/* Resolve a scan result before snapshot cleanup can clobber errno.
 * Valid RUNNING/ABSENT observations are not errors; UNKNOWN and invalid states
 * preserve the first concrete procfs error, then the operation errno. */
static inline int
process_inventory_presence_errno(enum process_presence presence,
				 int snapshot_error, int operation_errno)
{
	if (presence == PROCESS_PRESENCE_RUNNING ||
	    presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (snapshot_error > 0)
		return snapshot_error;
	if (operation_errno > 0)
		return operation_errno;
	return EIO;
}

struct process_identity {
	pid_t pid;
	unsigned long long start_time;
	unsigned long long argv0_hash;
	unsigned long long argv1_hash;
	unsigned long long argv2_hash;
	char comm[16];
	/* Truncated comm prefixes need argv evidence, even if procfs reports >15 bytes. */
	unsigned char comm_truncated;
};

/* Stable hash shared by procfs snapshots and callers checking a known argv item. */
static inline unsigned long long
process_inventory_argument_hash(const char *value, size_t length)
{
	unsigned long long hash = 1469598103934665603ULL;
	size_t i;

	for (i = 0; i < length; i++) {
		hash ^= (unsigned char)value[i];
		hash *= 1099511628211ULL;
	}
	return hash;
}

static inline int
process_identity_argv2_matches(const struct process_identity *identity,
			       const char *expected)
{
	return identity && expected && *expected &&
	       identity->argv2_hash ==
	       process_inventory_argument_hash(expected, strlen(expected));
}

struct process_snapshot {
	enum process_presence state;
	struct process_identity *items;
	size_t count;
	int error;
	void (*release_items)(void *context, void *pointer);
	void *release_context;
};

/*
 * dir_read: 1 = entry, 0 = clean EOF, -1 = error (errno is set).
 * read_file: 0 = complete file, -1 = error or truncation.
 */
struct process_inventory_ops {
	void *(*dir_open)(void *context, const char *path);
	int (*dir_read)(void *context, void *directory, char *name,
			size_t capacity);
	/* 0 = closed, -1 = failure (errno is set). */
	int (*dir_close)(void *context, void *directory);
	int (*read_file)(void *context, const char *path, char *buffer,
		 size_t capacity, size_t *length);
	void *(*allocate)(void *context, size_t size);
	void *(*reallocate)(void *context, void *pointer, size_t size);
	void (*release)(void *context, void *pointer);
};

/* A NULL snapshot returns UNKNOWN and sets errno to EINVAL. */
enum process_presence
process_inventory_scan_with_ops(const char *process_name,
				struct process_snapshot *snapshot,
				const struct process_inventory_ops *ops,
				void *context);

enum process_presence
process_identity_validate_with_ops(const char *process_name,
				   const struct process_identity *identity,
				   const struct process_inventory_ops *ops,
				   void *context);

enum process_presence
process_inventory_scan(const char *process_name, struct process_snapshot *snapshot);

/* Read one known PID without scanning unrelated /proc entries. */
enum process_presence
process_inventory_read_pid(const char *process_name, pid_t pid,
                           struct process_identity *identity,
                           int *identity_error);

/* Tri-state process query for callers that must distinguish UNKNOWN from ABSENT. */
enum process_presence
pids_presence(const char *process_name);

enum process_presence
process_identity_validate(const char *process_name,
			  const struct process_identity *identity);

static inline void
process_snapshot_release(struct process_snapshot *snapshot)
{
	if (!snapshot)
		return;
	if (snapshot->items) {
		if (snapshot->release_items)
			snapshot->release_items(snapshot->release_context,
					       snapshot->items);
		else
			free(snapshot->items);
	}
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->state = PROCESS_PRESENCE_UNKNOWN;
}

#endif
