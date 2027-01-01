#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <poll.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <unistd.h>

/* Inject EINTR specifically into the staged metadata-file durability barrier. */
static int fsync_interrupt_call = -1;
static int fsync_call_count;

static int
modem_test_fsync(int fd)
{
	fsync_call_count++;
	if (fsync_call_count == fsync_interrupt_call) {
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) modem_test_fsync(fd)
enum modem_node_test_read_action {
	MODEM_NODE_TEST_READ_REAL,
	MODEM_NODE_TEST_READ_ERROR,
	MODEM_NODE_TEST_READ_BYTES,
	MODEM_NODE_TEST_READ_EOF
};

struct modem_node_test_read_event {
	int action;
	ssize_t count;
	int error;
	unsigned char byte;
};

#define MODEM_NODE_TEST_READ_EVENTS 32U
static struct modem_node_test_read_event
	modem_node_test_read_events[MODEM_NODE_TEST_READ_EVENTS];
static size_t modem_node_test_read_event_count;
static size_t modem_node_test_read_event_index;
static unsigned int modem_node_test_read_calls;

static void
modem_node_test_read_script_reset(void)
{
	modem_node_test_read_event_count = 0;
	modem_node_test_read_event_index = 0;
	modem_node_test_read_calls = 0;
}

static void
modem_node_test_read_script_add(int action, ssize_t count, int error,
				unsigned char byte)
{
	struct modem_node_test_read_event *event;

	assert(modem_node_test_read_event_count < MODEM_NODE_TEST_READ_EVENTS);
	event = &modem_node_test_read_events[modem_node_test_read_event_count++];
	event->action = action;
	event->count = count;
	event->error = error;
	event->byte = byte;
}

static void
modem_node_test_read_script_eintr(unsigned int count)
{
	unsigned int i;

	for (i = 0; i < count; ++i)
		modem_node_test_read_script_add(
			MODEM_NODE_TEST_READ_ERROR, -1, EINTR, 0);
}

static void
modem_node_test_read_script_real(void)
{
	modem_node_test_read_script_add(MODEM_NODE_TEST_READ_REAL, 0, 0, 0);
}

static void
modem_node_test_read_script_bytes(ssize_t count, unsigned char byte)
{
	modem_node_test_read_script_add(MODEM_NODE_TEST_READ_BYTES,
					count, 0, byte);
}

static void
modem_node_test_read_script_eof(void)
{
	modem_node_test_read_script_add(MODEM_NODE_TEST_READ_EOF, 0, 0, 0);
}

static ssize_t
modem_node_test_read(int fd, void *buffer, size_t length)
{
	struct modem_node_test_read_event event;

	modem_node_test_read_calls++;
	if (modem_node_test_read_event_index >= modem_node_test_read_event_count)
		return read(fd, buffer, length);
	event = modem_node_test_read_events[modem_node_test_read_event_index++];
	switch (event.action) {
	case MODEM_NODE_TEST_READ_REAL:
		return read(fd, buffer, length);
	case MODEM_NODE_TEST_READ_ERROR:
		errno = event.error;
		return -1;
	case MODEM_NODE_TEST_READ_BYTES:
		if (event.count < 0 || (size_t)event.count > length) {
			errno = EINVAL;
			return -1;
		}
		memset(buffer, event.byte, (size_t)event.count);
		return event.count;
	case MODEM_NODE_TEST_READ_EOF:
		return 0;
	default:
		errno = EINVAL;
		return -1;
	}
}

#define MODEM_NODE_FILE_READ modem_node_test_read

enum modem_node_test_write_action {
	MODEM_NODE_TEST_WRITE_REAL,
	MODEM_NODE_TEST_WRITE_ERROR,
	MODEM_NODE_TEST_WRITE_PARTIAL
};

struct modem_node_test_write_event {
	int action;
	int error;
	ssize_t count;
};

#define MODEM_NODE_TEST_WRITE_EVENTS 32U
static struct modem_node_test_write_event
	modem_node_test_write_events[MODEM_NODE_TEST_WRITE_EVENTS];
static size_t modem_node_test_write_event_count;
static size_t modem_node_test_write_event_index;
static unsigned int modem_node_test_write_calls;

static void
modem_node_test_write_script_reset(void)
{
	modem_node_test_write_event_count = 0;
	modem_node_test_write_event_index = 0;
	modem_node_test_write_calls = 0;
}

static void
modem_node_test_write_script_add(int action, int error, ssize_t count)
{
	struct modem_node_test_write_event *event;

	assert(modem_node_test_write_event_count < MODEM_NODE_TEST_WRITE_EVENTS);
	event = &modem_node_test_write_events[modem_node_test_write_event_count++];
	event->action = action;
	event->error = error;
	event->count = count;
}

static void
modem_node_test_write_script_eintr(unsigned int count)
{
	unsigned int i;

	for (i = 0; i < count; ++i)
		modem_node_test_write_script_add(MODEM_NODE_TEST_WRITE_ERROR, EINTR, 0);
}

static void
modem_node_test_write_script_real(void)
{
	modem_node_test_write_script_add(MODEM_NODE_TEST_WRITE_REAL, 0, 0);
}

static void
modem_node_test_write_script_partial(ssize_t count)
{
	modem_node_test_write_script_add(MODEM_NODE_TEST_WRITE_PARTIAL, 0, count);
}

static ssize_t
modem_node_test_write(int fd, const void *buffer, size_t length)
{
	struct modem_node_test_write_event event;

	modem_node_test_write_calls++;
	if (modem_node_test_write_event_index >= modem_node_test_write_event_count)
		return write(fd, buffer, length);
	event = modem_node_test_write_events[modem_node_test_write_event_index++];
	if (event.action == MODEM_NODE_TEST_WRITE_ERROR) {
		errno = event.error;
		return -1;
	}
	if (event.action == MODEM_NODE_TEST_WRITE_PARTIAL) {
		if (event.count <= 0 || (size_t)event.count > length) {
			errno = EINVAL;
			return -1;
		}
		return write(fd, buffer, (size_t)event.count);
	}
	if (event.action == MODEM_NODE_TEST_WRITE_REAL)
		return write(fd, buffer, length);
	errno = EINVAL;
	return -1;
}

#define MODEM_NODE_FILE_WRITE modem_node_test_write

#include "../modem_node_file.h"
#include "../modem_node_identity_policy.h"
#include "../modem_qmi_owner_file.h"
#include "../modem_wan_start_policy.h"
#include "../modem_qmi_status_file.h"

static void
test_modem_node_file_read_status_error(void)
{
	assert(modem_node_file_read_status_error(0) == 0);
	assert(modem_node_file_read_status_error(ENOENT) == 0);
	assert(modem_node_file_read_status_error(EINVAL) == EINVAL);
	assert(modem_node_file_read_status_error(EPERM) == EPERM);
	assert(modem_node_file_read_status_error(ELOOP) == ELOOP);
	assert(modem_node_file_read_status_error(EIO) == EIO);
	assert(modem_node_file_read_status_error(-1) == EIO);
}

static int test_metadata_write_calls;
static int test_metadata_remove_calls;
static int test_metadata_write_result;
static int test_metadata_remove_result;

static int
test_metadata_write(const char *directory, const char *name, const char *contents)
{
	assert(strcmp(directory, "/modem") == 0);
	assert(strcmp(name, "wwan0") == 0);
	assert(strcmp(contents, "pref=1\\n") == 0);
	test_metadata_write_calls++;
	return test_metadata_write_result;
}

static int
test_metadata_remove(const char *directory, const char *name)
{
	assert(strcmp(directory, "/modem") == 0);
	assert(strcmp(name, "wwan0") == 0);
	test_metadata_remove_calls++;
	return test_metadata_remove_result;
}

static void
test_metadata_publication_cleanup(void)
{
	test_metadata_write_calls = 0;
	test_metadata_remove_calls = 0;
	test_metadata_write_result = 0;
	test_metadata_remove_result = 0;

	/* Successful replacement keeps the newly published identity. */
	assert(modem_node_file_publish_with_cleanup("/modem", "wwan0",
					    "pref=1\\n", 1,
					    test_metadata_write,
					    test_metadata_remove) == 0);
	assert(test_metadata_write_calls == 1);
	assert(test_metadata_remove_calls == 0);

	/* Failed replacement invalidates the previous interface identity. */
	test_metadata_write_result = -1;
	assert(modem_node_file_publish_with_cleanup("/modem", "wwan0",
					    "pref=1\\n", 1,
					    test_metadata_write,
					    test_metadata_remove) == -1);
	assert(test_metadata_write_calls == 2);
	assert(test_metadata_remove_calls == 1);

	/* Invalid or truncated content is never written and clears stale identity. */
	assert(modem_node_file_publish_with_cleanup("/modem", "wwan0",
					    "pref=1\\n", 0,
					    test_metadata_write,
					    test_metadata_remove) == -1);
	assert(test_metadata_write_calls == 2);
	assert(test_metadata_remove_calls == 2);

	/* Distinguish failed cleanup so hotplug can log residual stale state. */
	test_metadata_remove_result = -1;
	assert(modem_node_file_publish_with_cleanup("/modem", "wwan0",
					    "pref=1\\n", 1,
					    test_metadata_write,
					    test_metadata_remove) == -2);
	assert(test_metadata_write_calls == 3);
	assert(test_metadata_remove_calls == 3);

	/* Without a remover, refuse to publish because failure cannot be cleaned up. */
	assert(modem_node_file_publish_with_cleanup("/modem", "wwan0",
					    "pref=1\\n", 1,
					    test_metadata_write, NULL) == -1);
	assert(test_metadata_write_calls == 3);
	assert(test_metadata_remove_calls == 3);
}


static void
test_manual_node_index_status_is_fail_closed(void)
{
	int manual_index = 99;

	assert(modem_node_manual_index_status(0, 0, &manual_index) == 0);
	assert(manual_index == -1);
	assert(modem_node_manual_index_status(0, -1, &manual_index) == 0);
	assert(manual_index == -1);
	assert(modem_node_manual_index_status(0, 1, &manual_index) == 0);
	assert(manual_index == 0);
	assert(modem_node_manual_index_status(0, 15, &manual_index) == 0);
	assert(manual_index == 14);
	assert(modem_node_manual_index_status(0, INT_MAX, &manual_index) == 0);
	assert(manual_index == INT_MAX - 1);
	assert(modem_node_manual_index_status(EIO, 7, &manual_index) == EIO);
	assert(manual_index == -1);
	assert(modem_node_manual_index_status(-1, 7, &manual_index) == EIO);
	assert(manual_index == -1);
	assert(modem_node_manual_index_status(0, 7, NULL) == EINVAL);
}



static void
test_qmi_owner_session_preflight_two_device_arbitration(const char *directory)
{
	int owner_devnum = 0, session_state_present = 0, status;
	char owner_port_id[64] = {0};

	/* Device A persists ownership before a WDS CID/PDH marker exists. */
	assert(modem_qmi_owner_file_write(directory, "1-1.2", 7) == 0);
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == 0);
	assert(owner_devnum == 7 && strcmp(owner_port_id, "1-1.2") == 0);
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, 0, owner_port_id, owner_devnum,
		"1-1.2", 7, &session_state_present);
	assert(status == 0 && session_state_present);

	/* A second physical modem cannot adopt A's active CID or PDH state. */
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, 0, owner_port_id, owner_devnum,
		"1-1.3", 8, &session_state_present);
	assert(status == EXDEV && session_state_present);
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		ENOENT, 0, 0, owner_port_id, owner_devnum,
		"1-1.2", 8, &session_state_present);
	assert(status == EXDEV && session_state_present);

	/* Ownerless legacy markers and unreadable owner records fail closed. */
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, ENOENT, NULL, 0, "1-1.3", 8,
		&session_state_present);
	assert(status == EIO && session_state_present);
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, EACCES, NULL, 0, "1-1.3", 8,
		&session_state_present);
	assert(status == EACCES && session_state_present);

	/* Once both global markers are absent, B may replace A's stale owner. */
	session_state_present = 1;
	status = modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, 0, owner_port_id, owner_devnum,
		"1-1.3", 8, &session_state_present);
	assert(status == 0 && !session_state_present);
	assert(modem_qmi_owner_file_write(directory, "1-1.3", 8) == 0);
	memset(owner_port_id, 0, sizeof(owner_port_id));
	owner_devnum = 0;
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == 0);
	assert(owner_devnum == 8 && strcmp(owner_port_id, "1-1.3") == 0);
	status = modem_qmi_owner_session_preflight(
		ENOENT, 0, 0, owner_port_id, owner_devnum,
		"1-1.3", 8, &session_state_present);
	assert(status == 0 && session_state_present);
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, 0, owner_port_id, owner_devnum,
		"1-1.2", 7, &session_state_present);
	assert(status == EXDEV && session_state_present);

	/* A malformed on-disk owner cannot be mistaken for a valid owner. */
	assert(modem_node_file_write(directory, MODEM_QMI_OWNER_FILE_NAME,
				     "pref=1\ndevnum=8\nportid=1-1/3\n") == 0);
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == EINVAL);
	session_state_present = 0;
	status = modem_qmi_owner_session_preflight(
		0, ENOENT, EINVAL, NULL, 0, "1-1.3", 8,
		&session_state_present);
	assert(status == EINVAL && session_state_present);

	assert(modem_qmi_owner_file_remove(directory) == 0);
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == ENOENT);
}


struct test_qmi_flock_state {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int forced_errno;
};

static int
test_qmi_flock_call(int fd, int operation, void *context)
{
	struct test_qmi_flock_state *state =
		(struct test_qmi_flock_state *)context;

	(void)fd;
	(void)operation;
	++state->calls;
	if (state->interruptions_remaining > 0) {
		--state->interruptions_remaining;
		errno = EINTR;
		return -1;
	}
	if (state->forced_errno != 0) {
		errno = state->forced_errno;
		return -1;
	}
	return 0;
}

static void
test_qmi_flock_retry_policy(void)
{
	struct test_qmi_flock_state state;

	state.interruptions_remaining = MODEM_QMI_FLOCK_MAX_EINTR_RETRIES;
	state.calls = 0;
	state.forced_errno = 0;
	assert(modem_qmi_flock_with_retry(-1, LOCK_EX, test_qmi_flock_call,
					  &state) == 0);
	assert(state.calls == MODEM_QMI_FLOCK_MAX_EINTR_RETRIES + 1);

	state.interruptions_remaining = MODEM_QMI_FLOCK_MAX_EINTR_RETRIES + 1;
	state.calls = 0;
	errno = 0;
	assert(modem_qmi_flock_with_retry(-1, LOCK_EX, test_qmi_flock_call,
					  &state) == -1);
	assert(errno == EINTR);
	assert(state.calls == MODEM_QMI_FLOCK_MAX_EINTR_RETRIES + 1);

	state.interruptions_remaining = 0;
	state.calls = 0;
	state.forced_errno = EACCES;
	errno = 0;
	assert(modem_qmi_flock_with_retry(-1, LOCK_UN, test_qmi_flock_call,
					  &state) == -1);
	assert(errno == EACCES && state.calls == 1);

	errno = 0;
	assert(modem_qmi_flock_with_retry(-1, LOCK_EX, NULL, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_qmi_session_lock_serializes_forked_waiter(const char *directory)
{
	char lock_path[256], signal_byte;
	int lock_fd, pipe_fd[2], child_fd, poll_status, wait_status;
	pid_t child;
	struct pollfd ready;

	poll_status = snprintf(lock_path, sizeof(lock_path),
			      "%s/qmi-session.lock", directory);
	assert(poll_status > 0 && poll_status < (int)sizeof(lock_path));
	lock_fd = modem_qmi_session_lock_acquire(lock_path);
	assert(lock_fd >= 0);
	assert(pipe(pipe_fd) == 0);

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		close(pipe_fd[0]);
		child_fd = open(lock_path, O_RDWR | O_NOFOLLOW | O_CLOEXEC);
		if (child_fd < 0)
			_exit(10);
		if (flock(child_fd, LOCK_EX | LOCK_NB) == 0) {
			(void)write(pipe_fd[1], "E", 1);
			_exit(11);
		}
		if (errno != EWOULDBLOCK && errno != EAGAIN)
			_exit(12);
		if (write(pipe_fd[1], "B", 1) != 1)
			_exit(13);
		/* This blocks until the parent releases the helper-owned flock. */
		if (flock(child_fd, LOCK_EX) != 0)
			_exit(14);
		if (write(pipe_fd[1], "A", 1) != 1)
			_exit(15);
		(void)flock(child_fd, LOCK_UN);
		close(child_fd);
		close(pipe_fd[1]);
		_exit(0);
	}

	close(pipe_fd[1]);
	ready.fd = pipe_fd[0];
	ready.events = POLLIN;
	ready.revents = 0;
	assert(poll(&ready, 1, 2000) == 1);
	assert(read(pipe_fd[0], &signal_byte, 1) == 1 && signal_byte == 'B');

	/* The competing process proved the lock was held and is now blocked. */
	ready.revents = 0;
	assert(poll(&ready, 1, 100) == 0);
	assert(modem_qmi_session_lock_release(lock_fd) == 0);

	ready.revents = 0;
	assert(poll(&ready, 1, 2000) == 1);
	assert(read(pipe_fd[0], &signal_byte, 1) == 1 && signal_byte == 'A');
	close(pipe_fd[0]);
	assert(waitpid(child, &wait_status, 0) == child);
	assert(WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 0);
}


static void
test_qmi_status_marker_write(const char *path, const char *value)
{
	size_t length = strlen(value), offset = 0;
	ssize_t written;
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);

	assert(fd >= 0);
	while (offset < length) {
		written = write(fd, value + offset, length - offset);
		if (written < 0 && errno == EINTR)
			continue;
		assert(written > 0);
		offset += (size_t)written;
	}
	assert(fsync(fd) == 0);
	assert(close(fd) == 0);
}

static void
test_qmi_stop_seed_retry_state(const char *directory,
			       const char *client_id_path,
			       const char *pdh_path)
{
	if (unlink(client_id_path) != 0)
		assert(errno == ENOENT);
	if (unlink(pdh_path) != 0)
		assert(errno == ENOENT);
	assert(modem_qmi_owner_file_write(directory, "1-1.2", 7) == 0);
	test_qmi_status_marker_write(client_id_path, "17\n");
	test_qmi_status_marker_write(pdh_path, "4\n");
}

static void
test_qmi_stop_assert_retry_state(const char *directory,
				 const char *client_id_path,
				 const char *pdh_path, int expect_pdh)
{
	char port_id[64];
	int client_id = -1, pdh = -1, devnum = 0;
	int client_status, pdh_status;

	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	assert(client_status == 0 && client_id == 17);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh);
	if (expect_pdh)
		assert(pdh_status == 0 && pdh == 4);
	else
		assert(pdh_status == ENOENT && pdh == -1);

	assert(modem_qmi_owner_file_read(directory, &devnum,
					 port_id, sizeof(port_id)) == 0);
	assert(devnum == 7 && strcmp(port_id, "1-1.2") == 0);
}

static void
test_qmi_stop_cleanup_preserves_retry_state(const char *directory)
{
	char state_directory[PATH_MAX];
	char client_id_path[PATH_MAX], pdh_path[PATH_MAX], owner_port_id[64];
	int n, client_id = -1, pdh = -1, devnum = 0;
	int stop_required = -1, cleanup_status, release_status;
	int client_status, pdh_status;

	n = snprintf(state_directory, sizeof(state_directory),
		     "%s/qmi-stop-retry", directory);
	assert(n > 0 && n < (int)sizeof(state_directory));
	assert(mkdir(state_directory, 0700) == 0);
	n = snprintf(client_id_path, sizeof(client_id_path),
		     "%s/qmi-client-id", state_directory);
	assert(n > 0 && n < (int)sizeof(client_id_path));
	n = snprintf(pdh_path, sizeof(pdh_path),
		     "%s/qmi-handle-pdh", state_directory);
	assert(n > 0 && n < (int)sizeof(pdh_path));

	/* A failed stop-network command must leave both recovery markers and owner. */
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);
	assert(modem_qmi_stop_preflight(17, 0, 4, 0, &stop_required) == 0);
	assert(stop_required == 1);
	assert(modem_qmi_command_status(1) != 0);
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 1);

	/* A failed PDH unlink must block CID release and preserve all retry state. */
	cleanup_status = modem_qmi_handle_file_unlink_status(-1, EIO);
	assert(cleanup_status == EIO);
	assert(!modem_qmi_client_id_release_allowed(cleanup_status));
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 1);

	/* Once PDH is removed, a failed release still retains the persisted CID/owner. */
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);
	assert(unlink(pdh_path) == 0);
	cleanup_status = modem_qmi_handle_file_unlink_status(0, 0);
	assert(modem_qmi_client_id_release_allowed(cleanup_status));
	release_status = modem_qmi_command_status(1);
	assert(release_status != 0);
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 0);
	assert(modem_qmi_stop_preflight(17, 0, -1, ENOENT,
					&stop_required) == 0);
	assert(stop_required == 1);

	/* A failed CID-marker unlink retains the same CID and physical owner. */
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);
	assert(unlink(pdh_path) == 0);
	assert(modem_qmi_client_id_release_allowed(
		modem_qmi_handle_file_unlink_status(0, 0)));
	cleanup_status = modem_qmi_handle_file_unlink_status(-1, EIO);
	assert(cleanup_status == EIO);
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 0);

	/* Owner removal is forbidden until both markers are positively absent. */
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);
	assert(unlink(client_id_path) == 0);
	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh);
	assert(client_status == ENOENT && pdh_status == 0 && pdh == 4);
	assert(!modem_qmi_owner_markers_absent(client_status, pdh_status));
	assert(modem_qmi_owner_file_read(state_directory, &devnum,
					 owner_port_id, sizeof(owner_port_id)) == 0);
	assert(devnum == 7 && strcmp(owner_port_id, "1-1.2") == 0);

	/* Only the fully absent marker pair permits retirement of the owner. */
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);
	assert(unlink(pdh_path) == 0);
	assert(unlink(client_id_path) == 0);
	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh);
	assert(client_status == ENOENT && pdh_status == ENOENT);
	assert(modem_qmi_owner_markers_absent(client_status, pdh_status));
	assert(modem_qmi_owner_file_remove(state_directory) == 0);
	assert(modem_qmi_owner_file_read(state_directory, &devnum,
					 owner_port_id, sizeof(owner_port_id)) == ENOENT);
	assert(rmdir(state_directory) == 0);
}



static int
test_qmi_hotplug_owner_preflight(const char *directory,
				 const char *client_id_path,
				 const char *pdh_path,
				 const char *port_id, int devnum,
				 int *session_present, int *client_id,
				 int *client_status_out, int *pdh_status_out)
{
	char owner_port_id[64];
	int owner_devnum = 0, owner_status, pdh_handle = -1;

	*client_id = -1;
	*client_status_out = modem_qmi_status_file_read(client_id_path, client_id);
	*pdh_status_out = modem_qmi_status_file_read(pdh_path, &pdh_handle);
	owner_status = modem_qmi_owner_file_read(directory, &owner_devnum,
						 owner_port_id, sizeof(owner_port_id));
	return modem_qmi_owner_session_preflight(
		*client_status_out, *pdh_status_out, owner_status,
		owner_port_id, owner_devnum, port_id, devnum, session_present);
}

static void
test_qmi_wdm_add_remove_interleavings(const char *directory)
{
	char state_directory[PATH_MAX], client_id_path[PATH_MAX], pdh_path[PATH_MAX];
	char owner_port_id[64];
	int n, session_present = -1, client_id = -1;
	int client_status, pdh_status, preflight_status;
	int owner_devnum = 0, pdh_handle = -1;

	n = snprintf(state_directory, sizeof(state_directory),
		     "%s/qmi-hotplug-interleave", directory);
	assert(n > 0 && n < (int)sizeof(state_directory));
	assert(mkdir(state_directory, 0700) == 0);
	n = snprintf(client_id_path, sizeof(client_id_path),
		     "%s/qmi-client-id", state_directory);
	assert(n > 0 && n < (int)sizeof(client_id_path));
	n = snprintf(pdh_path, sizeof(pdh_path),
		     "%s/qmi-handle-pdh", state_directory);
	assert(n > 0 && n < (int)sizeof(pdh_path));
	test_qmi_stop_seed_retry_state(state_directory, client_id_path, pdh_path);

	/* Same-owner WDM ADD is never allowed to clear an active global CID. */
	preflight_status = test_qmi_hotplug_owner_preflight(
		state_directory, client_id_path, pdh_path, "1-1.2", 7,
		&session_present, &client_id, &client_status, &pdh_status);
	assert(preflight_status == 0 && session_present == 1 && client_id == 17);
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(
		0, preflight_status, client_id, client_status, pdh_status));
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 1);

	/* A second modem's ADD or REMOVE must not touch the first modem's CID. */
	preflight_status = test_qmi_hotplug_owner_preflight(
		state_directory, client_id_path, pdh_path, "1-1.3", 8,
		&session_present, &client_id, &client_status, &pdh_status);
	assert(preflight_status == EXDEV && session_present == 1);
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(
		0, preflight_status, client_id, client_status, pdh_status));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(
		1, preflight_status, client_id, client_status, pdh_status));
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 1);

	/* The owning modem's REMOVE still preserves CID while its PDH is present. */
	preflight_status = test_qmi_hotplug_owner_preflight(
		state_directory, client_id_path, pdh_path, "1-1.2", 7,
		&session_present, &client_id, &client_status, &pdh_status);
	assert(preflight_status == 0 && session_present == 1);
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(
		1, preflight_status, client_id, client_status, pdh_status));
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 1);

	/* Once PDH is confirmed absent, foreign REMOVE remains blocked. */
	assert(unlink(pdh_path) == 0);
	preflight_status = test_qmi_hotplug_owner_preflight(
		state_directory, client_id_path, pdh_path, "1-1.3", 8,
		&session_present, &client_id, &client_status, &pdh_status);
	assert(preflight_status == EXDEV && session_present == 1);
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(
		1, preflight_status, client_id, client_status, pdh_status));
	test_qmi_stop_assert_retry_state(state_directory, client_id_path,
					 pdh_path, 0);

	/* Only the exact owner's REMOVE may reconcile the stale CID and owner. */
	preflight_status = test_qmi_hotplug_owner_preflight(
		state_directory, client_id_path, pdh_path, "1-1.2", 7,
		&session_present, &client_id, &client_status, &pdh_status);
	assert(preflight_status == 0 && session_present == 1);
	assert(modem_qmi_owner_hotplug_cleanup_allowed(
		1, preflight_status, client_id, client_status, pdh_status));
	assert(unlink(client_id_path) == 0);
	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh_handle);
	assert(client_status == ENOENT && pdh_status == ENOENT);
	assert(modem_qmi_owner_markers_absent(client_status, pdh_status));
	assert(modem_qmi_owner_file_remove(state_directory) == 0);
	assert(modem_qmi_owner_file_read(state_directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == ENOENT);
	assert(rmdir(state_directory) == 0);
}



static void
test_qmi_pending_start_retains_rollback_identity(const char *directory)
{
	char state_directory[PATH_MAX], client_id_path[PATH_MAX], pdh_path[PATH_MAX];
	char owner_port_id[64];
	int n, client_id = -1, pdh_handle = -1, owner_devnum = 0;
	int client_status, pdh_status, owner_status, session_present = -1;
	int attempt_status, ambiguous_session, stop_required = -1, status;

	n = snprintf(state_directory, sizeof(state_directory),
		     "%s/qmi-pending-start", directory);
	assert(n > 0 && n < (int)sizeof(state_directory));
	assert(mkdir(state_directory, 0700) == 0);
	n = snprintf(client_id_path, sizeof(client_id_path),
		     "%s/qmi-client-id", state_directory);
	assert(n > 0 && n < (int)sizeof(client_id_path));
	n = snprintf(pdh_path, sizeof(pdh_path),
		     "%s/qmi-handle-pdh", state_directory);
	assert(n > 0 && n < (int)sizeof(pdh_path));

	/* Reserve the physical owner and exact WDS CID before a start request. */
	assert(modem_qmi_owner_file_write(state_directory, "1-1.2", 7) == 0);
	test_qmi_status_marker_write(client_id_path, "17\n");
	assert(modem_qmi_status_file_publish_pending(pdh_path) == 0);

	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh_handle);
	assert(client_status == 0 && client_id == 17);
	assert(pdh_status == EINVAL && pdh_handle == -1);
	owner_status = modem_qmi_owner_file_read(
		state_directory, &owner_devnum, owner_port_id, sizeof(owner_port_id));
	assert(modem_qmi_owner_session_preflight(
		client_status, pdh_status, owner_status, owner_port_id, owner_devnum,
		"1-1.2", 7, &session_present) == 0);
	assert(session_present == 1);

	/* uqmi failed after the request may have reached the modem: rollback is mandatory. */
	attempt_status = modem_qmi_start_attempt_status(1, pdh_handle);
	ambiguous_session = modem_qmi_start_attempt_is_ambiguous(
		1, pdh_handle, pdh_status);
	assert(attempt_status != 0 && ambiguous_session);
	assert(modem_qmi_start_attempt_requires_stop(
		attempt_status, ambiguous_session));
	assert(modem_qmi_stop_preflight(client_id, client_status, pdh_handle,
					pdh_status, &stop_required) == 0);
	assert(stop_required == 1);

	/* A failed rollback stop cannot delete the pending marker, CID or owner. */
	status = modem_qmi_command_status(1);
	assert(status != 0);
	assert(!modem_qmi_owner_markers_absent(client_status, pdh_status));
	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh_handle);
	assert(client_status == 0 && client_id == 17);
	assert(pdh_status == EINVAL && pdh_handle == -1);
	assert(modem_qmi_stop_preflight(client_id, client_status, pdh_handle,
					pdh_status, &stop_required) == 0);
	assert(stop_required == 1);
	owner_status = modem_qmi_owner_file_read(
		state_directory, &owner_devnum, owner_port_id, sizeof(owner_port_id));
	assert(owner_status == 0 && owner_devnum == 7 &&
	       strcmp(owner_port_id, "1-1.2") == 0);

	/* The dispatcher may retire a failed-start reservation only after both markers vanish. */
	assert(unlink(pdh_path) == 0);
	assert(unlink(client_id_path) == 0);
	client_status = modem_qmi_status_file_read(client_id_path, &client_id);
	pdh_status = modem_qmi_status_file_read(pdh_path, &pdh_handle);
	assert(modem_qmi_owner_markers_absent(client_status, pdh_status));
	assert(modem_qmi_owner_file_remove(state_directory) == 0);
	assert(modem_qmi_owner_file_read(
		state_directory, &owner_devnum, owner_port_id, sizeof(owner_port_id)) == ENOENT);
	assert(rmdir(state_directory) == 0);
}


static void
test_modem_node_file_read_eintr_is_bounded(const char *directory)
{
	char port_id[64];
	int devnum, status;

	/* Eight interruptions are retried before real metadata is consumed. */
	modem_node_test_read_script_reset();
	modem_node_test_read_script_eintr(RC_IO_MAX_EINTR_RETRIES);
	modem_node_test_read_script_real();
	modem_node_test_read_script_real();
	devnum = 0;
	port_id[0] = '\0';
	status = modem_node_file_read_identity(
		directory, "ttyUSB0", &devnum, port_id, sizeof(port_id));
	assert(status == 0);
	assert(devnum == 7 && strcmp(port_id, "1-1.2") == 0);
	assert(modem_node_test_read_calls == RC_IO_MAX_EINTR_RETRIES + 2U);
	assert(modem_node_test_read_event_index == modem_node_test_read_event_count);

	/* The ninth consecutive EINTR fails closed and clears the output identity. */
	modem_node_test_read_script_reset();
	modem_node_test_read_script_eintr(RC_IO_MAX_EINTR_RETRIES + 1U);
	devnum = 99;
	strcpy(port_id, "stale");
	status = modem_node_file_read_identity(
		directory, "ttyUSB0", &devnum, port_id, sizeof(port_id));
	assert(status == EINTR);
	assert(devnum == 0 && port_id[0] == '\0');
	assert(modem_node_test_read_calls == RC_IO_MAX_EINTR_RETRIES + 1U);

	/*
	 * Simulate a file that grows after fstat: the one-byte trailing probe has
	 * a fresh retry window after the full-buffer read made positive progress.
	 */
	modem_node_test_read_script_reset();
	modem_node_test_read_script_bytes(127, 'x');
	modem_node_test_read_script_eintr(RC_IO_MAX_EINTR_RETRIES);
	modem_node_test_read_script_eof();
	devnum = 99;
	strcpy(port_id, "stale");
	status = modem_node_file_read_identity(
		directory, "ttyUSB0", &devnum, port_id, sizeof(port_id));
	assert(status == EINVAL);
	assert(devnum == 0 && port_id[0] == '\0');
	assert(modem_node_test_read_calls == RC_IO_MAX_EINTR_RETRIES + 2U);
	assert(modem_node_test_read_event_index == modem_node_test_read_event_count);

	/* The trailing-byte probe also fails on the ninth consecutive EINTR. */
	modem_node_test_read_script_reset();
	modem_node_test_read_script_bytes(127, 'x');
	modem_node_test_read_script_eintr(RC_IO_MAX_EINTR_RETRIES + 1U);
	devnum = 99;
	strcpy(port_id, "stale");
	status = modem_node_file_read_identity(
		directory, "ttyUSB0", &devnum, port_id, sizeof(port_id));
	assert(status == EINTR);
	assert(devnum == 0 && port_id[0] == '\0');
	assert(modem_node_test_read_calls == RC_IO_MAX_EINTR_RETRIES + 2U);
	modem_node_test_read_script_reset();
}

static void
test_modem_node_file_write_eintr_is_bounded(const char *directory)
{
	char port_id[64];
	int devnum;

	/* The ninth consecutive EINTR is returned, and the existing identity survives. */
	modem_node_test_write_script_reset();
	modem_node_test_write_script_eintr(RC_IO_MAX_EINTR_RETRIES + 1U);
	errno = 0;
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=8\nportid=1-1.2\n") == -1);
	assert(errno == EINTR);
	assert(modem_node_test_write_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &devnum,
					     port_id, sizeof(port_id)) == 0);
	assert(devnum == 7 && strcmp(port_id, "1-1.2") == 0);

	/* Eight interruptions are retried; the real write then completes publication. */
	modem_node_test_write_script_reset();
	modem_node_test_write_script_eintr(RC_IO_MAX_EINTR_RETRIES);
	modem_node_test_write_script_real();
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=8\nportid=1-1.2\n") == 0);
	assert(modem_node_test_write_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &devnum,
					     port_id, sizeof(port_id)) == 0);
	assert(devnum == 8 && strcmp(port_id, "1-1.2") == 0);

	/*
	 * A positive short write resets the consecutive-EINTR budget. Two full
	 * retry windows separated by one byte of progress must both be allowed.
	 */
	modem_node_test_write_script_reset();
	modem_node_test_write_script_eintr(RC_IO_MAX_EINTR_RETRIES);
	modem_node_test_write_script_partial(1);
	modem_node_test_write_script_eintr(RC_IO_MAX_EINTR_RETRIES);
	modem_node_test_write_script_real();
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=9\nportid=1-1.2\n") == 0);
	assert(modem_node_test_write_calls ==
		2U * RC_IO_MAX_EINTR_RETRIES + 2U);
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &devnum,
					     port_id, sizeof(port_id)) == 0);
	assert(devnum == 9 && strcmp(port_id, "1-1.2") == 0);

	/* Restore the shared fixture for the following identity/parser cases. */
	modem_node_test_write_script_reset();
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=7\nportid=1-1.2\n") == 0);
	modem_node_test_write_script_reset();
}

static void
test_modem_node_parser_requires_complete_identity_fields(const char *directory)
{
	static const char *missing_fields[] = {
		"devnum=7\nportid=1-1.2\n",
		"pref=1\nportid=1-1.2\n",
		"pref=1\ndevnum=7\n"
	};
	char port_id[64];
	int devnum, preferred;
	size_t i;

	for (i = 0; i < sizeof(missing_fields) / sizeof(missing_fields[0]); ++i) {
		assert(modem_node_file_write(directory, "ttyUSB0",
					     missing_fields[i]) == 0);
		strcpy(port_id, "stale");
		devnum = 99;
		assert(modem_node_file_read_identity(directory, "ttyUSB0",
					     &devnum, port_id, sizeof(port_id)) == EINVAL);
		assert(devnum == 0 && port_id[0] == '\0');

		devnum = 99;
		preferred = 1;
		assert(modem_node_file_read_node_info(directory, "ttyUSB0",
					     &devnum, &preferred) == EINVAL);
		assert(devnum == 0 && preferred == 0);
	}

	/* Restore the valid shared fixture for following parser and owner tests. */
	assert(modem_node_file_write(directory, "ttyUSB0",
				     "pref=1\ndevnum=7\nportid=1-1.2\n") == 0);
}

static void
test_modem_node_parser_rejects_unknown_fields(const char *directory)
{
	char port_id[64];
	int devnum = 99, preferred = 1;

	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=7\nportid=1-1.2\nfuture=ignored\n") == 0);
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &devnum,
					     port_id, sizeof(port_id)) == EINVAL);
	assert(devnum == 0 && port_id[0] == '\0');

	devnum = 99;
	assert(modem_node_file_read_node_info(directory, "ttyUSB0",
					      &devnum, &preferred) == EINVAL);
	assert(devnum == 0 && preferred == 0);
}

int
main(void)
{
	char root[] = "/tmp/modem-node-policy.XXXXXX";
	char directory[PATH_MAX], outside[PATH_MAX], outside_file[PATH_MAX];
	char node_path[PATH_MAX], link_path[PATH_MAX], escape_path[PATH_MAX];
	char missing_path[PATH_MAX], linked_parent[PATH_MAX], linked_path[PATH_MAX];
	char fifo_path[PATH_MAX];
	char lock_path[PATH_MAX], owner_port_id[64];
	char overlong_port_id[65];
	char lock_target_path[PATH_MAX];
	int lock_target_fd;
	int lock_fd, second_lock_fd, owner_devnum;
	struct stat st;
	FILE *fp;
	char line[64], read_port_id[64], short_port_id[5];
	int n, read_devnum, read_status, read_preferred;

	test_modem_node_file_read_status_error();
	test_metadata_publication_cleanup();
	test_qmi_flock_retry_policy();
	test_manual_node_index_status_is_fail_closed();

	assert(modem_node_manual_index_matches(-1, 0));
	assert(modem_node_manual_index_matches(4, 4));
	assert(!modem_node_manual_index_matches(4, 3));
	assert(!modem_node_manual_index_matches(4, -1));
	assert(modem_node_usb_identity_is_valid("1-1", 7));
	assert(modem_node_usb_identity_is_valid("1-2.3", 127));
	assert(modem_node_usb_identity_is_valid("1-2_3.4", 9));
	assert(!modem_node_usb_identity_is_valid("invalid/port", 7));
	assert(!modem_node_usb_identity_is_valid("1-1\n", 7));
	assert(!modem_node_usb_identity_is_valid("1 -1", 7));
	assert(!modem_node_usb_identity_is_valid(NULL, 7));
	assert(!modem_node_usb_identity_is_valid("", 7));
	assert(!modem_node_usb_identity_is_valid("1-1", 0));
	assert(!modem_node_usb_identity_is_valid("1-1", -1));
	assert(!modem_node_usb_identity_is_valid("1-1", 128));
	memset(overlong_port_id, '1', sizeof(overlong_port_id) - 1);
	overlong_port_id[sizeof(overlong_port_id) - 1] = '\0';
	assert(!modem_node_usb_identity_is_valid(overlong_port_id, 7));
	assert(modem_node_usb_identity_matches("1-1", 7, "1-1", 7));
	assert(!modem_node_usb_identity_matches("1-1", 7, "1-2", 7));
	assert(!modem_node_usb_identity_matches("1-1", 7, "1-1", 8));
	assert(!modem_node_usb_identity_matches("1-1", 0, "1-1", 0));
	assert(!modem_node_usb_identity_matches(NULL, 7, "1-1", 7));
	assert(!modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 7, 2, 0, -1, 1));
	assert(modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 7, 2, 1, -1, 1));
	assert(modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 7, 2, 0, -1, 0));
	assert(!modem_node_usb_identity_node_is_eligible("1-1", 7, "1-2", 7, 2, 1, -1, 0));
	assert(!modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 8, 2, 1, -1, 0));
	/* Manual selection pins an index but bypasses preferred-port ranking. */
	assert(modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 7, 4, 0, 4, 1));
	assert(!modem_node_usb_identity_node_is_eligible("1-1", 7, "1-1", 7, 5, 1, 4, 0));
	assert(!modem_node_usb_identity_node_is_eligible("1-1", 7, "1-2", 7, 4, 1, 4, 0));
	assert(modem_node_name_is_safe("ttyUSB0"));
	assert(modem_node_name_is_safe("ttyACM12"));
	assert(modem_node_name_is_safe("cdc-wdm0"));
	assert(modem_node_name_is_safe("wwan0"));
	assert(modem_node_name_is_safe("weth0"));
	assert(!modem_node_name_is_safe(NULL));
	assert(!modem_node_name_is_safe(""));
	assert(!modem_node_name_is_safe("."));
	assert(!modem_node_name_is_safe(".."));
	assert(!modem_node_name_is_safe("../passwd"));
	assert(!modem_node_name_is_safe("tty/USB0"));
	assert(!modem_node_name_is_safe("tty USB0"));
	assert(!modem_node_name_is_safe("tty\nUSB0"));
	assert(!modem_node_name_is_safe("9ttyUSB0"));

	assert(mkdtemp(root) != NULL);
	n = snprintf(directory, sizeof(directory), "%s/modem", root);
	assert(n > 0 && n < (int)sizeof(directory));
	n = snprintf(outside, sizeof(outside), "%s/outside", root);
	assert(n > 0 && n < (int)sizeof(outside));
	n = snprintf(outside_file, sizeof(outside_file), "%s/sentinel", root);
	assert(n > 0 && n < (int)sizeof(outside_file));
	n = snprintf(node_path, sizeof(node_path), "%s/ttyUSB0", directory);
	assert(n > 0 && n < (int)sizeof(node_path));
	n = snprintf(link_path, sizeof(link_path), "%s/ttyUSB1", directory);
	assert(n > 0 && n < (int)sizeof(link_path));
	n = snprintf(escape_path, sizeof(escape_path), "%s/escape", root);
	assert(n > 0 && n < (int)sizeof(escape_path));
	n = snprintf(missing_path, sizeof(missing_path), "%s/missing/ttyUSB2", root);
	assert(n > 0 && n < (int)sizeof(missing_path));
	n = snprintf(linked_parent, sizeof(linked_parent), "%s/linked-parent", root);
	assert(n > 0 && n < (int)sizeof(linked_parent));
	n = snprintf(linked_path, sizeof(linked_path), "%s/ttyUSB3", linked_parent);
	assert(n > 0 && n < (int)sizeof(linked_path));

	fsync_call_count = 0;
	fsync_interrupt_call = 2;
	assert(modem_node_file_publish_identity(directory, "ttyUSB0", "pref=1\ndevnum=7\nportid=1-1.2\n", 1) == 0);
	assert(fsync_call_count == 4);
	fsync_interrupt_call = -1;
	assert(config_file_sync_parent(node_path) == 0);
	errno = 0;
	assert(config_file_sync_parent(missing_path) != 0);
	assert(errno == ENOENT);
	assert(symlink(root, linked_parent) == 0);
	errno = 0;
	assert(config_file_sync_parent(linked_path) != 0);
	assert(unlink(linked_parent) == 0);
	assert(lstat(directory, &st) == 0 && S_ISDIR(st.st_mode));
	assert((st.st_mode & 0777) == 0755);
	assert(st.st_uid == geteuid());
	assert(lstat(node_path, &st) == 0 && S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0644);
	assert(st.st_uid == geteuid());
	fp = fopen(node_path, "r");
	assert(fp != NULL);
	assert(fgets(line, sizeof(line), fp) != NULL);
	assert(strcmp(line, "pref=1\n") == 0);
	assert(fclose(fp) == 0);
	assert(modem_qmi_owner_file_write(directory, "1-1.2", 7) == 0);
	memset(owner_port_id, 0, sizeof(owner_port_id));
	owner_devnum = 0;
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == 0);
	assert(owner_devnum == 7);
	assert(strcmp(owner_port_id, "1-1.2") == 0);
	assert(modem_qmi_owner_file_write(directory, "invalid/port", 7) == -1);
	assert(modem_qmi_owner_file_read(directory, &owner_devnum,
					 owner_port_id, sizeof(owner_port_id)) == 0);
	assert(owner_devnum == 7 && strcmp(owner_port_id, "1-1.2") == 0);
	test_qmi_owner_session_preflight_two_device_arbitration(directory);
	test_qmi_session_lock_serializes_forked_waiter(directory);
	test_qmi_stop_cleanup_preserves_retry_state(directory);
	test_qmi_wdm_add_remove_interleavings(directory);
	test_qmi_pending_start_retains_rollback_identity(directory);

	/* The global QMI lock serializes different control-node/hotplug callers. */
	n = snprintf(lock_path, sizeof(lock_path), "%s/qmi-session.lock", root);
	assert(n > 0 && n < (int)sizeof(lock_path));
	lock_fd = modem_qmi_session_lock_acquire(lock_path);
	assert(lock_fd >= 0);
	second_lock_fd = open(lock_path, O_RDWR | O_NOFOLLOW);
	assert(second_lock_fd >= 0);
	errno = 0;
	assert(flock(second_lock_fd, LOCK_EX | LOCK_NB) == -1);
	assert(errno == EWOULDBLOCK || errno == EAGAIN);
	assert(modem_qmi_session_lock_release(lock_fd) == 0);
	assert(flock(second_lock_fd, LOCK_EX | LOCK_NB) == 0);
	assert(flock(second_lock_fd, LOCK_UN) == 0);
	assert(close(second_lock_fd) == 0);

	/*
	 * Lock paths are filesystem trust boundaries: symlinks, FIFOs and
	 * hard-linked regular files must not be accepted as the shared inode.
	 */
	assert(unlink(lock_path) == 0);
	n = snprintf(lock_target_path, sizeof(lock_target_path),
		     "%s/qmi-session-target", root);
	assert(n > 0 && n < (int)sizeof(lock_target_path));
	lock_target_fd = open(lock_target_path,
			     O_CREAT | O_EXCL | O_RDWR | O_NOFOLLOW, 0600);
	assert(lock_target_fd >= 0);
	assert(close(lock_target_fd) == 0);
	assert(symlink(lock_target_path, lock_path) == 0);
	errno = 0;
	assert(modem_qmi_session_lock_acquire(lock_path) == -1);
	assert(errno == ELOOP);
	assert(access(lock_target_path, F_OK) == 0);
	assert(unlink(lock_path) == 0);
	assert(unlink(lock_target_path) == 0);

	/* O_NONBLOCK must let the helper reject a FIFO instead of hanging. */
	assert(mkfifo(lock_path, 0600) == 0);
	errno = 0;
	assert(modem_qmi_session_lock_acquire(lock_path) == -1);
	assert(errno == EPERM);
	assert(unlink(lock_path) == 0);

	/* The flock inode must have a single link to prevent lock splitting. */
	lock_target_fd = open(lock_path,
			     O_CREAT | O_EXCL | O_RDWR | O_NOFOLLOW, 0600);
	assert(lock_target_fd >= 0);
	assert(close(lock_target_fd) == 0);
	assert(link(lock_path, lock_target_path) == 0);
	errno = 0;
	assert(modem_qmi_session_lock_acquire(lock_path) == -1);
	assert(errno == EPERM);
	assert(unlink(lock_target_path) == 0);
	assert(unlink(lock_path) == 0);
	assert(modem_qmi_owner_file_remove(directory) == 0);
	assert(modem_qmi_owner_file_remove(directory) == 0);

	assert(modem_node_file_read_devnum(directory, "ttyUSB0", &read_devnum) == 0);
	assert(read_devnum == 7);
	memset(read_port_id, 0, sizeof(read_port_id));
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &read_devnum,
					     read_port_id, sizeof(read_port_id)) == 0);
	assert(read_devnum == 7);
	assert(strcmp(read_port_id, "1-1.2") == 0);
	read_preferred = 0;
	assert(modem_node_file_read_node_info(directory, "ttyUSB0",
					      &read_devnum, &read_preferred) == 0);
	assert(read_devnum == 7 && read_preferred == 1);

	test_modem_node_file_read_eintr_is_bounded(directory);
	test_modem_node_file_write_eintr_is_bounded(directory);

	/* A small caller buffer must fail without returning a partial identity. */
	memset(short_port_id, 'x', sizeof(short_port_id));
	read_devnum = 99;
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &read_devnum,
					     short_port_id, sizeof(short_port_id)) == ENAMETOOLONG);
	assert(read_devnum == 0);
	assert(short_port_id[0] == '\0');

	/* Duplicate and out-of-range identity values are never trusted. */
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=7\ndevnum=8\nportid=1-1.2\n") == 0);
	strcpy(read_port_id, "stale");
	read_devnum = 99;
	assert(modem_node_file_read_identity(directory, "ttyUSB0", &read_devnum,
					     read_port_id, sizeof(read_port_id)) == EINVAL);
	assert(read_devnum == 0);
	assert(read_port_id[0] == '\0');
	read_devnum = 99;
	read_preferred = 1;
	assert(modem_node_file_read_node_info(directory, "ttyUSB0",
					      &read_devnum, &read_preferred) == EINVAL);
	assert(read_devnum == 0 && read_preferred == 0);
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=0\ndevnum=7\nportid=1-1.2\n") == 0);
	read_preferred = 1;
	assert(modem_node_file_read_node_info(directory, "ttyUSB0",
					      &read_devnum, &read_preferred) == 0);
	assert(read_devnum == 7 && read_preferred == 0);
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=128\nportid=1-1.2\n") == 0);
	assert(modem_node_file_read_devnum(directory, "ttyUSB0", &read_devnum) == EINVAL);
	test_modem_node_parser_requires_complete_identity_fields(directory);
	test_modem_node_parser_rejects_unknown_fields(directory);
	assert(modem_node_file_write(directory, "ttyUSB0",
		"pref=1\ndevnum=7\nportid=1-1.2\n") == 0);
	assert(chmod(node_path, 0600) == 0);
	assert(modem_node_file_read_devnum(directory, "ttyUSB0", &read_devnum) == EPERM);
	assert(chmod(node_path, 0644) == 0);
	assert(link(node_path, link_path) == 0);
	assert(modem_node_file_read_devnum(directory, "ttyUSB1", &read_devnum) == EPERM);
	assert(unlink(link_path) == 0);
	n = snprintf(fifo_path, sizeof(fifo_path), "%s/wwan9", directory);
	assert(n > 0 && n < (int)sizeof(fifo_path));
	assert(mkfifo(fifo_path, 0644) == 0);
	assert(modem_node_file_read_devnum(directory, "wwan9", &read_devnum) == EPERM);
	assert(unlink(fifo_path) == 0);

	fp = fopen(outside_file, "w");
	assert(fp != NULL);
	assert(fputs("sentinel\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(symlink(outside_file, link_path) == 0);
	read_status = modem_node_file_read_devnum(directory, "ttyUSB1", &read_devnum);
	assert(read_status == ELOOP || read_status == EPERM);
	assert(modem_node_file_write(directory, "ttyUSB1", "pref=0\ndevnum=9\n") == 0);
	assert(lstat(link_path, &st) == 0 && S_ISREG(st.st_mode));
	fp = fopen(outside_file, "r");
	assert(fp != NULL);
	assert(fgets(line, sizeof(line), fp) != NULL);
	assert(strcmp(line, "sentinel\n") == 0);
	assert(fclose(fp) == 0);

	assert(mkdir(outside, 0700) == 0);
	assert(symlink(outside, escape_path) == 0);
	assert(modem_node_dir_prepare(escape_path) == -1);
	assert(modem_node_file_write(escape_path, "ttyUSB2", "pref=1\n") == -1);

	assert(modem_node_file_remove(directory, "ttyUSB0") == 0);
	assert(lstat(node_path, &st) != 0);
	assert(modem_node_file_remove(directory, "../sentinel") == -1);

	unlink(link_path);
	unlink(outside_file);
	unlink(escape_path);
	rmdir(outside);
	rmdir(directory);
	rmdir(root);
	puts("USB modem node identity, bounded metadata I/O and private staging: PASS");
	return 0;
}
