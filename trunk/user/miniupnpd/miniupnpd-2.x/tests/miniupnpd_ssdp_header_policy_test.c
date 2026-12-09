#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_ssdp_header_policy.h"

static void
test_bounded_decimal_fields(void)
{
	int value = -7;
	const char digits[] = { '1', '2', 'x', '\r', '\n' };

	assert(miniupnpd_ssdp_parse_decimal_field("5", 1, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_decimal_field(" 5 \t", 4, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_decimal_field(digits, 2, &value) == 0);
	assert(value == 12);
	assert(miniupnpd_ssdp_parse_decimal_field("0", 1, &value) == 0);
	assert(value == 0);
}

static void
test_invalid_and_overflowing_decimal_fields(void)
{
	int value = 123;

	assert(miniupnpd_ssdp_parse_decimal_field("", 0, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("  \t", 3, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("-1", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("+1", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("1x", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("2147483648", 10, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("999999999999999999999", 21, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("1", 1, NULL) == -1);
	assert(miniupnpd_ssdp_parse_decimal_field(NULL, 1, &value) == -1);
}

static void
test_positive_mx_policy_rejects_zero(void)
{
	int value = 17;

	assert(miniupnpd_ssdp_parse_positive_decimal_field("1", 1, &value) == 0);
	assert(value == 1);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("5", 1, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("0", 1, &value) == -1);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("", 0, &value) == -1);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("2147483648", 10,
	                                                   &value) == -1);
	assert(value == 5);
}

static void
test_mx_value_policy(void)
{
	assert(miniupnpd_ssdp_normalize_mx_value(-1, 1) == -1);
	assert(miniupnpd_ssdp_normalize_mx_value(0, 1) == -1);
	assert(miniupnpd_ssdp_normalize_mx_value(-1, 0) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(0, 0) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(1, 1) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(5, 1) == 5);
	assert(miniupnpd_ssdp_normalize_mx_value(6, 1) == 5);
	assert(miniupnpd_ssdp_normalize_mx_value(INT_MAX, 0) == 5);
}


static void
test_positive_service_version_rejects_zero(void)
{
	int version = 7;

	assert(miniupnpd_ssdp_parse_positive_decimal_field("0", 1, &version) == -1);
	assert(version == 7);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("1", 1, &version) == 0);
	assert(version == 1);
}

static void
test_int_maximum_is_accepted(void)
{
	char maximum[32];
	int value = 0;

	snprintf(maximum, sizeof(maximum), "%d", INT_MAX);
	assert(miniupnpd_ssdp_parse_decimal_field(maximum, strlen(maximum),
	                                         &value) == 0);
	assert(value == INT_MAX);
}

static void
test_crlf_line_framing(void)
{
	const char valid[] = "ST: upnp:rootdevice\r\n";
	const char empty[] = "\r\n";
	const char bare_lf[] = "ST: upnp:rootdevice\n";
	const char missing_terminator[] = "ST: upnp:rootdevice";
	const char truncated_cr[] = { 'S', 'T', ':', ' ', 'x', '\r' };
	const char *line_end = NULL;

	assert(miniupnpd_ssdp_find_crlf_line(valid, valid + sizeof(valid) - 1,
	                                    &line_end) == 0);
	assert(line_end == valid + sizeof(valid) - 3);
	assert(miniupnpd_ssdp_find_crlf_line(empty, empty + sizeof(empty) - 1,
	                                    &line_end) == 0);
	assert(line_end == empty);
	assert(miniupnpd_ssdp_find_crlf_line(bare_lf, bare_lf + sizeof(bare_lf) - 1,
	                                    &line_end) == -1);
	assert(miniupnpd_ssdp_find_crlf_line(missing_terminator,
	                                    missing_terminator + sizeof(missing_terminator) - 1,
	                                    &line_end) == -1);
	assert(miniupnpd_ssdp_find_crlf_line(truncated_cr,
	                                    truncated_cr + sizeof(truncated_cr),
	                                    &line_end) == -1);
}

static void
test_type_version_match_policy(void)
{
	const char root[] = "upnp:rootdevice";
	const char root_suffix[] = "upnp:rootdevice:1";
	const char service_prefix[] =
		"urn:schemas-upnp-org:service:WANIPConnection:";
	const char service_v1[] =
		"urn:schemas-upnp-org:service:WANIPConnection:1";
	const char service_v0[] =
		"urn:schemas-upnp-org:service:WANIPConnection:0";
	const char service_extra_component[] =
		"urn:schemas-upnp-org:service:WANIPConnection:garbage:1";
	const char service_extra_suffix[] =
		"urn:schemas-upnp-org:service:WANIPConnection:1:extra";
	const char service_v2[] =
		"urn:schemas-upnp-org:service:WANIPConnection:2";

	assert(miniupnpd_ssdp_type_version_matches(
		root, sizeof(root) - 1, sizeof(root) - 1, 0) == 1);
	assert(miniupnpd_ssdp_type_version_matches(
		root_suffix, sizeof(root_suffix) - 1, sizeof(root) - 1, 0) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_v1, sizeof(service_v1) - 1,
		sizeof(service_prefix) - 1, 1) == 1);
	assert(miniupnpd_ssdp_type_version_matches(
		service_v0, sizeof(service_v0) - 1,
		sizeof(service_prefix) - 1, 1) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_extra_component, sizeof(service_extra_component) - 1,
		sizeof(service_prefix) - 1, 1) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_extra_suffix, sizeof(service_extra_suffix) - 1,
		sizeof(service_prefix) - 1, 1) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_v2, sizeof(service_v2) - 1,
		sizeof(service_prefix) - 1, 1) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_prefix, sizeof(service_prefix) - 1,
		sizeof(service_prefix) - 1, 1) == 0);
	assert(miniupnpd_ssdp_type_version_matches(
		service_v1, sizeof(service_v1) - 1,
		sizeof(service_v1) + 1, 1) == 0);
}

static void
test_strict_search_request_line(void)
{
	const char valid[] = "M-SEARCH * HTTP/1.1";
	const char wrong_method[] = "M-SEARCHX * HTTP/1.1";
	const char wrong_resource[] = "M-SEARCH / HTTP/1.1";
	const char wrong_version[] = "M-SEARCH * HTTP/1.0";
	const char trailing_space[] = "M-SEARCH * HTTP/1.1 ";

	assert(miniupnpd_ssdp_is_search_request_line(valid, sizeof(valid) - 1) == 1);
	assert(miniupnpd_ssdp_is_search_request_line(wrong_method, sizeof(wrong_method) - 1) == 0);
	assert(miniupnpd_ssdp_is_search_request_line(wrong_resource, sizeof(wrong_resource) - 1) == 0);
	assert(miniupnpd_ssdp_is_search_request_line(wrong_version, sizeof(wrong_version) - 1) == 0);
	assert(miniupnpd_ssdp_is_search_request_line(trailing_space, sizeof(trailing_space) - 1) == 0);
	assert(miniupnpd_ssdp_is_search_request_line(valid, sizeof(valid) - 2) == 0);
	assert(miniupnpd_ssdp_is_search_request_line(NULL, 0) == 0);
}

static void
test_required_header_seen_once(void)
{
	int seen = 0;

	assert(miniupnpd_ssdp_header_seen_once(&seen) == 1);
	assert(seen == 1);
	assert(miniupnpd_ssdp_header_seen_once(&seen) == 0);
	assert(miniupnpd_ssdp_header_seen_once(NULL) == 0);
}

static void
test_required_host_value(void)
{
	const char valid[] = "239.255.255.250:1900";
	const char padded[] = " \thost.example:1900 \t";
	const char whitespace[] = " \t ";
	const char embedded_nul[] = { 'h', 'o', 's', 't', ':', '\0', 'x' };
	const char control[] = { 'h', 'o', 's', 't', '\r', 'x' };
	const char high_bit[] = { 'h', 'o', 's', 't', (char)0x80 };

	assert(miniupnpd_ssdp_header_value_is_visible(valid, sizeof(valid) - 1) == 1);
	assert(miniupnpd_ssdp_header_value_is_visible(padded, sizeof(padded) - 1) == 1);
	assert(miniupnpd_ssdp_header_value_is_visible(whitespace, sizeof(whitespace) - 1) == 0);
	assert(miniupnpd_ssdp_header_value_is_visible(embedded_nul, sizeof(embedded_nul)) == 0);
	assert(miniupnpd_ssdp_header_value_is_visible(control, sizeof(control)) == 0);
	assert(miniupnpd_ssdp_header_value_is_visible(high_bit, sizeof(high_bit)) == 0);
	assert(miniupnpd_ssdp_header_value_is_visible(NULL, 0) == 0);
}

static void
test_msearch_body_must_be_empty(void)
{
	assert(miniupnpd_ssdp_msearch_body_is_empty(0) == 1);
	assert(miniupnpd_ssdp_msearch_body_is_empty(1) == 0);
	assert(miniupnpd_ssdp_msearch_body_is_empty(2) == 0);
	assert(miniupnpd_ssdp_msearch_body_is_empty(65535U) == 0);
}

int
main(void)
{
	test_bounded_decimal_fields();
	test_invalid_and_overflowing_decimal_fields();
	test_positive_mx_policy_rejects_zero();
	test_positive_service_version_rejects_zero();
	test_type_version_match_policy();
	test_strict_search_request_line();
	test_required_header_seen_once();
	test_required_host_value();
	test_msearch_body_must_be_empty();
	test_mx_value_policy();
	test_crlf_line_framing();
	test_int_maximum_is_accepted();
	puts("PASS: MiniUPnP SSDP bounded header decimal policy");
	return 0;
}
