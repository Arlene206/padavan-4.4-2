#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

#include "vpn_client_callback_policy.h"

static void
test_optional_script_presence_preserves_inspection_errors(void)
{
	int run_script = 77;

	assert(vpn_client_callback_optional_script_status(0, 0,
								&run_script) == 0);
	assert(run_script == 0);
	run_script = 77;
	assert(vpn_client_callback_optional_script_status(0, 1,
								&run_script) == 0);
	assert(run_script == 1);

	run_script = 77;
	assert(vpn_client_callback_optional_script_status(EACCES, 0,
								&run_script) == EACCES);
	assert(run_script == 0);
	assert(vpn_client_callback_optional_script_status(EIO, 1,
								&run_script) == EIO);
	assert(run_script == 0);
	assert(vpn_client_callback_optional_script_status(-1, 1,
								&run_script) == EIO);
	assert(run_script == 0);
	assert(vpn_client_callback_optional_script_status(0, 2,
								&run_script) == EINVAL);
	assert(run_script == 0);
	assert(vpn_client_callback_optional_script_status(0, 1, NULL) ==
	       EINVAL);
}

int
main(void)
{
	assert(vpn_client_callback_interface_is_valid("ppp0"));
	assert(vpn_client_callback_interface_is_valid("ppp10"));
	assert(vpn_client_callback_interface_is_valid("ppp255"));
	assert(!vpn_client_callback_interface_is_valid(NULL));
	assert(!vpn_client_callback_interface_is_valid(""));
	assert(!vpn_client_callback_interface_is_valid("eth0"));
	assert(!vpn_client_callback_interface_is_valid("ppp"));
	assert(!vpn_client_callback_interface_is_valid("ppp00"));
	assert(!vpn_client_callback_interface_is_valid("ppp010"));
	assert(!vpn_client_callback_interface_is_valid("ppp10x"));
	assert(!vpn_client_callback_interface_is_valid("ppp256"));

	assert(vpn_client_callback_session_matches(
		"ppp10", "12345", (pid_t)12345, (pid_t)12345));
	assert(!vpn_client_callback_session_matches(
		"ppp10", "12345", (pid_t)12346, (pid_t)12345));
	assert(!vpn_client_callback_session_matches(
		"ppp10", "12345", (pid_t)12345, (pid_t)12346));
	assert(!vpn_client_callback_session_matches(
		"ppp10", "12345", (pid_t)1, (pid_t)1));
	assert(!vpn_client_callback_session_matches(
		"ppp256", "12345", (pid_t)12345, (pid_t)12345));
	assert(!vpn_client_callback_session_matches(
		"ppp10", "12x", (pid_t)12345, (pid_t)12345));
	assert(!vpn_client_callback_session_matches(
		"ppp10", NULL, (pid_t)12345, (pid_t)12345));

	test_optional_script_presence_preserves_inspection_errors();
	puts("VPN client PPP callback identity policy: PASS");
	return 0;
}
