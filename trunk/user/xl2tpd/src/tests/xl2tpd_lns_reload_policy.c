#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "xl2tpd_lns_reload_policy.h"

struct lns {
	unsigned int generation;
};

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
	struct lns first = { 1U };
	struct lns second = { 2U };
	struct lns *active = &first;
	struct xl2tpd_lns_retired_config *retired = NULL;

	assert(xl2tpd_lns_reload_publish(&active, &retired, &second) == 0);
	assert(active == &second);
	assert(retired != NULL && retired->config == &first);
	assert(first.generation == 1U);
	assert(xl2tpd_lns_reload_publish(&active, &retired, &second) == 0);
	assert(active == &second && retired->config == &first);
	free_retired(&retired);
	assert(retired == NULL);
}

static void
test_removing_default_preserves_existing_session_config(void)
{
	struct lns previous = { 7U };
	struct lns *active = &previous;
	struct xl2tpd_lns_retired_config *retired = NULL;

	assert(xl2tpd_lns_reload_publish(&active, &retired, NULL) == 0);
	assert(active == NULL);
	assert(retired != NULL && retired->config == &previous);
	assert(previous.generation == 7U);
	free_retired(&retired);
}

static void
test_invalid_publish_arguments_fail_closed(void)
{
	struct lns candidate = { 9U };
	struct lns *active = NULL;
	struct xl2tpd_lns_retired_config *retired = NULL;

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
	puts("xl2tpd live default-LNS reload lifetime regression: PASS");
	return 0;
}
