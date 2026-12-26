#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../firewall_restore_transaction.h"

#define CALL_LIMIT 64
#define CALL_SIZE 160
typedef struct {
	char calls[CALL_LIMIT][CALL_SIZE];
	int call_count, snapshot_count, apply_count, rollback_count, remove_count, path_sequence;
	char fail_snapshot_family[16], fail_snapshot_table[16];
	char fail_apply_family[16], fail_apply_table[16];
	char fail_rollback_family[16], fail_rollback_table[16];
	char fail_remove_path[FIREWALL_RESTORE_TX_PATH_SIZE];
	int remove_attempt_count;
	int partial_snapshot_failure;
	int unterminated_snapshot;
	int unsafe_snapshot_success;
	int snapshot_errno, apply_errno, rollback_errno, remove_errno;
} test_context_t;

static void
record_call(test_context_t *t, const char *action, const char *family,
	    const char *table, const char *path)
{
	int n;
	assert(t->call_count < CALL_LIMIT);
	n = snprintf(t->calls[t->call_count], sizeof(t->calls[t->call_count]),
		     "%s:%s:%s:%s", action, family, table, path ? path : "");
	assert(n > 0 && (size_t)n < sizeof(t->calls[t->call_count]));
	++t->call_count;
}

static int
test_snapshot(const char *family, const char *table, char *path,
	      size_t path_size, void *context)
{
	test_context_t *t = (test_context_t *)context;
	int n;
	if (t->unterminated_snapshot) {
		memcpy(path, "/tmp/", 5);
		memset(path + 5, 'x', path_size - 5);
		++t->snapshot_count;
		return 0;
	}
	if (t->unsafe_snapshot_success) {
		n = snprintf(path, path_size, "/var/tmp/snapshot-%d", t->path_sequence++);
		assert(n > 0 && (size_t)n < path_size);
		++t->snapshot_count;
		return 0;
	}
	if (strcmp(t->fail_snapshot_family, family) == 0 &&
	    strcmp(t->fail_snapshot_table, table) == 0) {
		if (t->partial_snapshot_failure) {
			n = snprintf(path, path_size, "/tmp/snapshot-%d", t->path_sequence++);
			assert(n > 0 && (size_t)n < path_size);
			record_call(t, "snapshot-partial", family, table, path);
		}
		record_call(t, "snapshot-fail", family, table, "");
		if (t->snapshot_errno)
			errno = t->snapshot_errno;
		return -1;
	}
	n = snprintf(path, path_size, "/tmp/snapshot-%d", t->path_sequence++);
	assert(n > 0 && (size_t)n < path_size);
	record_call(t, "snapshot", family, table, path);
	++t->snapshot_count;
	return 0;
}

static int
test_command(const char *family, const char *table, const char *path,
	     int rollback, void *context)
{
	test_context_t *t = (test_context_t *)context;
	record_call(t, rollback ? "rollback" : "apply", family, table, path);
	if (rollback) {
		++t->rollback_count;
		if (t->rollback_errno)
			errno = t->rollback_errno;
		if (strcmp(t->fail_rollback_family, family) == 0 &&
		    strcmp(t->fail_rollback_table, table) == 0)
			return -1;
	} else {
		++t->apply_count;
		if (strcmp(t->fail_apply_family, family) == 0 &&
		    strcmp(t->fail_apply_table, table) == 0) {
			if (t->apply_errno)
				errno = t->apply_errno;
			return -1;
		}
	}
	return 0;
}

static int
test_remove(const char *path, void *context)
{
	test_context_t *t = (test_context_t *)context;
	assert(firewall_restore_transaction_path_is_safe(path));
	++t->remove_attempt_count;
	if (strcmp(t->fail_remove_path, path) == 0) {
		record_call(t, "remove-fail", "", "", path);
		errno = t->remove_errno > 0 ? t->remove_errno : EACCES;
		return -1;
	}
	record_call(t, "remove", "", "", path);
	++t->remove_count;
	if (t->remove_errno)
		errno = t->remove_errno;
	return 0;
}

static void
test_success(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter2.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat", "/tmp/nat.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(tx.snapshot_count == 2 && t.snapshot_count == 2 && t.apply_count == 3);
	assert(t.rollback_count == 0);
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == 0);
	assert(firewall_restore_transaction_ok(&tx) && tx.snapshot_count == 0);
	assert(firewall_restore_transaction_status(&tx) == 0);
	assert(t.remove_count == 2);
}

static void
test_apply_failure_reverse_rollback(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	strcpy(t.fail_apply_family, "iptables");
	strcpy(t.fail_apply_table, "nat");
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat", "/tmp/nat.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(!firewall_restore_transaction_ok(&tx));
	assert(!firewall_restore_transaction_rollback_failed(&tx));
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(t.rollback_count == 2 && t.remove_count == 2 && tx.snapshot_count == 0);
	assert(strcmp(t.calls[4], "rollback:iptables:nat:/tmp/snapshot-1") == 0);
	assert(strcmp(t.calls[5], "rollback:iptables:filter:/tmp/snapshot-0") == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "raw", "/tmp/raw.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(t.apply_count == 2);
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == -1);
}

static void
test_apply_failure_preserves_primary_errno(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	strcpy(t.fail_apply_family, "iptables");
	strcpy(t.fail_apply_table, "nat");
	t.apply_errno = ENOSPC;
	t.rollback_errno = ERANGE;
	t.remove_errno = EACCES;
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == 0);
	errno = 0;
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat",
		"/tmp/nat.rules", test_snapshot, test_command, test_remove, &t) == -1);
	assert(errno == ENOSPC);
	assert(t.rollback_count == 2 && t.remove_count == 2);
	assert(!firewall_restore_transaction_rollback_failed(&tx));
}

static void
test_snapshot_failure_preserves_primary_errno(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	strcpy(t.fail_snapshot_family, "ip6tables");
	strcpy(t.fail_snapshot_table, "nat");
	t.snapshot_errno = EPERM;
	t.rollback_errno = ERANGE;
	t.remove_errno = EACCES;
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == 0);
	errno = 0;
	assert(firewall_restore_transaction_apply(&tx, "ip6tables", "nat",
		"/tmp/ip6-nat.rules", test_snapshot, test_command, test_remove, &t) == -1);
	assert(errno == EPERM);
	assert(t.rollback_count == 1 && t.remove_count == 1);
}

static void
test_invalid_snapshot_output_sets_deterministic_errno(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	t.unsafe_snapshot_success = 1;
	firewall_restore_transaction_reset(&tx);
	errno = EBUSY;
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == -1);
	assert(errno == EINVAL);
	assert(tx.failed && tx.cleanup_untracked && tx.cleanup_failed);
}

static void
test_snapshot_failure_rolls_back_prior_tables(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	strcpy(t.fail_snapshot_family, "ip6tables");
	strcpy(t.fail_snapshot_table, "nat");
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "ip6tables", "nat", "/tmp/ip6-nat.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(t.apply_count == 1 && t.rollback_count == 1 && t.remove_count == 1);
	assert(strcmp(t.calls[3], "rollback:iptables:filter:/tmp/snapshot-0") == 0);
	assert(tx.snapshot_count == 0);
}

static void
test_partial_snapshot_cleanup_failure_is_retryable(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);

	strcpy(t.fail_snapshot_family, "iptables");
	strcpy(t.fail_snapshot_table, "nat");
	t.partial_snapshot_failure = 1;
	strcpy(t.fail_remove_path, "/tmp/snapshot-1");
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat", "/tmp/nat.rules",
		test_snapshot, test_command, test_remove, &t) == -1);

	/* The prior table was restored; the incomplete snapshot is cleanup-only. */
	assert(!firewall_restore_transaction_rollback_failed(&tx));
	assert(tx.snapshot_count == 0 && tx.cleanup_path_count == 1);
	assert(tx.cleanup_failed);
	assert(strcmp(tx.cleanup_paths[0], "/tmp/snapshot-1") == 0);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(t.rollback_count == 1 && t.remove_count == 1);
	assert(t.remove_attempt_count == 3);

	/* A later rebuild must retry the orphan cleanup before resetting state. */
	t.fail_remove_path[0] = '\0';
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == 0);
	assert(tx.snapshot_count == 0 && tx.cleanup_path_count == 0);
	assert(!tx.cleanup_failed && !tx.failed);
	assert(t.remove_attempt_count == 4 && t.remove_count == 2);
}

static void
test_rollback_failure_retains_snapshots(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	strcpy(t.fail_apply_family, "iptables");
	strcpy(t.fail_apply_table, "nat");
	strcpy(t.fail_rollback_family, "iptables");
	strcpy(t.fail_rollback_table, "nat");
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat", "/tmp/nat.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(firewall_restore_transaction_rollback_failed(&tx));
	assert(t.rollback_count == 2 && t.remove_count == 0 && tx.snapshot_count == 2);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(strcmp(t.calls[4], "rollback:iptables:nat:/tmp/snapshot-1") == 0);
	assert(strcmp(t.calls[5], "rollback:iptables:filter:/tmp/snapshot-0") == 0);
	assert(strcmp(tx.snapshots[0].path, "/tmp/snapshot-0") == 0);
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == -1);
	assert(t.remove_count == 0);
}

static void
test_path_validation_rejects_short_and_non_child_paths(void)
{
	char empty_path[] = "";
	char slash_path[] = "/";
	char tmp_path[] = "/tmp";
	char tmp_slash_path[] = "/tmp/";
	char dot_path[] = "/tmp/.";
	char maximum_path[FIREWALL_RESTORE_TX_PATH_SIZE];
	char oversized_path[FIREWALL_RESTORE_TX_PATH_SIZE + 8];

	/* ASan catches any attempt to inspect past these short string objects. */
	assert(!firewall_restore_transaction_path_is_safe(empty_path));
	assert(!firewall_restore_transaction_path_is_safe(slash_path));
	assert(!firewall_restore_transaction_path_is_safe(tmp_path));
	assert(!firewall_restore_transaction_path_is_safe(tmp_slash_path));
	assert(!firewall_restore_transaction_path_is_safe(dot_path));
	assert(firewall_restore_transaction_path_is_safe("/tmp/.hidden"));
	assert(firewall_restore_transaction_path_is_safe("/tmp/snapshot-123"));

	/* Fixed-size transaction storage must never silently truncate a safe path. */
	memcpy(maximum_path, "/tmp/", 5);
	memset(maximum_path + 5, 'a', sizeof(maximum_path) - 6);
	maximum_path[sizeof(maximum_path) - 1] = '\0';
	assert(strlen(maximum_path) == FIREWALL_RESTORE_TX_PATH_SIZE - 1);
	assert(firewall_restore_transaction_path_is_safe(maximum_path));

	memcpy(oversized_path, "/tmp/", 5);
	memset(oversized_path + 5, 'a', sizeof(oversized_path) - 6);
	oversized_path[sizeof(oversized_path) - 1] = '\0';
	assert(strlen(oversized_path) >= FIREWALL_RESTORE_TX_PATH_SIZE);
	assert(!firewall_restore_transaction_path_is_safe(oversized_path));
}

static void
test_abort_and_invalid_tokens(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "raw", "/tmp/raw.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_abort(&tx, test_command, test_remove, &t) == 0);
	assert(!firewall_restore_transaction_ok(&tx) && t.rollback_count == 1 && t.remove_count == 1);

	firewall_restore_transaction_reset(&tx);
	memset(&t, 0, sizeof(t));
	assert(firewall_restore_transaction_apply(&tx, "iptables;touch", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(!firewall_restore_transaction_ok(&tx));
	assert(t.snapshot_count == 0 && t.apply_count == 0 && t.rollback_count == 0 && t.remove_count == 0);
	assert(firewall_restore_transaction_path_is_safe("/tmp/ipt_filter.ABC123"));
	assert(!firewall_restore_transaction_path_is_safe("/tmp/filter.rules;touch"));
	assert(!firewall_restore_transaction_path_is_safe("/tmp/../outside"));
	assert(!firewall_restore_transaction_path_is_safe("/var/tmp/filter.rules"));
}

static void
test_cleanup_failure_retains_snapshot_for_retry(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "ip6tables", "filter", "/tmp/ip6-filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	strcpy(t.fail_remove_path, "/tmp/snapshot-0");
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == -1);
	assert(firewall_restore_transaction_ok(&tx));
	assert(tx.cleanup_failed && tx.snapshot_count == 1);
	assert(strcmp(tx.snapshots[0].path, "/tmp/snapshot-0") == 0);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(t.remove_attempt_count == 1 && t.remove_count == 0);
	t.fail_remove_path[0] = '\0';
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == 0);
	assert(!tx.cleanup_failed && tx.snapshot_count == 0);
	assert(t.remove_attempt_count == 2 && t.remove_count == 1);
}

static void
test_abort_cleanup_failure_is_retryable(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "ip6tables", "nat", "/tmp/ip6-nat.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	strcpy(t.fail_remove_path, "/tmp/snapshot-0");
	assert(firewall_restore_transaction_abort(&tx, test_command, test_remove, &t) == -1);
	assert(!firewall_restore_transaction_rollback_failed(&tx));
	assert(tx.cleanup_failed && tx.snapshot_count == 1);
	assert(t.rollback_count == 1 && t.remove_attempt_count == 1);
	t.fail_remove_path[0] = '\0';
	assert(firewall_restore_transaction_abort(&tx, test_command, test_remove, &t) == 0);
	assert(t.rollback_count == 1 && t.remove_attempt_count == 2 && t.remove_count == 1);
	assert(!tx.cleanup_failed && tx.snapshot_count == 0);
}

static void
test_prepare_reset_refuses_cleanup_failure_then_retries(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "ip6tables", "filter", "/tmp/ip6-filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	strcpy(t.fail_remove_path, "/tmp/snapshot-0");
	assert(firewall_restore_transaction_finish(&tx, test_remove, &t) == -1);
	assert(tx.cleanup_failed && tx.snapshot_count == 1);

	/* A failed retry must not reset or lose the still-present snapshot path. */
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == -1);
	assert(tx.cleanup_failed && tx.snapshot_count == 1);
	assert(strcmp(tx.snapshots[0].path, "/tmp/snapshot-0") == 0);
	assert(t.remove_attempt_count == 2 && t.remove_count == 0);

	t.fail_remove_path[0] = '\0';
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == 0);
	assert(tx.snapshot_count == 0 && !tx.cleanup_failed && !tx.failed);
	assert(t.remove_attempt_count == 3 && t.remove_count == 1);
}

static void
test_prepare_reset_preserves_failed_rollback_recovery_set(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	strcpy(t.fail_apply_family, "iptables");
	strcpy(t.fail_apply_table, "nat");
	strcpy(t.fail_rollback_family, "iptables");
	strcpy(t.fail_rollback_table, "nat");
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "nat", "/tmp/nat.rules",
		test_snapshot, test_command, test_remove, &t) == -1);
	assert(firewall_restore_transaction_rollback_failed(&tx));
	assert(tx.snapshot_count == 2 && t.remove_attempt_count == 0);

	/* Recovery snapshots are evidence for an incomplete rollback, not garbage. */
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == -1);
	assert(firewall_restore_transaction_rollback_failed(&tx));
	assert(tx.snapshot_count == 2 && t.remove_attempt_count == 0);
	assert(strcmp(tx.snapshots[0].path, "/tmp/snapshot-0") == 0);
	assert(strcmp(tx.snapshots[1].path, "/tmp/snapshot-1") == 0);
}

static void
test_snapshot_output_contract_fails_closed(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	t.unterminated_snapshot = 1;
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == -1);
	assert(tx.failed && tx.cleanup_failed && tx.cleanup_untracked);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(tx.snapshot_count == 0 && tx.cleanup_path_count == 0);
	assert(t.snapshot_count == 1 && t.apply_count == 0);
	assert(t.rollback_count == 0 && t.remove_attempt_count == 0);
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == -1);
	assert(tx.cleanup_untracked && tx.cleanup_failed);

	firewall_restore_transaction_reset(&tx);
	memset(&t, 0, sizeof(t));
	t.unsafe_snapshot_success = 1;
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == -1);
	assert(tx.failed && tx.cleanup_failed && tx.cleanup_untracked);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(tx.snapshot_count == 0 && tx.cleanup_path_count == 0);
	assert(t.snapshot_count == 1 && t.apply_count == 0);
	assert(t.rollback_count == 0 && t.remove_attempt_count == 0);
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == -1);
	assert(tx.cleanup_untracked && tx.cleanup_failed);
}

static void
test_untracked_cleanup_failure_blocks_reset(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};
	size_t i;

	firewall_restore_transaction_reset(&tx);
	for (i = 0; i < FIREWALL_RESTORE_TX_MAX_CLEANUP_PATHS; ++i) {
		snprintf(tx.cleanup_paths[i], sizeof(tx.cleanup_paths[i]),
			 "/tmp/queued-%lu", (unsigned long)i);
		++tx.cleanup_path_count;
	}
	assert(firewall_restore_transaction_retain_cleanup_path(
		&tx, "/tmp/untracked-overflow") == -1);
	assert(tx.cleanup_untracked);
	assert(firewall_restore_transaction_status(&tx) == EIO);
	assert(firewall_restore_transaction_prepare_reset(&tx, test_remove, &t) == -1);
	assert(tx.cleanup_untracked && tx.cleanup_failed);
	assert(t.remove_attempt_count == 0);
}


static void
test_builder_status_records_failures_without_confusing_module_masks(void)
{
	firewall_restore_transaction_t tx;

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_record_builder_status(&tx, 0, 0) == 0);
	assert(firewall_restore_transaction_record_builder_status(&tx, 1, 0) == 0);
	assert(!tx.failed);
	assert(firewall_restore_transaction_encode_builder_error(EPERM) == -2);
	assert(firewall_restore_transaction_encode_builder_error(EACCES) == -EACCES - 1);
	assert(firewall_restore_transaction_record_builder_status(
		&tx, firewall_restore_transaction_encode_builder_error(EPERM), EIO) == EPERM);
	assert(tx.failed && errno == EPERM);

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_record_builder_status(&tx, -1, ENOSPC) == ENOSPC);
	assert(tx.failed && errno == ENOSPC);
	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_record_builder_status(&tx, -1, 0) == EIO);
	assert(tx.failed && errno == EIO);
	assert(firewall_restore_transaction_record_builder_status(NULL, -1, 0) == EINVAL);
}

static void
test_builder_failure_aborts_prior_table_restores(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter", "/tmp/filter.rules",
		test_snapshot, test_command, test_remove, &t) == 0);
	assert(firewall_restore_transaction_record_builder_status(
		&tx, firewall_restore_transaction_encode_builder_error(EACCES), 0) == EACCES);
	assert(firewall_restore_transaction_abort(&tx, test_command, test_remove, &t) == 0);
	assert(t.rollback_count == 1 && t.remove_count == 1 && tx.snapshot_count == 0);
}


static void
test_abort_preserves_primary_errno(void)
{
	firewall_restore_transaction_t tx;
	test_context_t t = {0};

	firewall_restore_transaction_reset(&tx);
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == 0);
	t.rollback_errno = ERANGE;
	t.remove_errno = ENOENT;
	errno = ENOSPC;
	assert(firewall_restore_transaction_abort_preserving_errno(
		&tx, test_command, test_remove, &t) == 0);
	assert(errno == ENOSPC);
	assert(t.rollback_count == 1 && t.remove_count == 1);

	firewall_restore_transaction_reset(&tx);
	t = (test_context_t){0};
	assert(firewall_restore_transaction_apply(&tx, "iptables", "filter",
		"/tmp/filter.rules", test_snapshot, test_command, test_remove, &t) == 0);
	t.rollback_errno = EBUSY;
	t.remove_errno = EACCES;
	errno = 0;
	assert(firewall_restore_transaction_abort_preserving_errno(
		&tx, test_command, test_remove, &t) == 0);
	assert(errno == EIO);
}

int
main(void)
{
	test_abort_preserves_primary_errno();
	test_apply_failure_preserves_primary_errno();
	test_snapshot_failure_preserves_primary_errno();
	test_invalid_snapshot_output_sets_deterministic_errno();
	test_builder_status_records_failures_without_confusing_module_masks();
	test_builder_failure_aborts_prior_table_restores();
	test_cleanup_failure_retains_snapshot_for_retry();
	test_abort_cleanup_failure_is_retryable();
	test_prepare_reset_refuses_cleanup_failure_then_retries();
	test_partial_snapshot_cleanup_failure_is_retryable();
	test_prepare_reset_preserves_failed_rollback_recovery_set();
	test_success();
	test_apply_failure_reverse_rollback();
	test_snapshot_failure_rolls_back_prior_tables();
	test_rollback_failure_retains_snapshots();
	test_abort_and_invalid_tokens();
	test_path_validation_rejects_short_and_non_child_paths();
	test_untracked_cleanup_failure_blocks_reset();
	test_snapshot_output_contract_fails_closed();
	return 0;
}
