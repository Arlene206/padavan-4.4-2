#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "lan6_reset_snapshot_policy.h"

static const char *const services[] = {
	"static", "dhcp6", "6in4", "6to4", "6rd"
};

struct fake_nvram {
	int active, generation, begins, reads, ends;
	int begin_errno, end_errno;
	const char *fail_key, *service;
	char cache[96];
};

static int
fake_begin(void *context)
{
	struct fake_nvram *f = (struct fake_nvram *)context;
	assert(f != NULL);
	f->begins++;
	if (f->begin_errno) {
		errno = f->begin_errno;
		return -1;
	}
	f->active = 1;
	f->generation++;
	return 0;
}

static int
fake_get(void *context, const char *key, char **value)
{
	struct fake_nvram *f = (struct fake_nvram *)context;
	assert(f && key && value && f->active);
	f->reads++;
	*value = NULL;
	if (f->fail_key && strcmp(f->fail_key, key) == 0) {
		errno = EIO;
		return -1;
	}
	if (!strcmp(key, "ip6_service")) {
		if (!f->service || !f->service[0])
			return 0;
		snprintf(f->cache, sizeof(f->cache), "%s", f->service);
	} else if (!strcmp(key, "ip6_lan_auto")) {
		snprintf(f->cache, sizeof(f->cache), "0");
	} else if (!strcmp(key, "ip6_lan_addr")) {
		snprintf(f->cache, sizeof(f->cache), "2001:db8::%d", f->generation);
	} else if (!strcmp(key, "ip6_lan_size")) {
		snprintf(f->cache, sizeof(f->cache), "6%d", f->generation);
	} else if (!strcmp(key, "ip6_lan_radv")) {
		snprintf(f->cache, sizeof(f->cache), "1");
	} else if (!strcmp(key, "ip6_lan_dhcp")) {
		snprintf(f->cache, sizeof(f->cache), "3");
	} else if (!strcmp(key, "lan_addr6")) {
		snprintf(f->cache, sizeof(f->cache), "2001:db8::%d/64", f->generation);
	} else {
		errno = ENOENT;
		return -1;
	}
	*value = f->cache;
	return 1;
}

static int
fake_end(void *context)
{
	struct fake_nvram *f = (struct fake_nvram *)context;
	assert(f && f->active);
	f->ends++;
	f->active = 0;
	if (f->end_errno) {
		errno = f->end_errno;
		return -1;
	}
	return 0;
}

static void
init_fake(struct fake_nvram *f, const char *service)
{
	memset(f, 0, sizeof(*f));
	f->service = service;
}

static int
read_snapshot(struct fake_nvram *f, int *type,
	      char *auto_value, char *address, char *size)
{
	return lan6_reset_snapshot_read_with(
		services, 5, 0, 1, 1, 3, 4, 5,
		"ip6_service", "ip6_lan_auto", "ip6_lan_addr", "ip6_lan_size",
		fake_begin, fake_get, fake_end, f, type,
		auto_value, 16, address, 64, size, 16);
}


static int
read_service_option(struct fake_nvram *f, const char *option_key,
		    int *type, char *option_value, size_t option_size)
{
	return lan6_service_option_snapshot_read_with(
		services, 5, 0, 1, "ip6_service", option_key,
		fake_begin, fake_get, fake_end, f,
		type, option_value, option_size);
}

static void
test_service_and_dynamic_config_share_generation(void)
{
	struct fake_nvram f;
	char automatic[16], address[64], size[16];
	int type = -1;
	init_fake(&f, "dhcp6");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 2 && f.begins == 1 && f.ends == 1 && f.reads == 4);
	assert(strcmp(automatic, "0") == 0);
	assert(strcmp(address, "2001:db8::1") == 0 && strcmp(size, "61") == 0);
}

static void
test_static_tunnel_and_excluded_modes_keep_dependency_rules(void)
{
	struct fake_nvram f;
	char automatic[16], address[64], size[16];
	int type = -1;
	init_fake(&f, "static");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 1 && automatic[0] == '\0' && f.reads == 3);
	init_fake(&f, "6in4");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 3 && automatic[0] == '\0' && f.reads == 3);
	init_fake(&f, "6to4");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 4 && f.reads == 1 && address[0] == '\0');
	init_fake(&f, "6rd");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 5 && f.reads == 1 && address[0] == '\0');
}

static void
test_missing_and_unknown_service_fall_back_to_disabled(void)
{
	struct fake_nvram f;
	char automatic[16], address[64], size[16];
	int type = -1;
	init_fake(&f, NULL);
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 0 && f.reads == 1 && f.ends == 1);
	init_fake(&f, "unrecognized");
	assert(read_snapshot(&f, &type, automatic, address, size) == 0);
	assert(type == 0 && f.reads == 1 && f.ends == 1);
}

static void
test_transaction_failure_never_publishes_partial_values(void)
{
	struct fake_nvram f;
	char automatic[16] = "stale", address[64] = "stale", size[16] = "64";
	int type = 99;
	init_fake(&f, "dhcp6");
	f.fail_key = "ip6_lan_addr";
	assert(read_snapshot(&f, &type, automatic, address, size) == EIO);
	assert(f.begins == 1 && f.ends == 1 && type == 0);
	assert(automatic[0] == '\0' && address[0] == '\0' && size[0] == '\0');

	init_fake(&f, "dhcp6");
	f.end_errno = EBUSY;
	assert(read_snapshot(&f, &type, automatic, address, size) == EBUSY);
	assert(f.ends == 1 && type == 0);
	assert(automatic[0] == '\0' && address[0] == '\0' && size[0] == '\0');

	init_fake(&f, "dhcp6");
	f.begin_errno = EACCES;
	assert(read_snapshot(&f, &type, automatic, address, size) == EACCES);
	assert(f.begins == 1 && f.reads == 0 && f.ends == 0 && type == 0);
}


static void
test_service_selector_and_dependent_options_share_one_generation(void)
{
	struct fake_nvram f;
	char option_value[16] = "stale";
	int type = -1;

	init_fake(&f, "dhcp6");
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == 0);
	assert(type == 2 && strcmp(option_value, "1") == 0);
	assert(f.begins == 1 && f.reads == 2 && f.ends == 1);
	assert(f.generation == 1 && !f.active);

	init_fake(&f, "dhcp6");
	option_value[0] = '\0';
	type = -1;
	assert(read_service_option(
		&f, "ip6_lan_dhcp", &type, option_value,
		sizeof(option_value)) == 0);
	assert(type == 2 && strcmp(option_value, "3") == 0);
	assert(f.begins == 1 && f.reads == 2 && f.ends == 1);

	/* The selector and configured address must share one NVRAM generation. */
	{
		char address_value[64] = {0};

		init_fake(&f, "dhcp6");
		type = -1;
		assert(read_service_option(
			&f, "lan_addr6", &type, address_value,
			sizeof(address_value)) == 0);
		assert(type == 2 && strcmp(address_value, "2001:db8::1/64") == 0);
		assert(f.begins == 1 && f.reads == 2 && f.ends == 1);
		assert(f.generation == 1 && !f.active);
	}
}

static void
test_disabled_service_skips_dependent_option_read(void)
{
	struct fake_nvram f;
	char option_value[16] = "stale";
	int type = -1;

	init_fake(&f, NULL);
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == 0);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 1 && f.ends == 1);

	/* Disabled IPv6 does not fetch a stale address from another generation. */
	{
		char address_value[64] = "stale";

		init_fake(&f, NULL);
		type = -1;
		assert(read_service_option(
			&f, "lan_addr6", &type, address_value,
			sizeof(address_value)) == 0);
		assert(type == 0 && address_value[0] == '\0');
		assert(f.begins == 1 && f.reads == 1 && f.ends == 1);
	}

	init_fake(&f, "unknown");
	option_value[0] = 'x';
	type = -1;
	assert(read_service_option(
		&f, "ip6_lan_dhcp", &type, option_value,
		sizeof(option_value)) == 0);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 1 && f.ends == 1);
}

static void
test_option_snapshot_failures_clear_outputs_and_close_transaction(void)
{
	struct fake_nvram f;
	char option_value[16] = "stale";
	int type = 99;

	/* Selector read errors must not be mistaken for disabled IPv6. */
	init_fake(&f, "dhcp6");
	f.fail_key = "ip6_service";
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == EIO);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 1 && f.ends == 1 && !f.active);

	init_fake(&f, "dhcp6");
	f.fail_key = "ip6_lan_radv";
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == EIO);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 2 && f.ends == 1 && !f.active);

	/* Preserve the primary option-read error if transaction close also fails. */
	init_fake(&f, "dhcp6");
	f.fail_key = "ip6_lan_radv";
	f.end_errno = EBUSY;
	option_value[0] = 'x';
	type = 99;
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == EIO);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 2 && f.ends == 1 && !f.active);

	init_fake(&f, "dhcp6");
	f.end_errno = EBUSY;
	option_value[0] = 'x';
	type = 99;
	assert(read_service_option(
		&f, "ip6_lan_dhcp", &type, option_value,
		sizeof(option_value)) == EBUSY);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 2 && f.ends == 1 && !f.active);

	init_fake(&f, "dhcp6");
	f.begin_errno = EACCES;
	option_value[0] = 'x';
	type = 99;
	assert(read_service_option(
		&f, "ip6_lan_radv", &type, option_value,
		sizeof(option_value)) == EACCES);
	assert(type == 0 && option_value[0] == '\0');
	assert(f.begins == 1 && f.reads == 0 && f.ends == 0 && !f.active);
}

static void
test_host_address_text_validation_rejects_malformed_or_injectable_values(void)
{
	const char *invalid[] = {
		"not-an-ipv6-address",
		"/64",
		"2001:db8::1/",
		"2001:db8::1/129",
		"2001:db8::1/4294967296",
		"2001:db8::1/4294967360",
		"2001:db8::1/999999999999999999999999999999999999",
		"2001:db8::1/64/extra",
		"2001:db8::1/64\\n192.0.2.9 bad.example",
		"2001:db8::1\n192.0.2.9 bad.example",
		"2001:db8::1 with-space"
	};
	size_t i;

	assert(lan6_host_address_text_status("2001:db8::1/64") == 0);
	assert(lan6_host_address_text_status("2001:db8::1") == 0);
	assert(lan6_host_address_text_status("::ffff:192.0.2.1/128") == 0);
	assert(lan6_host_address_text_status("2001:db8::1/00000000000000000000000000000064") == 0);
	assert(lan6_host_address_text_status("") == 0);
	assert(lan6_host_address_text_status(NULL) == EINVAL);

	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
		assert(lan6_host_address_text_status(invalid[i]) != 0);
}

static void
test_host_address_and_service_type_publish_atomically(void)
{
	char host_address[64] = "stale";
	int ipv6_type = 99;

	assert(lan6_host_address_snapshot_publish_status(
		       0, 2, 0, "2001:db8::1/64", host_address,
		       sizeof(host_address), &ipv6_type) == 0);
	assert(ipv6_type == 2);
	assert(strcmp(host_address, "2001:db8::1") == 0);

	/* A short output buffer must not publish only the enabled selector. */
	strcpy(host_address, "stale");
	ipv6_type = 99;
	assert(lan6_host_address_snapshot_publish_status(
		       0, 2, 0, "2001:db8::1/64", host_address,
		       4, &ipv6_type) == ENAMETOOLONG);
	assert(ipv6_type == 0);
	assert(host_address[0] == '\0');

	/* A failed NVRAM snapshot likewise leaves the pair disabled and empty. */
	strcpy(host_address, "stale");
	ipv6_type = 99;
	assert(lan6_host_address_snapshot_publish_status(
		       EACCES, 2, 0, "2001:db8::1/64", host_address,
		       sizeof(host_address), &ipv6_type) == EACCES);
	assert(ipv6_type == 0);
	assert(host_address[0] == '\0');

	/* Invalid stored values never publish an enabled host address. */
	strcpy(host_address, "stale");
	ipv6_type = 99;
	assert(lan6_host_address_snapshot_publish_status(
		       0, 2, 0, "2001:db8::1\n192.0.2.9 bad.example",
		       host_address, sizeof(host_address), &ipv6_type) == EINVAL);
	assert(ipv6_type == 0 && host_address[0] == '\0');

	/* Enabled service without a derived address remains a valid empty result. */
	ipv6_type = 99;
	assert(lan6_host_address_snapshot_publish_status(
		       0, 2, 0, "", host_address,
		       sizeof(host_address), &ipv6_type) == 0);
	assert(ipv6_type == 2 && host_address[0] == '\0');

	/* Disabled IPv6 never exposes a stale address. */
	strcpy(host_address, "stale");
	ipv6_type = 99;
	assert(lan6_host_address_snapshot_publish_status(
		       0, 0, 0, "2001:db8::1/64", host_address,
		       sizeof(host_address), &ipv6_type) == 0);
	assert(ipv6_type == 0 && host_address[0] == '\0');
}

int
main(void)
{
	test_service_and_dynamic_config_share_generation();
	test_service_selector_and_dependent_options_share_one_generation();
	test_disabled_service_skips_dependent_option_read();
	test_option_snapshot_failures_clear_outputs_and_close_transaction();
	test_static_tunnel_and_excluded_modes_keep_dependency_rules();
	test_missing_and_unknown_service_fall_back_to_disabled();
	test_transaction_failure_never_publishes_partial_values();
	test_host_address_text_validation_rejects_malformed_or_injectable_values();
	test_host_address_and_service_type_publish_atomically();
	puts("LAN IPv6 service/config generation snapshot regression: PASS");
	return 0;
}
