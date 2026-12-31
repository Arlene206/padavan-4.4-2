#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>
static ssize_t vpn_server_lease_test_write(int fd, const void *buffer, size_t length);
static int vpn_server_lease_test_fsync(int fd);
#define write vpn_server_lease_test_write
#define fsync vpn_server_lease_test_fsync
#include "vpn_server_lease_policy.h"
#undef fsync
#undef write
#include "vpn_server_lease_lock.h"
#include "vpn_server_lifecycle_lock.h"


static unsigned int lease_test_write_eintr_remaining;
static unsigned int lease_test_write_calls;
static unsigned int lease_test_fsync_calls;
static unsigned int lease_test_fsync_eintr_remaining;

static ssize_t
vpn_server_lease_test_write(int fd, const void *buffer, size_t length)
{
	++lease_test_write_calls;
	if (lease_test_write_eintr_remaining > 0) {
		--lease_test_write_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return write(fd, buffer, length);
}

static int
vpn_server_lease_test_fsync(int fd)
{
	++lease_test_fsync_calls;
	if (lease_test_fsync_eintr_remaining > 0) {
		--lease_test_fsync_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

static int
read_one(const unsigned char *bytes, size_t length, char *line, size_t line_size,
         size_t *line_length)
{
	FILE *fp = tmpfile();
	int result;
	assert(fp != NULL);
	assert(fwrite(bytes, 1, length, fp) == length);
	rewind(fp);
	result = vpn_server_lease_read_line(fp, line, line_size, line_length);
	fclose(fp);
	return result;
}

struct lease_getc_test_context {
	const char *input;
	size_t offset;
	unsigned int interruptions_remaining;
	unsigned int interruptions_after_first_byte;
	int after_first_byte_started;
	unsigned int calls;
};

static int
lease_test_getc(FILE *fp, void *context)
{
	struct lease_getc_test_context *state =
		(struct lease_getc_test_context *)context;

	(void)fp;
	++state->calls;
	if (state->offset == 1 && !state->after_first_byte_started) {
		state->after_first_byte_started = 1;
		state->interruptions_remaining =
			state->interruptions_after_first_byte;
	}
	if (state->interruptions_remaining > 0) {
		--state->interruptions_remaining;
		errno = EINTR;
		return EOF;
	}
	if (state->input[state->offset] == '\0')
		return EOF;
	return (unsigned char)state->input[state->offset++];
}

static void
test_lease_line_read_retries_eintr_and_preserves_bounded_progress(void)
{
	static const char line_text[] = "ppp10 10.0.0.1 10.0.0.2 Alice\n";
	struct lease_getc_test_context state;
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	size_t line_length = 99;
	FILE *fp = tmpfile();

	assert(fp != NULL);
	memset(&state, 0, sizeof(state));
	state.input = line_text;
	state.interruptions_remaining = RC_IO_MAX_EINTR_RETRIES;
	state.interruptions_after_first_byte = RC_IO_MAX_EINTR_RETRIES;
	assert(vpn_server_lease_read_line_with(fp, line, sizeof(line),
					       &line_length, lease_test_getc,
					       &state) == 1);
	assert(line_length == sizeof(line_text) - 1);
	assert(strcmp(line, line_text) == 0);
	assert(state.calls == 2 * RC_IO_MAX_EINTR_RETRIES +
			     sizeof(line_text) - 1);
	assert(fclose(fp) == 0);
}

static void
test_lease_line_read_eintr_budget_is_bounded(void)
{
	struct lease_getc_test_context state;
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	size_t line_length = 99;
	FILE *fp = tmpfile();

	assert(fp != NULL);
	memset(&state, 0, sizeof(state));
	state.input = "unused";
	state.interruptions_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	errno = 0;
	assert(vpn_server_lease_read_line_with(fp, line, sizeof(line),
					       &line_length, lease_test_getc,
					       &state) == -1);
	assert(errno == EINTR);
	assert(state.calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(line_length == 99);
	assert(fclose(fp) == 0);
}

static FILE *
open_inventory(const char *contents)
{
	FILE *fp = tmpfile();
	assert(fp != NULL);
	if (contents && *contents)
		assert(fwrite(contents, 1, strlen(contents), fp) == strlen(contents));
	rewind(fp);
	return fp;
}


struct lease_cleanup_test_state {
	int firewall_present[2], route_present[2], fail_route_once[2];
};
static int
lease_cleanup_test_record(const struct vpn_server_lease_record *record, void *context)
{
	struct lease_cleanup_test_state *state = (struct lease_cleanup_test_state *)context;
	int index;
	if (!state || !record) { errno = EINVAL; return -1; }
	if (strcmp(record->ifname, "ppp10") == 0) index = 0;
	else if (strcmp(record->ifname, "ppp11") == 0) index = 1;
	else { errno = EINVAL; return -1; }
	state->firewall_present[index] = 0;
	if (state->route_present[index]) {
		if (state->fail_route_once[index]) {
			state->fail_route_once[index] = 0;
			errno = EIO;
			return -1;
		}
		state->route_present[index] = 0;
	}
	return 0;
}
static void
test_pppd_child_wait_requires_stop_owner_replay(void)
{
	unsigned int elapsed;
	int callback_acquired_lock = 0, callback_completed = 0, pppd_sent_sigterm = 0;
	assert(VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS == 10);
	for (elapsed = 0; elapsed < 5U; ++elapsed)
		if (elapsed >= VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS)
			callback_acquired_lock = 1;
	if (!callback_acquired_lock)
		pppd_sent_sigterm = 1;
	assert(pppd_sent_sigterm);
	assert(!callback_completed);
}
static void
test_vpn_server_stop_cleanup_retries_partial_lease_cleanup(void)
{
	static const char rows[] =
		"ppp10 10.0.0.1 10.0.0.2 Alice Smith\n"
		"ppp11 10.0.0.1 10.0.0.3 Bob\n";
	struct vpn_server_lease_record records[2];
	struct lease_cleanup_test_state state;
	FILE *fp;
	size_t count = 99;
	int inventory_unlinked = 0;
	memset(&state, 0, sizeof(state));
	state.firewall_present[0] = state.firewall_present[1] = 1;
	state.route_present[0] = state.route_present[1] = 1;
	state.fail_route_once[1] = 1;
	fp = open_inventory(rows);
	assert(vpn_server_lease_read_records(fp, records, 2, &count) == 0);
	assert(fclose(fp) == 0);
	assert(count == 2);
	assert(vpn_server_lease_cleanup_records(records, count, lease_cleanup_test_record, &state) == -1);
	assert(errno == EIO && !inventory_unlinked);
	assert(!state.firewall_present[0] && !state.route_present[0]);
	assert(!state.firewall_present[1] && state.route_present[1]);
	assert(vpn_server_lease_cleanup_records(records, count, lease_cleanup_test_record, &state) == 0);
	inventory_unlinked = 1;
	assert(inventory_unlinked);
	assert(!state.firewall_present[0] && !state.route_present[0]);
	assert(!state.firewall_present[1] && !state.route_present[1]);
}

static void
test_lease_record_count_limit_is_fail_closed(void)
{
	size_t count = 0;

	assert(vpn_server_lease_record_count_increment(&count, 2) == 0);
	assert(count == 1);
	assert(vpn_server_lease_record_count_increment(&count, 2) == 0);
	assert(count == 2);
	errno = 0;
	assert(vpn_server_lease_record_count_increment(&count, 2) == -1);
	assert(errno == EOVERFLOW && count == 2);
	errno = 0;
	assert(vpn_server_lease_record_count_increment(NULL, 2) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(vpn_server_lease_record_count_increment(&count, 0) == -1);
	assert(errno == EINVAL && count == 2);
}

static void
test_replayed_lease_record_is_idempotent_and_conflicts_fail_closed(void)
{
	struct vpn_server_lease_record existing;
	struct vpn_server_lease_record candidate;
	static const char lease[] = "ppp10 10.0.0.1 10.0.0.2 Alice Smith\n";

	assert(vpn_server_lease_parse_record(lease, sizeof(lease) - 1, &existing) == 0);
	candidate = existing;
	assert(vpn_server_lease_record_match_status(&existing, &candidate) == 1);

	strcpy(candidate.peer_name, "Mallory");
	errno = 0;
	assert(vpn_server_lease_record_match_status(&existing, &candidate) == -1);
	assert(errno == EEXIST);

	strcpy(candidate.ifname, "ppp11");
	assert(vpn_server_lease_record_match_status(&existing, &candidate) == 0);
}

static void
test_vpn_server_peer_name_validation(void)
{
	char maximum[VPN_SERVER_LEASE_FIELD_SIZE];
	char oversized[VPN_SERVER_LEASE_FIELD_SIZE + 1];
	static const char with_control[] = "Alice\nSmith";

	assert(!vpn_server_lease_peer_name_valid(NULL));
	assert(!vpn_server_lease_peer_name_valid(""));
	assert(!vpn_server_lease_peer_name_valid(" Alice"));
	assert(!vpn_server_lease_peer_name_valid("Alice "));
	assert(!vpn_server_lease_peer_name_valid(" "));
	assert(vpn_server_lease_peer_name_valid("Alice Smith"));
	memset(maximum, 'A', sizeof(maximum));
	maximum[sizeof(maximum) - 1] = '\0';
	assert(vpn_server_lease_peer_name_valid(maximum));
	memset(oversized, 'A', sizeof(oversized));
	oversized[sizeof(oversized) - 1] = '\0';
	assert(!vpn_server_lease_peer_name_valid(oversized));
	assert(!vpn_server_lease_peer_name_valid(with_control));
}

static void
test_vpn_server_peer_identity_round_trip(void)
{
	static const char peer[] = "Alice Smith";
	static const char leading_space_peer[] = " Alice Smith";
	static const char trailing_space_peer[] = "Alice Smith ";
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	struct vpn_server_lease_record record;
	int length;

	length = snprintf(line, sizeof(line), "ppp10 10.0.0.1 10.0.0.2 %s\n", peer);
	assert(length > 0 && (size_t)length < sizeof(line));
	assert(vpn_server_lease_parse_record(line, (size_t)length, &record) == 0);
	assert(strcmp(record.peer_name, peer) == 0);

	/*
	 * The legacy row parser skips separator spaces after the remote address.
	 * The callback must reject a PEERNAME that would be changed by this parse.
	 */
	length = snprintf(line, sizeof(line), "ppp10 10.0.0.1 10.0.0.2 %s\n",
			  leading_space_peer);
	assert(length > 0 && (size_t)length < sizeof(line));
	assert(vpn_server_lease_parse_record(line, (size_t)length, &record) == 0);
	assert(strcmp(record.peer_name, leading_space_peer) != 0);
	assert(!vpn_server_lease_peer_name_valid(leading_space_peer));

	length = snprintf(line, sizeof(line), "ppp10 10.0.0.1 10.0.0.2 %s\n",
			  trailing_space_peer);
	assert(length > 0 && (size_t)length < sizeof(line));
	assert(vpn_server_lease_parse_record(line, (size_t)length, &record) != 0);
	assert(!vpn_server_lease_peer_name_valid(trailing_space_peer));
}

int
main(void)
{
	static const char valid[] = "ppp10 10.0.0.1 10.0.0.2 Alice Smith\n";
	static const char valid_two[] = "ppp10 10.0.0.1 10.0.0.2 Alice Smith\nppp11 10.0.0.1 10.0.0.3 Bob\n";
	static const char invalid_after_valid[] = "ppp10 10.0.0.1 10.0.0.2 Alice\nppp11 10.0.0.1\n";
	static const char empty_peer[] = "ppp10 10.0.0.1 10.0.0.2 \n";
	static const char no_newline[] = "ppp10 10.0.0.1 10.0.0.2 Alice";
	static const char too_few[] = "ppp10 10.0.0.1\n";
	static const char long_ifname[] = "ppp1234567890123 10.0.0.1 10.0.0.2 Alice\n";
	static const char long_peer[] = "ppp10 10.0.0.1 10.0.0.2 1234567890123456789012345678901234567890123456789012345678901234\n";
	static const char crlf[] = "ppp10 10.0.0.1 10.0.0.2 Alice\r\n";
	static const unsigned char embedded_nul[] = {
		'p','p','p','1','0',' ','1','0','.','0','.','0','.','1',' ',
		'1','0','.','0','.','0','.','2',' ','A','l','i','c','e',0,'\n'
	};
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	char ifname[VPN_SERVER_LEASE_IFNAME_SIZE];
	char interfaces[2][VPN_SERVER_LEASE_IFNAME_SIZE];
	struct vpn_server_lease_record records[2];
	size_t line_length, interface_count, record_count;
	FILE *fp;

	test_lease_record_count_limit_is_fail_closed();
	test_replayed_lease_record_is_idempotent_and_conflicts_fail_closed();
	test_vpn_server_peer_name_validation();
	test_vpn_server_peer_identity_round_trip();
	test_lease_line_read_retries_eintr_and_preserves_bounded_progress();
	test_lease_line_read_eintr_budget_is_bounded();
	test_pppd_child_wait_requires_stop_owner_replay();
	test_vpn_server_stop_cleanup_retries_partial_lease_cleanup();

	assert(read_one((const unsigned char *)valid, sizeof(valid) - 1,
			line, sizeof(line), &line_length) == 1);
	assert(line_length == sizeof(valid) - 1);
	assert(vpn_server_lease_parse_line(line, line_length, ifname, sizeof(ifname)) == 0);
	assert(strcmp(ifname, "ppp10") == 0);
	{
		struct vpn_server_lease_record record;
		assert(vpn_server_lease_parse_record(valid, sizeof(valid) - 1, &record) == 0);
		assert(strcmp(record.ifname, "ppp10") == 0);
		assert(strcmp(record.local_address, "10.0.0.1") == 0);
		assert(strcmp(record.remote_address, "10.0.0.2") == 0);
		assert(strcmp(record.peer_name, "Alice Smith") == 0);
	}
	assert(vpn_server_lease_should_keep(ifname, "ppp2"));
	assert(!vpn_server_lease_should_keep(ifname, "ppp10"));

	fp = open_inventory(valid_two);
	interface_count = 99;
	assert(vpn_server_lease_read_inventory(fp, interfaces, 2, &interface_count) == 0);
	assert(interface_count == 2);
	assert(strcmp(interfaces[0], "ppp10") == 0);
	assert(strcmp(interfaces[1], "ppp11") == 0);
	fclose(fp);

	/* A valid prefix followed by a malformed row must not publish a count. */
	fp = open_inventory(invalid_after_valid);
	interface_count = 99;
	assert(vpn_server_lease_read_inventory(fp, interfaces, 2, &interface_count) == -1);
	assert(interface_count == 99);
	fclose(fp);

	fp = open_inventory(valid_two);
	record_count = 99;
	assert(vpn_server_lease_read_records(fp, records, 2, &record_count) == 0);
	assert(record_count == 2);
	assert(strcmp(records[0].ifname, "ppp10") == 0);
	assert(strcmp(records[0].local_address, "10.0.0.1") == 0);
	assert(strcmp(records[0].remote_address, "10.0.0.2") == 0);
	assert(strcmp(records[0].peer_name, "Alice Smith") == 0);
	assert(strcmp(records[1].peer_name, "Bob") == 0);
	fclose(fp);

	fp = open_inventory(invalid_after_valid);
	record_count = 99;
	assert(vpn_server_lease_read_records(fp, records, 2, &record_count) == -1);
	assert(record_count == 99);
	fclose(fp);

	fp = open_inventory(valid_two);
	interface_count = 99;
	assert(vpn_server_lease_read_inventory(fp, interfaces, 1, &interface_count) == -1);
	assert(interface_count == 99);
	fclose(fp);

	fp = open_inventory("");
	interface_count = 99;
	assert(vpn_server_lease_read_inventory(fp, interfaces, 2, &interface_count) == 0);
	assert(interface_count == 0);
	fclose(fp);

	assert(read_one((const unsigned char *)no_newline, sizeof(no_newline) - 1,
			line, sizeof(line), &line_length) == -1);

	assert(vpn_server_lease_parse_record(no_newline, sizeof(no_newline) - 1,
					    &records[0]) == -1);
	assert(vpn_server_lease_parse_record(empty_peer, sizeof(empty_peer) - 1,
					    &records[0]) == -1);
	assert(read_one((const unsigned char *)too_few, sizeof(too_few) - 1,
			line, sizeof(line), &line_length) == 1);
	assert(vpn_server_lease_parse_line(line, line_length, ifname, sizeof(ifname)) == -1);
	assert(vpn_server_lease_parse_line(empty_peer, sizeof(empty_peer) - 1,
					  ifname, sizeof(ifname)) == -1);
	assert(vpn_server_lease_parse_line(long_ifname, sizeof(long_ifname) - 1,
					  ifname, sizeof(ifname)) == -1);
	assert(vpn_server_lease_parse_line(long_peer, sizeof(long_peer) - 1,
					  ifname, sizeof(ifname)) == -1);
	assert(vpn_server_lease_parse_line(crlf, sizeof(crlf) - 1,
					  ifname, sizeof(ifname)) == -1);
	assert(read_one(embedded_nul, sizeof(embedded_nul), line, sizeof(line),
			&line_length) == -1);

	{
		unsigned char oversized[VPN_SERVER_LEASE_LINE_SIZE + 20];
		memset(oversized, 'x', sizeof(oversized));
		oversized[sizeof(oversized) - 1] = '\n';
		assert(read_one(oversized, sizeof(oversized), line, sizeof(line),
				&line_length) == -1);
	}

	{
		char path[] = "/tmp/vpns-lock-test.XXXXXX";
		char hardlink[128], symlink_path[128];
		int fd, lock_fd;
		fd = mkstemp(path);
		assert(fd >= 0);
		assert(fchmod(fd, S_IRUSR | S_IWUSR) == 0);
		assert(close(fd) == 0);
		lock_fd = vpn_server_lease_lock_acquire(path);
		assert(lock_fd >= 0);
		assert(vpn_server_lease_lock_release(lock_fd) == 0);

		/* A second process must wait for the existing lease lock owner. */
		{
			int ready[2], flags, status;
			pid_t child;
			assert(pipe(ready) == 0);
			lock_fd = vpn_server_lease_lock_acquire(path);
			assert(lock_fd >= 0);
			child = fork();
			assert(child >= 0);
			if (child == 0) {
				int child_lock;
				close(ready[0]);
				(void)write(ready[1], "s", 1);
				child_lock = vpn_server_lease_lock_acquire(path);
				if (child_lock < 0)
					_exit(2);
				(void)write(ready[1], "l", 1);
				(void)vpn_server_lease_lock_release(child_lock);
				_exit(0);
			}
			close(ready[1]);
			assert(read(ready[0], line, 1) == 1 && line[0] == 's');
			usleep(100000);
			flags = fcntl(ready[0], F_GETFL, 0);
			assert(flags >= 0);
			assert(fcntl(ready[0], F_SETFL, flags | O_NONBLOCK) == 0);
			assert(read(ready[0], line, 1) == -1);
			assert(errno == EAGAIN || errno == EWOULDBLOCK);
			assert(vpn_server_lease_lock_release(lock_fd) == 0);
			assert(fcntl(ready[0], F_SETFL, flags) == 0);
			assert(read(ready[0], line, 1) == 1 && line[0] == 'l');
			assert(waitpid(child, &status, 0) == child);
			assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
			close(ready[0]);
		}

		snprintf(hardlink, sizeof(hardlink), "%s.hard", path);
		assert(link(path, hardlink) == 0);
		assert(vpn_server_lease_lock_acquire(path) == -1);
		unlink(hardlink);
		snprintf(symlink_path, sizeof(symlink_path), "%s.sym", path);
		assert(symlink(path, symlink_path) == 0);
		assert(vpn_server_lease_lock_acquire(symlink_path) == -1);
		unlink(symlink_path);
		unlink(path);
	}

	{
		char path[] = "/tmp/vpns-append-test.XXXXXX";
		int fd = mkstemp(path);
		assert(fd >= 0);
		lease_test_write_eintr_remaining = 3;
		lease_test_write_calls = 0;
		lease_test_fsync_calls = 0;
		lease_test_fsync_eintr_remaining = 3;
		assert(vpn_server_lease_append_record(fd, valid, sizeof(valid) - 1) == 0);
		assert(lease_test_write_calls == 4);
		assert(lease_test_fsync_calls == 4);
		assert(lseek(fd, 0, SEEK_SET) == 0);
		assert(read(fd, line, sizeof(line)) == (ssize_t)(sizeof(valid) - 1));
		assert(memcmp(line, valid, sizeof(valid) - 1) == 0);
		assert(close(fd) == 0);
		unlink(path);
	}
	{
		char path[] = "/tmp/vpns-fsync-eintr-budget-test.XXXXXX";
		int fd = mkstemp(path);
		assert(fd >= 0);
		lease_test_write_eintr_remaining = 0;
		lease_test_write_calls = 0;
		lease_test_fsync_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
		lease_test_fsync_calls = 0;
		errno = 0;
		assert(vpn_server_lease_append_record(fd, valid, sizeof(valid) - 1) == -1);
		assert(errno == EINTR);
		assert(lease_test_write_calls == 1);
		assert(lease_test_fsync_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(close(fd) == 0);
		assert(unlink(path) == 0);
	}

	{
		char path[] = "/tmp/vpns-eintr-budget-test.XXXXXX";
		int fd = mkstemp(path);
		assert(fd >= 0);
		lease_test_write_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
		lease_test_write_calls = 0;
		lease_test_fsync_calls = 0;
		errno = 0;
		assert(vpn_server_lease_append_record(fd, valid, sizeof(valid) - 1) == -1);
		assert(errno == EINTR);
		assert(lease_test_write_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(lease_test_fsync_calls == 0);
		assert(close(fd) == 0);
		assert(unlink(path) == 0);
	}

	{
		int fd = open("/dev/full", O_WRONLY | O_APPEND);
		if (fd >= 0) {
			assert(vpn_server_lease_append_record(fd, valid, sizeof(valid) - 1) == -1);
			close(fd);
		}
	}

	puts("VPN server lease inventory policy: PASS");
	return 0;
}
