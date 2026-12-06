#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <unistd.h>

#include "u2ec_socket_io_policy.h"
#include "u2ec_discovery_snapshot_policy.h"
#include "u2ec_log_output_policy.h"
#include "u2ec_pidfile_policy.h"


#define U2EC_PIDFILE_TEST_SCRIPT_MAX 32
#define U2EC_PIDFILE_TEST_EINTR 1
#define U2EC_PIDFILE_TEST_SHORT 2

struct u2ec_pidfile_test_write_step {
    int action;
    size_t amount;
};

static struct u2ec_pidfile_test_write_step u2ec_pidfile_test_write_script[U2EC_PIDFILE_TEST_SCRIPT_MAX];
static size_t u2ec_pidfile_test_write_script_length;
static size_t u2ec_pidfile_test_write_script_position;
static unsigned int u2ec_pidfile_test_write_calls;

static void
u2ec_pidfile_test_write_reset(void)
{
    u2ec_pidfile_test_write_script_length = 0;
    u2ec_pidfile_test_write_script_position = 0;
    u2ec_pidfile_test_write_calls = 0;
}

static void
u2ec_pidfile_test_write_add(int action, size_t amount)
{
    size_t index = u2ec_pidfile_test_write_script_length;
    assert(index < U2EC_PIDFILE_TEST_SCRIPT_MAX);
    u2ec_pidfile_test_write_script[index].action = action;
    u2ec_pidfile_test_write_script[index].amount = amount;
    ++u2ec_pidfile_test_write_script_length;
}

static ssize_t
u2ec_pidfile_test_write(int fd, const void *buffer, size_t length)
{
    ++u2ec_pidfile_test_write_calls;
    if (u2ec_pidfile_test_write_script_position <
        u2ec_pidfile_test_write_script_length) {
        struct u2ec_pidfile_test_write_step step =
            u2ec_pidfile_test_write_script[u2ec_pidfile_test_write_script_position++];
        if (step.action == U2EC_PIDFILE_TEST_EINTR) {
            errno = EINTR;
            return -1;
        }
        if (step.action == U2EC_PIDFILE_TEST_SHORT) {
            size_t amount = step.amount < length ? step.amount : length;
            return write(fd, buffer, amount);
        }
    }
    return write(fd, buffer, length);
}



static unsigned int u2ec_test_fifo_write_eintr;
static unsigned int u2ec_test_fifo_write_calls;
static unsigned int u2ec_test_fifo_read_eintr;
static unsigned int u2ec_test_fifo_read_calls;
static unsigned int u2ec_test_recv_eintr;
static unsigned int u2ec_test_recv_calls;

static ssize_t
u2ec_test_fifo_write(int fd, const void *buffer, size_t length)
{
    ++u2ec_test_fifo_write_calls;
    if (u2ec_test_fifo_write_eintr != 0U) {
        --u2ec_test_fifo_write_eintr;
        errno = EINTR;
        return -1;
    }
    return write(fd, buffer, length);
}

static ssize_t
u2ec_test_fifo_read(int fd, void *buffer, size_t length)
{
    ++u2ec_test_fifo_read_calls;
    if (u2ec_test_fifo_read_eintr != 0U) {
        --u2ec_test_fifo_read_eintr;
        errno = EINTR;
        return -1;
    }
    return read(fd, buffer, length);
}

static ssize_t
u2ec_test_recv(int fd, void *buffer, size_t length, int flags)
{
    ++u2ec_test_recv_calls;
    if (u2ec_test_recv_eintr != 0U) {
        --u2ec_test_recv_eintr;
        errno = EINTR;
        return -1;
    }
    return recv(fd, buffer, length, flags);
}

static unsigned int u2ec_test_recvfrom_eintr;
static unsigned int u2ec_test_recvfrom_calls;

static ssize_t
u2ec_test_recvfrom(int fd, void *buffer, size_t length, int flags,
                   struct sockaddr *address, socklen_t *address_length)
{
    ++u2ec_test_recvfrom_calls;
    if (u2ec_test_recvfrom_eintr != 0U) {
        --u2ec_test_recvfrom_eintr;
        errno = EINTR;
        return -1;
    }
    return recvfrom(fd, buffer, length, flags, address, address_length);
}

static unsigned int u2ec_test_sendto_eintr;
static unsigned int u2ec_test_sendto_calls;

static ssize_t
u2ec_test_sendto(int fd, const void *buffer, size_t length, int flags,
                 const struct sockaddr *address, socklen_t address_length)
{
    ++u2ec_test_sendto_calls;
    if (u2ec_test_sendto_eintr != 0U) {
        --u2ec_test_sendto_eintr;
        errno = EINTR;
        return -1;
    }
    return sendto(fd, buffer, length, flags, address, address_length);
}


static void
test_discovery_product_snapshot_copy_is_bounded(void)
{
    char product[8];

    assert(u2ec_copy_discovery_product(1, "Printer", product,
                                       sizeof(product)) == 0);
    assert(strcmp(product, "Printer") == 0);

    assert(u2ec_copy_discovery_product(1, "Long printer name", product,
                                       sizeof(product)) == 0);
    assert(strcmp(product, "Long pr") == 0);

    assert(u2ec_copy_discovery_product(0, "stale", product,
                                       sizeof(product)) == 0);
    assert(product[0] == '\0');

    errno = 0;
    assert(u2ec_copy_discovery_product(1, NULL, product,
                                       sizeof(product)) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(u2ec_copy_discovery_product(1, "Printer", product, 0U) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(u2ec_copy_discovery_product(1, "Printer", NULL, 1U) == -1);
    assert(errno == EINVAL);
}

static void
test_product_ascii_uppercase_preserves_non_ascii_bytes(void)
{
    unsigned char product[] = {
        'h', 'p', ' ', 'l', 'a', 's', 'e', 'r', 'j', 'e', 't',
        0xe9U, 0xffU, '\0'
    };
    const unsigned char expected[] = {
        'H', 'P', ' ', 'L', 'A', 'S', 'E', 'R', 'J', 'E', 'T',
        0xe9U, 0xffU, '\0'
    };

    u2ec_ascii_uppercase_product((char *)product);
    assert(memcmp(product, expected, sizeof(expected)) == 0);
    u2ec_ascii_uppercase_product(NULL);
}


static void
test_log_messages_are_written_as_literal_text(void)
{
    FILE *stream;
    const char message[] = "raw percent tokens: %s %n %08x\n";
    char output[sizeof(message)];
    long length;

    stream = tmpfile();
    assert(stream != NULL);
    assert(u2ec_log_write_message(stream, message) == 0);
    assert(fflush(stream) == 0);
    assert(fseek(stream, 0L, SEEK_END) == 0);
    length = ftell(stream);
    assert(length == (long)(sizeof(message) - 1U));
    rewind(stream);
    memset(output, 0, sizeof(output));
    assert(fread(output, 1U, sizeof(message) - 1U, stream) ==
           sizeof(message) - 1U);
    assert(memcmp(output, message, sizeof(message)) == 0);
    assert(fclose(stream) == 0);

    errno = 0;
    assert(u2ec_log_write_message(NULL, message) == -1);
    assert(errno == EINVAL);
}


static void
test_log_append_rejects_unsafe_paths_and_appends_safely(void)
{
    char directory[128];
    char path[160];
    char target[160];
    char output[32];
    struct stat status;
    FILE *stream;
    int fd, flags, reader;

    assert(snprintf(directory, sizeof(directory), "/tmp/u2ec-log.%ld",
                    (long)getpid()) > 0);
    assert(mkdir(directory, 0700) == 0);
    assert(snprintf(path, sizeof(path), "%s/hotplug_usb", directory) > 0);
    assert(snprintf(target, sizeof(target), "%s/target", directory) > 0);

    /* Creation, append semantics, ownership, and close-on-exec are bound to
     * the descriptor actually returned by the no-follow open. */
    stream = u2ec_log_open_append(path);
    assert(stream != NULL);
    flags = fcntl(fileno(stream), F_GETFD);
    assert(flags >= 0);
    assert((flags & FD_CLOEXEC) != 0);
    assert(u2ec_log_write_message(stream, "first\n") == 0);
    assert(fclose(stream) == 0);
    assert(stat(path, &status) == 0);
    assert(S_ISREG(status.st_mode));
    assert(status.st_uid == geteuid());
    assert(status.st_nlink == 1);
    assert((status.st_mode & 0777) == 0644);

    /* Existing legacy modes are normalized instead of preserving a
     * world-writable log after opening it through a checked descriptor. */
    assert(chmod(path, 0666) == 0);
    stream = u2ec_log_open_append(path);
    assert(stream != NULL);
    assert(u2ec_log_write_message(stream, "second\n") == 0);
    assert(fclose(stream) == 0);
    assert(stat(path, &status) == 0);
    assert((status.st_mode & 0777) == 0644);
    stream = fopen(path, "r");
    assert(stream != NULL);
    memset(output, 0, sizeof(output));
    assert(fread(output, 1U, sizeof(output) - 1U, stream) == 13U);
    assert(strcmp(output, "first\nsecond\n") == 0);
    assert(fclose(stream) == 0);

    /* A symlink must fail before its referent receives even an append. */
    fd = open(target, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "protected", 9U) == 9);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
    assert(symlink(target, path) == 0);
    errno = 0;
    assert(u2ec_log_open_append(path) == NULL);
    assert(errno == ELOOP);
    assert(lstat(path, &status) == 0 && S_ISLNK(status.st_mode));
    fd = open(target, O_RDONLY);
    assert(fd >= 0);
    memset(output, 0, sizeof(output));
    assert(read(fd, output, 9U) == 9);
    assert(strcmp(output, "protected") == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
    assert(unlink(target) == 0);

    /* A hard-link alias is rejected before changing or appending to it. */
    fd = open(target, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "keep", 4U) == 4);
    assert(close(fd) == 0);
    assert(link(target, path) == 0);
    errno = 0;
    assert(u2ec_log_open_append(path) == NULL);
    assert(errno == EINVAL);
    assert(stat(path, &status) == 0);
    assert(status.st_nlink == 2);
    fd = open(target, O_RDONLY);
    assert(fd >= 0);
    memset(output, 0, sizeof(output));
    assert(read(fd, output, 4U) == 4);
    assert(strcmp(output, "keep") == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
    assert(unlink(target) == 0);

    /* Nonblocking open plus fstat rejects FIFOs and directories. */
    assert(mkfifo(path, 0600) == 0);
    reader = open(path, O_RDONLY | O_NONBLOCK);
    assert(reader >= 0);
    errno = 0;
    assert(u2ec_log_open_append(path) == NULL);
    assert(errno == EINVAL);
    assert(close(reader) == 0);
    assert(unlink(path) == 0);

    assert(mkdir(path, 0700) == 0);
    assert(u2ec_log_open_append(path) == NULL);
    assert(rmdir(path) == 0);

    errno = 0;
    assert(u2ec_log_open_append(NULL) == NULL);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_log_open_append("") == NULL);
    assert(errno == EINVAL);

    assert(rmdir(directory) == 0);
}

static void
test_send_completes_a_tcp_stream_write(void)
{
    int sockets[2];
    char received[16];
    const char payload[] = "u2ec-frame";

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(u2ec_send_all_no_sigpipe(sockets[0], payload,
                                    sizeof(payload) - 1U) ==
           (ssize_t)(sizeof(payload) - 1U));
    assert(u2ec_recv_all(sockets[1], received, sizeof(payload) - 1U) ==
           (ssize_t)(sizeof(payload) - 1U));
    assert(memcmp(received, payload, sizeof(payload) - 1U) == 0);
    close(sockets[0]);
    close(sockets[1]);
}


static void
test_recv_all_bounds_eintr_retries(void)
{
    int sockets[2];
    char buffer[8] = {0};
    const char payload[] = "frame";

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(write(sockets[0], payload, sizeof(payload) - 1U) ==
           (ssize_t)(sizeof(payload) - 1U));

    u2ec_test_recv_eintr = U2EC_IO_MAX_EINTR_RETRIES + 1U;
    u2ec_test_recv_calls = 0;
    errno = 0;
    assert(u2ec_recv_all_with(sockets[1], buffer, sizeof(payload) - 1U,
                              u2ec_test_recv) == -1);
    assert(errno == EINTR);
    assert(u2ec_test_recv_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);

    memset(buffer, 0, sizeof(buffer));
    assert(u2ec_recv_all(sockets[1], buffer, sizeof(payload) - 1U) ==
           (ssize_t)(sizeof(payload) - 1U));
    assert(memcmp(buffer, payload, sizeof(payload) - 1U) == 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void
test_disconnected_peer_returns_epipe_without_sigpipe(void)
{
    int sockets[2];
    const char payload[] = "printer reply";

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    close(sockets[1]);

    errno = 0;
    assert(u2ec_send_all_no_sigpipe(sockets[0], payload,
                                    sizeof(payload) - 1U) == -1);
    assert(errno == EPIPE);
    close(sockets[0]);
}

static void
test_monotonic_timeout_arithmetic(void)
{
    struct timespec started, deadline, now;
    struct timeval remaining;

    started.tv_sec = 100;
    started.tv_nsec = 900000000L;
    assert(u2ec_timespec_deadline_after_seconds(&started, 1UL,
                                                &deadline) == 0);
    assert(deadline.tv_sec == 101 && deadline.tv_nsec == 900000000L);

    now.tv_sec = 101;
    now.tv_nsec = 400000000L;
    assert(u2ec_timespec_remaining(&deadline, &now, &remaining) == 1);
    assert(remaining.tv_sec == 0 && remaining.tv_usec == 500000);

    now.tv_nsec = 899999999L;
    assert(u2ec_timespec_remaining(&deadline, &now, &remaining) == 1);
    assert(remaining.tv_sec == 0 && remaining.tv_usec == 1);
    now.tv_nsec = 900000000L;
    errno = 0;
    assert(u2ec_timespec_remaining(&deadline, &now, &remaining) == 0);
    assert(errno == ETIMEDOUT);

    now.tv_sec = 99;
    now.tv_nsec = 900000000L;
    assert(u2ec_timespec_remaining(&deadline, &now, &remaining) == 1);
    assert(remaining.tv_sec == 2 && remaining.tv_usec == 0);

    now.tv_nsec = 1000000000L;
    errno = 0;
    assert(u2ec_timespec_remaining(&deadline, &now, &remaining) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_timespec_deadline_after_seconds(NULL, 1UL,
                                                &deadline) == -1);
    assert(errno == EINVAL);

    started.tv_sec = (time_t)LONG_MAX;
    started.tv_nsec = 0;
    errno = 0;
    assert(u2ec_timespec_deadline_after_seconds(&started, 1UL,
                                                &deadline) == -1);
    assert(errno == EOVERFLOW);
}

static void
test_timed_send_completes_a_ready_field(void)
{
    int sockets[2];
    char received[5];
    const char payload[] = "u2ec";

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(u2ec_send_all_no_sigpipe_timeout(sockets[0], payload,
                                           sizeof(payload), 1U) ==
           (ssize_t)sizeof(payload));
    assert(read(sockets[1], received, sizeof(payload)) ==
           (ssize_t)sizeof(payload));
    assert(memcmp(received, payload, sizeof(payload)) == 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void
test_timed_send_expires_when_peer_does_not_read(void)
{
    int sockets[2];
    int send_buffer = 4096;
    unsigned char *payload;
    size_t payload_length = 1024U * 1024U;

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(setsockopt(sockets[0], SOL_SOCKET, SO_SNDBUF, &send_buffer,
                      sizeof(send_buffer)) == 0);
    payload = (unsigned char *)malloc(payload_length);
    assert(payload != NULL);
    memset(payload, 0x5a, payload_length);
    errno = 0;
    assert(u2ec_send_all_no_sigpipe_timeout(sockets[0], payload,
                                           payload_length, 1U) == -1);
    assert(errno == ETIMEDOUT);
    free(payload);
    close(sockets[0]);
    close(sockets[1]);
}
static void
test_timed_recv_completes_a_ready_field(void)
{
    int sockets[2];
    char received[4];

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(write(sockets[0], "u2ec", 4U) == 4);
    assert(u2ec_recv_all_timeout(sockets[1], received, sizeof(received),
                                 1U) == (ssize_t)sizeof(received));
    assert(memcmp(received, "u2ec", sizeof(received)) == 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void
test_timed_recv_expires_after_a_partial_field(void)
{
    int sockets[2];
    char received[2];

    assert(U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS == 1U);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(write(sockets[0], "x", 1U) == 1);
    errno = 0;
    assert(u2ec_recv_all_timeout(
               sockets[1], received, sizeof(received),
               U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS) == -1);
    assert(errno == ETIMEDOUT);
    assert(received[0] == 'x');
    close(sockets[0]);
    close(sockets[1]);
}
static void
test_mid_frame_eof_is_reported_as_reset(void)
{
    int sockets[2];
    char received[8];

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(write(sockets[0], "abc", 3U) == 3);
    assert(shutdown(sockets[0], SHUT_WR) == 0);

    errno = 0;
    assert(u2ec_recv_all(sockets[1], received, sizeof(received)) == -1);
    assert(errno == ECONNRESET);
    assert(memcmp(received, "abc", 3U) == 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void
test_frame_size_is_bounded_and_positive(void)
{
    const size_t capacity = 262144U;

    assert(u2ec_frame_size_is_valid(104L, 104U, capacity));
    assert(u2ec_frame_size_is_valid((long)capacity, 104U, capacity));
    assert(!u2ec_frame_size_is_valid(103L, 104U, capacity));
    assert(!u2ec_frame_size_is_valid(0L, 104U, capacity));
    assert(!u2ec_frame_size_is_valid(-1L, 104U, capacity));
    assert(!u2ec_frame_size_is_valid((long)capacity + 1L, 104U, capacity));
    assert(!u2ec_frame_size_is_valid(1L, 104U, 0U));
}

static void
test_urb_buffer_bounds_reject_underflow_and_oversized_transfers(void)
{
    assert(u2ec_urb_buffer_bounds_are_valid(256L, 64UL, 64UL,
                                             192UL, 256U));
    assert(u2ec_urb_buffer_bounds_are_valid(256L, 64UL, 64UL,
                                             0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(-1L, 64UL, 64UL,
                                              0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(257L, 64UL, 64UL,
                                              0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(63L, 64UL, 64UL,
                                              0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(256L, 63UL, 64UL,
                                              0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(256L, 64UL, 64UL,
                                            193UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(256L, 64UL, 0UL,
                                              0UL, 256U));
    assert(!u2ec_urb_buffer_bounds_are_valid(256L, 64UL, 257UL,
                                              0UL, 256U));
}

static void
test_irp_buffer_size_must_fit_actual_received_frame(void)
{
    const size_t prefix = 96U;
    const size_t capacity = 262144U;

    assert(u2ec_irp_frame_buffer_bounds_valid(96L, 0L, prefix, capacity));
    assert(u2ec_irp_frame_buffer_bounds_valid(112L, 16L, prefix, capacity));
    assert(u2ec_irp_frame_buffer_bounds_valid(112L, 8L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(112L, 17L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(112L, -1L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(-1L, 0L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(95L, 0L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(96L, 1L, prefix, capacity));
    assert(!u2ec_irp_frame_buffer_bounds_valid(96L, 0L, prefix - 1U, 0U));
    assert(!u2ec_irp_frame_buffer_bounds_valid(96L, 1L, prefix, 0U));
}

static void
test_usb_selection_indices_and_variable_interface_records_are_bounded(void)
{
    assert(u2ec_usb_index_is_valid(0UL, 1UL));
    assert(u2ec_usb_index_is_valid(2UL, 3UL));
    assert(!u2ec_usb_index_is_valid(0UL, 0UL));
    assert(!u2ec_usb_index_is_valid(3UL, 3UL));

    assert(u2ec_urb_interface_record_bounds_valid(40U, 40U, 2UL, 8U, 16U));
    assert(u2ec_urb_interface_record_bounds_valid(8U, 40U, 0UL, 8U, 16U));
    assert(!u2ec_urb_interface_record_bounds_valid(7U, 40U, 0UL, 8U, 16U));
    assert(!u2ec_urb_interface_record_bounds_valid(41U, 40U, 1UL, 8U, 16U));
    assert(!u2ec_urb_interface_record_bounds_valid(23U, 40U, 2UL, 8U, 16U));
    assert(!u2ec_urb_interface_record_bounds_valid(40U, 40U, 1UL, 8U, 0U));
}

static void
test_pipe_handle_decoding_validates_encoded_indices(void)
{
    unsigned long config = 99UL, interface = 99UL;
    unsigned long alternate = 99UL, endpoint = 99UL;

    assert(u2ec_pipe_handle_decode(0x80001112UL, &config, &interface,
                                   &alternate, &endpoint));
    assert(config == 0UL && interface == 0UL &&
           alternate == 0UL && endpoint == 0UL);
    assert(u2ec_pipe_handle_decode(0x80003426UL, &config, &interface,
                                   &alternate, &endpoint));
    assert(config == 2UL && interface == 3UL &&
           alternate == 1UL && endpoint == 4UL);
}

static void
test_pipe_handle_decoding_rejects_underflow_and_null_outputs(void)
{
    unsigned long config = 11UL, interface = 12UL;
    unsigned long alternate = 13UL, endpoint = 14UL;

    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80000112UL, &config, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    assert(config == 11UL && interface == 12UL &&
           alternate == 13UL && endpoint == 14UL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001012UL, &config, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001102UL, &config, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001101UL, &config, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001110UL, &config, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001112UL, NULL, &interface,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001112UL, &config, NULL,
                                    &alternate, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001112UL, &config, &interface,
                                    NULL, &endpoint));
    assert(errno == EINVAL);
    errno = 0;
    assert(!u2ec_pipe_handle_decode(0x80001112UL, &config, &interface,
                                    &alternate, NULL));
    assert(errno == EINVAL);
}

static void
test_fd_set_descriptors_must_fit_both_capacities(void)
{
    assert(u2ec_fd_is_usable(0, 1U));
    assert(u2ec_fd_is_usable(FD_SETSIZE - 1, (size_t)FD_SETSIZE));
    assert(!u2ec_fd_is_usable(-1, 8U));
    assert(!u2ec_fd_is_usable(FD_SETSIZE, (size_t)FD_SETSIZE + 1U));
    assert(!u2ec_fd_is_usable(8, 8U));
    assert(!u2ec_fd_is_usable(0, 0U));
}

static int u2ec_test_select_calls;

static int
u2ec_test_select_interrupt_once(int nfds, fd_set *readfds,
                                fd_set *writefds, fd_set *exceptfds,
                                struct timeval *timeout)
{
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    assert(nfds == 8);
    assert(FD_ISSET(3, readfds));
    if (u2ec_test_select_calls++ == 0) {
        FD_ZERO(readfds);
        errno = EINTR;
        return -1;
    }
    return 1;
}

static int
u2ec_test_select_hard_failure(int nfds, fd_set *readfds,
                              fd_set *writefds, fd_set *exceptfds,
                              struct timeval *timeout)
{
    (void)nfds;
    (void)readfds;
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    u2ec_test_select_calls++;
    errno = EINVAL;
    return -1;
}

static volatile sig_atomic_t *u2ec_test_alarm_pending;
static int u2ec_test_pselect_calls;

static int
u2ec_test_pselect_alarm_interrupt(int nfds, fd_set *readfds,
                                  fd_set *writefds, fd_set *exceptfds,
                                  const struct timespec *timeout,
                                  const sigset_t *wait_mask)
{
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    assert(nfds == 8);
    assert(wait_mask != NULL);
    assert(FD_ISSET(3, readfds));
    assert(!FD_ISSET(7, readfds));
    u2ec_test_pselect_calls++;
    FD_ZERO(readfds);
    *u2ec_test_alarm_pending = 1;
    errno = EINTR;
    return -1;
}


static int
u2ec_test_select_interrupt_forever(int nfds, fd_set *readfds,
                                   fd_set *writefds, fd_set *exceptfds,
                                   struct timeval *timeout)
{
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    assert(nfds == 8);
    assert(FD_ISSET(3, readfds));
    ++u2ec_test_select_calls;
    FD_ZERO(readfds);
    errno = EINTR;
    return -1;
}

static int
u2ec_test_pselect_interrupt_forever(int nfds, fd_set *readfds,
                                    fd_set *writefds, fd_set *exceptfds,
                                    const struct timespec *timeout,
                                    const sigset_t *wait_mask)
{
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    assert(nfds == 8);
    assert(wait_mask != NULL);
    assert(FD_ISSET(3, readfds));
    ++u2ec_test_pselect_calls;
    FD_ZERO(readfds);
    errno = EINTR;
    return -1;
}

static void
test_pselect_alarm_interrupt_is_not_swallowed(void)
{
    fd_set master, readfds;
    sigset_t wait_mask;
    volatile sig_atomic_t alarm_pending = 0;
    int result;

    sigemptyset(&wait_mask);
    FD_ZERO(&master);
    FD_SET(3, &master);
    FD_ZERO(&readfds);
    FD_SET(7, &readfds);

    u2ec_test_alarm_pending = &alarm_pending;
    u2ec_test_pselect_calls = 0;
    errno = 0;
    result = u2ec_pselect_readable_retry_with(
        8, &master, &readfds, &wait_mask, &alarm_pending,
        u2ec_test_pselect_alarm_interrupt);
    assert(result == -1);
    assert(errno == EINTR);
    assert(alarm_pending == 1);
    assert(u2ec_test_pselect_calls == 1);
    assert(!FD_ISSET(7, &readfds));
    u2ec_test_alarm_pending = NULL;

    errno = 0;
    result = u2ec_pselect_readable_retry_with(
        FD_SETSIZE + 1, &master, &readfds, &wait_mask, &alarm_pending,
        u2ec_test_pselect_alarm_interrupt);
    assert(result == -1);
    assert(errno == EINVAL);
    assert(u2ec_test_pselect_calls == 1);
}

static void
test_select_retries_restore_fdsets_and_preserve_errors(void)
{
    fd_set master, readfds;
    int result;

    FD_ZERO(&master);
    FD_SET(3, &master);
    FD_ZERO(&readfds);

    u2ec_test_select_calls = 0;
    result = u2ec_select_readable_retry_with(
        8, &master, &readfds, u2ec_test_select_interrupt_once);
    assert(result == 1);
    assert(u2ec_test_select_calls == 2);
    assert(FD_ISSET(3, &readfds));

    u2ec_test_select_calls = 0;
    errno = 0;
    result = u2ec_select_readable_retry_with(
        8, &master, &readfds, u2ec_test_select_hard_failure);
    assert(result == -1);
    assert(errno == EINVAL);
    assert(u2ec_test_select_calls == 1);

    u2ec_test_select_calls = 0;
    errno = 0;
    result = u2ec_select_readable_retry_with(
        FD_SETSIZE + 1, &master, &readfds,
        u2ec_test_select_hard_failure);
    assert(result == -1);
    assert(errno == EINVAL);
    assert(u2ec_test_select_calls == 0);
}


static void
test_select_and_pselect_bound_eintr_retries(void)
{
    fd_set master, readfds;
    sigset_t wait_mask;
    volatile sig_atomic_t alarm_pending = 0;
    int result;

    sigemptyset(&wait_mask);
    FD_ZERO(&master);
    FD_SET(3, &master);
    FD_ZERO(&readfds);

    u2ec_test_select_calls = 0;
    errno = 0;
    result = u2ec_select_readable_retry_with(
        8, &master, &readfds, u2ec_test_select_interrupt_forever);
    assert(result == -1);
    assert(errno == EINTR);
    assert(u2ec_test_select_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);

    u2ec_test_pselect_calls = 0;
    errno = 0;
    result = u2ec_pselect_readable_retry_with(
        8, &master, &readfds, &wait_mask, &alarm_pending,
        u2ec_test_pselect_interrupt_forever);
    assert(result == -1);
    assert(errno == EINTR);
    assert(alarm_pending == 0);
    assert(u2ec_test_pselect_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
}

static void
test_udp_discovery_reply_retries_eintr_and_rejects_partial_send(void)
{
    int sockets[2];
    char message[5];
    ssize_t result;

    assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);

    u2ec_test_sendto_eintr = 2U;
    u2ec_test_sendto_calls = 0U;
    result = u2ec_sendto_exact_with(
        sockets[0], "GETIP", 5U, NULL, 0U, u2ec_test_sendto);
    assert(result == 5);
    assert(u2ec_test_sendto_calls == 3U);
    assert(recv(sockets[1], message, sizeof(message), 0) == 5);
    assert(memcmp(message, "GETIP", sizeof(message)) == 0);

    /* The ninth EINTR ends the initial attempt plus eight retries. */
    u2ec_test_sendto_eintr = U2EC_IO_MAX_EINTR_RETRIES + 1U;
    u2ec_test_sendto_calls = 0U;
    errno = 0;
    result = u2ec_sendto_exact_with(
        sockets[0], "GETIP", 5U, NULL, 0U, u2ec_test_sendto);
    assert(result == -1);
    assert(errno == EINTR);
    assert(u2ec_test_sendto_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
    errno = 0;
    assert(recv(sockets[1], message, sizeof(message), MSG_DONTWAIT) == -1);
    assert(errno == EAGAIN || errno == EWOULDBLOCK);

    errno = 0;
    assert(u2ec_sendto_exact_with(
        -1, "GETIP", 5U, NULL, 0U, u2ec_test_sendto) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_sendto_exact_with(
        sockets[0], "GETIP", 5U, NULL, 0U, NULL) == -1);
    assert(errno == EINVAL);

    assert(close(sockets[0]) == 0);
    assert(close(sockets[1]) == 0);
}


static void
test_udp_discovery_datagrams_must_be_exact_and_retry_eintr(void)
{
    int sockets[2];
    char message[5];
    ssize_t result;

    assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);

    /* A valid token survives bounded EINTR retries without consuming it. */
    assert(send(sockets[1], "GETIP", 5U, 0) == 5);
    u2ec_test_recvfrom_eintr = 2U;
    u2ec_test_recvfrom_calls = 0U;
    memset(message, 0, sizeof(message));
    result = u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom);
    assert(result == 5);
    assert(memcmp(message, "GETIP", sizeof(message)) == 0);
    assert(u2ec_test_recvfrom_calls == 3U);

    /* A datagram longer than the buffer must not pass as its five-byte prefix. */
    assert(send(sockets[1], "GETIPx", 6U, 0) == 6);
    errno = 0;
    result = u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom);
    assert(result == -1);
    assert(errno == EMSGSIZE);

    /* Short datagrams are not valid discovery commands either. */
    assert(send(sockets[1], "GET", 3U, 0) == 3);
    errno = 0;
    result = u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom);
    assert(result == -1);
    assert(errno == EMSGSIZE);

    /* One initial attempt plus the bounded retry budget must terminate. */
    assert(send(sockets[1], "GETIP", 5U, 0) == 5);
    u2ec_test_recvfrom_eintr = U2EC_IO_MAX_EINTR_RETRIES + 1U;
    u2ec_test_recvfrom_calls = 0U;
    errno = 0;
    result = u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom);
    assert(result == -1);
    assert(errno == EINTR);
    assert(u2ec_test_recvfrom_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
    u2ec_test_recvfrom_eintr = 0U;
    assert(u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom) == 5);
    assert(memcmp(message, "GETIP", sizeof(message)) == 0);

    errno = 0;
    assert(u2ec_recvfrom_exact_with(
        -1, message, sizeof(message), NULL, NULL,
        u2ec_test_recvfrom) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_recvfrom_exact_with(
        sockets[0], message, sizeof(message), NULL, NULL, NULL) == -1);
    assert(errno == EINVAL);

    assert(close(sockets[0]) == 0);
    assert(close(sockets[1]) == 0);
}


static void
test_discovery_commands_are_read_as_complete_stream_tokens(void)
{
    int sockets[2];
    char command[10] = {0};

    assert(u2ec_config_command_kind("GETNAME", 7U) ==
           U2EC_CONFIG_COMMAND_GETNAME);
    assert(u2ec_config_command_kind("GETCONFIG", 9U) ==
           U2EC_CONFIG_COMMAND_GETCONFIG);
    assert(u2ec_config_command_kind("GETCONF", 7U) ==
           U2EC_CONFIG_COMMAND_UNKNOWN);
    assert(u2ec_config_command_kind("GETCONFIG", 8U) ==
           U2EC_CONFIG_COMMAND_UNKNOWN);
    assert(u2ec_config_command_kind(NULL, 7U) ==
           U2EC_CONFIG_COMMAND_UNKNOWN);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    /* Two writes model a command split across TCP segments. */
    assert(write(sockets[0], "GETCON", 6U) == 6);
    assert(write(sockets[0], "FIG", 3U) == 3);
    assert(u2ec_recv_all_timeout(sockets[1], command, 7U,
                                 U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS) == 7);
    assert(memcmp(command, "GETCONF", 7U) == 0);
    assert(u2ec_config_command_kind(command, 7U) ==
           U2EC_CONFIG_COMMAND_UNKNOWN);
    assert(u2ec_recv_all_timeout(sockets[1], command + 7, 2U,
                                 U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS) == 2);
    assert(u2ec_config_command_kind(command, 9U) ==
           U2EC_CONFIG_COMMAND_GETCONFIG);
    close(sockets[0]);
    close(sockets[1]);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(write(sockets[0], "GET", 3U) == 3);
    assert(write(sockets[0], "NAME", 4U) == 4);
    memset(command, 0, sizeof(command));
    assert(u2ec_recv_all_timeout(sockets[1], command, 7U,
                                 U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS) == 7);
    assert(u2ec_config_command_kind(command, 7U) ==
           U2EC_CONFIG_COMMAND_GETNAME);
    close(sockets[0]);
    close(sockets[1]);
}

static void
test_invalid_buffers_are_rejected(void)
{
    int sockets[2];

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    errno = 0;
    assert(u2ec_send_all_no_sigpipe(sockets[0], NULL, 1U) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_recv_all(sockets[0], NULL, 1U) == -1);
    assert(errno == EINVAL);
    assert(u2ec_send_all_no_sigpipe(sockets[0], NULL, 0U) == 0);
    assert(u2ec_recv_all(sockets[0], NULL, 0U) == 0);
    close(sockets[0]);
    close(sockets[1]);
}



static int u2ec_test_unlock_calls;
static int u2ec_test_unlocked_fd;

static void
u2ec_test_unlock_record(int fd)
{
    u2ec_test_unlock_calls++;
    u2ec_test_unlocked_fd = fd;
}


static void
test_printer_lock_acquisition_failure_is_normalized(void)
{
    errno = 0;
    assert(u2ec_lock_acquisition_is_valid(12, 0));

    errno = 0;
    assert(!u2ec_lock_acquisition_is_valid(-1, EACCES));
    assert(errno == EACCES);

    errno = 0;
    assert(!u2ec_lock_acquisition_is_valid(-1, 0));
    assert(errno == EIO);
}

static void
test_lock_fd_is_released_exactly_once(void)
{
    int lock_fd = 19;

    u2ec_test_unlock_calls = 0;
    u2ec_test_unlocked_fd = -1;
    u2ec_release_lock_once(&lock_fd, u2ec_test_unlock_record);
    assert(lock_fd == -1);
    assert(u2ec_test_unlock_calls == 1);
    assert(u2ec_test_unlocked_fd == 19);

    u2ec_release_lock_once(&lock_fd, u2ec_test_unlock_record);
    assert(u2ec_test_unlock_calls == 1);
    lock_fd = -1;
    u2ec_release_lock_once(&lock_fd, u2ec_test_unlock_record);
    assert(u2ec_test_unlock_calls == 1);
    u2ec_release_lock_once(&lock_fd, NULL);
    assert(u2ec_test_unlock_calls == 1);
}

static void
test_fifo_open_rejects_non_fifo_and_symlink_paths(void)
{
    char fifo_path[128];
    char regular_path[128];
    char symlink_path[128];
    struct stat status;
    int fd;

    assert(snprintf(fifo_path, sizeof(fifo_path), "/tmp/u2ec-open-fifo.%ld",
                    (long)getpid()) > 0);
    assert(snprintf(regular_path, sizeof(regular_path),
                    "/tmp/u2ec-open-regular.%ld", (long)getpid()) > 0);
    assert(snprintf(symlink_path, sizeof(symlink_path),
                    "/tmp/u2ec-open-link.%ld", (long)getpid()) > 0);
    (void)unlink(fifo_path);
    (void)unlink(regular_path);
    (void)unlink(symlink_path);

    assert(u2ec_open_fifo_nonblocking(NULL) == -1);
    assert(errno == EINVAL);
    assert(mkfifo(fifo_path, 0600) == 0);

    fd = u2ec_open_fifo_nonblocking(fifo_path);
    assert(fd >= 0);
    assert(fstat(fd, &status) == 0);
    assert(S_ISFIFO(status.st_mode));
    assert(close(fd) == 0);

    fd = open(regular_path, O_CREAT | O_EXCL | O_RDWR, 0600);
    assert(fd >= 0);
    assert(close(fd) == 0);
    errno = 0;
    assert(u2ec_open_fifo_nonblocking(regular_path) == -1);
    assert(errno == EINVAL);
    assert(stat(regular_path, &status) == 0);
    assert(S_ISREG(status.st_mode));

    assert(symlink(fifo_path, symlink_path) == 0);
    errno = 0;
    assert(u2ec_open_fifo_nonblocking(symlink_path) == -1);
    assert(errno == ELOOP);
    assert(lstat(symlink_path, &status) == 0);
    assert(S_ISLNK(status.st_mode));
    assert(stat(fifo_path, &status) == 0);
    assert(S_ISFIFO(status.st_mode));

    assert(unlink(symlink_path) == 0);
    assert(unlink(regular_path) == 0);
    assert(unlink(fifo_path) == 0);
}

static void
test_pidfile_metadata_requires_private_single_link_regular_file(void)
{
    uid_t owner = geteuid();
    uid_t other = owner == (uid_t)0 ? (uid_t)1 : (uid_t)0;

    assert(u2ec_pidfile_metadata_valid(S_IFREG | 0600, owner, owner, 1));
    assert(!u2ec_pidfile_metadata_valid(S_IFREG | 0600, owner, owner, 2));
    assert(!u2ec_pidfile_metadata_valid(S_IFREG | 0600, owner, other, 1));
    assert(!u2ec_pidfile_metadata_valid(S_IFREG | 0660, owner, owner, 1));
    assert(!u2ec_pidfile_metadata_valid(S_IFREG | 0600, owner, owner, 0));
    assert(!u2ec_pidfile_metadata_valid(S_IFDIR | 0700, owner, owner, 1));
}

static void
test_pidfile_rejects_symlink_without_truncating_target(void)
{
    char target[] = "/tmp/u2ec-pid-target.XXXXXX";
    char link_path[] = "/tmp/u2ec-pid-link.XXXXXX";
    char contents[8] = {0};
    int target_fd, link_fd;

    target_fd = mkstemp(target);
    assert(target_fd >= 0);
    assert(write(target_fd, "keep", 4) == 4);
    assert(close(target_fd) == 0);

    link_fd = mkstemp(link_path);
    assert(link_fd >= 0);
    assert(close(link_fd) == 0);
    assert(unlink(link_path) == 0);
    assert(symlink(target, link_path) == 0);

    errno = 0;
    assert(u2ec_publish_pidfile(link_path, (pid_t)4321) == -1);
    assert(errno == ELOOP);

    target_fd = open(target, O_RDONLY);
    assert(target_fd >= 0);
    assert(read(target_fd, contents, 4) == 4);
    assert(memcmp(contents, "keep", 4) == 0);
    assert(close(target_fd) == 0);

    assert(unlink(link_path) == 0);
    assert(unlink(target) == 0);
}

static void
test_pidfile_rejects_hard_link_before_truncation(void)
{
    char original[] = "/tmp/u2ec-pid-original.XXXXXX";
    char alias[] = "/tmp/u2ec-pid-alias.XXXXXX";
    char contents[8] = {0};
    int fd;

    fd = mkstemp(original);
    assert(fd >= 0);
    assert(write(fd, "keep", 4) == 4);
    assert(close(fd) == 0);

    fd = mkstemp(alias);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(unlink(alias) == 0);
    assert(link(original, alias) == 0);

    errno = 0;
    assert(u2ec_publish_pidfile(alias, (pid_t)4321) == -1);
    assert(errno == EINVAL);

    fd = open(original, O_RDONLY);
    assert(fd >= 0);
    assert(read(fd, contents, 4) == 4);
    assert(memcmp(contents, "keep", 4) == 0);
    assert(close(fd) == 0);

    assert(unlink(alias) == 0);
    assert(unlink(original) == 0);
}

static void
test_pidfile_rejects_world_writable_file_before_truncation(void)
{
    char path[] = "/tmp/u2ec-pid-writable.XXXXXX";
    char contents[8] = {0};
    int fd;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(write(fd, "keep", 4) == 4);
    assert(fchmod(fd, 0666) == 0);
    assert(close(fd) == 0);

    errno = 0;
    assert(u2ec_publish_pidfile(path, (pid_t)4321) == -1);
    assert(errno == EINVAL);

    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    assert(read(fd, contents, 4) == 4);
    assert(memcmp(contents, "keep", 4) == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}

static void
test_pidfile_publishes_complete_pid_to_private_regular_file(void)
{
    char path[] = "/tmp/u2ec-pid-valid.XXXXXX";
    char contents[32] = {0};
    struct stat status;
    int fd;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(write(fd, "stale", 5) == 5);
    assert(close(fd) == 0);

    assert(u2ec_publish_pidfile(path, (pid_t)4321) == 0);
    assert(stat(path, &status) == 0);
    assert(S_ISREG(status.st_mode));
    assert(status.st_uid == geteuid());
    assert(status.st_nlink == 1);
    assert((status.st_mode & 0777) == 0644);
    assert(status.st_size == 4);

    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    assert(read(fd, contents, sizeof(contents) - 1U) == 4);
    assert(strcmp(contents, "4321") == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}


static void
test_pidfile_write_bounds_eintr_retries(void)
{
    char path[] = "/tmp/u2ec-pid-eintr.XXXXXX";
    char contents[16] = {0};
    struct stat status;
    unsigned int retries = U2EC_PIDFILE_MAX_EINTR_RETRIES;
    unsigned int i;
    int fd;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(close(fd) == 0);

    u2ec_pidfile_test_write_reset();
    for (i = 0; i < retries + 1U; ++i)
        u2ec_pidfile_test_write_add(U2EC_PIDFILE_TEST_EINTR, 0);
    errno = 0;
    assert(u2ec_publish_pidfile_with(path, (pid_t)4321,
                                     u2ec_pidfile_test_write) == -1);
    assert(errno == EINTR);
    assert(u2ec_pidfile_test_write_calls == retries + 1U);
    assert(stat(path, &status) == 0);
    assert(status.st_size == 0);

    u2ec_pidfile_test_write_reset();
    for (i = 0; i < retries; ++i)
        u2ec_pidfile_test_write_add(U2EC_PIDFILE_TEST_EINTR, 0);
    u2ec_pidfile_test_write_add(U2EC_PIDFILE_TEST_SHORT, 1);
    for (i = 0; i < retries; ++i)
        u2ec_pidfile_test_write_add(U2EC_PIDFILE_TEST_EINTR, 0);

    assert(u2ec_publish_pidfile_with(path, (pid_t)4321,
                                     u2ec_pidfile_test_write) == 0);
    assert(u2ec_pidfile_test_write_calls == (retries * 2U) + 2U);
    assert(stat(path, &status) == 0);
    assert(status.st_size == 4);

    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    assert(read(fd, contents, sizeof(contents) - 1U) == 4);
    assert(strcmp(contents, "4321") == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}

static void
test_pidfile_rejects_invalid_arguments(void)
{
    errno = 0;
    assert(u2ec_publish_pidfile(NULL, (pid_t)1) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_publish_pidfile("/tmp/u2ec-pid-invalid", (pid_t)0) == -1);
    assert(errno == EINVAL);
}

static void
test_fifo_event_writer_delivers_one_scheduler_event(void)
{
    char path[128];
    char event = '\0';
    int reader;

    assert(snprintf(path, sizeof(path), "/tmp/u2ec-event-writer.%ld",
                    (long)getpid()) > 0);
    (void)unlink(path);
    assert(mkfifo(path, 0600) == 0);
    reader = open(path, O_RDWR | O_NONBLOCK);
    assert(reader >= 0);
    assert(u2ec_write_fifo_event(path, 'c') == 0);
    assert(read(reader, &event, 1U) == 1);
    assert(event == 'c');
    assert(close(reader) == 0);
    assert(unlink(path) == 0);
}


static void
test_fifo_event_writer_bounds_eintr_retries(void)
{
    char path[128];
    char event = '\0';
    int reader;

    assert(snprintf(path, sizeof(path), "/tmp/u2ec-event-retry.%ld",
                    (long)getpid()) > 0);
    (void)unlink(path);
    assert(mkfifo(path, 0600) == 0);
    reader = open(path, O_RDWR | O_NONBLOCK);
    assert(reader >= 0);

    u2ec_test_fifo_write_eintr = U2EC_IO_MAX_EINTR_RETRIES;
    u2ec_test_fifo_write_calls = 0;
    assert(u2ec_write_fifo_event_with(path, 'a', u2ec_test_fifo_write) == 0);
    assert(u2ec_test_fifo_write_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
    assert(read(reader, &event, 1U) == 1);
    assert(event == 'a');

    u2ec_test_fifo_write_eintr = U2EC_IO_MAX_EINTR_RETRIES + 1U;
    u2ec_test_fifo_write_calls = 0;
    errno = 0;
    assert(u2ec_write_fifo_event_with(path, 'b', u2ec_test_fifo_write) == -1);
    assert(errno == EINTR);
    assert(u2ec_test_fifo_write_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
    errno = 0;
    assert(read(reader, &event, 1U) == -1);
    assert(errno == EAGAIN || errno == EWOULDBLOCK);

    assert(close(reader) == 0);
    assert(unlink(path) == 0);
}

static void
test_fifo_event_reader_bounds_eintr_retries(void)
{
    char path[128];
    char event = '?';
    int fd;

    assert(snprintf(path, sizeof(path), "/tmp/u2ec-event-read-retry.%ld",
                    (long)getpid()) > 0);
    (void)unlink(path);
    assert(mkfifo(path, 0600) == 0);
    fd = open(path, O_RDWR | O_NONBLOCK);
    assert(fd >= 0);
    assert(write(fd, "rs", 2U) == 2);

    u2ec_test_fifo_read_eintr = U2EC_IO_MAX_EINTR_RETRIES;
    u2ec_test_fifo_read_calls = 0;
    assert(u2ec_read_fifo_event_with(fd, &event, u2ec_test_fifo_read) == 1);
    assert(event == 'r');
    assert(u2ec_test_fifo_read_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);

    event = '?';
    u2ec_test_fifo_read_eintr = U2EC_IO_MAX_EINTR_RETRIES + 1U;
    u2ec_test_fifo_read_calls = 0;
    errno = 0;
    assert(u2ec_read_fifo_event_with(fd, &event, u2ec_test_fifo_read) == -1);
    assert(errno == EINTR);
    assert(event == '?');
    assert(u2ec_test_fifo_read_calls == U2EC_IO_MAX_EINTR_RETRIES + 1U);
    assert(u2ec_read_fifo_event(fd, &event) == 1);
    assert(event == 's');

    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}

static void
test_fifo_event_writer_rejects_regular_and_symlink_paths(void)
{
    char regular_path[128];
    char fifo_path[128];
    char link_path[128];
    struct stat status;
    int fd;

    assert(snprintf(regular_path, sizeof(regular_path),
                    "/tmp/u2ec-event-regular.%ld", (long)getpid()) > 0);
    assert(snprintf(fifo_path, sizeof(fifo_path),
                    "/tmp/u2ec-event-target.%ld", (long)getpid()) > 0);
    assert(snprintf(link_path, sizeof(link_path),
                    "/tmp/u2ec-event-link.%ld", (long)getpid()) > 0);
    (void)unlink(regular_path);
    (void)unlink(fifo_path);
    (void)unlink(link_path);

    fd = open(regular_path, O_CREAT | O_EXCL | O_RDWR, 0600);
    assert(fd >= 0);
    assert(write(fd, "keep", 4U) == 4);
    assert(close(fd) == 0);
    errno = 0;
    assert(u2ec_write_fifo_event(regular_path, 'c') == -1);
    assert(errno == EINVAL);
    assert(stat(regular_path, &status) == 0);
    assert(status.st_size == 4);

    assert(mkfifo(fifo_path, 0600) == 0);
    assert(symlink(fifo_path, link_path) == 0);
    errno = 0;
    assert(u2ec_write_fifo_event(link_path, 'c') == -1);
    assert(errno == ELOOP);
    assert(lstat(link_path, &status) == 0);
    assert(S_ISLNK(status.st_mode));
    assert(stat(fifo_path, &status) == 0);
    assert(S_ISFIFO(status.st_mode));

    errno = 0;
    assert(u2ec_write_fifo_event(NULL, 'c') == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(u2ec_write_fifo_event(fifo_path, '\0') == -1);
    assert(errno == EINVAL);

    assert(unlink(link_path) == 0);
    assert(unlink(fifo_path) == 0);
    assert(unlink(regular_path) == 0);
}

static void
test_fifo_idle_readiness_and_event_bytes_are_safe(void)
{
    char path[128];
    char event = '?';
    int fd, old_read_fd, writer, ready;
    fd_set readfds;
    struct timeval timeout;

    assert(snprintf(path, sizeof(path), "/tmp/u2ec-fifo-test.%ld",
                    (long)getpid()) > 0);
    (void)unlink(path);
    assert(mkfifo(path, 0600) == 0);

    /*
     * A read-only FIFO becomes EOF-readable after a writer has connected,
     * sent an event and closed. An unopened writer does not necessarily
     * produce POLLHUP, so exercise the real notification lifecycle.
     */
    old_read_fd = open(path, O_RDONLY | O_NONBLOCK);
    assert(old_read_fd >= 0);
    writer = open(path, O_WRONLY | O_NONBLOCK);
    assert(writer >= 0);
    assert(write(writer, "r", 1U) == 1);
    assert(close(writer) == 0);
    assert(read(old_read_fd, &event, 1U) == 1);
    assert(event == 'r');

    FD_ZERO(&readfds);
    FD_SET(old_read_fd, &readfds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;
    ready = select(old_read_fd + 1, &readfds, NULL, NULL, &timeout);
    assert(ready == 1 && FD_ISSET(old_read_fd, &readfds));
    assert(read(old_read_fd, &event, 1U) == 0);
    assert(close(old_read_fd) == 0);

    /* Holding the FIFO RDWR prevents idle EOF and select() busy looping. */
    fd = open(path, O_RDWR | O_NONBLOCK);
    assert(fd >= 0);
    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;
    ready = select(fd + 1, &readfds, NULL, NULL, &timeout);
    assert(ready == 0);
    event = '?';
    assert(u2ec_read_fifo_event(fd, &event) == 0);
    assert(event == '?');

    writer = open(path, O_WRONLY | O_NONBLOCK);
    assert(writer >= 0);
    assert(write(writer, "c", 1U) == 1);
    assert(close(writer) == 0);
    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;
    ready = select(fd + 1, &readfds, NULL, NULL, &timeout);
    assert(ready == 1 && FD_ISSET(fd, &readfds));
    assert(u2ec_read_fifo_event(fd, &event) == 1);
    assert(event == 'c');
    assert(u2ec_read_fifo_event(fd, &event) == 0);
    assert(event == 'c');

    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}


static void
test_socket_initialization_failure_closes_descriptor_and_preserves_errno(void)
{
    int sockets[2];

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    errno = EADDRINUSE;
    assert(u2ec_close_failed_socket(sockets[0]) == -1);
    assert(errno == EADDRINUSE);

    errno = 0;
    assert(fcntl(sockets[0], F_GETFD) == -1);
    assert(errno == EBADF);
    close(sockets[1]);
}


int
main(void)
{
    test_printer_lock_acquisition_failure_is_normalized();
    test_lock_fd_is_released_exactly_once();
    test_discovery_product_snapshot_copy_is_bounded();
    test_product_ascii_uppercase_preserves_non_ascii_bytes();
    test_log_messages_are_written_as_literal_text();
    test_log_append_rejects_unsafe_paths_and_appends_safely();
    test_pidfile_metadata_requires_private_single_link_regular_file();
    test_pidfile_rejects_symlink_without_truncating_target();
    test_pidfile_rejects_hard_link_before_truncation();
    test_pidfile_rejects_world_writable_file_before_truncation();
    test_pidfile_publishes_complete_pid_to_private_regular_file();
    test_pidfile_write_bounds_eintr_retries();
    test_pidfile_rejects_invalid_arguments();
    test_fifo_event_writer_delivers_one_scheduler_event();
    test_fifo_event_writer_bounds_eintr_retries();
    test_fifo_event_reader_bounds_eintr_retries();
    test_fifo_event_writer_rejects_regular_and_symlink_paths();
    test_fifo_open_rejects_non_fifo_and_symlink_paths();
    test_fifo_idle_readiness_and_event_bytes_are_safe();
    test_socket_initialization_failure_closes_descriptor_and_preserves_errno();
    test_send_completes_a_tcp_stream_write();
    test_recv_all_bounds_eintr_retries();
    test_disconnected_peer_returns_epipe_without_sigpipe();
    test_monotonic_timeout_arithmetic();
    test_timed_send_completes_a_ready_field();
    test_timed_send_expires_when_peer_does_not_read();
    test_timed_recv_completes_a_ready_field();
    test_timed_recv_expires_after_a_partial_field();
    test_mid_frame_eof_is_reported_as_reset();
    test_frame_size_is_bounded_and_positive();
    test_irp_buffer_size_must_fit_actual_received_frame();
    test_urb_buffer_bounds_reject_underflow_and_oversized_transfers();
    test_usb_selection_indices_and_variable_interface_records_are_bounded();
    test_pipe_handle_decoding_validates_encoded_indices();
    test_pipe_handle_decoding_rejects_underflow_and_null_outputs();
    test_udp_discovery_reply_retries_eintr_and_rejects_partial_send();
    test_udp_discovery_datagrams_must_be_exact_and_retry_eintr();
    test_discovery_commands_are_read_as_complete_stream_tokens();
    test_select_retries_restore_fdsets_and_preserve_errors();
    test_select_and_pselect_bound_eintr_retries();
    test_pselect_alarm_interrupt_is_not_swallowed();
    test_fd_set_descriptors_must_fit_both_capacities();
    test_invalid_buffers_are_rejected();
    puts("U2EC bounded EINTR policy, TCP framing, FIFO events, select retry and SIGPIPE-safe I/O: PASS");
    return 0;
}
