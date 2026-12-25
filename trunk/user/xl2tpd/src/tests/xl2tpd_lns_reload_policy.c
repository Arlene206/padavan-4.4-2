#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xl2tpd_lns_reload_policy.h"

static void
test_identical_configuration_ignores_runtime_state(void)
{
	struct lns left, right;
	struct iprange left_acl, right_acl;

	memset(&left, 0, sizeof(left));
	memset(&right, 0, sizeof(right));
	memset(&left_acl, 0, sizeof(left_acl));
	memset(&right_acl, 0, sizeof(right_acl));
	left.tun_rws = right.tun_rws = 16;
	left.authself = right.authself = 1;
	left.assign_ip = right.assign_ip = 1;
	left.active = 1;
	right.active = 0;
	left.next = &right;
	right.next = NULL;
	left_acl.start = right_acl.start = 0x0a000001U;
	left_acl.end = right_acl.end = 0x0a0000feU;
	left_acl.sense = right_acl.sense = SENSE_ALLOW;
	left.lacs = &left_acl;
	right.lacs = &right_acl;

	assert(xl2tpd_lns_config_equal(&left, &right));
	assert(xl2tpd_lns_config_equal(NULL, NULL));
	assert(!xl2tpd_lns_config_equal(&left, NULL));
}

static void
test_configuration_changes_are_detected(void)
{
	struct lns left, right;
	struct iprange left_range, right_range;

	memset(&left, 0, sizeof(left));
	memset(&right, 0, sizeof(right));
	left.tun_rws = right.tun_rws = 16;
	assert(xl2tpd_lns_config_equal(&left, &right));

	right.tun_rws++;
	assert(!xl2tpd_lns_config_equal(&left, &right));
	right.tun_rws--;
	strcpy(right.pppoptfile, "/etc/ppp/options.l2tp");
	assert(!xl2tpd_lns_config_equal(&left, &right));
	memset(right.pppoptfile, 0, sizeof(right.pppoptfile));

	memset(&left_range, 0, sizeof(left_range));
	memset(&right_range, 0, sizeof(right_range));
	left_range.start = right_range.start = 0x0a000001U;
	left_range.end = right_range.end = 0x0a0000feU;
	left_range.sense = right_range.sense = SENSE_ALLOW;
	left.range = &left_range;
	right.range = &right_range;
	assert(xl2tpd_lns_config_equal(&left, &right));
	right_range.end--;
	assert(!xl2tpd_lns_config_equal(&left, &right));
}

static void
free_retired(struct xl2tpd_lns_retired_config **retired)
{
	struct xl2tpd_lns_retired_config *entry;

	while (retired && *retired) {
		entry = *retired;
		*retired = entry->next;
		free(entry);
	}
}

static void
test_publish_retires_old_config_until_daemon_exit(void)
{
	struct lns first, second;
	struct lns *active = &first;
	struct xl2tpd_lns_retired_config *retired = NULL;

	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	first.tun_rws = 11;
	first.active = 1;
	assert(xl2tpd_lns_reload_publish(&active, &retired, &second) == 0);
	assert(active == &second);
	assert(retired != NULL && retired->config == &first);
	assert(first.tun_rws == 11 && first.active == 1);
	assert(xl2tpd_lns_reload_publish(&active, &retired, &second) == 0);
	assert(active == &second && retired->config == &first);
	free_retired(&retired);
	assert(retired == NULL);
}

static void
test_removing_default_preserves_existing_session_config(void)
{
	struct lns previous;
	struct lns *active = &previous;
	struct xl2tpd_lns_retired_config *retired = NULL;

	memset(&previous, 0, sizeof(previous));
	previous.tun_rws = 7;
	assert(xl2tpd_lns_reload_publish(&active, &retired, NULL) == 0);
	assert(active == NULL);
	assert(retired != NULL && retired->config == &previous);
	assert(previous.tun_rws == 7);
	free_retired(&retired);
}

static void
test_invalid_publish_arguments_fail_closed(void)
{
	struct lns candidate;
	struct lns *active = NULL;
	struct xl2tpd_lns_retired_config *retired = NULL;

	memset(&candidate, 0, sizeof(candidate));
	errno = 0;
	assert(xl2tpd_lns_reload_publish(NULL, &retired, &candidate) == EINVAL);
	assert(errno == EINVAL);
	errno = 0;
	assert(xl2tpd_lns_reload_publish(&active, NULL, &candidate) == EINVAL);
	assert(errno == EINVAL && active == NULL);
}

int
main(void)
{
	test_publish_retires_old_config_until_daemon_exit();
	test_removing_default_preserves_existing_session_config();
	test_invalid_publish_arguments_fail_closed();
	test_identical_configuration_ignores_runtime_state();
	test_configuration_changes_are_detected();
	puts("xl2tpd live default-LNS reload lifetime regression: PASS");
	return 0;
}
