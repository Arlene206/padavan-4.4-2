#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>

#include "httpd_body_timeout_policy.h"

struct setter_state {
	int result;
	int failure_errno;
	int fail_option;
	int calls;
	int options[4];

	int fd;
	int level;
	int option;
	socklen_t value_length;
	struct timeval timeout;
};

static struct setter_state state;

static int
scripted_setsockopt(int fd, int level, int option, const void *value,
		    socklen_t value_length)
{
	++state.calls;
	if (state.calls <= 4)
		state.options[state.calls - 1] = option;
	state.fd = fd;
	state.level = level;
	state.option = option;
	state.value_length = value_length;
	if (value && value_length == (socklen_t)sizeof(state.timeout))
		memcpy(&state.timeout, value, sizeof(state.timeout));
	if (state.result != 0 &&
	    (state.fail_option == 0 || state.fail_option == option)) {
		if (state.failure_errno != 0)
			errno = state.failure_errno;
		return state.result;
	}
	return 0;
}

static void
reset_state(void)
{
	memset(&state, 0, sizeof(state));
}

static void
test_success_installs_the_finite_receive_timeout(void)
{
	struct timeval timeout = {30, 0};

	reset_state();
	assert(httpd_request_body_timeout_apply(7, &timeout,
						scripted_setsockopt) == 0);
	assert(state.calls == 1);
	assert(state.fd == 7);
	assert(state.level == SOL_SOCKET);
	assert(state.option == SO_RCVTIMEO);
	assert(state.value_length == (socklen_t)sizeof(timeout));
	assert(state.timeout.tv_sec == timeout.tv_sec);
	assert(state.timeout.tv_usec == timeout.tv_usec);
}

static void
test_setter_failure_is_preserved(void)
{
	struct timeval timeout = {30, 0};

	reset_state();
	state.result = -1;
	state.failure_errno = EACCES;
	errno = 0;
	assert(httpd_request_body_timeout_apply(7, &timeout,
						scripted_setsockopt) == -1);
	assert(errno == EACCES);
	assert(state.calls == 1);
}

static void
test_errno_less_setter_failure_becomes_eio(void)
{
	struct timeval timeout = {30, 0};

	reset_state();
	state.result = -1;
	errno = 0;
	assert(httpd_request_body_timeout_apply(7, &timeout,
						scripted_setsockopt) == -1);
	assert(errno == EIO);
	assert(state.calls == 1);
}

static void
test_absolute_body_deadline_scales_and_caps_content_length(void)
{
	assert(httpd_request_body_timeout_seconds(0U) ==
	       HTTPD_BODY_TIMEOUT_GRACE_SECONDS);
	assert(httpd_request_body_timeout_seconds(1U) ==
	       HTTPD_BODY_TIMEOUT_GRACE_SECONDS + 1U);
	assert(httpd_request_body_timeout_seconds(32768U) ==
	       HTTPD_BODY_TIMEOUT_GRACE_SECONDS + 1U);
	assert(httpd_request_body_timeout_seconds(32769U) ==
	       HTTPD_BODY_TIMEOUT_GRACE_SECONDS + 2U);
	assert(httpd_request_body_timeout_seconds(18677760U) ==
	       HTTPD_BODY_TIMEOUT_MAX_SECONDS);
	assert(httpd_request_body_timeout_seconds(18677761U) ==
	       HTTPD_BODY_TIMEOUT_MAX_SECONDS);
	assert(httpd_request_body_timeout_seconds(50000000U) ==
	       HTTPD_BODY_TIMEOUT_MAX_SECONDS);
	errno = 0;
	assert(httpd_request_body_timeout_seconds(50000001U) == 0U);
	assert(errno == EFBIG);
}

static void
test_invalid_socket_or_unbounded_timeout_fails_before_setter(void)
{
	struct timeval zero = {0, 0};
	struct timeval negative = {-1, 0};
	struct timeval bad_fraction = {1, 1000000L};

	reset_state();
	errno = 0;
	assert(httpd_request_body_timeout_apply(-1, &zero,
						scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_request_body_timeout_apply(7, &zero,
						scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_request_body_timeout_apply(7, &negative,
						scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_request_body_timeout_apply(7, &bad_fraction,
						scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_request_body_timeout_apply(7, &bad_fraction, NULL) == -1);
	assert(errno == EINVAL);
	assert(state.calls == 0);
}


static void
test_connection_timeouts_require_receive_and_send_options(void)
{
	struct timeval receive_timeout = {5, 0};
	struct timeval send_timeout = {10, 0};

	reset_state();
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &send_timeout,
					      scripted_setsockopt) == 0);
	assert(state.calls == 2);
	assert(state.options[0] == SO_RCVTIMEO);
	assert(state.options[1] == SO_SNDTIMEO);
}

static void
test_connection_receive_timeout_failure_rejects_before_send_option(void)
{
	struct timeval receive_timeout = {5, 0};
	struct timeval send_timeout = {10, 0};

	reset_state();
	state.result = -1;
	state.failure_errno = EACCES;
	state.fail_option = SO_RCVTIMEO;
	errno = 0;
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &send_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == EACCES);
	assert(state.calls == 1);
}

static void
test_connection_send_timeout_failure_rejects_after_receive_setup(void)
{
	struct timeval receive_timeout = {5, 0};
	struct timeval send_timeout = {10, 0};

	reset_state();
	state.result = -1;
	state.failure_errno = ENOPROTOOPT;
	state.fail_option = SO_SNDTIMEO;
	errno = 0;
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &send_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == ENOPROTOOPT);
	assert(state.calls == 2);
	assert(state.options[0] == SO_RCVTIMEO);
	assert(state.options[1] == SO_SNDTIMEO);
}

static void
test_connection_timeout_errno_less_failure_becomes_eio(void)
{
	struct timeval receive_timeout = {5, 0};
	struct timeval send_timeout = {10, 0};

	reset_state();
	state.result = -1;
	state.fail_option = SO_SNDTIMEO;
	errno = 0;
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &send_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == EIO);
	assert(state.calls == 2);
}

static void
test_connection_timeout_invalid_inputs_fail_before_setsockopt(void)
{
	struct timeval receive_timeout = {5, 0};
	struct timeval zero_timeout = {0, 0};
	struct timeval send_timeout = {10, 0};

	reset_state();
	errno = 0;
	assert(httpd_socket_io_timeouts_apply(-1, &receive_timeout,
					      &send_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_socket_io_timeouts_apply(9, &zero_timeout,
					      &send_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &zero_timeout,
					      scripted_setsockopt) == -1);
	assert(errno == EINVAL);
	assert(httpd_socket_io_timeouts_apply(9, &receive_timeout,
					      &send_timeout, NULL) == -1);
	assert(errno == EINVAL);
	assert(state.calls == 0);
}

int
main(void)
{
	test_connection_timeouts_require_receive_and_send_options();
	test_connection_receive_timeout_failure_rejects_before_send_option();
	test_connection_send_timeout_failure_rejects_after_receive_setup();
	test_connection_timeout_errno_less_failure_becomes_eio();
	test_connection_timeout_invalid_inputs_fail_before_setsockopt();
	test_success_installs_the_finite_receive_timeout();
	test_setter_failure_is_preserved();
	test_errno_less_setter_failure_becomes_eio();
	test_absolute_body_deadline_scales_and_caps_content_length();
	test_invalid_socket_or_unbounded_timeout_fails_before_setter();
	puts("HTTPD fail-closed request-body timeout regression: PASS");
	return 0;
}
