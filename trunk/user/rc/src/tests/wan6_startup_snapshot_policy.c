#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "wan6_startup_snapshot_policy.h"

enum { V6_DISABLED, V6_STATIC, V6_DHCP6, V6_6IN4, V6_6TO4, V6_6RD };
struct entry { const char *name; const char *value; };
static const struct entry p6rd[] = {
	{"ip6_service","6rd"},{"wan1_ipaddr","198.51.100.10"},
	{"wan1_gateway","198.51.100.1"},{"wan1_addr6","2001:db8:1234::/32"},
	{"wan0_6rd_size","24"},{"wan0_6rd_relay","192.0.2.1"},
	{"ip6_sit_mtu","1480"},{"ip6_sit_ttl","65"},
	{"ip6_dns1","2001:db8::53"},{"ip6_dns2","2001:db8::54"},{"ip6_dns3",""}
};
static const struct entry pstatic[] = {
	{"ip6_service","static"},{"wan1_addr6","2001:db8:200::1/64"},
	{"wan1_gate6","2001:db8:200::fe"},
	{"ip6_dns1","2001:db8:200::53"},{"ip6_dns2","2001:db8:200::54"},{"ip6_dns3",""}
};
static const struct entry pdhcp[] = {
	{"ip6_service","dhcp6"},{"ip6_wan_dhcp","0"},
	{"ip6_dns_auto","1"},{"ip6_lan_auto","0"},{"wan_hwaddr","001122334455"},
	{"ip6_wan_priv","1"}
};
static const struct entry pdhcp_invalid[] = {
	{"ip6_service","dhcp6"},{"ip6_wan_dhcp","2"},
	{"ip6_dns_auto","1"},{"ip6_lan_auto","0"},{"ip6_wan_priv","1"}
};
static const struct entry pdhcp_missing[] = {
	{"ip6_service","dhcp6"},{"ip6_wan_dhcp","0"},{"ip6_wan_priv","1"}
};
static const struct entry p6in4[] = {
	{"ip6_service","6in4"},{"wan1_ipaddr","198.51.100.20"},
	{"wan1_gateway","198.51.100.1"},{"wan1_addr6","2001:db8:20::/32"},
	{"ip6_6in4_remote","192.0.2.20"},{"wan0_gate6","2001:db8:20::1"},
	{"ip6_sit_mtu","1472"},{"ip6_sit_ttl","66"}
};
static const struct entry p6to4[] = {
	{"ip6_service","6to4"},{"wan1_ipaddr","198.51.100.30"},
	{"wan1_gateway","198.51.100.1"},{"ip6_6to4_relay","192.0.2.30"},
	{"ip6_sit_mtu","1480"},{"ip6_sit_ttl","67"}
};
static const struct entry p6rd_flag[] = {
	{"ip6_service","6rd"},{"ip6_6rd_dhcp","0"}
};
static const struct entry pdhcp_dns_flag[] = {
	{"ip6_service","dhcp6"},{"ip6_dns_auto","0"},
	{"ip6_dns1","2001:db8:400::53"},{"ip6_dns2","2001:db8:400::54"},{"ip6_dns3",""}
};
static const struct entry pdhcp_dns_flag_noncanonical[] = {
	{"ip6_service","dhcp6"},{"ip6_wan_dhcp","0"},
	{"ip6_dns_auto","00"},{"ip6_lan_auto","1"},{"wan_hwaddr","00aabbccddee"},
	{"ip6_wan_priv","1"},
	{"ip6_dns1","2001:db8:400::53"},{"ip6_dns2","2001:db8:400::54"},{"ip6_dns3",""}
};
static const struct entry pdisabled[] = {{"ip6_service","unknown"}};

struct fake {
	int active, locked, open, begins, ends, gets, outside;
	int flip, next, fail_end;
	const char *fail_key;
	int fail_errno;
};
static void
profile(struct fake *f, const struct entry **items, unsigned int *count)
{
	switch(f->locked) {
	case 0: *items=p6rd; *count=sizeof(p6rd)/sizeof(p6rd[0]); break;
	case 1: *items=pstatic; *count=sizeof(pstatic)/sizeof(pstatic[0]); break;
	case 2: *items=pdhcp; *count=sizeof(pdhcp)/sizeof(pdhcp[0]); break;
	case 3: *items=p6in4; *count=sizeof(p6in4)/sizeof(p6in4[0]); break;
	case 4: *items=p6to4; *count=sizeof(p6to4)/sizeof(p6to4[0]); break;
	case 6: *items=pdhcp_invalid; *count=sizeof(pdhcp_invalid)/sizeof(pdhcp_invalid[0]); break;
	case 7: *items=pdhcp_missing; *count=sizeof(pdhcp_missing)/sizeof(pdhcp_missing[0]); break;
	case 8: *items=p6rd_flag; *count=sizeof(p6rd_flag)/sizeof(p6rd_flag[0]); break;
	case 9: *items=pdhcp_dns_flag; *count=sizeof(pdhcp_dns_flag)/sizeof(pdhcp_dns_flag[0]); break;
	case 10: *items=pdhcp_dns_flag_noncanonical; *count=sizeof(pdhcp_dns_flag_noncanonical)/sizeof(pdhcp_dns_flag_noncanonical[0]); break;
	default: *items=pdisabled; *count=sizeof(pdisabled)/sizeof(pdisabled[0]); break;
	}
}
static int
begin(void *ctx)
{
	struct fake *f=(struct fake *)ctx;
	if(!f||f->open){errno=EBUSY;return -1;}
	f->open=1;f->locked=f->active;++f->begins;return 0;
}
static int
get(void *ctx,const char *name,char **value)
{
	struct fake *f=(struct fake *)ctx;
	const struct entry *items;unsigned int count,i;
	if(!f||!name||!value||!f->open){if(f)++f->outside;errno=EBUSY;return -1;}
	++f->gets;
	if(f->flip&&f->gets==1)f->active=f->next;
	if(f->fail_key&&strcmp(name,f->fail_key)==0){errno=f->fail_errno;return -1;}
	profile(f,&items,&count);
	for(i=0;i<count;++i)if(strcmp(name,items[i].name)==0){*value=(char *)items[i].value;return 1;}
	*value=NULL;return 0;
}
static int
end(void *ctx)
{
	struct fake *f=(struct fake *)ctx;
	if(!f||!f->open){errno=EINVAL;return -1;}
	f->open=0;++f->ends;
	if(f->fail_end){errno=EIO;return -1;}
	return 0;
}
static int
read_dhcp_startup_values(struct fake *f,
			 struct wan6_dhcp_startup_values *snapshot)
{
	int api_result, saved_errno, status, end_status;

	memset(snapshot, 0, sizeof(*snapshot));
	errno = 0;
	api_result = begin(f);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = wan6_dhcp_startup_values_read_with(get, f, snapshot);
	errno = 0;
	api_result = end(f);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

static int
read_snapshot(struct fake *f,struct wan6_startup_snapshot *s)
{
	static const char *const names[]={"static","dhcp6","6in4","6to4","6rd"};
	return wan6_startup_snapshot_read_with(
		1,names,5,V6_DISABLED,V6_STATIC,V6_STATIC,V6_DHCP6,
		V6_6IN4,V6_6TO4,V6_6RD,begin,get,end,f,s);
}
static int
read_service_flag_snapshot(struct fake *f, int flag_service_type,
			   const char *flag_name,
			   struct wan6_service_flag_snapshot *snapshot)
{
	static const char *const names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	return wan6_service_flag_snapshot_read_with(
		names, sizeof(names) / sizeof(names[0]),
		V6_DISABLED, V6_STATIC, flag_service_type,
		flag_name, "0", begin, get, end, f, snapshot);
}

static void
test_service_flag_snapshot_keeps_mode_and_flag_from_one_generation(void)
{
	struct fake f;
	struct wan6_service_flag_snapshot snapshot;

	memset(&f, 0, sizeof(f));
	f.active = 8;
	f.flip = 1;
	f.next = 1;
	assert(read_service_flag_snapshot(
		&f, V6_6RD, "ip6_6rd_dhcp", &snapshot) == 0);
	assert(f.active == 1 && f.locked == 8);
	assert(f.begins == 1 && f.ends == 1 && f.gets == 2 && f.outside == 0);
	assert(snapshot.ipv6_type == V6_6RD && snapshot.flag_matches == 1);

	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.flip = 1;
	f.next = 1;
	assert(read_service_flag_snapshot(
		&f, V6_DHCP6, "ip6_dns_auto", &snapshot) == 0);
	assert(f.active == 1 && f.locked == 9);
	assert(f.begins == 1 && f.ends == 1 && f.gets == 2 && f.outside == 0);
	assert(snapshot.ipv6_type == V6_DHCP6 && snapshot.flag_matches == 1);

	memset(&f, 0, sizeof(f));
	f.active = 1;
	assert(read_service_flag_snapshot(
		&f, V6_DHCP6, "ip6_dns_auto", &snapshot) == 0);
	assert(f.gets == 1 && f.ends == 1);
	assert(snapshot.ipv6_type == V6_STATIC && snapshot.flag_matches == 0);

	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.fail_key = "ip6_dns_auto";
	f.fail_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_service_flag_snapshot(
		&f, V6_DHCP6, "ip6_dns_auto", &snapshot) == EACCES);
	assert(f.ends == 1 && snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.flag_matches == 0);

	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.fail_end = 1;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_service_flag_snapshot(
		&f, V6_DHCP6, "ip6_dns_auto", &snapshot) == EIO);
	assert(f.ends == 1 && snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.flag_matches == 0);
}

static void
test_6rd_snapshot_is_coherent_across_generation_change(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=0;f.flip=1;f.next=1;
	assert(read_snapshot(&f,&s)==0);
	assert(f.active==1&&f.begins==1&&f.ends==1&&f.gets==11&&f.outside==0);
	assert(s.ipv6_type==V6_6RD);
	assert(strcmp(s.wan_addr4,"198.51.100.10")==0);
	assert(strcmp(s.wan_gate4,"198.51.100.1")==0);
	assert(strcmp(s.wan_addr6,"2001:db8:1234::/32")==0);
	assert(s.sixrd_size4==24&&strcmp(s.sit_relay,"192.0.2.1")==0);
	assert(s.sit_mtu==1480&&s.sit_ttl==65);
	assert(s.dns_static==1&&strcmp(s.dns_servers[0],"2001:db8::53")==0);
	assert(strcmp(s.dns_servers[1],"2001:db8::54")==0&&s.dns_servers[2][0]=='\0');
}
static void
test_native_static_address_pair_is_snapshotted_atomically(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=1;
	assert(read_snapshot(&f,&s)==0);
	assert(f.begins==1&&f.ends==1&&f.gets==6&&f.outside==0);
	assert(s.ipv6_type==V6_STATIC);
	assert(strcmp(s.wan_addr6,"2001:db8:200::1/64")==0);
	assert(strcmp(s.wan_gate6,"2001:db8:200::fe")==0);
	assert(s.dns_static==1&&strcmp(s.dns_servers[0],"2001:db8:200::53")==0);
	assert(strcmp(s.dns_servers[1],"2001:db8:200::54")==0);
	memset(&f,0,sizeof(f));f.active=1;f.fail_key="ip6_dns2";f.fail_errno=EACCES;
	memset(&s,0x5a,sizeof(s));
	assert(read_snapshot(&f,&s)==EACCES&&f.ends==1);
	assert(s.ipv6_type==V6_DISABLED&&s.wan_addr6[0]=='\0'&&s.wan_gate6[0]=='\0');
	assert(s.dns_static==0&&s.dns_servers[0][0]=='\0');
}
static void
test_dhcp_flags_share_service_transaction(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=2;f.flip=1;f.next=1;
	assert(read_snapshot(&f,&s)==0&&f.gets==6);
	assert(s.ipv6_type==V6_DHCP6&&s.allow_ra&&s.wan_priv_enabled&&s.privacy_enabled);
	assert(s.wan_dhcp_enabled==0&&s.dns6_auto==1&&s.lan6_auto==0);
	assert(strcmp(s.wan_hwaddr,"001122334455")==0);
	assert(s.dns_static==0&&s.dns_servers[0][0]=='\0');
	assert(f.begins==1&&f.ends==1&&f.outside==0);

	memset(&f,0,sizeof(f));f.active=7;
	assert(read_snapshot(&f,&s)==0);
	assert(s.dns6_auto==0&&s.lan6_auto==0);

	memset(&f,0,sizeof(f));f.active=2;f.fail_key="ip6_dns_auto";f.fail_errno=EACCES;
	memset(&s,0x5a,sizeof(s));
	assert(read_snapshot(&f,&s)==EACCES&&f.ends==1);
	assert(s.ipv6_type==V6_DISABLED&&s.dns6_auto==0&&s.lan6_auto==0);

	memset(&f,0,sizeof(f));f.active=6;
	memset(&s,0x5a,sizeof(s));
	assert(read_snapshot(&f,&s)==EINVAL&&f.ends==1);
	assert(s.ipv6_type==V6_DISABLED&&s.wan_dhcp_enabled==0);
	assert(s.dns6_auto==0&&s.lan6_auto==0);
}
static void
test_exported_startup_reader_keeps_flags_and_mac_in_one_generation(void)
{
	struct fake f;
	struct wan6_dhcp_startup_values snapshot;

	memset(&f, 0, sizeof(f));
	f.active = 2;
	f.flip = 1;
	f.next = 1;
	assert(read_dhcp_startup_values(&f, &snapshot) == 0);
	assert(f.active == 1 && f.locked == 2);
	assert(f.begins == 1 && f.ends == 1 && f.gets == 4 && f.outside == 0);
	assert(snapshot.wan_dhcp_enabled == 0);
	assert(snapshot.dns6_auto == 1 && snapshot.lan6_auto == 0);
	assert(snapshot.dns_auto_is_manual == 0);
	assert(strcmp(snapshot.wan_hwaddr, "001122334455") == 0);
}

static void
test_exported_startup_reader_invalidates_failed_mac_read(void)
{
	struct fake f;
	struct wan6_dhcp_startup_values snapshot;

	memset(&f, 0, sizeof(f));
	f.active = 2;
	f.fail_key = "wan_hwaddr";
	f.fail_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_dhcp_startup_values(&f, &snapshot) == EACCES);
	assert(f.begins == 1 && f.ends == 1 && !f.open);
	assert(snapshot.wan_dhcp_enabled == 0 && snapshot.dns6_auto == 0);
	assert(snapshot.lan6_auto == 0 && snapshot.dns_auto_is_manual == 0);
	assert(snapshot.wan_hwaddr[0] == '\0');
}

static void
test_exported_startup_reader_preserves_exact_dns_mode_and_skips_unused_mac(void)
{
	struct fake f;
	struct wan6_dhcp_startup_values snapshot;

	memset(&f, 0, sizeof(f));
	f.active = 10;
	assert(read_dhcp_startup_values(&f, &snapshot) == 0);
	assert(f.gets == 4);
	assert(snapshot.dns6_auto == 0 && snapshot.lan6_auto == 1);
	assert(snapshot.dns_auto_is_manual == 0);
	assert(strcmp(snapshot.wan_hwaddr, "00aabbccddee") == 0);

	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.fail_key = "wan_hwaddr";
	f.fail_errno = EACCES;
	assert(read_dhcp_startup_values(&f, &snapshot) == 0);
	assert(f.gets == 3 && snapshot.wan_hwaddr[0] == '\0');
	assert(snapshot.dns_auto_is_manual == 1);
}

static void
test_dhcp_identity_uses_the_same_startup_generation(void)
{
	struct fake f;
	struct wan6_startup_snapshot s;

	memset(&f, 0, sizeof(f));
	f.active = 2;
	f.flip = 1;
	f.next = 1;
	assert(read_snapshot(&f, &s) == 0);
	assert(f.active == 1 && f.locked == 2);
	assert(f.begins == 1 && f.ends == 1 && f.outside == 0);
	assert(strcmp(s.wan_hwaddr, "001122334455") == 0);
}

static void
test_dhcp_identity_read_failure_invalidates_startup(void)
{
	struct fake f;
	struct wan6_startup_snapshot s;

	memset(&f, 0, sizeof(f));
	f.active = 2;
	f.fail_key = "wan_hwaddr";
	f.fail_errno = EACCES;
	memset(&s, 0x5a, sizeof(s));
	assert(read_snapshot(&f, &s) == EACCES);
	assert(f.ends == 1 && !f.open);
	assert(s.ipv6_type == V6_DISABLED);
	assert(s.wan_hwaddr[0] == '\0');
	assert(s.wan_dhcp_enabled == 0 && s.dns6_auto == 0 && s.lan6_auto == 0);
}

static void
test_sit_relay_settings_are_snapshotted(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=3;
	assert(read_snapshot(&f,&s)==0&&s.ipv6_type==V6_6IN4);
	assert(strcmp(s.sit_remote,"192.0.2.20")==0);
	assert(strcmp(s.wan_gate6,"2001:db8:20::1")==0);
	assert(s.sit_mtu==1472&&s.sit_ttl==66);
	memset(&f,0,sizeof(f));f.active=4;
	assert(read_snapshot(&f,&s)==0&&s.ipv6_type==V6_6TO4);
	assert(strcmp(s.sit_relay,"192.0.2.30")==0);
}
static void
test_dhcp_manual_dns_is_snapshotted_with_the_service_selector(void)
{
	struct fake f;
	struct wan6_startup_snapshot s;

	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.flip = 1;
	f.next = 2;
	assert(read_snapshot(&f, &s) == 0);
	assert(f.active == 2 && f.locked == 9);
	assert(f.begins == 1 && f.ends == 1 && f.gets == 8 && f.outside == 0);
	assert(s.ipv6_type == V6_DHCP6 && s.dns6_auto == 0);
	assert(s.dns_static == 1);
	assert(strcmp(s.dns_servers[0], "2001:db8:400::53") == 0);
	assert(strcmp(s.dns_servers[1], "2001:db8:400::54") == 0);

	memset(&f, 0, sizeof(f));
	f.active = 10;
	assert(read_snapshot(&f, &s) == 0);
	assert(f.gets == 6);
	assert(s.dns6_auto == 0 && s.dns_static == 0);
	assert(strcmp(s.wan_hwaddr, "00aabbccddee") == 0);
	assert(s.dns_servers[0][0] == '\0');

	/* No client work means the hardware identity need not be read. */
	memset(&f, 0, sizeof(f));
	f.active = 9;
	f.fail_key = "wan_hwaddr";
	f.fail_errno = EACCES;
	assert(read_snapshot(&f, &s) == 0);
	assert(f.gets == 8 && s.wan_hwaddr[0] == '\0');
}

static void
test_disabled_mode_reads_no_address_fields(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=5;
	assert(read_snapshot(&f,&s)==0&&f.gets==1);
	assert(s.ipv6_type==V6_DISABLED);
}
static void
test_read_or_close_failure_invalidates_every_field(void)
{
	struct fake f;struct wan6_startup_snapshot s;
	memset(&f,0,sizeof(f));f.active=0;f.fail_key="wan1_addr6";f.fail_errno=EACCES;
	memset(&s,0x5a,sizeof(s));
	assert(read_snapshot(&f,&s)==EACCES&&f.ends==1);
	assert(s.ipv6_type==V6_DISABLED&&s.wan_addr4[0]=='\0'&&s.sit_relay[0]=='\0');
	memset(&f,0,sizeof(f));f.active=1;f.fail_end=1;
	memset(&s,0x5a,sizeof(s));
	assert(read_snapshot(&f,&s)==EIO&&f.ends==1);
	assert(s.ipv6_type==V6_DISABLED&&s.wan_addr6[0]=='\0'&&s.wan_gate6[0]=='\0');
	assert(s.dns_static==0&&s.dns_servers[0][0]=='\0');
}
int
main(void)
{
	test_service_flag_snapshot_keeps_mode_and_flag_from_one_generation();
	test_6rd_snapshot_is_coherent_across_generation_change();
	test_native_static_address_pair_is_snapshotted_atomically();
	test_dhcp_flags_share_service_transaction();
	test_exported_startup_reader_keeps_flags_and_mac_in_one_generation();
	test_exported_startup_reader_invalidates_failed_mac_read();
	test_exported_startup_reader_preserves_exact_dns_mode_and_skips_unused_mac();
	test_dhcp_identity_uses_the_same_startup_generation();
	test_dhcp_identity_read_failure_invalidates_startup();
	test_dhcp_manual_dns_is_snapshotted_with_the_service_selector();
	test_sit_relay_settings_are_snapshotted();
	test_disabled_mode_reads_no_address_fields();
	test_read_or_close_failure_invalidates_every_field();
	puts("WAN IPv6 transactional startup snapshot regression: PASS");
	return 0;
}
