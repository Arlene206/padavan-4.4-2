#include <assert.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../miniupnpd_nfqueue_ssdp_policy.h"
#define TEST_DESTINATION inet_addr("239.255.255.250")
static void write_be16(unsigned char *target, unsigned int value)
{
	target[0] = (unsigned char)(value >> 8);
	target[1] = (unsigned char)value;
}
static size_t
make_packet(unsigned char *packet, size_t capacity, size_t ip_header_length,
            unsigned int udp_length, unsigned int ip_total_length)
{
	static const unsigned char destination[4] = { 239, 255, 255, 250 };
	size_t udp_offset = ip_header_length;
	if (ip_header_length < 20 || capacity < ip_header_length + udp_length)
		return 0;
	memset(packet, 0, capacity);
	packet[0] = (unsigned char)(0x40U | (ip_header_length / 4U));
	write_be16(packet + 2, ip_total_length);
	packet[8] = 64;
	packet[9] = 17;
	packet[12] = 192;
	packet[13] = 0;
	packet[14] = 2;
	packet[15] = 10;
	memcpy(packet + 16, destination, sizeof(destination));
	write_be16(packet + udp_offset, 54321);
	write_be16(packet + udp_offset + 2, 1900);
	write_be16(packet + udp_offset + 4, udp_length);
	if (udp_length > 8)
		memcpy(packet + udp_offset + 8, "M-SEARCH", 8);
	return ip_header_length + udp_length;
}
static void test_valid_minimum_ipv4_udp_ssdp_packet(void)
{
	unsigned char packet[64];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 16, 36);
	assert(length == 36);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 1);
	assert(view.udp_header_offset == 20);
	assert(view.payload_offset == 28);
	assert(view.payload_length == 8);
	assert(memcmp(packet + view.payload_offset, "M-SEARCH", 8) == 0);
}
static void test_ipv4_options_and_udp_payload_boundary(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 24, 12, 36);
	assert(length == 36);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length + 8, TEST_DESTINATION, &view) == 1);
	assert(view.udp_header_offset == 24);
	assert(view.payload_offset == 32);
	assert(view.payload_length == 4);
}
static void test_short_ip_headers_are_rejected(void)
{
	unsigned char packet[64] = {0};
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length;
	for (length = 0; length < 20; ++length)
		assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
}
static void test_version_and_header_length_are_validated(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	packet[0] = 0x60;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	packet[0] = 0x44;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	packet[0] = 0x4f;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
}
static void test_ip_total_length_is_bounded_by_capture(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	write_be16(packet + 2, 27);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 2, 29);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 2, 28);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length - 1, TEST_DESTINATION, &view) == 0);
}
static void test_non_udp_and_wrong_destination_or_port_are_ignored(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	packet[9] = 6;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	packet[9] = 17;
	packet[19] = 1;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	packet[19] = 250;
	write_be16(packet + 22, 1901);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
}
static void test_udp_header_and_length_are_validated(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	write_be16(packet + 2, 27);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 2, 28);
	write_be16(packet + 24, 7);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 24, 9);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 24, 8);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 1);
	write_be16(packet + 24, 12);
	write_be16(packet + 2, 36);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length + 8, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 2, 28);
	write_be16(packet + 24, 8);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, 27, TEST_DESTINATION, &view) == 0);
}
static void test_fragmented_or_reserved_packets_are_rejected(void)
{
	unsigned char packet[80];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	write_be16(packet + 6, 0x2000);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 6, 0x0001);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 6, 0x8000);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 0);
	write_be16(packet + 6, 0x4000);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 1);
}
static void test_zero_payload_is_valid_but_empty(void)
{
	unsigned char packet[64];
	struct miniupnpd_nfqueue_ssdp_view view;
	size_t length = make_packet(packet, sizeof(packet), 20, 8, 28);
	assert(miniupnpd_nfqueue_ssdp_parse(packet, length, TEST_DESTINATION, &view) == 1);
	assert(view.payload_length == 0);
}
static void test_invalid_helper_arguments_fail_closed(void)
{
	unsigned char packet[32] = {0};
	struct miniupnpd_nfqueue_ssdp_view view;
	errno = 0;
	assert(miniupnpd_nfqueue_ssdp_parse(NULL, sizeof(packet), TEST_DESTINATION, &view) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_nfqueue_ssdp_parse(packet, sizeof(packet), TEST_DESTINATION, NULL) == -1);
	assert(errno == EINVAL);
}
int main(void)
{
	test_valid_minimum_ipv4_udp_ssdp_packet();
	test_ipv4_options_and_udp_payload_boundary();
	test_short_ip_headers_are_rejected();
	test_version_and_header_length_are_validated();
	test_ip_total_length_is_bounded_by_capture();
	test_non_udp_and_wrong_destination_or_port_are_ignored();
	test_udp_header_and_length_are_validated();
	test_fragmented_or_reserved_packets_are_rejected();
	test_zero_payload_is_valid_but_empty();
	test_invalid_helper_arguments_fail_closed();
	puts("MiniUPnP NFQUEUE IPv4/UDP framing regression: PASS");
	return 0;
}
