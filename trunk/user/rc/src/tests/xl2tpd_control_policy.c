#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "xl2tpd_control_policy.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s errno=%d\n", __FILE__, __LINE__, #x, errno); return 1; } } while (0)


static int
test_command_result_preserves_indeterminate_status(void)
{
	/* Keep this policy test independent of process-inventory headers. */
	int unknown = -2;

	CHECK(xl2tpd_control_policy_command_result(0, 1, 0, 0, 0, unknown) == 0);
	CHECK(xl2tpd_control_policy_command_result(0, 1, 0, 0, 1, unknown) == 0);
	CHECK(xl2tpd_control_policy_command_result(0, 1, 0, 1, 0, unknown) == -1);
	/* Deleting a tunnel that is already absent is an idempotent success. */
	CHECK(xl2tpd_control_policy_command_result(0, 1, 0, 1, 1, unknown) == 0);
	CHECK(xl2tpd_control_policy_command_result(0, 1, 0, 2, 1, unknown) == -1);
	CHECK(xl2tpd_control_policy_command_result(-1, 0, -1, 0, 0, unknown) == -1);
	CHECK(xl2tpd_control_policy_command_result(-1, 1, -1, 0, 0, unknown) == unknown);
	CHECK(xl2tpd_control_policy_command_result(0, 1, -1, 0, 0, unknown) == unknown);
	CHECK(xl2tpd_control_policy_command_result(0, 0, -1, 0, 0, unknown) == -1);
	return 0;
}


static int
test_response_directory_is_private_under_sticky_tmp(void)
{
	struct stat st;

	CHECK(xl2tpd_control_prepare_response_directory() == 0);
	CHECK(lstat(XL2TPD_CONTROL_RESPONSE_DIRECTORY, &st) == 0);
	CHECK(S_ISDIR(st.st_mode));
	CHECK(st.st_uid == geteuid());
	CHECK((st.st_mode & 07777) == 0700);
	/* Repeated startup reconciliation must be idempotent. */
	CHECK(xl2tpd_control_prepare_response_directory() == 0);
	CHECK(chmod(XL2TPD_CONTROL_RESPONSE_DIRECTORY, 0755) == 0);
	errno = 0;
	CHECK(xl2tpd_control_prepare_response_directory() == -1);
	CHECK(errno == EPERM);
	CHECK(chmod(XL2TPD_CONTROL_RESPONSE_DIRECTORY, 0700) == 0);
	return 0;
}

int
main(void)
{
	char command[XL2TPD_CONTROL_COMMAND_SIZE];
	char too_small[32];
	int status;

	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn.example.net", "user-name", 2) == 0);
	CHECK(strstr(command, "a VPNC ") == command);
	CHECK(strstr(command, "pppoptfile=/tmp/ppp/options.vpnc") != NULL);
	CHECK(strstr(command, "lns=vpn.example.net") != NULL);
	CHECK(strstr(command, "name=user-name") != NULL);
	CHECK(strstr(command, "route_rdgw=2;autodial=no") != NULL);
	CHECK(strstr(command, "redial=yes;redial timeout=15") != NULL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn.example.net", "", 0) == 0);
	CHECK(strstr(command, "name=;require authentication=no") != NULL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "", "user", 0) < 0 && errno == EINVAL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn;autodial=yes", "user", 0) < 0 &&
	      errno == EINVAL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn", "user;lns=evil", 0) < 0 &&
	      errno == EINVAL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn\nname", "user", 0) < 0 &&
	      errno == EINVAL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		command, sizeof(command), "vpn", "user", 1) < 0 && errno == EINVAL);
	CHECK(xl2tpd_control_build_vpnc_lac_add(
		too_small, sizeof(too_small), "vpn.example.net", "user", 0) < 0 &&
	      errno == EMSGSIZE);
	CHECK(xl2tpd_control_value_is_safe("printable user name"));
	CHECK(!xl2tpd_control_value_is_safe("bad\rvalue"));
	CHECK(!xl2tpd_control_value_is_safe("bad\177value"));

	CHECK(xl2tpd_control_parse_response("00 OK\n", &status) == 0 && status == 0);
	CHECK(xl2tpd_control_parse_response("01 No such tunnel\n", &status) == 0 &&
	      status == 1);
	CHECK(xl2tpd_control_parse_response("02 Out of memory\n", &status) == 0 &&
	      xl2tpd_control_response_errno(status) == ENOMEM);
	CHECK(xl2tpd_control_parse_response("03 Configuration parse error\n", &status) == 0 &&
	      xl2tpd_control_response_errno(status) == EINVAL);
	CHECK(xl2tpd_control_response_errno(1) == EIO);
	CHECK(xl2tpd_control_parse_response("00 OK", &status) < 0 && errno == EPROTO);
	CHECK(xl2tpd_control_parse_response("x0 OK\n", &status) < 0 && errno == EPROTO);
	CHECK(xl2tpd_control_parse_response(NULL, &status) < 0 && errno == EINVAL);

	CHECK(test_command_result_preserves_indeterminate_status() == 0);
	CHECK(test_response_directory_is_private_under_sticky_tmp() == 0);
	puts("xl2tpd live VPNC LAC command and response policy: PASS");
	return 0;
}
