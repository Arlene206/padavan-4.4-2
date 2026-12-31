#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "ddns_fqdn_policy.h"

static void
test_primary_provider_hostname_priority(void)
{
	char result[128];

	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@no-ip.com", "second.example.com",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "router.example.com") == 0);
}

static void
test_primary_hostname_fallback_order(void)
{
	char result[128];

	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		"single-label", "backup.example.net", "third.example.org",
		NULL, "",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "backup.example.net") == 0);

	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		"single-label", "still-local", "third.example.org",
		NULL, "",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "third.example.org") == 0);
}

static void
test_asus_provider_requires_managed_suffix(void)
{
	char result[128];

	assert(ddns_fqdn_select_status(
		1, "update@asus.com",
		"router.asuscomm.com", "backup.example.net", "third.example.org",
		NULL, "",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "router.asuscomm.com") == 0);

	assert(ddns_fqdn_select_status(
		1, "update@asus.com",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@no-ip.com", "second.example.com",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "second.example.com") == 0);

	assert(ddns_fqdn_asus_hostname_valid("router.asuscomm.com"));
	assert(ddns_fqdn_asus_hostname_valid("router.asuscomm.com."));
	assert(ddns_fqdn_asus_hostname_valid("router.ASUSCOMM.COM"));
	assert(ddns_fqdn_asus_hostname_valid("Router.AsUsCoMm.CoM."));
	assert(!ddns_fqdn_asus_hostname_valid("router.asuscomm.com.attacker.example"));
	assert(!ddns_fqdn_asus_hostname_valid(
		"router.asuscomm.com\nremote attacker 1194"));

	/* Invalid ASUS candidates fall back only to a separately validated DDNS host. */
	assert(ddns_fqdn_select_status(
		1, "update@asus.com",
		"router.asuscomm.com\nremote attacker 1194",
		"ignored.asuscomm.com", "also-ignored.asuscomm.com",
		"default@no-ip.com", "second.example.com",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "second.example.com") == 0);

	assert(ddns_fqdn_select_status(
		1, "update@asus.com",
		"router.asuscomm.com.attacker.example", "", "",
		NULL, "",
		result, sizeof(result)) == 0);
	assert(result[0] == '\0');
}

static void
test_unsupported_primary_provider_falls_back_to_secondary(void)
{
	char result[128];

	assert(ddns_fqdn_select_status(
		1, "ipv6tb@netassist.ua",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@dyndns.org", "secondary.example.net",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "secondary.example.net") == 0);

	assert(ddns_fqdn_select_status(
		1, "default@tunnelbroker.net",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@dyndns.org", "secondary.example.net",
		result, sizeof(result)) == 0);
	assert(strcmp(result, "secondary.example.net") == 0);
}

static void
test_missing_or_disabled_endpoint_stays_empty(void)
{
	char result[128];

	memset(result, 'x', sizeof(result));
	assert(ddns_fqdn_select_status(
		0, "default@dyndns.org",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@no-ip.com", "secondary.example.com",
		result, sizeof(result)) == 0);
	assert(result[0] == '\0');

	assert(ddns_fqdn_select_status(
		2, "default@dyndns.org",
		"router.example.com", "backup.example.net", "third.example.org",
		"default@no-ip.com", "secondary.example.com",
		result, sizeof(result)) == 0);
	assert(result[0] == '\0');

	assert(ddns_fqdn_select_status(
		1, "ipv6tb@netassist.ua",
		"single-label", "still-local", "also-local",
		"default@no-ip.com", "single-label",
		result, sizeof(result)) == 0);
	assert(result[0] == '\0');
}

static void
test_selected_hostname_is_copied_and_never_truncated(void)
{
	char source[] = "router.example.com";
	char result[128];
	char short_result[8];

	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		source, "", "",
		NULL, "",
		result, sizeof(result)) == 0);
	source[0] = 'X';
	assert(strcmp(result, "router.example.com") == 0);

	memset(short_result, 'x', sizeof(short_result));
	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		"router.example.com", "", "",
		NULL, "",
		short_result, sizeof(short_result)) == ENAMETOOLONG);
	assert(short_result[0] == '\0');
}

static void
test_unrooted_hostname_cannot_exceed_253_octets(void)
{
	char hostname[255];
	size_t offset = 0;

	memset(hostname + offset, 'a', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'b', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'c', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'd', 62);
	offset += 62;
	hostname[offset] = '\0';

	assert(offset == 254);
	assert(strlen(hostname) == 254);
	assert(!ddns_fqdn_valid_hostname(hostname));
}


static void
test_maximum_length_fqdn_with_root_dot_is_valid(void)
{
	char hostname[255];
	size_t offset = 0;

	memset(hostname + offset, 'a', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'b', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'c', 63);
	offset += 63;
	hostname[offset++] = '.';
	memset(hostname + offset, 'd', 61);
	offset += 61;
	hostname[offset++] = '.';
	hostname[offset] = '\0';

	assert(offset == 254);
	assert(strlen(hostname) == 254);
	assert(ddns_fqdn_valid_hostname(hostname));
}


static void
test_remote_hostname_rejects_configuration_injection(void)
{
	char result[256];

	assert(ddns_fqdn_valid_hostname("router.example.com"));
	assert(ddns_fqdn_valid_hostname("router.example.com."));
	assert(ddns_fqdn_valid_hostname("xn--bcher-kva.example"));
	assert(!ddns_fqdn_valid_hostname("evil.example.com\nroute 10.0.0.0 255.0.0.0"));
	assert(!ddns_fqdn_valid_hostname("evil.example.com remote attacker 1"));
	assert(!ddns_fqdn_valid_hostname("evil.example.com;script-security 2"));
	assert(!ddns_fqdn_valid_hostname("evil.example.com#route 10.0.0.0 255.0.0.0"));
	assert(!ddns_fqdn_valid_hostname("evil.example.com\"\\\\script-security"));
	assert(!ddns_fqdn_valid_hostname("bad..example.com"));
	assert(!ddns_fqdn_valid_hostname("-bad.example.com"));
	assert(!ddns_fqdn_valid_hostname("bad-.example.com"));
	assert(!ddns_fqdn_valid_hostname("bad_label.example.com"));
	assert(!ddns_fqdn_valid_hostname("single-label"));
	assert(!ddns_fqdn_valid_hostname(""));

	assert(ddns_fqdn_select_status(
		1, "default@dyndns.org",
		"attacker.example.com\nroute 10.0.0.0 255.0.0.0", "", "",
		"default@no-ip.com", "also\nmalicious.example.net",
		result, sizeof(result)) == 0);
	assert(result[0] == '\0');
}

static void
test_invalid_destination_and_inputs_are_rejected(void)
{
	char result[32];

	assert(ddns_fqdn_select_status(
		1, NULL, "router.example.com", "", "",
		NULL, "", NULL, sizeof(result)) == EINVAL);
	result[0] = 'x';
	assert(ddns_fqdn_select_status(
		1, NULL, NULL, "", "",
		NULL, "", result, sizeof(result)) == EINVAL);
	assert(result[0] == '\0');
	result[0] = 'x';
	assert(ddns_fqdn_select_status(
		1, NULL, "router.example.com", "", "",
		NULL, "", result, 0) == EINVAL);
	assert(result[0] == 'x');
}

int
main(void)
{
	test_primary_provider_hostname_priority();
	test_primary_hostname_fallback_order();
	test_asus_provider_requires_managed_suffix();
	test_unsupported_primary_provider_falls_back_to_secondary();
	test_missing_or_disabled_endpoint_stays_empty();
	test_selected_hostname_is_copied_and_never_truncated();
	test_unrooted_hostname_cannot_exceed_253_octets();
	test_maximum_length_fqdn_with_root_dot_is_valid();
	test_remote_hostname_rejects_configuration_injection();
	test_invalid_destination_and_inputs_are_rejected();
	puts("DDNS FQDN endpoint selection policy: PASS");
	return 0;
}
