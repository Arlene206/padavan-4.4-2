#include <stdio.h>
#include <string.h>

#include "../raeth_lan_ip_ioctl_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

int
main(void)
{
	static const char normal[] = "192.0.2.1";
	static const char maximum[] = "255.255.255.255";
	static const char zero[] = "0.0.0.0";
	static const char empty[] = "";
	static const char unterminated[16] = {
		'2', '5', '5', '.', '2', '5', '5', '.', '2', '5', '5', '.', '2', '5', '5', '.'
	};
	static const char bad_alpha[] = "192.a.2.1";
	static const char bad_range[] = "192.0.256.1";
	static const char bad_hex[] = "192.0.2.0x10";
	static const char bad_missing[] = "192.0.2";
	static const char bad_extra[] = "192.0.2.1.5";
	static const char bad_long_octet[] = "192.0.0000.1";
	unsigned int address = 0xdeadbeefU;

	CHECK(raeth_lan_ip_parse(normal, sizeof(normal) - 1, &address) == 0);
	CHECK(address == 0xc0000201U);
	CHECK(raeth_lan_ip_parse(maximum, sizeof(maximum) - 1, &address) == 0);
	CHECK(address == 0xffffffffU);
	CHECK(raeth_lan_ip_parse(zero, sizeof(zero) - 1, &address) == 0);
	CHECK(address == 0U);
	address = 0xdeadbeefU;
	CHECK(raeth_lan_ip_parse(bad_alpha, sizeof(bad_alpha) - 1, &address) == -EINVAL);
	CHECK(address == 0xdeadbeefU);
	CHECK(raeth_lan_ip_parse(bad_range, sizeof(bad_range) - 1, &address) == -EINVAL);
	CHECK(raeth_lan_ip_parse(bad_hex, sizeof(bad_hex) - 1, &address) == -EINVAL);
	CHECK(raeth_lan_ip_parse(bad_missing, sizeof(bad_missing) - 1, &address) == -EINVAL);
	CHECK(raeth_lan_ip_parse(bad_extra, sizeof(bad_extra) - 1, &address) == -EINVAL);
	CHECK(raeth_lan_ip_parse(bad_long_octet, sizeof(bad_long_octet) - 1, &address) == -EINVAL);
	CHECK(address == 0xdeadbeefU);

	{
		char destination[16];
		static const char proc_normal[] = "192.0.2.1";
		static const char proc_max_lf[] = "255.255.255.255\n";
		static const char proc_max_crlf[] = "255.255.255.255\r\n";
		static const char proc_too_long[] = "1234567890123456";
		static const char proc_embedded_nul[] = {
			'1', '2', '7', '.', '0', '.', '0', '.', '1', '\0', 'x'
		};
		static const char proc_embedded_newline[] = "192.0.\n2.1";
		static const char proc_tab[] = "192.0.\t2.1";
		static const char proc_double_newline[] = "192.0.2.1\n\n";
		static const char proc_over_capacity[] = "123456789012345678";
		static const char proc_invalid_ip[] = "192.0.999.1";

		memset(destination, 0xa5, sizeof(destination));
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_normal, sizeof(proc_normal) - 1) == 0);
		CHECK(strcmp(destination, proc_normal) == 0);
		CHECK(destination[sizeof(proc_normal) - 1] == '\0');

		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_max_lf, sizeof(proc_max_lf) - 1) == 0);
		CHECK(strcmp(destination, "255.255.255.255") == 0);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_max_crlf, sizeof(proc_max_crlf) - 1) == 0);
		CHECK(strcmp(destination, "255.255.255.255") == 0);

		strcpy(destination, "192.0.2.1");
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_too_long, sizeof(proc_too_long) - 1) == -EINVAL);
		CHECK(strcmp(destination, "192.0.2.1") == 0);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_embedded_nul, sizeof(proc_embedded_nul)) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_embedded_newline,
					     sizeof(proc_embedded_newline) - 1) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_tab, sizeof(proc_tab) - 1) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_over_capacity,
					     sizeof(proc_over_capacity) - 1) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_double_newline,
					     sizeof(proc_double_newline) - 1) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_invalid_ip,
					     sizeof(proc_invalid_ip) - 1) == -EINVAL);
		CHECK(strcmp(destination, "192.0.2.1") == 0);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     proc_normal, 0) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(NULL, sizeof(destination),
					     proc_normal, sizeof(proc_normal) - 1) == -EINVAL);
		CHECK(raeth_lan_ip_input_copy(destination, sizeof(destination),
					     NULL, sizeof(proc_normal) - 1) == -EINVAL);
	}

	CHECK(raeth_lan_ip_ioctl_status(normal, sizeof(normal)) == 0);
	CHECK(raeth_lan_ip_ioctl_status(maximum, sizeof(maximum)) == 0);
	CHECK(raeth_lan_ip_ioctl_status(empty, sizeof(empty)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(unterminated, sizeof(unterminated)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(NULL, sizeof(normal)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(normal, 0) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(bad_alpha, sizeof(bad_alpha)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(bad_range, sizeof(bad_range)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(bad_missing, sizeof(bad_missing)) == -EINVAL);
	CHECK(raeth_lan_ip_ioctl_status(bad_extra, sizeof(bad_extra)) == -EINVAL);

	puts("RAETH SET_LAN_IP dotted-quad and bounded string policy: PASS");
	return 0;
}
