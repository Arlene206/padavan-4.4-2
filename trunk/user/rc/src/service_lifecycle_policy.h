#ifndef SERVICE_LIFECYCLE_POLICY_H
#define SERVICE_LIFECYCLE_POLICY_H

#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <process_inventory.h>

#define SERVICE_LIFECYCLE_FORCE_WAIT_SECONDS 3

enum service_lifecycle_result {
	SERVICE_LIFECYCLE_STOPPED = 0,
	SERVICE_LIFECYCLE_FAILED = -1,
	SERVICE_LIFECYCLE_UNKNOWN = -2,
	SERVICE_LIFECYCLE_TIMEOUT = -3,
	SERVICE_LIFECYCLE_CHANGED = -4
};

/* Keep the public errno contract deterministic for every lifecycle result. */
static inline int
service_lifecycle_result_errno(enum service_lifecycle_result result,
			       int operation_errno)
{
	if (result == SERVICE_LIFECYCLE_STOPPED)
		return 0;
	if (operation_errno > 0)
		return operation_errno;
	switch (result) {
	case SERVICE_LIFECYCLE_UNKNOWN:
		return EIO;
	case SERVICE_LIFECYCLE_CHANGED:
		return EAGAIN;
	case SERVICE_LIFECYCLE_TIMEOUT:
		return ETIMEDOUT;
	case SERVICE_LIFECYCLE_FAILED:
	default:
		return EINVAL;
	}
}

/*
 * A dependent daemon must not be stopped until its supervisor has been
 * confirmed absent by the complete lifecycle stop transaction.
 */
static inline int
service_lifecycle_dependent_stop_allowed(int prerequisite_stop_status)
{
	return prerequisite_stop_status == SERVICE_LIFECYCLE_STOPPED;
}

struct service_lifecycle_ops {
	enum process_presence (*scan)(void *context, const char *service_name,
				      struct process_snapshot *snapshot);
	enum process_presence (*validate)(void *context,
					   const char *service_name,
					   const struct process_identity *identity);
	int (*send_signal)(void *context,
			   const struct process_identity *identity,
			   int signal_number);
	int (*sleep_seconds)(void *context, unsigned int seconds);
	enum process_presence (*read_pidfile)(void *context, const char *path,
					       const char *process_name,
					       struct process_identity *identity);
};

struct service_lifecycle_target {
	const char *name;
	const char *pidfile;
	int force_only;
	struct process_snapshot initial;
};


static inline int
service_lifecycle_identity_equal(const struct process_identity *left,
				 const struct process_identity *right)
{
	return left->pid == right->pid &&
		left->start_time == right->start_time &&
		left->argv0_hash == right->argv0_hash &&
		left->argv1_hash == right->argv1_hash &&
		left->argv2_hash == right->argv2_hash &&
		left->comm_truncated == right->comm_truncated &&
		strcmp(left->comm, right->comm) == 0;
}

/* A RUNNING inventory must carry identities; an ABSENT inventory must not. */
static inline int
service_lifecycle_snapshot_matches_presence(
	enum process_presence state, const struct process_snapshot *snapshot)
{
	if (!snapshot || snapshot->state != state)
		return 0;
	if (state == PROCESS_PRESENCE_RUNNING)
		return snapshot->count > 0 && snapshot->items != NULL;
	if (state == PROCESS_PRESENCE_ABSENT)
		return snapshot->count == 0 && snapshot->items == NULL;
	return 0;
}

static inline int
service_lifecycle_targets_require_scan(
	const struct service_lifecycle_target *targets, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		if (!targets[i].pidfile)
			return 1;
	}
	return 0;
}

static inline int
service_lifecycle_targets_require_pidfile_reader(
	const struct service_lifecycle_target *targets, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		if (targets[i].pidfile)
			return 1;
	}
	return 0;
}

static inline enum process_presence
service_lifecycle_scan_target(const struct service_lifecycle_target *target,
			      const struct service_lifecycle_ops *ops,
			      void *context, struct process_snapshot *snapshot)
{
	enum process_presence state;
	struct process_identity identity;

	if (!target->pidfile) {
		errno = 0;
		state = ops->scan(context, target->name, snapshot);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			if (snapshot->error <= 0)
				snapshot->error = errno > 0 ? errno : EIO;
			errno = snapshot->error;
		} else {
			errno = 0;
		}
		return state;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	if (!ops->read_pidfile) {
		snapshot->state = PROCESS_PRESENCE_UNKNOWN;
		snapshot->error = EINVAL;
		errno = EINVAL;
		return snapshot->state;
	}
	errno = 0;
	state = ops->read_pidfile(context, target->pidfile, target->name, &identity);
	snapshot->state = state;
	if (state == PROCESS_PRESENCE_RUNNING) {
		snapshot->items = (struct process_identity *)malloc(sizeof(identity));
		if (!snapshot->items) {
			snapshot->state = PROCESS_PRESENCE_UNKNOWN;
			snapshot->error = ENOMEM;
			errno = ENOMEM;
			return snapshot->state;
		}
		snapshot->items[0] = identity;
		snapshot->count = 1;
		errno = 0;
	} else if (state == PROCESS_PRESENCE_ABSENT) {
		snapshot->count = 0;
		errno = 0;
	} else {
		snapshot->state = PROCESS_PRESENCE_UNKNOWN;
		snapshot->error = errno > 0 ? errno : EIO;
		errno = snapshot->error;
	}
	return snapshot->state;
}

static inline enum process_presence
service_lifecycle_validate_identity(const struct service_lifecycle_target *target,
				    const struct service_lifecycle_ops *ops,
				    void *context,
				    const struct process_identity *identity)
{
	enum process_presence state;
	enum process_presence validation_state;
	struct process_identity confirmed;

	/*
	 * A PID-file target is selected by both its process generation and the
	 * current contents of its configured PID file. Re-read that authority
	 * immediately before every signal; validating only the old PID would
	 * still signal a detached instance after the path was replaced.
	 */
	if (target->pidfile) {
		struct process_identity current;

		if (!ops->read_pidfile) {
			errno = EINVAL;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		errno = 0;
		state = ops->read_pidfile(context, target->pidfile,
					  target->name, &current);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			if (errno <= 0)
				errno = EIO;
			return state;
		}
		if (state == PROCESS_PRESENCE_ABSENT) {
			/*
			 * A missing file is not proof that the previously selected
			 * process exited. Do not authorize follow-up while that exact
			 * generation remains alive but has lost its authority path.
			 */
			errno = 0;
			state = ops->validate(context, target->name, identity);
			if (state == PROCESS_PRESENCE_ABSENT) {
				/*
				 * The captured process is now confirmed absent. Re-read the
				 * authority path before reporting STOPPED: a replacement may
				 * have published its PID file during the identity check.
				 */
				errno = 0;
				state = ops->read_pidfile(context, target->pidfile,
							  target->name, &current);
				if (state == PROCESS_PRESENCE_ABSENT) {
					errno = 0;
					return state;
				}
				if (state == PROCESS_PRESENCE_UNKNOWN) {
					if (errno <= 0)
						errno = EIO;
					return state;
				}
				if (state == PROCESS_PRESENCE_RUNNING) {
					errno = EAGAIN;
					return PROCESS_PRESENCE_UNKNOWN;
				}
				errno = EIO;
				return PROCESS_PRESENCE_UNKNOWN;
			}
			if (state == PROCESS_PRESENCE_UNKNOWN) {
				if (errno <= 0)
					errno = EIO;
				return state;
			}
			if (state == PROCESS_PRESENCE_RUNNING) {
				errno = EAGAIN;
				return PROCESS_PRESENCE_UNKNOWN;
			}
			errno = EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (state != PROCESS_PRESENCE_RUNNING) {
			errno = EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (!service_lifecycle_identity_equal(&current, identity)) {
			/*
			 * The authority path now selects another process generation.
			 * Even if the captured generation has exited, do not let this
			 * stale stop plan report success while a replacement service
			 * may already be running.
			 */
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}

	errno = 0;
	validation_state = ops->validate(context, target->name, identity);
	if (validation_state == PROCESS_PRESENCE_UNKNOWN) {
		if (errno <= 0)
			errno = EIO;
		return validation_state;
	}
	if (validation_state != PROCESS_PRESENCE_RUNNING &&
	    validation_state != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	if (target->pidfile) {
		/*
		 * The PID file may be replaced while validating /proc identity.
		 * Recheck it after validation so a still-live but detached daemon
		 * cannot be signalled after another generation becomes authoritative.
		 */
		errno = 0;
		state = ops->read_pidfile(context, target->pidfile,
					  target->name, &confirmed);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			if (errno <= 0)
				errno = EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (state == PROCESS_PRESENCE_ABSENT) {
			if (validation_state == PROCESS_PRESENCE_ABSENT) {
				errno = 0;
				return validation_state;
			}
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (state != PROCESS_PRESENCE_RUNNING) {
			errno = EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (!service_lifecycle_identity_equal(&confirmed, identity)) {
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}
	errno = 0;
	return validation_state;
}

static inline int
service_lifecycle_target_contains(const struct service_lifecycle_target *target,
				  const struct process_identity *identity)
{
	size_t i;

	for (i = 0; i < target->initial.count; i++) {
		if (service_lifecycle_identity_equal(&target->initial.items[i],
						     identity))
			return 1;
	}
	return 0;
}


/*
 * kill(2) returning ESRCH proves only that the captured PID could not be
 * signalled. Recheck the complete selector inventory before treating the
 * captured generation as gone: a same-name replacement may already exist.
 */
static inline enum service_lifecycle_result
service_lifecycle_confirm_esrch_absence(
	const struct service_lifecycle_target *target,
	const struct service_lifecycle_ops *ops, void *context,
	const struct process_identity *identity)
{
	struct process_snapshot current;
	enum process_presence state;
	size_t i;
	int identity_still_present = 0;
	int saved_errno;

	memset(&current, 0, sizeof(current));
	state = service_lifecycle_scan_target(target, ops, context, &current);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = current.error > 0 ? current.error :
			(errno > 0 ? errno : EIO);
		process_snapshot_release(&current);
		errno = saved_errno;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	if (!service_lifecycle_snapshot_matches_presence(state, &current)) {
		process_snapshot_release(&current);
		errno = EIO;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}

	for (i = 0; i < current.count; i++) {
		if (!service_lifecycle_target_contains(target, &current.items[i])) {
			process_snapshot_release(&current);
			errno = EAGAIN;
			return SERVICE_LIFECYCLE_CHANGED;
		}
		if (service_lifecycle_identity_equal(&current.items[i], identity))
			identity_still_present = 1;
	}

	saved_errno = identity_still_present ? ESRCH : 0;
	process_snapshot_release(&current);
	errno = saved_errno;
	return identity_still_present ? SERVICE_LIFECYCLE_FAILED :
		SERVICE_LIFECYCLE_STOPPED;
}


/*
 * Identity validation may report a captured generation absent after the
 * preflight scan. Before skipping its signal, rescan the selector: a new
 * same-name process may have appeared in the gap and must not be mistaken
 * for a successfully notified/stopped service.
 */
static inline enum service_lifecycle_result
service_lifecycle_confirm_validated_absence(
	const struct service_lifecycle_target *target,
	const struct service_lifecycle_ops *ops, void *context,
	const struct process_identity *identity)
{
	struct process_snapshot current;
	enum process_presence state;
	size_t i;
	int saved_errno;

	memset(&current, 0, sizeof(current));
	state = service_lifecycle_scan_target(target, ops, context, &current);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = current.error > 0 ? current.error :
			(errno > 0 ? errno : EIO);
		process_snapshot_release(&current);
		errno = saved_errno;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	if (!service_lifecycle_snapshot_matches_presence(state, &current)) {
		process_snapshot_release(&current);
		errno = EIO;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}

	for (i = 0; i < current.count; i++) {
		if (!service_lifecycle_target_contains(target, &current.items[i])) {
			process_snapshot_release(&current);
			errno = EAGAIN;
			return SERVICE_LIFECYCLE_CHANGED;
		}
		if (service_lifecycle_identity_equal(&current.items[i], identity)) {
			process_snapshot_release(&current);
			errno = EAGAIN;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
	}

	process_snapshot_release(&current);
	errno = 0;
	return SERVICE_LIFECYCLE_STOPPED;
}


static inline enum service_lifecycle_result
service_lifecycle_confirm_probe_absence(
	const struct service_lifecycle_target *target,
	const struct service_lifecycle_ops *ops, void *context)
{
	struct process_snapshot current;
	enum process_presence state;
	size_t i;
	int saved_errno;

	memset(&current, 0, sizeof(current));
	state = service_lifecycle_scan_target(target, ops, context, &current);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = current.error > 0 ? current.error :
			(errno > 0 ? errno : EIO);
		process_snapshot_release(&current);
		errno = saved_errno;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	if (!service_lifecycle_snapshot_matches_presence(state, &current)) {
		process_snapshot_release(&current);
		errno = EIO;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}

	for (i = 0; i < current.count; i++) {
		if (!service_lifecycle_target_contains(target, &current.items[i])) {
			process_snapshot_release(&current);
			errno = EAGAIN;
			return SERVICE_LIFECYCLE_CHANGED;
		}
		/* A captured identity returned after validating ABSENT: contradictory. */
		process_snapshot_release(&current);
		errno = EAGAIN;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}

	process_snapshot_release(&current);
	errno = 0;
	return SERVICE_LIFECYCLE_STOPPED;
}

static inline void
service_lifecycle_release_targets(struct service_lifecycle_target *targets,
				  size_t count)
{
	size_t i;

	if (!targets)
		return;
	for (i = 0; i < count; i++)
		process_snapshot_release(&targets[i].initial);
	free(targets);
}

static inline enum service_lifecycle_result
service_lifecycle_preflight(struct service_lifecycle_target *targets,
			     size_t count,
			     const struct service_lifecycle_ops *ops,
			     void *context, int capture_snapshots)
{
	size_t i, j;
	enum process_presence state;

	/*
	 * Capture the original inventory only once. Before KILL, retain those
	 * identities and compare a fresh inventory to the original plan; never
	 * overwrite the original snapshots with the second pass.
	 */
	if (capture_snapshots) {
		for (i = 0; i < count; i++) {
			state = service_lifecycle_scan_target(&targets[i], ops, context,
					     &targets[i].initial);
			if (state == PROCESS_PRESENCE_UNKNOWN)
				return SERVICE_LIFECYCLE_UNKNOWN;
			if (state == PROCESS_PRESENCE_UNKNOWN)
				return SERVICE_LIFECYCLE_UNKNOWN;
			if (!service_lifecycle_snapshot_matches_presence(
				    state, &targets[i].initial)) {
				errno = EIO;
				return SERVICE_LIFECYCLE_UNKNOWN;
			}
		}
	} else {
		for (i = 0; i < count; i++) {
			state = targets[i].initial.state;
			if (!service_lifecycle_snapshot_matches_presence(
				    state, &targets[i].initial)) {
				errno = EIO;
				return SERVICE_LIFECYCLE_UNKNOWN;
			}
		}
	}

	/*
	 * Rescan every service before the first TERM and again before KILL.
	 * Newly appeared/replaced PIDs invalidate the original plan.
	 */
	for (i = 0; i < count; i++) {
		struct process_snapshot current;

		memset(&current, 0, sizeof(current));
		state = service_lifecycle_scan_target(&targets[i], ops, context, &current);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			int saved_errno = errno > 0 ? errno : EIO;
			process_snapshot_release(&current);
			errno = saved_errno;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
		if (!service_lifecycle_snapshot_matches_presence(state, &current)) {
			process_snapshot_release(&current);
			errno = EIO;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
		for (j = 0; j < current.count; j++) {
			if (!service_lifecycle_target_contains(&targets[i],
							       &current.items[j])) {
				process_snapshot_release(&current);
				errno = EAGAIN;
				return SERVICE_LIFECYCLE_CHANGED;
			}
		}
		process_snapshot_release(&current);
	}

	/* Validate all captured identities before the transaction can signal. */
	for (i = 0; i < count; i++) {
		for (j = 0; j < targets[i].initial.count; j++) {
			state = service_lifecycle_validate_identity(
				&targets[i], ops, context,
				&targets[i].initial.items[j]);
			if (state == PROCESS_PRESENCE_UNKNOWN)
				return SERVICE_LIFECYCLE_UNKNOWN;
			if (state != PROCESS_PRESENCE_RUNNING &&
			    state != PROCESS_PRESENCE_ABSENT)
				return SERVICE_LIFECYCLE_UNKNOWN;
		}
	}
	return SERVICE_LIFECYCLE_STOPPED;
}

static inline enum service_lifecycle_result
service_lifecycle_signal_targets(struct service_lifecycle_target *targets,
				 size_t count,
				 const struct service_lifecycle_ops *ops,
				 void *context, int signal_number)
{
	struct process_identity *signalled_identities = NULL;
	size_t i, j, k, identity_capacity = 0, signalled_count = 0;
	enum process_presence state;
	enum service_lifecycle_result result = SERVICE_LIFECYCLE_STOPPED;
	int signal_status, signal_errno, duplicate;
	int saved_errno;

	/*
	 * A transaction can select the same daemon through both its process-name
	 * inventory and its PID-file authority. Reserve the complete signal
	 * deduplication set before the first signal so allocation failure remains
	 * fail-closed and cannot leave a partially signalled service group.
	 */
	for (i = 0; i < count; i++) {
		if (targets[i].initial.count > (size_t)-1 - identity_capacity) {
			errno = EOVERFLOW;
			return SERVICE_LIFECYCLE_FAILED;
		}
		identity_capacity += targets[i].initial.count;
	}
	if (identity_capacity > (size_t)-1 / sizeof(*signalled_identities)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if (identity_capacity != 0) {
		signalled_identities = (struct process_identity *)malloc(
			identity_capacity * sizeof(*signalled_identities));
		if (!signalled_identities) {
			errno = ENOMEM;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
	}

	for (i = 0; i < count; i++) {
		if (signal_number == SIGTERM && targets[i].force_only)
			continue;
		for (j = 0; j < targets[i].initial.count; j++) {
			/* Revalidate the exact PID/start-time identity before each signal. */
			state = service_lifecycle_validate_identity(
				&targets[i], ops, context,
				&targets[i].initial.items[j]);
			if (state == PROCESS_PRESENCE_UNKNOWN) {
				result = SERVICE_LIFECYCLE_UNKNOWN;
				goto done;
			}
			if (state == PROCESS_PRESENCE_ABSENT) {
				result = service_lifecycle_confirm_validated_absence(
					&targets[i], ops, context,
					&targets[i].initial.items[j]);
				if (result == SERVICE_LIFECYCLE_STOPPED) {
					errno = 0;
					continue;
				}
				goto done;
			}
			if (state != PROCESS_PRESENCE_RUNNING) {
				errno = EIO;
				result = SERVICE_LIFECYCLE_UNKNOWN;
				goto done;
			}

			/*
			 * Overlapping selectors must not deliver duplicate TERM/KILL or
			 * notification signals to the same process generation. The
			 * current selector is still revalidated above, so PID-file
			 * authority remains enforced even when another selector already
			 * signalled this exact identity.
			 */
			duplicate = 0;
			for (k = 0; k < signalled_count; k++) {
				if (service_lifecycle_identity_equal(
					    &signalled_identities[k],
					    &targets[i].initial.items[j])) {
					duplicate = 1;
					break;
				}
			}
			if (duplicate)
				continue;

			/*
			 * The process can exit after identity validation but before
			 * kill(2). ESRCH is benign only when a second generation-aware
			 * validation proves that the captured process is now absent.
			 * A replacement or an unreadable identity remains fail-closed.
			 */
			errno = 0;
			signal_status = ops->send_signal(
				context, &targets[i].initial.items[j], signal_number);
			if (signal_status != 0) {
				signal_errno = errno > 0 ? errno : EIO;
				if (signal_errno == ESRCH) {
					errno = 0;
					state = service_lifecycle_validate_identity(
						&targets[i], ops, context,
						&targets[i].initial.items[j]);
					if (state == PROCESS_PRESENCE_ABSENT) {
						result = service_lifecycle_confirm_esrch_absence(
							&targets[i], ops, context,
							&targets[i].initial.items[j]);
						if (result == SERVICE_LIFECYCLE_STOPPED) {
							errno = 0;
							continue;
						}
						goto done;
					}
					if (state == PROCESS_PRESENCE_UNKNOWN) {
						result = SERVICE_LIFECYCLE_UNKNOWN;
						goto done;
					}
					if (state != PROCESS_PRESENCE_RUNNING) {
						errno = EIO;
						result = SERVICE_LIFECYCLE_UNKNOWN;
						goto done;
					}
				}
				errno = signal_errno;
				result = SERVICE_LIFECYCLE_FAILED;
				goto done;
			}

			signalled_identities[signalled_count++] =
				targets[i].initial.items[j];
		}
	}

done:
	saved_errno = errno;
	free(signalled_identities);
	errno = saved_errno;
	return result;
}

static inline int
service_lifecycle_notification_allowed(int signal_number)
{
	return signal_number == SIGHUP || signal_number == SIGUSR1 ||
	       signal_number == SIGUSR2;
}

static inline enum service_lifecycle_result
service_lifecycle_notify_targets(struct service_lifecycle_target *targets,
				 size_t count,
				 const struct service_lifecycle_ops *ops,
				 void *context, int signal_number)
{
	enum service_lifecycle_result result;

	if ((!targets && count != 0) ||
	    !service_lifecycle_notification_allowed(signal_number) ||
	    !ops || !ops->validate || !ops->send_signal) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if ((service_lifecycle_targets_require_scan(targets, count) && !ops->scan) ||
	    (service_lifecycle_targets_require_pidfile_reader(targets, count) &&
	     !ops->read_pidfile)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}

	result = service_lifecycle_preflight(targets, count, ops, context, 1);
	if (result == SERVICE_LIFECYCLE_STOPPED)
		result = service_lifecycle_signal_targets(targets, count, ops,
							  context, signal_number);
	return result;
}

static inline enum service_lifecycle_result
service_lifecycle_notify(char *service_names[], int signal_number,
			 const struct service_lifecycle_ops *ops, void *context)
{
	struct service_lifecycle_target *targets;
	size_t count = 0, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if (!service_names || !service_lifecycle_notification_allowed(signal_number) ||
	    !ops || !ops->scan || !ops->validate || !ops->send_signal) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}

	while (service_names[count] && *service_names[count])
		count++;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}

	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < count; i++)
		targets[i].name = service_names[i];

	result = service_lifecycle_notify_targets(targets, count, ops, context,
						  signal_number);
	saved_errno = errno;
	/* release_targets owns and frees the target array. */
	service_lifecycle_release_targets(targets, count);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		errno = saved_errno;
	else
		errno = 0;
	return result;
}

static inline enum service_lifecycle_result
service_lifecycle_probe_targets(struct service_lifecycle_target *targets,
				 size_t count,
				 const struct service_lifecycle_ops *ops,
				 void *context, int *any_running)
{
	size_t i, j;
	enum process_presence state;

	*any_running = 0;
	for (i = 0; i < count; i++) {
		struct process_snapshot current;

		memset(&current, 0, sizeof(current));
		state = service_lifecycle_scan_target(&targets[i], ops, context, &current);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			int saved_errno = errno > 0 ? errno : EIO;
			process_snapshot_release(&current);
			errno = saved_errno;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
		if (!service_lifecycle_snapshot_matches_presence(state, &current)) {
			process_snapshot_release(&current);
			errno = EIO;
			return SERVICE_LIFECYCLE_UNKNOWN;
		}
		if (state == PROCESS_PRESENCE_ABSENT) {
			int target_running = 0;
			enum service_lifecycle_result absence_result;

			/*
			 * The authority path or process-name scan may stop reporting a
			 * selected identity before that exact process generation exits.
			 * Do not let an empty current snapshot authorize follow-up until
			 * every identity captured at stop start has been validated.
			 */
			for (j = 0; j < targets[i].initial.count; j++) {
				enum process_presence identity_state;

				identity_state = service_lifecycle_validate_identity(
					&targets[i], ops, context,
					&targets[i].initial.items[j]);
				if (identity_state == PROCESS_PRESENCE_UNKNOWN) {
					int saved_errno = errno > 0 ? errno : EIO;

					process_snapshot_release(&current);
					errno = saved_errno;
					return SERVICE_LIFECYCLE_UNKNOWN;
				}
				if (identity_state == PROCESS_PRESENCE_RUNNING) {
					*any_running = 1;
					target_running = 1;
					continue;
				}
				if (identity_state != PROCESS_PRESENCE_ABSENT) {
					process_snapshot_release(&current);
					errno = EIO;
					return SERVICE_LIFECYCLE_UNKNOWN;
				}
			}
			if (!target_running) {
				absence_result = service_lifecycle_confirm_probe_absence(
					&targets[i], ops, context);
				if (absence_result != SERVICE_LIFECYCLE_STOPPED) {
					int saved_errno = service_lifecycle_result_errno(
						absence_result, errno);

					process_snapshot_release(&current);
					errno = saved_errno;
					return absence_result;
				}
			}
		}
		for (j = 0; j < current.count; j++) {
			if (!service_lifecycle_target_contains(&targets[i],
							       &current.items[j])) {
				process_snapshot_release(&current);
				errno = EAGAIN;
				return SERVICE_LIFECYCLE_CHANGED;
			}
			*any_running = 1;
		}
		process_snapshot_release(&current);
	}
	return SERVICE_LIFECYCLE_STOPPED;
}

static inline enum service_lifecycle_result
service_lifecycle_wait_for_exit(struct service_lifecycle_target *targets,
				 size_t count,
				 const struct service_lifecycle_ops *ops,
				 void *context, unsigned int timeout_seconds)
{
	unsigned int waited;
	int any_running;
	enum service_lifecycle_result result;

	for (waited = 0; ; waited++) {
		result = service_lifecycle_probe_targets(targets, count, ops,
							 context, &any_running);
		if (result != SERVICE_LIFECYCLE_STOPPED)
			return result;
		if (!any_running)
			return SERVICE_LIFECYCLE_STOPPED;
		if (waited >= timeout_seconds) {
			errno = ETIMEDOUT;
			return SERVICE_LIFECYCLE_TIMEOUT;
		}
		errno = 0;
		if (ops->sleep_seconds(context, 1) != 0) {
			if (errno <= 0)
				errno = EIO;
			return SERVICE_LIFECYCLE_FAILED;
		}
	}
}

static inline int
service_lifecycle_allows_followup(enum service_lifecycle_result result)
{
	return result == SERVICE_LIFECYCLE_STOPPED;
}

/*
 * UNKNOWN/CHANGED/FAILED/TIMEOUT are all stop failures. Only STOPPED may
 * authorize restart, destructive cleanup, stopped-state publication,
 * storage release or firmware-update progression.
 */
static inline enum service_lifecycle_result
service_lifecycle_stop_targets(struct service_lifecycle_target *targets,
			       size_t count,
			       const struct service_lifecycle_ops *ops,
			       void *context, int wait_timeout, int forcekill)
{
	enum service_lifecycle_result result;

	if ((!targets && count != 0) || !ops || !ops->validate ||
	    !ops->send_signal || !ops->sleep_seconds) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if ((service_lifecycle_targets_require_scan(targets, count) && !ops->scan) ||
	    (service_lifecycle_targets_require_pidfile_reader(targets, count) &&
	     !ops->read_pidfile)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}

	/* No TERM may occur until every process and PID-file target passed the
	 * complete preflight, including strict PID/start-time identity matching. */
	result = service_lifecycle_preflight(targets, count, ops, context, 1);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		return result;
	result = service_lifecycle_signal_targets(targets, count, ops, context,
					  SIGTERM);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		return result;

	if (wait_timeout < 1)
		wait_timeout = 1;
	result = service_lifecycle_wait_for_exit(targets, count, ops, context,
						 (unsigned int)wait_timeout);
	if (result == SERVICE_LIFECYCLE_STOPPED)
		return result;
	if (!forcekill || result != SERVICE_LIFECYCLE_TIMEOUT)
		return result;

	/* Re-inventory the entire plan before escalation, then recheck each PID. */
	result = service_lifecycle_preflight(targets, count, ops, context, 0);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		return result;
	result = service_lifecycle_signal_targets(targets, count, ops, context,
					  SIGKILL);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		return result;
	return service_lifecycle_wait_for_exit(targets, count, ops, context,
					       SERVICE_LIFECYCLE_FORCE_WAIT_SECONDS);
}

static inline enum service_lifecycle_result
service_lifecycle_stop(char *service_names[], int wait_timeout, int forcekill,
		       const struct service_lifecycle_ops *ops, void *context)
{
	struct service_lifecycle_target *targets;
	size_t count = 0, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if (!service_names || !ops || !ops->scan || !ops->validate ||
	    !ops->send_signal || !ops->sleep_seconds) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	while (service_names[count] && *service_names[count])
		count++;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}

	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < count; i++)
		targets[i].name = service_names[i];
	result = service_lifecycle_stop_targets(targets, count, ops, context,
						wait_timeout, forcekill);
	saved_errno = errno;
	service_lifecycle_release_targets(targets, count);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		errno = saved_errno;
	else
		errno = 0;
	return result;
}
#endif
