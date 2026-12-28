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

int
main(void)
{
	test_service_and_dynamic_config_share_generation();
	test_static_tunnel_and_excluded_modes_keep_dependency_rules();
	test_missing_and_unknown_service_fall_back_to_disabled();
	test_transaction_failure_never_publishes_partial_values();
	puts("LAN IPv6 service/config generation snapshot regression: PASS");
	return 0;
}
