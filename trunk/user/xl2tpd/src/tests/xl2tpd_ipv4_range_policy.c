#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "xl2tpd_ipv4_range_policy.h"

static void test_single_component_suffix(void)
{
	char address[16] = "192.168.1.2";
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "20") == 0);
	assert(strcmp(address, "192.168.1.20") == 0);
}
static void test_two_component_suffix(void)
{
	char address[16] = "192.168.1.2";
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "17.30") == 0);
	assert(strcmp(address, "192.168.17.30") == 0);
}
static void test_three_component_suffix(void)
{
	char address[16] = "192.168.1.2";
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "4.5.6") == 0);
	assert(strcmp(address, "192.4.5.6") == 0);
}
static void test_missing_prefix_component_is_rejected_without_mutation(void)
{
	char address[16] = "10.2";
	const char before[16] = "10.2";
	errno = 0;
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "9") == -1);
	assert(errno == EINVAL);
	assert(memcmp(address, before, sizeof(address)) == 0);
}
static void test_capacity_failure_is_rejected_without_mutation(void)
{
	char address[12] = "192.168.1.2";
	const char before[12] = "192.168.1.2";
	errno = 0;
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "12345678901") == -1);
	assert(errno == ENAMETOOLONG);
	assert(memcmp(address, before, sizeof(address)) == 0);
}
static void test_unterminated_input_is_rejected(void)
{
	char address[4] = { '1', '.', '2', '3' };
	errno = 0;
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "4") == -1);
	assert(errno == EINVAL);
}
static void test_invalid_arguments_are_rejected(void)
{
	char address[8] = "1.2.3.4";
	assert(xl2tpd_ipv4_range_expand_suffix(NULL, sizeof(address), "5") == -1);
	assert(xl2tpd_ipv4_range_expand_suffix(address, 0, "5") == -1);
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), NULL) == -1);
	assert(xl2tpd_ipv4_range_expand_suffix(address, sizeof(address), "") == -1);
}
int main(void)
{
	test_single_component_suffix();
	test_two_component_suffix();
	test_three_component_suffix();
	test_missing_prefix_component_is_rejected_without_mutation();
	test_capacity_failure_is_rejected_without_mutation();
	test_unterminated_input_is_rejected();
	test_invalid_arguments_are_rejected();
	puts("xl2tpd IPv4 range suffix regression: PASS");
	return 0;
}
