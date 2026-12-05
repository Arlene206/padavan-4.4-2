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
	static const char empty[] = "";
	static const char unterminated[16] = {
		'2', '5', '5', '.', '2', '5', '5', '.', '2', '5', '5', '.', '2', '5', '5', '.'
	};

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
					     proc_normal, sizeof(proc_over_capacity) - 1) == -EINVAL);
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

	puts("RAETH SET_LAN_IP bounded string policy: PASS");
	return 0;
}
