#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "openvpn_server_lease_policy.h"
#include "openvpn_ccd_name_policy.h"

static void
expect_read(FILE *fp, const char *expected)
{
	char actual[512];
	size_t length;

	assert(fflush(fp) == 0);
	rewind(fp);
	length = fread(actual, 1, sizeof(actual) - 1, fp);
	actual[length] = '\0';
	assert(strcmp(actual, expected) == 0);
}

static void
test_openvpn_ccd_name_rejects_reserved_default_fallback(void)
{
	assert(openvpn_ccd_name_valid("Alice"));
	assert(openvpn_ccd_name_valid("default"));
	assert(openvpn_ccd_name_valid("Default"));
	assert(!openvpn_ccd_name_valid("DEFAULT"));
	assert(!openvpn_ccd_name_valid(NULL));
	assert(!openvpn_ccd_name_valid(""));
	assert(!openvpn_ccd_name_valid("."));
	assert(!openvpn_ccd_name_valid(".."));
	assert(!openvpn_ccd_name_valid("Alice/../DEFAULT"));
	assert(!openvpn_ccd_name_valid("Alice\\Admin"));
}

static void
test_openvpn_peer_name_validation(void)
{
	char maximum[64], oversized[65];
	static const char tab_name[] = "Alice\tAdmin";
	static const char control_name[] = { 'A', 1, 'B', '\0' };
	static const char del_name[] = { 'A', 127, 'B', '\0' };

	memset(maximum, 'A', sizeof(maximum) - 1);
	maximum[sizeof(maximum) - 1] = '\0';
	memset(oversized, 'A', sizeof(oversized) - 1);
	oversized[sizeof(oversized) - 1] = '\0';

	assert(openvpn_server_lease_peer_name_valid("Alice"));
	assert(openvpn_server_lease_peer_name_valid("Alice Smith"));
	assert(openvpn_server_lease_peer_name_valid(maximum));
	assert(!openvpn_server_lease_peer_name_valid(NULL));
	assert(!openvpn_server_lease_peer_name_valid(""));
	assert(!openvpn_server_lease_peer_name_valid(" Alice"));
	assert(!openvpn_server_lease_peer_name_valid("Alice "));
	assert(!openvpn_server_lease_peer_name_valid(oversized));
	assert(!openvpn_server_lease_peer_name_valid(tab_name));
	assert(!openvpn_server_lease_peer_name_valid(control_name));
	assert(!openvpn_server_lease_peer_name_valid(del_name));

	assert(openvpn_server_lease_callback_values_valid(
		"tun11", "10.8.0.2", "198.51.100.7", "Alice Smith", 1));
	assert(openvpn_server_lease_callback_values_valid(
		"", "10.8.0.2", "198.51.100.7", "Alice Smith", 0));
	assert(!openvpn_server_lease_callback_values_valid(
		"", "10.8.0.2", "198.51.100.7", "Alice Smith", 1));
	assert(!openvpn_server_lease_callback_values_valid(
		"tun11", "10.8.0.2", "198.51.100.7", "Alice\tAdmin", 1));
	assert(!openvpn_server_lease_callback_values_valid(
		"tun11", "10.8.0.2\001", "198.51.100.7", "Alice", 1));
	assert(openvpn_server_lease_callback_values_valid(
		"tun11", "10.8.0.2", "198.51.100.7", "Alice", 0));
}

static void
test_openvpn_server_lease_parser_rejects_noncanonical_identity(void)
{
	char ifname[16], addr_l[64], addr_r[64], peer_name[64];

	assert(openvpn_server_lease_parse_line(
		"tun11 10.8.0.2 198.51.100.7 Alice Smith\n",
		ifname, addr_l, addr_r, peer_name) == 0);
	assert(strcmp(peer_name, "Alice Smith") == 0);
	assert(openvpn_server_lease_parse_line(
		"tun11 10.8.0.2 198.51.100.7  Alice\n",
		ifname, addr_l, addr_r, peer_name) == -1);
	assert(openvpn_server_lease_parse_line(
		"tun11 10.8.0.2 198.51.100.7 Alice \n",
		ifname, addr_l, addr_r, peer_name) == -1);
	assert(openvpn_server_lease_parse_line(
		"tun11 10.8.0.2 198.51.100.7 Alice\tAdmin\n",
		ifname, addr_l, addr_r, peer_name) == -1);
	assert(openvpn_server_lease_parse_line(
		"tun11\t10.8.0.2 198.51.100.7 Alice\n",
		ifname, addr_l, addr_r, peer_name) == -1);
	assert(openvpn_server_lease_parse_line(
		"tun11 10.8.0.2 198.51.100.7 Alice\nextra",
		ifname, addr_l, addr_r, peer_name) == -1);
}

static void
test_openvpn_server_lease_copy_rejects_invalid_peer_before_publish(void)
{
	FILE *source = tmpfile();
	FILE *destination = tmpfile();
	int trailing_newline = 0;

	assert(source != NULL && destination != NULL);
	assert(fputs("tun11 10.8.0.2 198.51.100.7 Alice\tAdmin\n", source) >= 0);
	rewind(source);
	errno = 0;
	assert(openvpn_server_lease_copy(source, destination, NULL, NULL, 0,
					 &trailing_newline) == -1);
	assert(errno == EINVAL);
	expect_read(destination, "");
	assert(fclose(source) == 0);
	assert(fclose(destination) == 0);
}

int
main(void)
{
	FILE *source, *destination;
	int trailing_newline = 0;
	char long_line[320];

	test_openvpn_ccd_name_rejects_reserved_default_fallback();
	test_openvpn_peer_name_validation();
	test_openvpn_server_lease_parser_rejects_noncanonical_identity();
	test_openvpn_server_lease_copy_rejects_invalid_peer_before_publish();

	assert(openvpn_server_lease_pid_matches("4321", 4, (pid_t)4321) == 1);
	assert(openvpn_server_lease_pid_matches("4321\n", 5, (pid_t)4321) == 1);
	assert(openvpn_server_lease_pid_matches("4321", 4, (pid_t)4322) == 0);
	errno = 0;
	assert(openvpn_server_lease_pid_matches("1", 1, (pid_t)1) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(openvpn_server_lease_pid_matches("43x1", 4, (pid_t)4321) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(openvpn_server_lease_pid_matches("999999999999999999999999", 24,
		(pid_t)4321) == -1);
	assert(errno == ERANGE);

	assert(openvpn_server_lease_line_matches(
		"tun11 10.8.0.2 198.51.100.7 laptop\n",
		"10.8.0.2", "198.51.100.7") == 1);
	assert(openvpn_server_lease_line_matches(
		"tun11 10.8.0.2 198.51.100.7 laptop\n",
		"10.8.0.3", "198.51.100.7") == 0);
	assert(openvpn_server_lease_line_matches(
		"tun11 10.8.0.2 198.51.100.7 laptop\n",
		"10.8.0.2", "198.51.100.8") == 0);
	errno = 0;
	assert(openvpn_server_lease_line_matches("malformed\n", "10.8.0.2", "198.51.100.7") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(openvpn_server_lease_line_matches(NULL, "10.8.0.2", "198.51.100.7") == -1);
	assert(errno == EINVAL);

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fputs("tun11 10.8.0.2 198.51.100.7 laptop\n", source) >= 0);
	assert(fputs("tun11 10.8.0.3 198.51.100.8 phone\n", source) >= 0);
	rewind(source);
	assert(openvpn_server_lease_copy(source, destination,
		"10.8.0.2", "198.51.100.7", 1, &trailing_newline) == 0);
	assert(trailing_newline == 1);
	expect_read(destination, "tun11 10.8.0.3 198.51.100.8 phone\n");
	fclose(source);
	fclose(destination);

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fputs("tun11 10.8.0.2 198.51.100.7 laptop", source) >= 0);
	rewind(source);
	assert(openvpn_server_lease_copy(source, destination, NULL, NULL, 0,
		&trailing_newline) == 0);
	assert(trailing_newline == 0);
	expect_read(destination, "tun11 10.8.0.2 198.51.100.7 laptop");
	fclose(source);
	fclose(destination);

	memset(long_line, 'x', sizeof(long_line));
	long_line[sizeof(long_line) - 1] = '\0';
	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fputs(long_line, source) >= 0);
	rewind(source);
	errno = 0;
	assert(openvpn_server_lease_copy(source, destination, NULL, NULL, 0,
		&trailing_newline) == -1);
	assert(errno == EOVERFLOW);
	fclose(source);
	fclose(destination);

	source = tmpfile();
	destination = tmpfile();
	assert(source != NULL && destination != NULL);
	assert(fwrite("tun11 10.8.0.2 198.51.100.7 laptop\0ignored\n", 1,
		sizeof("tun11 10.8.0.2 198.51.100.7 laptop\0ignored\n") - 1,
		source) == sizeof("tun11 10.8.0.2 198.51.100.7 laptop\0ignored\n") - 1);
	rewind(source);
	errno = 0;
	assert(openvpn_server_lease_copy(source, destination, NULL, NULL, 0,
		&trailing_newline) == -1);
	assert(errno == EINVAL);
	expect_read(destination, "");
	fclose(source);
	fclose(destination);

	puts("OpenVPN server lease snapshot parsing and filtering policy: PASS");
	return 0;
}
