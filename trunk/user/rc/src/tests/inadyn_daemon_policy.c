#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "inadyn_daemon_policy.h"
#include "service_lifecycle_policy.h"
#include "service_start_status.h"
#include "ddns_enabled_policy.h"

struct fake_signal {
	const enum process_presence *states;
	size_t state_count;
	size_t next_state;
	int validation_error;
	int signal_error;
	pid_t signal_error_pid;
	int signal_attempt_count;
	int signal_count;
	pid_t signalled_pids[4];
	int signalled_signals[4];
};

static enum process_presence
fake_validate(void *context, const struct process_identity *identity)
{
	struct fake_signal *fake = (struct fake_signal *)context;
	assert(identity != NULL && identity->pid > 0);
	if (fake->next_state >= fake->state_count) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (fake->states[fake->next_state] == PROCESS_PRESENCE_UNKNOWN)
		errno = fake->validation_error ? fake->validation_error : EIO;
	return fake->states[fake->next_state++];
}

static int
fake_send_signal(void *context, pid_t pid, int sig)
{
	struct fake_signal *fake = (struct fake_signal *)context;
	fake->signal_attempt_count++;
	if (fake->signal_error &&
	    (!fake->signal_error_pid || fake->signal_error_pid == pid)) {
		errno = fake->signal_error;
		return -1;
	}
	assert(fake->signal_count < 4);
	fake->signalled_pids[fake->signal_count] = pid;
	fake->signalled_signals[fake->signal_count] = sig;
	fake->signal_count++;
	return 0;
}

static void
test_ddns_enabled_read_status(void)
{
	int enabled = 99;

	assert(inadyn_ddns_enabled_status(0, 0, NULL, &enabled) == 0);
	assert(enabled == 0);
	enabled = 99;
	assert(inadyn_ddns_enabled_status(1, 0, "1", &enabled) == 0);
	assert(enabled == 1);
	enabled = 99;
	assert(inadyn_ddns_enabled_status(1, 0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(inadyn_ddns_enabled_status(1, 0, NULL, &enabled) == EIO);
	assert(inadyn_ddns_enabled_status(2, 0, "1", &enabled) == EIO);
	assert(inadyn_ddns_enabled_status(-1, EACCES, "1", &enabled) == EACCES);
	assert(enabled == 0);
	assert(inadyn_ddns_enabled_status(-1, 0, "1", &enabled) == EIO);
	assert(inadyn_ddns_enabled_status(0, 0, NULL, NULL) == EINVAL);
}

static void
test_update_configuration_gate(void)
{
	assert(inadyn_update_should_run(1, 0) == 1);
	assert(inadyn_update_should_run(0, 0) == 0);
	assert(inadyn_update_should_run(1, 1) == 0);
	assert(inadyn_update_should_run(0, 1) == 0);
}

static void
test_presence_decisions(void)
{
	assert(inadyn_action_for_presence(PROCESS_PRESENCE_ABSENT) ==
	       INADYN_DAEMON_START);
	assert(inadyn_action_for_presence(PROCESS_PRESENCE_RUNNING) ==
	       INADYN_DAEMON_RELOAD);
	assert(inadyn_action_for_presence(PROCESS_PRESENCE_UNKNOWN) ==
	       INADYN_DAEMON_ABORT);
	assert(inadyn_action_for_presence((enum process_presence)7) ==
	       INADYN_DAEMON_ABORT);
	assert(inadyn_presence_error(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(inadyn_presence_error(PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(inadyn_presence_error((enum process_presence)7, 0) == EINVAL);
}

static void
test_config_preflight_requires_all_live_identities(void)
{
	struct process_identity identities[2];
	struct process_snapshot snapshot;
	struct fake_signal fake;
	const enum process_presence live[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence unknown[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN
	};

	memset(identities, 0, sizeof(identities));
	identities[0].pid = 101;
	identities[1].pid = 202;
	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = identities;
	snapshot.count = 2;

	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = 2;
	assert(inadyn_validate_snapshot(&snapshot, fake_validate, &fake) == 0);
	assert(fake.next_state == 2);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown;
	fake.state_count = 2;
	fake.validation_error = EACCES;
	errno = 0;
	assert(inadyn_validate_snapshot(&snapshot, fake_validate, &fake) == -1);
	assert(errno == EACCES && fake.next_state == 2);
}

static void
test_identity_bound_hup_signal(void)
{
	struct process_identity identities[2];
	struct process_snapshot snapshot;
	struct fake_signal fake;
	const enum process_presence live[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence unknown_preflight[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN
	};
	const enum process_presence unknown_revalidate[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN
	};
	const enum process_presence all_vanished[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT
	};

	memset(identities, 0, sizeof(identities));
	identities[0].pid = 101;
	identities[1].pid = 202;
	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = identities;
	snapshot.count = 2;

	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = 4;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == 0);
	assert(fake.next_state == 4 && fake.signal_count == 2);
	assert(fake.signalled_pids[0] == 101 && fake.signalled_pids[1] == 202);
	assert(fake.signalled_signals[0] == SIGHUP &&
	       fake.signalled_signals[1] == SIGHUP);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown_preflight;
	fake.state_count = 2;
	fake.validation_error = EACCES;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == EACCES && fake.signal_count == 0);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown_revalidate;
	fake.state_count = 4;
	fake.validation_error = EPERM;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == EPERM && fake.signal_count == 1);

	memset(&fake, 0, sizeof(fake));
	fake.states = all_vanished;
	fake.state_count = 4;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == ESRCH && fake.signal_attempt_count == 0 &&
	       fake.signal_count == 0);

	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = 4;
	fake.signal_error = ESRCH;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == ESRCH && fake.signal_attempt_count == 2 &&
	       fake.signal_count == 0);

	/* One process can vanish while another captured instance still accepts
	 * the notification; only an all-ESRCH snapshot is a failed refresh. */
	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = 4;
	fake.signal_error = ESRCH;
	fake.signal_error_pid = 101;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == 0);
	assert(fake.signal_attempt_count == 2 && fake.signal_count == 1 &&
	       fake.signalled_pids[0] == 202);

	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = 4;
	fake.signal_error = EPERM;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGHUP, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == EPERM && fake.signal_count == 0);

	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGTERM, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == EINVAL);
}

static void
test_identity_bound_usr1_signal(void)
{
	struct process_identity identity;
	struct process_snapshot snapshot;
	struct fake_signal fake;
	const enum process_presence live[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence unknown[] = { PROCESS_PRESENCE_UNKNOWN };

	memset(&identity, 0, sizeof(identity));
	identity.pid = 303;
	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = &identity;
	snapshot.count = 1;

	memset(&fake, 0, sizeof(fake));
	fake.states = live;
	fake.state_count = sizeof(live) / sizeof(live[0]);
	assert(inadyn_signal_snapshot(&snapshot, SIGUSR1, fake_validate,
				      fake_send_signal, &fake) == 0);
	assert(fake.next_state == 2 && fake.signal_count == 1);
	assert(fake.signalled_pids[0] == identity.pid);
	assert(fake.signalled_signals[0] == SIGUSR1);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown;
	fake.state_count = sizeof(unknown) / sizeof(unknown[0]);
	fake.validation_error = EACCES;
	errno = 0;
	assert(inadyn_signal_snapshot(&snapshot, SIGUSR1, fake_validate,
				      fake_send_signal, &fake) == -1);
	assert(errno == EACCES && fake.signal_count == 0);
}

static void
test_restore_previous_instance_action(void)
{
	assert(inadyn_restore_action_for_state(0, PROCESS_PRESENCE_ABSENT) ==
	       INADYN_RESTORE_NOOP);
	assert(inadyn_restore_action_for_state(1, PROCESS_PRESENCE_RUNNING) ==
	       INADYN_RESTORE_NOOP);
	assert(inadyn_restore_action_for_state(1, PROCESS_PRESENCE_ABSENT) ==
	       INADYN_RESTORE_LAUNCH);
	assert(inadyn_restore_action_for_state(1, PROCESS_PRESENCE_UNKNOWN) ==
	       INADYN_RESTORE_ABORT);
	assert(inadyn_restore_action_for_state(1, (enum process_presence)7) ==
	       INADYN_RESTORE_ABORT);
}

static void
test_restore_launcher_status_is_normalized(void)
{
	assert(rc_service_eval_failure_errno(1, 0) == EIO);
	assert(rc_service_eval_failure_errno(37, 0) == EIO);
	assert(rc_service_eval_failure_errno(127, 0) == EIO);
	assert(rc_service_eval_failure_errno(-1, ENOENT) == ENOENT);
	assert(rc_service_eval_failure_errno(0, EACCES) == 0);
}

static void
test_start_postcondition_status(void)
{
	assert(inadyn_start_status(17, PROCESS_PRESENCE_RUNNING, 0) == 17);
	assert(inadyn_start_status(0, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(inadyn_start_status(0, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(inadyn_start_status(0, PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(inadyn_start_status(0, PROCESS_PRESENCE_ABSENT, 0) == ETIMEDOUT);
	assert(inadyn_start_status(0, (enum process_presence)7, 0) == EINVAL);
	assert(errno == EINVAL);
}


struct fake_cache {
	int clear_status;
	int clear_errno;
	int mkdir_status;
	int mkdir_errno;
	int lstat_status;
	int lstat_errno;
	int chmod_status;
	int chmod_errno;
	mode_t path_mode;
	uid_t path_uid;
	int clear_calls;
	int mkdir_calls;
	int lstat_calls;
	int chmod_calls;
};

static int
fake_cache_clear(void *context, const char *path)
{
	struct fake_cache *fake = (struct fake_cache *)context;

	assert(strcmp(path, "/tmp/inadyn") == 0);
	fake->clear_calls++;
	if (fake->clear_status < 0)
		errno = fake->clear_errno;
	return fake->clear_status;
}

static int
fake_cache_mkdir(void *context, const char *path, mode_t mode)
{
	struct fake_cache *fake = (struct fake_cache *)context;

	assert(strcmp(path, "/tmp/inadyn") == 0);
	assert(mode == 0700);
	fake->mkdir_calls++;
	if (fake->mkdir_status != 0)
		errno = fake->mkdir_errno;
	return fake->mkdir_status;
}

static int
fake_cache_lstat(void *context, const char *path, struct stat *st)
{
	struct fake_cache *fake = (struct fake_cache *)context;

	assert(strcmp(path, "/tmp/inadyn") == 0);
	assert(st != NULL);
	fake->lstat_calls++;
	if (fake->lstat_status != 0) {
		errno = fake->lstat_errno;
		return fake->lstat_status;
	}
	st->st_mode = fake->path_mode;
	st->st_uid = fake->path_uid;
	return 0;
}

static int
fake_cache_chmod(void *context, const char *path, mode_t mode)
{
	struct fake_cache *fake = (struct fake_cache *)context;

	assert(strcmp(path, "/tmp/inadyn") == 0);
	assert(mode == 0700);
	fake->chmod_calls++;
	if (fake->chmod_status != 0) {
		errno = fake->chmod_errno;
		return fake->chmod_status;
	}
	fake->path_mode = (fake->path_mode & S_IFMT) | mode;
	return 0;
}

static void
test_cache_prepare_status(void)
{
	struct fake_cache fake;
	int status;

	assert(inadyn_cache_command_status(0, 0) == 0);
	assert(inadyn_cache_command_status(-1, EACCES) == EACCES);
	assert(inadyn_cache_command_status(-1, 0) == EIO);
	assert(inadyn_cache_command_status(256, 0) == EIO);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.path_mode = S_IFDIR | 0700;
	assert(inadyn_prepare_cache_directory(1, "/tmp/inadyn",
		fake_cache_clear, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod,
		&fake) == 0);
	assert(fake.clear_calls == 1 && fake.mkdir_calls == 1 &&
	       fake.lstat_calls == 1);
	assert(fake.chmod_calls == 0);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.clear_status = EIO;
	status = inadyn_prepare_cache_directory(1, "/tmp/inadyn",
		fake_cache_clear, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod,
		&fake);
	assert(status == EIO && errno == EIO);
	assert(fake.clear_calls == 1 && fake.mkdir_calls == 0 &&
	       fake.lstat_calls == 0);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.clear_status = -1;
	fake.clear_errno = EACCES;
	status = inadyn_prepare_cache_directory(1, "/tmp/inadyn",
		fake_cache_clear, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod,
		&fake);
	assert(status == EACCES);
	assert(fake.mkdir_calls == 0 && fake.lstat_calls == 0);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.mkdir_status = -1;
	fake.mkdir_errno = EACCES;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == EACCES);
	assert(fake.clear_calls == 0 && fake.mkdir_calls == 1 &&
	       fake.lstat_calls == 0);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.mkdir_status = -1;
	fake.mkdir_errno = EEXIST;
	fake.path_mode = S_IFDIR | 0700;
	assert(inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake) == 0);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.mkdir_status = -1;
	fake.mkdir_errno = EEXIST;
	fake.path_mode = S_IFREG | 0600;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == ENOTDIR);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.path_mode = S_IFLNK | 0777;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == ENOTDIR);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.path_mode = S_IFDIR | 0700;
	fake.lstat_status = -1;
	fake.lstat_errno = EIO;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == EIO);


	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.path_mode = S_IFDIR | 0777;
	assert(inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake) == 0);
	assert(fake.chmod_calls == 1 && fake.path_mode == (S_IFDIR | 0700));

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = geteuid();
	fake.path_mode = S_IFDIR | 0777;
	fake.chmod_status = -1;
	fake.chmod_errno = EACCES;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == EACCES && fake.chmod_calls == 1);

	memset(&fake, 0, sizeof(fake));
	fake.path_uid = (uid_t)(geteuid() + 1);
	fake.path_mode = S_IFDIR | 0700;
	status = inadyn_prepare_cache_directory(0, "/tmp/inadyn",
		NULL, fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake);
	assert(status == EPERM && fake.chmod_calls == 0);

	errno = 0;
	assert(inadyn_prepare_cache_directory(1, "/tmp/inadyn", NULL,
		fake_cache_mkdir, fake_cache_lstat, fake_cache_chmod, &fake) == EINVAL);
	assert(errno == EINVAL);
}

static void
test_failed_start_may_leave_daemon(void)
{
	assert(!inadyn_failed_start_may_leave_daemon(PROCESS_PRESENCE_ABSENT));
	assert(inadyn_failed_start_may_leave_daemon(PROCESS_PRESENCE_RUNNING));
	assert(inadyn_failed_start_may_leave_daemon(PROCESS_PRESENCE_UNKNOWN));
	assert(inadyn_failed_start_may_leave_daemon((enum process_presence)99));
}



struct fake_snapshot_release {
	int calls;
};

static void
fake_snapshot_release_items(void *context, void *pointer)
{
	struct fake_snapshot_release *fake =
		(struct fake_snapshot_release *)context;

	fake->calls++;
	free(pointer);
}

static void
test_inadyn_snapshot_filter_releases_empty_inventory(void)
{
	struct process_snapshot snapshot;
	struct process_identity *items;
	struct fake_snapshot_release release_state;
	enum process_presence state;

	memset(&snapshot, 0, sizeof(snapshot));
	memset(&release_state, 0, sizeof(release_state));
	items = calloc(2, sizeof(*items));
	assert(items != NULL);
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = items;
	snapshot.count = 2;
	snapshot.release_items = fake_snapshot_release_items;
	snapshot.release_context = &release_state;

	/* Both same-name entries were rejected as non-/bin/inadyn executables. */
	errno = EACCES;
	state = inadyn_process_snapshot_filter_result(&snapshot, 0);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(service_lifecycle_snapshot_matches_presence(state, &snapshot));
	assert(snapshot.items == NULL && snapshot.count == 0);
	assert(snapshot.release_items == NULL && snapshot.release_context == NULL);
	assert(snapshot.error == 0 && errno == 0);
	assert(release_state.calls == 1);
}

static void
test_inadyn_snapshot_filter_retains_live_identities(void)
{
	struct process_snapshot snapshot;
	struct process_identity *items;
	struct fake_snapshot_release release_state;
	enum process_presence state;

	memset(&snapshot, 0, sizeof(snapshot));
	memset(&release_state, 0, sizeof(release_state));
	items = calloc(2, sizeof(*items));
	assert(items != NULL);
	items[0].pid = 101;
	items[1].pid = 202;
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = items;
	snapshot.count = 2;
	snapshot.release_items = fake_snapshot_release_items;
	snapshot.release_context = &release_state;

	state = inadyn_process_snapshot_filter_result(&snapshot, 1);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(service_lifecycle_snapshot_matches_presence(state, &snapshot));
	assert(snapshot.items == items && snapshot.count == 1);
	assert(snapshot.items[0].pid == 101);
	assert(snapshot.error == 0 && errno == 0);
	assert(release_state.calls == 0);

	process_snapshot_release(&snapshot);
	assert(release_state.calls == 1);
	assert(snapshot.items == NULL && snapshot.count == 0);
}

static void
test_inadyn_snapshot_filter_rejects_invalid_retained_count(void)
{
	struct process_snapshot snapshot;
	struct process_identity *items;
	struct fake_snapshot_release release_state;

	memset(&snapshot, 0, sizeof(snapshot));
	memset(&release_state, 0, sizeof(release_state));
	items = calloc(1, sizeof(*items));
	assert(items != NULL);
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = items;
	snapshot.count = 1;
	snapshot.release_items = fake_snapshot_release_items;
	snapshot.release_context = &release_state;

	errno = 0;
	assert(inadyn_process_snapshot_filter_result(&snapshot, 2) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EINVAL && snapshot.error == EINVAL);
	assert(snapshot.state == PROCESS_PRESENCE_UNKNOWN);
	process_snapshot_release(&snapshot);
	assert(release_state.calls == 1);
}

struct fake_inadyn_executable {
	enum process_presence base_state;
	int base_error;
	int read_status;
	int read_error;
	const char *path;
	int base_calls;
	int read_calls;
};

static enum process_presence
fake_inadyn_base_validate(void *context,
			   const struct process_identity *identity)
{
	struct fake_inadyn_executable *fake =
		(struct fake_inadyn_executable *)context;

	assert(identity != NULL && identity->pid > 0);
	fake->base_calls++;
	if (fake->base_state == PROCESS_PRESENCE_UNKNOWN)
		errno = fake->base_error ? fake->base_error : EIO;
	return fake->base_state;
}

static int
fake_inadyn_read_executable(void *context, pid_t pid,
			    char *path, size_t path_size)
{
	struct fake_inadyn_executable *fake =
		(struct fake_inadyn_executable *)context;
	size_t length;

	assert(pid == 404 && path != NULL && path_size > 1);
	fake->read_calls++;
	if (fake->read_status != 0) {
		errno = fake->read_error;
		return -1;
	}
	assert(fake->path != NULL);
	length = strlen(fake->path);
	if (length >= path_size) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(path, fake->path, length + 1);
	return 0;
}

static void
test_executable_bound_inadyn_identity(void)
{
	struct process_identity identity;
	struct fake_inadyn_executable fake;

	memset(&identity, 0, sizeof(identity));
	identity.pid = 404;
	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_RUNNING;
	fake.path = "/bin/inadyn";
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_RUNNING);
	assert(fake.base_calls == 1 && fake.read_calls == 1);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_RUNNING;
	fake.path = "/bin/inadyn (deleted)";
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_RUNNING);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_RUNNING;
	fake.path = "/tmp/not-inadyn";
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_ABSENT);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_RUNNING;
	fake.read_status = -1;
	fake.read_error = ENOENT;
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_ABSENT);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_RUNNING;
	fake.read_status = -1;
	fake.read_error = EACCES;
	errno = 0;
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_UNKNOWN;
	fake.base_error = EPERM;
	fake.path = "/bin/inadyn";
	errno = 0;
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EPERM && fake.read_calls == 0);

	memset(&fake, 0, sizeof(fake));
	fake.base_state = PROCESS_PRESENCE_ABSENT;
	fake.path = "/bin/inadyn";
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_ABSENT);
	assert(fake.read_calls == 0);

	identity.pid = 0;
	errno = 0;
	assert(inadyn_executable_identity_validate(
		&identity, "/bin/inadyn", fake_inadyn_base_validate,
		fake_inadyn_read_executable, &fake) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EINVAL);
}

static void
test_service_lifecycle_result_errno_is_deterministic(void)
{
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_STOPPED, EACCES) == 0);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_UNKNOWN, EACCES) == EACCES);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_UNKNOWN, 0) == EIO);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_CHANGED, 0) == EAGAIN);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_TIMEOUT, 0) == ETIMEDOUT);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_FAILED, 0) == EINVAL);

	errno = EBADF; /* Simulate the logging performed by a lifecycle caller. */
	rc_service_lifecycle_restore_errno(EACCES);
	assert(errno == EACCES);
}

int
main(void)
{
	test_service_lifecycle_result_errno_is_deterministic();
	test_ddns_enabled_read_status();
	test_update_configuration_gate();
	test_presence_decisions();
	test_start_postcondition_status();
	test_failed_start_may_leave_daemon();
	test_restore_previous_instance_action();
	test_restore_launcher_status_is_normalized();
	test_cache_prepare_status();
	test_config_preflight_requires_all_live_identities();
	test_identity_bound_hup_signal();
	test_identity_bound_usr1_signal();
	test_executable_bound_inadyn_identity();
	test_inadyn_snapshot_filter_releases_empty_inventory();
	test_inadyn_snapshot_filter_retains_live_identities();
	test_inadyn_snapshot_filter_rejects_invalid_retained_count();
	puts("inadyn tri-state daemon and PID-bound HUP/USR1 policy: PASS");
	return 0;
}
