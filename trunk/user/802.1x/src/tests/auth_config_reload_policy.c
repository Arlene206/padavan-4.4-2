#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "auth_config_reload_policy.h"

struct fake_reload {
	void *active_config;
	void *candidate_config;
	char events[32];
	size_t event_count;
	int init_status[2];
	int init_errno[2];
	unsigned int init_calls;
	void *freed_configs[2];
	unsigned int free_count;
};

static void
record_event(struct fake_reload *fake, char event)
{
	assert(fake->event_count + 1 < sizeof(fake->events));
	fake->events[fake->event_count++] = event;
	fake->events[fake->event_count] = '\0';
}

static void
fake_clear_radius(void *context)
{
	record_event((struct fake_reload *)context, 'C');
}

static void
fake_free_stations(void *context)
{
	record_event((struct fake_reload *)context, 'S');
}

static void
fake_set_config(void *context, void *config)
{
	struct fake_reload *fake = (struct fake_reload *)context;

	fake->active_config = config;
	record_event(fake, config == fake->candidate_config ? 'N' : 'O');
}

static int
fake_init_radius(void *context)
{
	struct fake_reload *fake = (struct fake_reload *)context;
	unsigned int call = fake->init_calls++;

	record_event(fake, 'I');
	assert(call < 2U);
	errno = fake->init_errno[call];
	return fake->init_status[call];
}

static void
fake_free_config(void *context, void *config)
{
	struct fake_reload *fake = (struct fake_reload *)context;

	assert(fake->free_count < 2U);
	fake->freed_configs[fake->free_count++] = config;
	record_event(fake, 'F');
}

static const struct auth_config_reload_ops fake_ops = {
	fake_clear_radius,
	fake_free_stations,
	fake_set_config,
	fake_init_radius,
	fake_free_config
};

static int previous_config;
static int candidate_config;

static void
fake_init(struct fake_reload *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->active_config = &previous_config;
	fake->candidate_config = &candidate_config;
}

static void
test_candidate_configuration_replaces_previous_only_after_ready(void)
{
	struct fake_reload fake;
	int candidate_error = -1;
	int restore_error = -1;
	int status;

	fake_init(&fake);
	fake.init_status[0] = 0;
	status = auth_config_reload_with_rollback(
		&previous_config, &candidate_config, &fake_ops, &fake,
		&candidate_error, &restore_error);
	assert(status == AUTH_CONFIG_RELOAD_CANDIDATE_ACTIVE);
	assert(fake.active_config == &candidate_config);
	assert(strcmp(fake.events, "CSNIF") == 0);
	assert(fake.init_calls == 1U);
	assert(fake.free_count == 1U);
	assert(fake.freed_configs[0] == &previous_config);
	assert(candidate_error == 0 && restore_error == 0);
}

static void
test_candidate_failure_restores_previous_configuration(void)
{
	struct fake_reload fake;
	int candidate_error = 0;
	int restore_error = 0;
	int status;

	fake_init(&fake);
	fake.init_status[0] = -1;
	fake.init_errno[0] = EADDRNOTAVAIL;
	fake.init_status[1] = 0;
	status = auth_config_reload_with_rollback(
		&previous_config, &candidate_config, &fake_ops, &fake,
		&candidate_error, &restore_error);
	assert(status == AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED);
	assert(fake.active_config == &previous_config);
	assert(strcmp(fake.events, "CSNICOIF") == 0);
	assert(fake.init_calls == 2U);
	assert(fake.free_count == 1U);
	assert(fake.freed_configs[0] == &candidate_config);
	assert(candidate_error == EADDRNOTAVAIL);
	assert(restore_error == 0);
	assert(errno == EADDRNOTAVAIL);
}

static void
test_failed_previous_restore_leaves_old_config_owned_and_reports_both_errors(void)
{
	struct fake_reload fake;
	int candidate_error = 0;
	int restore_error = 0;
	int status;

	fake_init(&fake);
	fake.init_status[0] = -1;
	fake.init_errno[0] = ENOMEM;
	fake.init_status[1] = -1;
	fake.init_errno[1] = EIO;
	status = auth_config_reload_with_rollback(
		&previous_config, &candidate_config, &fake_ops, &fake,
		&candidate_error, &restore_error);
	assert(status == AUTH_CONFIG_RELOAD_ROLLBACK_FAILED);
	assert(fake.active_config == &previous_config);
	assert(strcmp(fake.events, "CSNICOICF") == 0);
	assert(fake.init_calls == 2U);
	assert(fake.free_count == 1U);
	assert(fake.freed_configs[0] == &candidate_config);
	assert(candidate_error == ENOMEM);
	assert(restore_error == EIO);
	assert(errno == ENOMEM);
}

static void
test_invalid_reload_is_rejected_without_mutating_active_config(void)
{
	struct fake_reload fake;
	int status;

	fake_init(&fake);
	errno = 0;
	status = auth_config_reload_with_rollback(
		&previous_config, &previous_config, &fake_ops, &fake, NULL, NULL);
	assert(status == AUTH_CONFIG_RELOAD_INVALID);
	assert(errno == EINVAL);
	assert(fake.active_config == &previous_config);
	assert(fake.event_count == 0U);
	assert(fake.init_calls == 0U);
}

int
main(void)
{
	test_candidate_configuration_replaces_previous_only_after_ready();
	test_candidate_failure_restores_previous_configuration();
	test_failed_previous_restore_leaves_old_config_owned_and_reports_both_errors();
	test_invalid_reload_is_rejected_without_mutating_active_config();
	puts("802.1x transactional RADIUS configuration reload regression: PASS");
	return 0;
}
