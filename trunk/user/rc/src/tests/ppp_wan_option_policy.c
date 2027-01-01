#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "ppp_wan_option_policy.h"

#define MAX_READS 12
struct fake_reader {
	int fail_at, failure_status, calls;
	const char *names[MAX_READS];
	int values[MAX_READS];
};
static int fake_read(void *context,const char *name,int *value)
{
	struct fake_reader *f=(struct fake_reader *)context;
	int i;
	assert(f && name && value);
	i=f->calls++;
	assert(i<MAX_READS);
	f->names[i]=name;
	if(i==f->fail_at) return f->failure_status;
	*value=f->values[i];
	return 0;
}
static void test_pppoe_options(void)
{
	static const char *const names[]={"ppp_auth","pppoe_mtu","pppoe_mru","pppoe_idletime","pppoe_demand","pppoe_txonly_x","dnsenable_x","ppp_lcp","ppp_alcp"};
	struct fake_reader f; struct ppp_wan_option_values v; unsigned int i;
	memset(&f,0,sizeof(f)); f.fail_at=-1;
	for(i=0;i<9;i++) f.values[i]=(int)i+1;
	assert(ppp_wan_option_values_read(1,0,0,fake_read,&f,&v)==0);
	assert(f.calls==9);
	for(i=0;i<9;i++) assert(strcmp(f.names[i],names[i])==0);
	assert(v.auth_type==1 && v.mtu==2 && v.mru==3);
	assert(v.pppoe_idletime==4 && v.pppoe_demand==5 && v.pppoe_txonly_x==6);
	assert(v.dnsenable_x==7 && v.lcp_echo==8 && v.adaptive_lcp==9);
	assert(v.mppe_mode==0);
}
static void test_pptp_and_l2tp_options(void)
{
	static const char *const pptp[]={"ppp_auth","pptp_mtu","pptp_mru","dnsenable_x","ppp_mppe","ppp_lcp","ppp_alcp"};
	static const char *const l2tp[]={"ppp_auth","l2tp_mtu","l2tp_mru","dnsenable_x","ppp_mppe","ppp_lcp","ppp_alcp"};
	struct fake_reader f; struct ppp_wan_option_values v; unsigned int i;
	memset(&f,0,sizeof(f)); f.fail_at=-1;
	for(i=0;i<7;i++) f.values[i]=(int)i+10;
	assert(ppp_wan_option_values_read(0,1,0,fake_read,&f,&v)==0 && f.calls==7);
	for(i=0;i<7;i++) assert(strcmp(f.names[i],pptp[i])==0);
	assert(v.auth_type==10 && v.mtu==11 && v.mru==12);
	assert(v.dnsenable_x==13 && v.mppe_mode==14 && v.lcp_echo==15 && v.adaptive_lcp==16);
	memset(&f,0,sizeof(f)); f.fail_at=-1;
	for(i=0;i<7;i++) f.values[i]=(int)i+20;
	assert(ppp_wan_option_values_read(0,0,1,fake_read,&f,&v)==0 && f.calls==7);
	for(i=0;i<7;i++) assert(strcmp(f.names[i],l2tp[i])==0);
	assert(v.auth_type==20 && v.mtu==21 && v.mru==22);
	assert(v.dnsenable_x==23 && v.mppe_mode==24 && v.lcp_echo==25 && v.adaptive_lcp==26);
}
static void test_missing_values_keep_zero_defaults(void)
{
	struct fake_reader f; struct ppp_wan_option_values v;
	memset(&f,0,sizeof(f)); f.fail_at=-1;
	assert(ppp_wan_option_values_read(1,0,0,fake_read,&f,&v)==0);
	assert(f.calls==9);
	assert(v.auth_type==0 && v.mtu==0 && v.mru==0);
	assert(v.pppoe_idletime==0 && v.pppoe_demand==0 && v.pppoe_txonly_x==0);
	assert(v.dnsenable_x==0 && v.mppe_mode==0 && v.lcp_echo==0 && v.adaptive_lcp==0);
}
static void test_failures_stop_and_clear_snapshot(void)
{
	struct fake_reader f; struct ppp_wan_option_values v; int fail_at;
	for(fail_at=0;fail_at<9;fail_at++) {
		memset(&f,0,sizeof(f)); f.fail_at=fail_at; f.failure_status=EACCES;
		memset(&v,0x5a,sizeof(v));
		assert(ppp_wan_option_values_read(1,0,0,fake_read,&f,&v)==EACCES);
		assert(f.calls==fail_at+1);
		assert(v.auth_type==0 && v.mtu==0 && v.mru==0);
		assert(v.pppoe_idletime==0 && v.pppoe_demand==0 && v.pppoe_txonly_x==0);
		assert(v.dnsenable_x==0 && v.mppe_mode==0 && v.lcp_echo==0 && v.adaptive_lcp==0);
	}
}
static void test_invalid_arguments_fail_closed(void)
{
	struct fake_reader f; struct ppp_wan_option_values v;
	memset(&f,0,sizeof(f));
	assert(ppp_wan_option_values_read(0,0,0,fake_read,&f,&v)==EINVAL);
	assert(ppp_wan_option_values_read(1,1,0,fake_read,&f,&v)==EINVAL);
	assert(ppp_wan_option_values_read(1,0,0,NULL,&f,&v)==EINVAL);
	assert(ppp_wan_option_values_read(1,0,0,fake_read,&f,NULL)==EINVAL);
	assert(f.calls==0);
}
#define MAX_TEXT_READS 10
struct fake_text_reader {
	int fail_at, failure_status, calls;
	const char *names[MAX_TEXT_READS];
	const char *values[MAX_TEXT_READS];
};

static int
fake_read_text(void *context, const char *name, char *value, size_t value_size)
{
	struct fake_text_reader *fake = (struct fake_text_reader *)context;
	int index;
	size_t length;

	assert(fake && name && value && value_size > 0);
	index = fake->calls++;
	assert(index < MAX_TEXT_READS);
	fake->names[index] = name;
	if (index == fake->fail_at)
		return fake->failure_status;
	if (!fake->values[index])
		fake->values[index] = "";
	length = strlen(fake->values[index]);
	if (length >= value_size)
		return ENAMETOOLONG;
	memcpy(value, fake->values[index], length + 1);
	return 0;
}

static void
test_pppoe_string_snapshot_reads_only_pppoe_fields(void)
{
	static const char *const names[] = {
		"pppoe_username", "pppoe_passwd", "ifname", "pppoe_ac",
		"pppoe_service", "ppp_pppd"
	};
	static const char *const inputs[] = {
		"alice", "secret", "eth0", "access-node", "fiber", "debug"
	};
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;
	int i;

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	for (i = 0; i < 6; ++i)
		fake.values[i] = inputs[i];
	assert(ppp_wan_option_text_values_read(1, 0, fake_read_text, &fake, &values) == 0);
	assert(fake.calls == 6);
	for (i = 0; i < 6; ++i)
		assert(strcmp(fake.names[i], names[i]) == 0);
	assert(strcmp(values.username, "alice") == 0);
	assert(strcmp(values.password, "secret") == 0);
	assert(strcmp(values.interface_name, "eth0") == 0);
	assert(values.peer[0] == '\0');
	assert(strcmp(values.access_concentrator, "access-node") == 0);
	assert(strcmp(values.service, "fiber") == 0);
	assert(strcmp(values.user_options, "debug") == 0);
}

static void
test_empty_peer_uses_checked_management_gateway_fallback(void)
{
	static const char *const names[] = {
		"pppoe_username", "pppoe_passwd", "ppp_peer", "man_gateway", "ppp_pppd"
	};
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;
	int i;

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	fake.values[0] = "alice";
	fake.values[1] = "secret";
	fake.values[2] = "";
	fake.values[3] = "gateway.example";
	fake.values[4] = "";
	assert(ppp_wan_option_text_values_read(0, 1, fake_read_text, &fake, &values) == 0);
	assert(fake.calls == 5);
	for (i = 0; i < 5; ++i)
		assert(strcmp(fake.names[i], names[i]) == 0);
	assert(strcmp(values.peer, "gateway.example") == 0);
	assert(values.access_concentrator[0] == '\0');
	assert(values.service[0] == '\0');
}

static void
test_l2tp_string_snapshot_skips_inactive_peer_and_pppoe_fields(void)
{
	static const char *const names[] = {
		"pppoe_username", "pppoe_passwd", "ppp_pppd"
	};
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;
	int i;

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	fake.values[0] = "l2tp-user";
	fake.values[1] = "l2tp-password";
	fake.values[2] = "debug";
	assert(ppp_wan_option_text_values_read(0, 0, fake_read_text, &fake, &values) == 0);
	assert(fake.calls == 3);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.names[i], names[i]) == 0);
	assert(strcmp(values.username, "l2tp-user") == 0);
	assert(strcmp(values.password, "l2tp-password") == 0);
	assert(values.peer[0] == '\0');
	assert(values.interface_name[0] == '\0');
	assert(values.access_concentrator[0] == '\0');
	assert(values.service[0] == '\0');
	assert(strcmp(values.user_options, "debug") == 0);
}

static void
test_text_backend_failure_discards_partial_values(void)
{
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;
	int failure;

	for (failure = 0; failure < 6; ++failure) {
		memset(&fake, 0, sizeof(fake));
		fake.fail_at = failure;
		fake.failure_status = EACCES;
		fake.values[0] = "alice";
		fake.values[1] = "secret";
		fake.values[2] = "eth0";
		fake.values[3] = "ac";
		fake.values[4] = "service";
		fake.values[5] = "extra";
		memset(&values, 0x5a, sizeof(values));
		assert(ppp_wan_option_text_values_read(1, 0, fake_read_text, &fake, &values) == EACCES);
		assert(fake.calls == failure + 1);
		assert(values.username[0] == '\0' && values.password[0] == '\0');
		assert(values.interface_name[0] == '\0');
		assert(values.peer[0] == '\0' && values.access_concentrator[0] == '\0');
		assert(values.service[0] == '\0' && values.user_options[0] == '\0');
	}
}

static void
test_empty_text_defaults_and_oversize_failure(void)
{
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;
	char oversized[300];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(ppp_wan_option_text_values_read(1, 0, fake_read_text, &fake, &values) == 0);
	assert(fake.calls == 6);
	assert(values.username[0] == '\0' && values.password[0] == '\0');
	assert(values.interface_name[0] == '\0');
	assert(values.peer[0] == '\0' && values.access_concentrator[0] == '\0');
	assert(values.service[0] == '\0' && values.user_options[0] == '\0');

	memset(oversized, 'x', sizeof(oversized) - 1);
	oversized[sizeof(oversized) - 1] = '\0';
	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	fake.values[0] = oversized;
	assert(ppp_wan_option_text_values_read(0, 1, fake_read_text, &fake, &values) == ENAMETOOLONG);
	assert(fake.calls == 1 && values.username[0] == '\0');
}

static void
test_text_snapshot_rejects_invalid_protocol_flags(void)
{
	struct fake_text_reader fake;
	struct ppp_wan_option_text_values values;

	memset(&fake, 0, sizeof(fake));
	assert(ppp_wan_option_text_values_read(1, 1, fake_read_text,
					       &fake, &values) == EINVAL);
	assert(ppp_wan_option_text_values_read(2, 0, fake_read_text,
					       &fake, &values) == EINVAL);
	assert(ppp_wan_option_text_values_read(0, 2, fake_read_text,
					       &fake, &values) == EINVAL);
	assert(ppp_wan_option_text_values_read(1, 0, NULL,
					       &fake, &values) == EINVAL);
	assert(ppp_wan_option_text_values_read(1, 0, fake_read_text,
					       &fake, NULL) == EINVAL);
	assert(fake.calls == 0);
}


static void
test_launch_unit_status_reports_invalid_index(void)
{
	assert(ppp_wan_launch_unit_status(0) == 0);
	assert(ppp_wan_launch_unit_status(1) == 0);
	assert(ppp_wan_launch_unit_status(-1) == EINVAL);
	assert(ppp_wan_launch_unit_status(-2) == EINVAL);
}

static void
test_launch_mode_exact_nvram_match_compatibility(void)
{
	struct ppp_wan_launch_mode mode;

	assert(ppp_wan_launch_mode_resolve(0, "1", "1", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 1 && mode.use_rpl2tp == 1);
	assert(ppp_wan_launch_mode_resolve(0, "1", "0", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 1 && mode.use_rpl2tp == 0);
	assert(ppp_wan_launch_mode_resolve(0, "0", "1", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 1);
	assert(ppp_wan_launch_mode_resolve(0, "", "", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
	assert(ppp_wan_launch_mode_resolve(0, "01", "true", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
	assert(ppp_wan_launch_mode_resolve(0, " 1", "1 ", 1, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
}

static void
test_launch_mode_protocol_and_build_gates(void)
{
	struct ppp_wan_launch_mode mode;

	assert(ppp_wan_launch_mode_resolve(0, "1", NULL, 1, 0, &mode) == 0);
	assert(mode.multiwan_enabled == 1 && mode.use_rpl2tp == 0);
	assert(ppp_wan_launch_mode_resolve(0, "0", NULL, 0, 1, &mode) == 0);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
	assert(ppp_wan_launch_mode_resolve(0, "1", "1", 1, 0, &mode) == 0);
	assert(mode.multiwan_enabled == 1 && mode.use_rpl2tp == 0);
}

static void
test_launch_mode_snapshot_errors_fail_closed(void)
{
	struct ppp_wan_launch_mode mode;

	memset(&mode, 0x5a, sizeof(mode));
	assert(ppp_wan_launch_mode_resolve(EACCES, "1", "1", 1, 1, &mode) == EACCES);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
	memset(&mode, 0x5a, sizeof(mode));
	assert(ppp_wan_launch_mode_resolve(-1, "1", "1", 1, 1, &mode) == EIO);
	assert(mode.multiwan_enabled == 0 && mode.use_rpl2tp == 0);
}

static void
test_launch_mode_invalid_arguments_fail_closed(void)
{
	struct ppp_wan_launch_mode mode;

	assert(ppp_wan_launch_mode_resolve(0, NULL, NULL, 0, 0, &mode) == EINVAL);
	assert(ppp_wan_launch_mode_resolve(0, "1", NULL, 1, 1, &mode) == EINVAL);
	assert(ppp_wan_launch_mode_resolve(0, "1", "1", 2, 1, &mode) == EINVAL);
	assert(ppp_wan_launch_mode_resolve(0, "1", "1", 1, 2, &mode) == EINVAL);
	assert(ppp_wan_launch_mode_resolve(0, "1", "1", 1, 1, NULL) == EINVAL);
}

static void
test_ipv6cp_option_requires_checked_configuration(void)
{
	int enabled = 1;

	/* Disabled and tunneled IPv6 do not consult ip6_wan_if. */
	assert(ppp_wan_ipv6cp_option_resolve(0, -1, EACCES, 0, &enabled) == 0);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 1, EACCES, 0, &enabled) == 0);
	assert(enabled == 0);

	/* Native IPv6 enables IPv6CP only when the WAN interface is PPP. */
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, 0, 1, &enabled) == 0);
	assert(enabled == 1);
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, 0, 0, &enabled) == 0);
	assert(enabled == 0);

	/* Failed or malformed service/interface reads must not create an option. */
	enabled = 1;
	assert(ppp_wan_ipv6cp_option_resolve(EACCES, 0, 0, 1, &enabled) == EACCES);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(-1, 0, 0, 1, &enabled) == EIO);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, EACCES, 1, &enabled) == EACCES);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, -1, 1, &enabled) == EIO);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 2, 0, 1, &enabled) == EINVAL);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, 0, 2, &enabled) == EINVAL);
	assert(enabled == 0);
	assert(ppp_wan_ipv6cp_option_resolve(0, 0, 0, 1, 0) == EINVAL);
}

static void
test_ipv6cp_option_name_enforces_checked_policy(void)
{
	assert(strcmp(ppp_wan_ipv6cp_option_name(1), "+ipv6") == 0);
	assert(strcmp(ppp_wan_ipv6cp_option_name(0), "noipv6") == 0);
	assert(ppp_wan_ipv6cp_option_name(-1) == NULL);
	assert(ppp_wan_ipv6cp_option_name(2) == NULL);
}

#define SNAPSHOT_INT_READS 9
#define SNAPSHOT_TEXT_READS 8
struct fake_joint_snapshot {
	const char *int_names[SNAPSHOT_INT_READS];
	int backing_int[SNAPSHOT_INT_READS];
	int captured_int[SNAPSHOT_INT_READS];
	const char *text_names[SNAPSHOT_TEXT_READS];
	char backing_text[SNAPSHOT_TEXT_READS][32];
	char captured_text[SNAPSHOT_TEXT_READS][32];
	int begin_status, int_fail_at, int_failure_status;
	int text_fail_at, text_failure_status, end_status;
	int mutate_after_first_int, begin_calls, int_calls, text_calls, end_calls, locked;
};

static void
fake_joint_snapshot_init(struct fake_joint_snapshot *fake)
{
	static const char *const int_names[SNAPSHOT_INT_READS] = {
		"ppp_auth", "pppoe_mtu", "pppoe_mru", "pppoe_idletime",
		"pppoe_demand", "pppoe_txonly_x", "dnsenable_x", "ppp_lcp", "ppp_alcp"
	};
	static const char *const text_names[SNAPSHOT_TEXT_READS] = {
		"proto", "ifname", "pppoe_username", "pppoe_passwd",
		"ifname", "pppoe_ac", "pppoe_service", "ppp_pppd"
	};
	static const char *const text_values[SNAPSHOT_TEXT_READS] = {
		"pppoe", "eth0", "old-user", "old-secret",
		"eth0", "old-ac", "old-service", "old-options"
	};
	unsigned int i;

	memset(fake, 0, sizeof(*fake));
	fake->int_fail_at = -1;
	fake->text_fail_at = -1;
	fake->int_failure_status = EACCES;
	fake->text_failure_status = ENODATA;
	for (i = 0; i < SNAPSHOT_INT_READS; ++i) {
		fake->int_names[i] = int_names[i];
		fake->backing_int[i] = (int)i + 1;
	}
	for (i = 0; i < SNAPSHOT_TEXT_READS; ++i) {
		fake->text_names[i] = text_names[i];
		snprintf(fake->backing_text[i], sizeof(fake->backing_text[i]),
			 "%s", text_values[i]);
	}
}

static int
fake_joint_snapshot_begin(void *context)
{
	struct fake_joint_snapshot *fake = context;
	unsigned int i;

	++fake->begin_calls;
	if (fake->begin_status != 0)
		return fake->begin_status;
	for (i = 0; i < SNAPSHOT_INT_READS; ++i)
		fake->captured_int[i] = fake->backing_int[i];
	for (i = 0; i < SNAPSHOT_TEXT_READS; ++i)
		snprintf(fake->captured_text[i], sizeof(fake->captured_text[i]),
			 "%s", fake->backing_text[i]);
	fake->locked = 1;
	return 0;
}

static int
fake_joint_snapshot_read_int(void *context, const char *name, int *value)
{
	struct fake_joint_snapshot *fake = context;
	unsigned int i;

	assert(fake->locked && name && value);
	i = (unsigned int)fake->int_calls++;
	assert(i < SNAPSHOT_INT_READS && strcmp(name, fake->int_names[i]) == 0);
	if ((int)i == fake->int_fail_at)
		return fake->int_failure_status;
	*value = fake->captured_int[i];
	if (fake->mutate_after_first_int && i == 0) {
		fake->backing_int[0] = 99;
		snprintf(fake->backing_text[2], sizeof(fake->backing_text[2]),
			 "%s", "new-user");
		snprintf(fake->backing_text[1], sizeof(fake->backing_text[1]),
			 "%s", "eth1");
	}
	return 0;
}

static int
fake_joint_snapshot_read_text(void *context, const char *name,
			      char *value, size_t value_size)
{
	struct fake_joint_snapshot *fake = context;
	unsigned int i;
	size_t length;

	assert(fake->locked && name && value && value_size > 0);
	i = (unsigned int)fake->text_calls++;
	assert(i < SNAPSHOT_TEXT_READS && strcmp(name, fake->text_names[i]) == 0);
	if ((int)i == fake->text_fail_at)
		return fake->text_failure_status;
	length = strlen(fake->captured_text[i]);
	if (length >= value_size)
		return ENAMETOOLONG;
	memcpy(value, fake->captured_text[i], length + 1);
	return 0;
}

static int
fake_joint_snapshot_end(void *context)
{
	struct fake_joint_snapshot *fake = context;

	++fake->end_calls;
	fake->locked = 0;
	return fake->end_status;
}

static void
test_joint_snapshot_keeps_integer_and_text_options_in_one_generation(void)
{
	struct fake_joint_snapshot fake;
	struct ppp_wan_option_values option_values;
	struct ppp_wan_option_text_values text_values;

	fake_joint_snapshot_init(&fake);
	fake.mutate_after_first_int = 1;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.locked);
	assert(fake.int_calls == SNAPSHOT_INT_READS);
	assert(fake.text_calls == SNAPSHOT_TEXT_READS);
	assert(option_values.auth_type == 1 && option_values.mtu == 2);
	assert(strcmp(text_values.username, "old-user") == 0);
	assert(strcmp(text_values.password, "old-secret") == 0);
	assert(strcmp(text_values.interface_name, "eth0") == 0);
	assert(fake.backing_int[0] == 99);
	assert(strcmp(fake.backing_text[2], "new-user") == 0);
	assert(strcmp(fake.backing_text[1], "eth1") == 0);
}

static void
test_joint_snapshot_read_and_close_failures_clear_both_groups(void)
{
	struct fake_joint_snapshot fake;
	struct ppp_wan_option_values option_values;
	struct ppp_wan_option_text_values text_values;

	fake_joint_snapshot_init(&fake);
	memset(&option_values, 0x5a, sizeof(option_values));
	memset(&text_values, 0x5a, sizeof(text_values));
	fake.int_fail_at = 2;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == EACCES);
	assert(fake.end_calls == 1 && !fake.locked && fake.text_calls == 2);
	assert(option_values.auth_type == 0 && option_values.mtu == 0);
	assert(text_values.username[0] == '\0');

	fake_joint_snapshot_init(&fake);
	fake.text_fail_at = 3;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == ENODATA);
	assert(fake.end_calls == 1 && !fake.locked);
	assert(fake.int_calls == SNAPSHOT_INT_READS && fake.text_calls == 4);
	assert(option_values.auth_type == 0 && text_values.username[0] == '\0');

	fake_joint_snapshot_init(&fake);
	fake.text_fail_at = 4;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == ENODATA);
	assert(fake.end_calls == 1 && !fake.locked);
	assert(fake.int_calls == SNAPSHOT_INT_READS && fake.text_calls == 5);
	assert(option_values.auth_type == 0 && text_values.username[0] == '\0');
	assert(text_values.interface_name[0] == '\0');

	fake_joint_snapshot_init(&fake);
	fake.end_status = EBUSY;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == EBUSY);
	assert(fake.end_calls == 1 && !fake.locked);
	assert(option_values.auth_type == 0 && text_values.username[0] == '\0');
	assert(text_values.interface_name[0] == '\0');
}

static void
test_joint_snapshot_rejects_changed_startup_identity(void)
{
	struct fake_joint_snapshot fake;
	struct ppp_wan_option_values option_values, zero_options;
	struct ppp_wan_option_text_values text_values, zero_text_values;

	memset(&zero_options, 0, sizeof(zero_options));
	memset(&zero_text_values, 0, sizeof(zero_text_values));
	fake_joint_snapshot_init(&fake);
	strcpy(fake.backing_text[0], "pptp");
	memset(&option_values, 0x5a, sizeof(option_values));
	memset(&text_values, 0x5a, sizeof(text_values));
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin,
		fake_joint_snapshot_read_int, fake_joint_snapshot_read_text,
		fake_joint_snapshot_end, &fake, &option_values, &text_values) == EAGAIN);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.locked);
	assert(fake.text_calls == 2 && fake.int_calls == 0);
	assert(memcmp(&option_values, &zero_options, sizeof(option_values)) == 0);
	assert(memcmp(&text_values, &zero_text_values, sizeof(text_values)) == 0);

	fake_joint_snapshot_init(&fake);
	strcpy(fake.backing_text[1], "eth1");
	memset(&option_values, 0x5a, sizeof(option_values));
	memset(&text_values, 0x5a, sizeof(text_values));
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin,
		fake_joint_snapshot_read_int, fake_joint_snapshot_read_text,
		fake_joint_snapshot_end, &fake, &option_values, &text_values) == EAGAIN);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.locked);
	assert(fake.text_calls == 2 && fake.int_calls == 0);
	assert(memcmp(&option_values, &zero_options, sizeof(option_values)) == 0);
	assert(memcmp(&text_values, &zero_text_values, sizeof(text_values)) == 0);
	assert(ppp_wan_option_startup_identity_status(
		1, 0, 0, "pppoe", "eth0", "eth0") == 0);
	assert(ppp_wan_option_startup_identity_status(
		1, 0, 0, "pptp", "eth0", "eth0") == EAGAIN);
	assert(ppp_wan_option_startup_identity_status(
		1, 0, 0, "pppoe", "eth1", "eth0") == EAGAIN);
}

static void
test_joint_snapshot_begin_failure_and_invalid_mode_do_not_read(void)
{
	struct fake_joint_snapshot fake;
	struct ppp_wan_option_values option_values;
	struct ppp_wan_option_text_values text_values;

	fake_joint_snapshot_init(&fake);
	fake.begin_status = ENOLCK;
	assert(ppp_wan_option_config_snapshot_read(
		1, 0, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == ENOLCK);
	assert(fake.begin_calls == 1 && fake.end_calls == 0);
	assert(fake.int_calls == 0 && fake.text_calls == 0);

	fake_joint_snapshot_init(&fake);
	assert(ppp_wan_option_config_snapshot_read(
		1, 1, 0, "eth0", fake_joint_snapshot_begin, fake_joint_snapshot_read_int,
		fake_joint_snapshot_read_text, fake_joint_snapshot_end, &fake,
		&option_values, &text_values) == EINVAL);
	assert(fake.begin_calls == 0 && fake.end_calls == 0);
	assert(fake.int_calls == 0 && fake.text_calls == 0);
	assert(option_values.auth_type == 0 && text_values.username[0] == '\0');
}

int main(void)
{
	test_pppoe_options();
	test_pptp_and_l2tp_options();
	test_missing_values_keep_zero_defaults();
	test_failures_stop_and_clear_snapshot();
	test_invalid_arguments_fail_closed();
	test_pppoe_string_snapshot_reads_only_pppoe_fields();
	test_l2tp_string_snapshot_skips_inactive_peer_and_pppoe_fields();
	test_empty_peer_uses_checked_management_gateway_fallback();
	test_text_backend_failure_discards_partial_values();
	test_empty_text_defaults_and_oversize_failure();
	test_text_snapshot_rejects_invalid_protocol_flags();
	test_launch_unit_status_reports_invalid_index();
	test_launch_mode_exact_nvram_match_compatibility();
	test_launch_mode_protocol_and_build_gates();
	test_launch_mode_snapshot_errors_fail_closed();
	test_launch_mode_invalid_arguments_fail_closed();
	test_ipv6cp_option_requires_checked_configuration();
	test_ipv6cp_option_name_enforces_checked_policy();
	test_joint_snapshot_keeps_integer_and_text_options_in_one_generation();
	test_joint_snapshot_read_and_close_failures_clear_both_groups();
	test_joint_snapshot_rejects_changed_startup_identity();
	test_joint_snapshot_begin_failure_and_invalid_mode_do_not_read();
	puts("PPP WAN option checked-read preflight regression: PASS");
	return 0;
}
