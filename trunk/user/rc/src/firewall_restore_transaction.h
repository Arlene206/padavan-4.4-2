#ifndef PADAVAN_FIREWALL_RESTORE_TRANSACTION_H
#define PADAVAN_FIREWALL_RESTORE_TRANSACTION_H
#include <stddef.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

#define FIREWALL_RESTORE_TX_MAX_SNAPSHOTS 8
#define FIREWALL_RESTORE_TX_MAX_CLEANUP_PATHS 8
#define FIREWALL_RESTORE_TX_FAMILY_SIZE 12
#define FIREWALL_RESTORE_TX_TABLE_SIZE 16
#define FIREWALL_RESTORE_TX_PATH_SIZE 256

typedef struct {
	char family[FIREWALL_RESTORE_TX_FAMILY_SIZE];
	char table[FIREWALL_RESTORE_TX_TABLE_SIZE];
	char path[FIREWALL_RESTORE_TX_PATH_SIZE];
} firewall_restore_snapshot_t;

typedef struct {
	int failed;
	int rollback_failed;
	int rollback_attempted;
	int cleanup_failed;
	int cleanup_untracked;
	size_t snapshot_count;
	firewall_restore_snapshot_t snapshots[FIREWALL_RESTORE_TX_MAX_SNAPSHOTS];
	size_t cleanup_path_count;
	char cleanup_paths[FIREWALL_RESTORE_TX_MAX_CLEANUP_PATHS][FIREWALL_RESTORE_TX_PATH_SIZE];
} firewall_restore_transaction_t;

typedef int (*firewall_restore_snapshot_fn)(const char *, const char *, char *, size_t, void *);
typedef int (*firewall_restore_command_fn)(const char *, const char *, const char *, int, void *);
typedef int (*firewall_restore_remove_fn)(const char *, void *);

static int
firewall_restore_transaction_family_is_safe(const char *family)
{
	return family &&
	       (strcmp(family, "iptables") == 0 || strcmp(family, "ip6tables") == 0);
}

static int
firewall_restore_transaction_table_is_safe(const char *table)
{
	return table && (strcmp(table, "filter") == 0 ||
			 strcmp(table, "nat") == 0 ||
			 strcmp(table, "mangle") == 0 ||
			 strcmp(table, "raw") == 0);
}

/* Shell-safe paths must be direct children of /tmp. */
static int
firewall_restore_transaction_path_is_safe(const char *path)
{
	size_t i;

	/*
	 * strncmp stops at the first NUL, so short caller strings are rejected
	 * without indexing beyond their allocated object.
	 */
	if (!path || strlen(path) >= FIREWALL_RESTORE_TX_PATH_SIZE ||
	    strncmp(path, "/tmp/", 5) != 0 ||
	    path[5] == '\0' || strcmp(path + 5, ".") == 0)
		return 0;

	for (i = 5; path[i]; ++i) {
		unsigned char ch = (unsigned char)path[i];
		if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
		      (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-'))
			return 0;
		if (ch == '.' && path[i + 1] == '.')
			return 0;
	}
	return 1;
}

static int
firewall_restore_transaction_find(const firewall_restore_transaction_t *tx,
				  const char *family, const char *table)
{
	size_t i;
	if (!tx || !family || !table)
		return -1;
	for (i = 0; i < tx->snapshot_count; ++i)
		if (strcmp(tx->snapshots[i].family, family) == 0 &&
		    strcmp(tx->snapshots[i].table, table) == 0)
			return (int)i;
	return -1;
}

static void
firewall_restore_transaction_reset(firewall_restore_transaction_t *tx)
{
	if (tx)
		memset(tx, 0, sizeof(*tx));
}

static int
firewall_restore_transaction_ok(const firewall_restore_transaction_t *tx)
{
	return tx && !tx->failed;
}

/* Map any failed apply, rollback, or retained snapshot cleanup to an error. */
static int
firewall_restore_transaction_status(const firewall_restore_transaction_t *tx)
{
	if (!tx)
		return EINVAL;
	if (tx->failed || tx->rollback_failed || tx->cleanup_failed ||
	    tx->cleanup_untracked)
		return EIO;
	return 0;
}

static int
firewall_restore_transaction_rollback_failed(const firewall_restore_transaction_t *tx)
{
	return tx && tx->rollback_failed;
}

/*
 * Roll back every known table in reverse application order. If any rollback
 * fails, retain all original snapshots so the mixed state remains recoverable.
 */
/*
 * Remove completed snapshots without forgetting paths that could not be
 * unlinked. Failed rollback snapshots never enter this cleanup path.
 */
/* Partial snapshots are cleanup-only: never replay them as rollback sources. */
static int
firewall_restore_transaction_retain_cleanup_path(firewall_restore_transaction_t *tx,
						 const char *path)
{
	size_t i;

	if (!tx || !firewall_restore_transaction_path_is_safe(path))
		return -1;
	for (i = 0; i < tx->snapshot_count; ++i)
		if (strcmp(tx->snapshots[i].path, path) == 0)
			return 0;
	for (i = 0; i < tx->cleanup_path_count; ++i)
		if (strcmp(tx->cleanup_paths[i], path) == 0)
			return 0;
	if (tx->cleanup_path_count >= FIREWALL_RESTORE_TX_MAX_CLEANUP_PATHS) {
		tx->cleanup_failed = 1;
		tx->cleanup_untracked = 1;
		return -1;
	}
	strncpy(tx->cleanup_paths[tx->cleanup_path_count], path,
		sizeof(tx->cleanup_paths[tx->cleanup_path_count]) - 1);
	tx->cleanup_paths[tx->cleanup_path_count][
		sizeof(tx->cleanup_paths[tx->cleanup_path_count]) - 1] = '\0';
	++tx->cleanup_path_count;
	return 0;
}

static int
firewall_restore_transaction_cleanup_snapshots(firewall_restore_transaction_t *tx,
						firewall_restore_remove_fn remove_fn,
						void *context)
{
	size_t i, retained_snapshots, retained_cleanup_paths;
	int failed;

	if (!tx)
		return -1;
	if ((tx->snapshot_count || tx->cleanup_path_count) && !remove_fn) {
		tx->cleanup_failed = 1;
		return -1;
	}
	retained_snapshots = 0;
	failed = 0;
	for (i = 0; i < tx->snapshot_count; ++i) {
		if (remove_fn(tx->snapshots[i].path, context) != 0) {
			if (retained_snapshots != i)
				tx->snapshots[retained_snapshots] = tx->snapshots[i];
			++retained_snapshots;
			failed = 1;
		}
	}
	tx->snapshot_count = retained_snapshots;

	retained_cleanup_paths = 0;
	for (i = 0; i < tx->cleanup_path_count; ++i) {
		if (remove_fn(tx->cleanup_paths[i], context) != 0) {
			if (retained_cleanup_paths != i)
				memcpy(tx->cleanup_paths[retained_cleanup_paths],
				       tx->cleanup_paths[i],
				       sizeof(tx->cleanup_paths[retained_cleanup_paths]));
			++retained_cleanup_paths;
			failed = 1;
		}
	}
	tx->cleanup_path_count = retained_cleanup_paths;
	tx->cleanup_failed = failed;
	return failed ? -1 : 0;
}

/*
 * Do not forget a prior transaction when starting a new one. A failed
 * rollback is an operator-recovery condition; otherwise retry pending
 * snapshot cleanup and reset only after every tracked path is gone.
 */
static int
firewall_restore_transaction_prepare_reset(firewall_restore_transaction_t *tx,
					   firewall_restore_remove_fn remove_fn,
					   void *context)
{
	if (!tx || tx->rollback_failed || tx->cleanup_untracked)
		return -1;
	if ((tx->snapshot_count || tx->cleanup_path_count) &&
	    firewall_restore_transaction_cleanup_snapshots(tx, remove_fn, context) != 0)
		return -1;
	if (tx->snapshot_count || tx->cleanup_path_count)
		return -1;

	firewall_restore_transaction_reset(tx);
	return 0;
}

static int
firewall_restore_transaction_abort(firewall_restore_transaction_t *tx,
				   firewall_restore_command_fn command_fn,
				   firewall_restore_remove_fn remove_fn,
				   void *context)
{
	size_t i;

	if (!tx)
		return -1;
	tx->failed = 1;
	if (tx->rollback_attempted)
		return tx->rollback_failed ? -1 :
			firewall_restore_transaction_cleanup_snapshots(tx, remove_fn, context);

	tx->rollback_attempted = 1;
	if (tx->snapshot_count && (!command_fn || !remove_fn))
		tx->rollback_failed = 1;

	if (command_fn) {
		for (i = tx->snapshot_count; i > 0; --i) {
			firewall_restore_snapshot_t *s = &tx->snapshots[i - 1];
			if (command_fn(s->family, s->table, s->path, 1, context) != 0)
				tx->rollback_failed = 1;
		}
	} else if (tx->snapshot_count) {
		tx->rollback_failed = 1;
	}

	if (tx->rollback_failed)
		return -1;

	return firewall_restore_transaction_cleanup_snapshots(tx, remove_fn, context);
}

static int
firewall_restore_transaction_abort_preserving_errno(
					   firewall_restore_transaction_t *tx,
					   firewall_restore_command_fn command_fn,
					   firewall_restore_remove_fn remove_fn,
					   void *context);

/*
 * Save each family/table once before its first mutation. A failed restore also
 * rolls back that same table because restore may partially apply before exit.
 */
static int
firewall_restore_transaction_apply(firewall_restore_transaction_t *tx,
				   const char *family, const char *table,
				   const char *rule_path,
				   firewall_restore_snapshot_fn snapshot_fn,
				   firewall_restore_command_fn command_fn,
				   firewall_restore_remove_fn remove_fn,
				   void *context)
{
	int index, snapshot_status, snapshot_path_terminated;
	int snapshot_path_safe, snapshot_untracked, saved_errno;
	char snapshot_path[FIREWALL_RESTORE_TX_PATH_SIZE];
	size_t i;

	if (!tx) {
		errno = EINVAL;
		return -1;
	}
	if (tx->failed) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	if (!firewall_restore_transaction_family_is_safe(family) ||
	    !firewall_restore_transaction_table_is_safe(table) ||
	    !firewall_restore_transaction_path_is_safe(rule_path) ||
	    !snapshot_fn || !command_fn || !remove_fn) {
		errno = EINVAL;
		(void)firewall_restore_transaction_abort_preserving_errno(
			tx, command_fn, remove_fn, context);
		return -1;
	}

	index = firewall_restore_transaction_find(tx, family, table);
	if (index < 0) {
		if (tx->snapshot_count >= FIREWALL_RESTORE_TX_MAX_SNAPSHOTS) {
			errno = ENOSPC;
			(void)firewall_restore_transaction_abort_preserving_errno(
				tx, command_fn, remove_fn, context);
			return -1;
		}
		/*
		 * Poison the complete output object before the callback. A callback that
		 * fills every byte without a terminator must not make strlen() read past
		 * the buffer or allow a truncated path to be tracked as a real snapshot.
		 */
		memset(snapshot_path, 'X', sizeof(snapshot_path));
		snapshot_path[0] = '\0';
		errno = 0;
		snapshot_status = snapshot_fn(family, table, snapshot_path,
					      sizeof(snapshot_path), context);
		saved_errno = errno;
		snapshot_path_terminated =
			memchr(snapshot_path, '\0', sizeof(snapshot_path)) != NULL;
		snapshot_path_safe = snapshot_path_terminated &&
			firewall_restore_transaction_path_is_safe(snapshot_path);
		snapshot_untracked = 0;
		if (snapshot_status != 0 || !snapshot_path_safe) {
			if (snapshot_status != 0)
				saved_errno = saved_errno > 0 ? saved_errno : EIO;
			else
				saved_errno = EINVAL;
			if (snapshot_path_safe) {
				for (i = 0; i < tx->snapshot_count; ++i)
					if (strcmp(tx->snapshots[i].path, snapshot_path) == 0)
						break;
				if (i == tx->snapshot_count) {
					for (i = 0; i < tx->cleanup_path_count; ++i)
						if (strcmp(tx->cleanup_paths[i], snapshot_path) == 0)
							break;
					if (i == tx->cleanup_path_count &&
					    remove_fn(snapshot_path, context) != 0)
						(void)firewall_restore_transaction_retain_cleanup_path(tx, snapshot_path);
				}
			} else if (snapshot_path[0] != '\0' || snapshot_status == 0) {
				/* We cannot safely remove or track this possible callback artifact. */
				snapshot_untracked = 1;
			}
			errno = saved_errno;
			(void)firewall_restore_transaction_abort_preserving_errno(
				tx, command_fn, remove_fn, context);
			if (snapshot_untracked) {
				tx->cleanup_failed = 1;
				tx->cleanup_untracked = 1;
			}
			return -1;
		}
		for (i = 0; i < tx->snapshot_count; ++i) {
			if (strcmp(tx->snapshots[i].path, snapshot_path) == 0) {
				errno = EEXIST;
				(void)firewall_restore_transaction_abort_preserving_errno(
					tx, command_fn, remove_fn, context);
				return -1;
			}
		}

		index = (int)tx->snapshot_count;
		strncpy(tx->snapshots[index].family, family, sizeof(tx->snapshots[index].family) - 1);
		tx->snapshots[index].family[sizeof(tx->snapshots[index].family) - 1] = '\0';
		strncpy(tx->snapshots[index].table, table, sizeof(tx->snapshots[index].table) - 1);
		tx->snapshots[index].table[sizeof(tx->snapshots[index].table) - 1] = '\0';
		strncpy(tx->snapshots[index].path, snapshot_path, sizeof(tx->snapshots[index].path) - 1);
		tx->snapshots[index].path[sizeof(tx->snapshots[index].path) - 1] = '\0';
		++tx->snapshot_count;
	}

	errno = 0;
	if (command_fn(family, table, rule_path, 0, context) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		(void)firewall_restore_transaction_abort_preserving_errno(
			tx, command_fn, remove_fn, context);
		return -1;
	}
	return 0;
}

/*
 * Rollback and snapshot cleanup are secondary actions. Preserve the errno
 * that caused the abort even when a restore or unlink callback changes it.
 */
static int
firewall_restore_transaction_abort_preserving_errno(
					   firewall_restore_transaction_t *tx,
					   firewall_restore_command_fn command_fn,
					   firewall_restore_remove_fn remove_fn,
					   void *context)
{
	int saved_errno = errno ? errno : EIO;
	int result;

	result = firewall_restore_transaction_abort(tx, command_fn, remove_fn,
						    context);
	errno = saved_errno;
	return result;
}

/* A successful transaction keeps the new rules and removes its snapshots. */
static int
firewall_restore_transaction_finish(firewall_restore_transaction_t *tx,
				    firewall_restore_remove_fn remove_fn,
				    void *context)
{
	if (!tx || tx->failed)
		return -1;
	return firewall_restore_transaction_cleanup_snapshots(tx, remove_fn, context);
}

/*
 * Rule builders may return a positive module bitmask on success. Encode
 * positive errno-style failures below zero without colliding with -1, the
 * generic staging-failure sentinel.
 */
static int
firewall_restore_transaction_encode_builder_error(int status)
{
	if (status <= 0 || status >= INT_MAX)
		return -1;
	return -status - 1;
}

/* Capture builder failures in the same sticky rollback boundary as restores. */
static int
firewall_restore_transaction_record_builder_status(
	firewall_restore_transaction_t *tx, int builder_status, int builder_errno)
{
	int status;

	if (!tx) {
		errno = EINVAL;
		return EINVAL;
	}
	if (builder_status >= 0)
		return 0;
	if (builder_status == -1)
		status = builder_errno > 0 ? builder_errno : EIO;
	else if (builder_status == INT_MIN)
		status = EIO;
	else
		status = -builder_status - 1;
	if (status <= 0)
		status = EIO;
	tx->failed = 1;
	errno = status;
	return status;
}

#endif
