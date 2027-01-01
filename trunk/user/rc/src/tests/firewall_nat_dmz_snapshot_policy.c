#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_nat_dmz_snapshot_policy.h"

struct generation { const char *nat; const char *dmz; };
struct fake_nvram {
	struct generation values[2];
	int active, active_generation, current_generation;
	int begin_calls, end_calls, read_calls, fail_read_at;
	int begin_errno, end_errno, read_errno;
	char names[2][32];
};

static int fake_begin(void *opaque)
{
	struct fake_nvram *f = opaque;
	++f->begin_calls;
	if (f->begin_errno) { errno = f->begin_errno; return -1; }
	assert(!f->active);
	f->active = 1;
	f->active_generation = f->current_generation;
	return 0;
}
static int fake_get(void *opaque, const char *name, char **value)
{
	struct fake_nvram *f = opaque;
	struct generation *g;
	const char *stored = NULL;
	int index = f->read_calls++;
	assert(f->active && index < 2);
	g = &f->values[f->active_generation];
	snprintf(f->names[index], sizeof(f->names[index]), "%s", name);
	if (index == f->fail_read_at) {
		*value = NULL;
		errno = f->read_errno ? f->read_errno : EIO;
		return -1;
	}
	if (!strcmp(name, "wan_nat_x")) stored = g->nat;
	else if (!strcmp(name, "dmz_ip")) stored = g->dmz;
	else assert(0 && "unexpected NVRAM key");
	if (index == 0) f->current_generation = 1;
	if (!stored) { *value = NULL; return 0; }
	*value = (char *)stored;
	return 1;
}
static int fake_end(void *opaque)
{
	struct fake_nvram *f = opaque;
	++f->end_calls;
	assert(f->active);
	f->active = 0;
	if (f->end_errno) { errno = f->end_errno; return -1; }
	return 0;
}
static void init_fake(struct fake_nvram *f)
{
	memset(f, 0, sizeof(*f));
	f->fail_read_at = -1;
	f->values[0].nat = "1";
	f->values[0].dmz = "192.0.2.10";
	f->values[1].nat = "0";
	f->values[1].dmz = "203.0.113.20";
}
static int read_snapshot(struct fake_nvram *f, struct firewall_nat_dmz_snapshot *s)
{
	return firewall_nat_dmz_snapshot_read(fake_begin, fake_get, fake_end, f, s);
}

static void test_same_generation(void)
{
	struct fake_nvram f;
	struct firewall_nat_dmz_snapshot s;
	init_fake(&f);
	assert(read_snapshot(&f, &s) == 0);
	assert(f.begin_calls == 1 && f.end_calls == 1 && f.read_calls == 2 && !f.active);
	assert(!strcmp(f.names[0], "wan_nat_x") && !strcmp(f.names[1], "dmz_ip"));
	assert(s.nat_enabled == 1 && !strcmp(s.dmz_ip, "192.0.2.10"));
}
static void test_disabled_or_missing_nat_skips_dmz(void)
{
	struct fake_nvram f;
	struct firewall_nat_dmz_snapshot s;
	init_fake(&f); f.values[0].nat = "0";
	assert(read_snapshot(&f, &s) == 0 && f.read_calls == 1 && f.end_calls == 1);
	assert(s.nat_enabled == 0 && !s.dmz_ip[0]);
	init_fake(&f); f.values[0].nat = NULL;
	assert(read_snapshot(&f, &s) == 0 && f.read_calls == 1 && f.end_calls == 1);
	assert(s.nat_enabled == 0 && !s.dmz_ip[0]);
}
static void test_missing_or_oversized_dmz_is_empty(void)
{
	struct fake_nvram f;
	struct firewall_nat_dmz_snapshot s;
	init_fake(&f); f.values[0].dmz = NULL;
	assert(read_snapshot(&f, &s) == 0 && s.nat_enabled == 1 && !s.dmz_ip[0]);
	init_fake(&f); f.values[0].dmz = "192.0.2.100-extra";
	assert(read_snapshot(&f, &s) == 0 && s.nat_enabled == 1 && !s.dmz_ip[0]);
}
static void test_read_failures_close_and_discard(void)
{
	int i;
	for (i = 0; i < 2; ++i) {
		struct fake_nvram f;
		struct firewall_nat_dmz_snapshot s;
		init_fake(&f); f.fail_read_at = i; f.read_errno = EACCES;
		memset(&s, 0x5a, sizeof(s));
		assert(read_snapshot(&f, &s) == EACCES);
		assert(f.end_calls == 1 && !f.active && s.nat_enabled == 0 && !s.dmz_ip[0]);
	}
}
static void test_begin_end_failures(void)
{
	struct fake_nvram f;
	struct firewall_nat_dmz_snapshot s;
	init_fake(&f); f.begin_errno = EBUSY; memset(&s, 0x5a, sizeof(s));
	assert(read_snapshot(&f, &s) == EBUSY && f.read_calls == 0 && f.end_calls == 0);
	assert(s.nat_enabled == 0 && !s.dmz_ip[0]);
	init_fake(&f); f.end_errno = EIO; memset(&s, 0x5a, sizeof(s));
	assert(read_snapshot(&f, &s) == EIO && f.read_calls == 2 && f.end_calls == 1);
	assert(s.nat_enabled == 0 && !s.dmz_ip[0]);
}
static void test_invalid_arguments(void)
{
	struct fake_nvram f;
	struct firewall_nat_dmz_snapshot s;
	init_fake(&f);
	assert(firewall_nat_dmz_snapshot_read(NULL, fake_get, fake_end, &f, &s) == EINVAL);
	assert(!f.begin_calls);
	assert(firewall_nat_dmz_snapshot_read(fake_begin, fake_get, fake_end, &f, NULL) == EINVAL);
	assert(!f.begin_calls);
}
int main(void)
{
	test_same_generation();
	test_disabled_or_missing_nat_skips_dmz();
	test_missing_or_oversized_dmz_is_empty();
	test_read_failures_close_and_discard();
	test_begin_end_failures();
	test_invalid_arguments();
	puts("Firewall NAT/DMZ NVRAM snapshot: PASS");
	return 0;
}
