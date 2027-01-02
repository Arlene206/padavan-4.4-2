#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wireless_guest_isolation_policy.h"
#include "wireless_radio_policy.h"


typedef struct {
	int begin_result;
	int begin_errno;
	int end_result;
	int end_errno;
	int read_result[3];
	int read_errno[3];
	const char *value[3];
	const char *read_name[3];
	unsigned int begin_calls;
	unsigned int end_calls;
	unsigned int read_calls;
	int locked;
} guest_snapshot_mock_t;

static int
guest_snapshot_mock_begin(void *context)
{
	guest_snapshot_mock_t *mock = (guest_snapshot_mock_t *)context;

	assert(mock != NULL);
	mock->begin_calls++;
	if (mock->begin_result != 0) {
		errno = mock->begin_errno;
		return mock->begin_result;
	}
	mock->locked = 1;
	return 0;
}

static int
guest_snapshot_mock_get(void *context, const char *name, char **value)
{
	static const char *const expected_names[] = {
		"wan_route_x", "wl_guest_lan_isolate", "rt_guest_lan_isolate"
	};
	guest_snapshot_mock_t *mock = (guest_snapshot_mock_t *)context;
	unsigned int index;

	assert(mock != NULL);
	assert(mock->locked);
	assert(name != NULL);
	assert(value != NULL);
	index = mock->read_calls;
	assert(index < 3);
	assert(strcmp(name, expected_names[index]) == 0);
	mock->read_name[index] = name;
	mock->read_calls++;
	*value = mock->read_result[index] == 1 ?
		(char *)mock->value[index] : NULL;
	if (mock->read_result[index] < 0)
		errno = mock->read_errno[index];
	return mock->read_result[index];
}

static int
guest_snapshot_mock_end(void *context)
{
	guest_snapshot_mock_t *mock = (guest_snapshot_mock_t *)context;

	assert(mock != NULL);
	assert(mock->locked);
	mock->locked = 0;
	mock->end_calls++;
	if (mock->end_result != 0)
		errno = mock->end_errno;
	return mock->end_result;
}

static int
guest_snapshot_mock_parse_mode(int api_result, int saved_errno,
			       const char *value, int *is_ap_mode)
{
	if (!is_ap_mode)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*is_ap_mode = 0;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;
	*is_ap_mode = strcmp(value, "IP_Bridged") == 0;
	return 0;
}

static int
guest_snapshot_mock_parse_flag(int api_result, int saved_errno,
			       const char *value, int *enabled)
{
	int configured_value = 0;
	int read_status;

	if (!enabled)
		return EINVAL;
	if (api_result < 0)
		read_status = saved_errno > 0 ? saved_errno : EIO;
	else if (api_result == 0)
		read_status = value ? EIO : 0;
	else if (api_result == 1 && value)
		read_status = 0;
	else
		read_status = EIO;
	if (read_status == 0 && api_result == 1) {
		if (strcmp(value, "0") == 0)
			configured_value = 0;
		else if (strcmp(value, "1") == 0 || strcmp(value, "-1") == 0)
			configured_value = 1;
		else
			read_status = EINVAL;
	}
	return wireless_guest_isolation_nvram_flag_status(
		read_status, configured_value, enabled);
}

static int
guest_snapshot_mock_run(guest_snapshot_mock_t *mock, int *is_ap_mode,
			int *wl_isolation, int *rt_isolation)
{
	return wireless_guest_isolation_config_snapshot_status(
		guest_snapshot_mock_begin, guest_snapshot_mock_get,
		guest_snapshot_mock_end, guest_snapshot_mock_parse_mode,
		guest_snapshot_mock_parse_flag, mock, is_ap_mode,
		wl_isolation, rt_isolation);
}

static void
test_guest_isolation_snapshot_reads_one_generation(void)
{
	guest_snapshot_mock_t mock = {
		0, 0, 0, 0,
		{ 1, 1, 0 }, { 0, 0, 0 },
		{ "IP_Bridged", "-1", NULL }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	int is_ap_mode = 9, wl_isolation = 9, rt_isolation = 9;

	assert(guest_snapshot_mock_run(&mock, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == 0);
	assert(mock.begin_calls == 1);
	assert(mock.read_calls == 3);
	assert(mock.end_calls == 1);
	assert(!mock.locked);
	assert(is_ap_mode == 1);
	assert(wl_isolation == 1);
	assert(rt_isolation == 0);
	assert(strcmp(mock.read_name[0], "wan_route_x") == 0);
	assert(strcmp(mock.read_name[1], "wl_guest_lan_isolate") == 0);
	assert(strcmp(mock.read_name[2], "rt_guest_lan_isolate") == 0);
}

static void
test_guest_isolation_snapshot_releases_lock_on_read_failure(void)
{
	guest_snapshot_mock_t mock = {
		0, 0, 0, 0,
		{ 1, 1, -1 }, { 0, 0, EACCES },
		{ "IP_Routed", "1", NULL }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	guest_snapshot_mock_t read_and_close_failure = {
		0, 0, -1, EPERM,
		{ 1, 1, -1 }, { 0, 0, EACCES },
		{ "IP_Routed", "1", NULL }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	int is_ap_mode = 9, wl_isolation = 9, rt_isolation = 9;

	assert(guest_snapshot_mock_run(&mock, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == EACCES);
	assert(mock.begin_calls == 1);
	assert(mock.read_calls == 3);
	assert(mock.end_calls == 1);
	assert(!mock.locked);
	assert(is_ap_mode == 0 && wl_isolation == 0 && rt_isolation == 0);
	assert(errno == EACCES);

	/* A failing release must not mask the earlier read failure. */
	is_ap_mode = wl_isolation = rt_isolation = 9;
	assert(guest_snapshot_mock_run(&read_and_close_failure, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == EACCES);
	assert(read_and_close_failure.begin_calls == 1);
	assert(read_and_close_failure.read_calls == 3);
	assert(read_and_close_failure.end_calls == 1);
	assert(!read_and_close_failure.locked);
	assert(is_ap_mode == 0 && wl_isolation == 0 && rt_isolation == 0);
	assert(errno == EACCES);
}

static void
test_guest_isolation_snapshot_rejects_malformed_read_and_close_failure(void)
{
	guest_snapshot_mock_t malformed = {
		0, 0, 0, 0,
		{ 1, 1, 1 }, { 0, 0, 0 },
		{ "IP_Bridged", "malformed", "0" }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	guest_snapshot_mock_t close_failure = {
		0, 0, -1, EIO,
		{ 1, 1, 1 }, { 0, 0, 0 },
		{ "IP_Routed", "1", "0" }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	int is_ap_mode, wl_isolation, rt_isolation;

	assert(guest_snapshot_mock_run(&malformed, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == EINVAL);
	assert(malformed.end_calls == 1);
	assert(malformed.read_calls == 2);
	assert(is_ap_mode == 0 && wl_isolation == 0 && rt_isolation == 0);

	assert(guest_snapshot_mock_run(&close_failure, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == EIO);
	assert(close_failure.end_calls == 1);
	assert(close_failure.read_calls == 3);
	assert(is_ap_mode == 0 && wl_isolation == 0 && rt_isolation == 0);
}

static void
test_guest_isolation_snapshot_begin_failure_does_not_read_or_close(void)
{
	guest_snapshot_mock_t mock = {
		-1, EBUSY, 0, 0,
		{ 1, 1, 1 }, { 0, 0, 0 },
		{ "IP_Routed", "1", "0" }, { NULL, NULL, NULL },
		0, 0, 0, 0
	};
	int is_ap_mode = 9, wl_isolation = 9, rt_isolation = 9;

	assert(guest_snapshot_mock_run(&mock, &is_ap_mode,
				       &wl_isolation, &rt_isolation) == EBUSY);
	assert(mock.begin_calls == 1);
	assert(mock.read_calls == 0);
	assert(mock.end_calls == 0);
	assert(!mock.locked);
	assert(is_ap_mode == 0 && wl_isolation == 0 && rt_isolation == 0);
	assert(errno == EBUSY);
}


static void
test_empty_and_success_status(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	assert(wireless_guest_isolation_status_result(&status) == 0);
	wireless_guest_isolation_status_record(&status, "bridge port", 0);
	assert(status.failure_count == 0);
	assert(status.first_operation == NULL);
}

static void
test_first_failure_and_independent_later_operations(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	errno = EACCES;
	wireless_guest_isolation_status_record(&status, "5GHz bridge isolation", -1);
	errno = EPERM;
	wireless_guest_isolation_status_record(&status, "2.4GHz bridge isolation", 0);
	wireless_guest_isolation_status_record(&status, "ebtables flush", 256);
	assert(status.first_errno == EACCES);
	assert(wireless_guest_isolation_status_result(&status) == -EIO);
	assert(errno == EACCES);
	assert(status.first_status == -1);
	assert(status.failure_count == 2);
	assert(strcmp(status.first_operation, "5GHz bridge isolation") == 0);
}

static void
test_positive_system_wait_status_is_a_failure(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	errno = EACCES;
	wireless_guest_isolation_status_record(&status, "ebtables rule", 256);
	assert(status.first_errno == EIO);
	assert(wireless_guest_isolation_status_result(&status) == -EIO);
	assert(errno == EIO);
	assert(status.first_status == 256);
	assert(status.failure_count == 1);
	assert(strcmp(status.first_operation, "ebtables rule") == 0);
}

static void
test_later_failures_do_not_replace_first_error(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	errno = 0;
	wireless_guest_isolation_status_record(&status, "module load", ENODEV);
	errno = EACCES;
	wireless_guest_isolation_status_record(&status, "flush", EIO);
	wireless_guest_isolation_status_record(&status, "rule install", -1);
	assert(status.first_status == ENODEV);
	assert(status.first_errno == ENODEV);
	assert(status.failure_count == 3);
	assert(strcmp(status.first_operation, "module load") == 0);
}

static void
test_control_result_preserves_changed_boolean_only_on_success(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	assert(wireless_guest_isolation_control_result(0, &status) == 0);
	assert(wireless_guest_isolation_control_result(1, &status) == 1);

	errno = 0;
	wireless_guest_isolation_status_record(&status, "ebtables rules", 256);
	assert(wireless_guest_isolation_control_result(0, &status) == -EIO);
	assert(errno == EIO);
	assert(wireless_guest_isolation_control_result(1, &status) == -EIO);
	assert(errno == EIO);
}

typedef struct {
	int bring_down_status;
	int detach_status;
	int verify_status;
	char order[4];
	unsigned int calls;
} rollback_mock_t;

static void
rollback_mock_record(rollback_mock_t *mock, char step)
{
	assert(mock->calls < sizeof(mock->order));
	mock->order[mock->calls++] = step;
}

static int
rollback_mock_bring_down(void *context)
{
	rollback_mock_t *mock = (rollback_mock_t *)context;

	rollback_mock_record(mock, 'D');
	return mock->bring_down_status;
}

static int
rollback_mock_detach(void *context)
{
	rollback_mock_t *mock = (rollback_mock_t *)context;

	rollback_mock_record(mock, 'B');
	return mock->detach_status;
}

static int
rollback_mock_verify_down(void *context)
{
	rollback_mock_t *mock = (rollback_mock_t *)context;

	rollback_mock_record(mock, 'V');
	return mock->verify_status;
}

static void
test_fail_closed_rollback_attempts_every_step(void)
{
	static const wireless_guest_isolation_rollback_ops_t ops = {
		rollback_mock_bring_down,
		rollback_mock_detach,
		rollback_mock_verify_down
	};
	wireless_guest_isolation_status_t status;
	rollback_mock_t mock = { 0, -EBUSY, -EIO, { 0 }, 0 };

	wireless_guest_isolation_status_reset(&status);
	wireless_guest_isolation_status_record(&status,
		"guest bridge membership", -EACCES);

	assert(wireless_guest_isolation_status_rollback(&status, &ops, &mock) == -EIO);
	assert(mock.calls == 3);
	assert(memcmp(mock.order, "DBV", 3) == 0);
	assert(status.first_status == -EACCES);
	assert(strcmp(status.first_operation, "guest bridge membership") == 0);
	assert(status.failure_count == 3);
}

static void
test_fail_closed_rollback_success_and_invalid_ops(void)
{
	static const wireless_guest_isolation_rollback_ops_t ops = {
		rollback_mock_bring_down,
		rollback_mock_detach,
		rollback_mock_verify_down
	};
	wireless_guest_isolation_status_t status;
	rollback_mock_t mock = { 0, 0, 0, { 0 }, 0 };

	wireless_guest_isolation_status_reset(&status);
	assert(wireless_guest_isolation_status_rollback(&status, &ops, &mock) == 0);
	assert(mock.calls == 3);
	assert(memcmp(mock.order, "DBV", 3) == 0);
	assert(status.failure_count == 0);

	wireless_guest_isolation_status_reset(&status);
	assert(wireless_guest_isolation_status_rollback(&status, NULL, NULL) == -EIO);
	assert(status.failure_count == 1);
	assert(strcmp(status.first_operation, "validate guest AP rollback operations") == 0);
}

static void
test_unknown_guest_link_state_still_requests_down(void)
{
	assert(!wireless_guest_rollback_should_request_down(0, 0));
	assert(wireless_guest_rollback_should_request_down(0, 1));
	assert(wireless_guest_rollback_should_request_down(-EIO, 0));
	assert(wireless_guest_rollback_should_request_down(-EACCES, 1));
}

typedef struct guest_activation_snapshot_mock {
	int begin_status, radio_status, mode_status, end_status;
	int radio_value, mode_value, active;
	unsigned int begin_calls, read_calls, end_calls;
	const char *read_names[2];
	int ap_mode_status, ap_mode_value;
	unsigned int ap_mode_calls;
} guest_activation_snapshot_mock_t;

static int guest_activation_snapshot_mock_begin(void *context)
{
	guest_activation_snapshot_mock_t *m = context;
	m->begin_calls++;
	if (m->begin_status)
		return m->begin_status;
	m->active = 1;
	return 0;
}
static int
guest_activation_snapshot_mock_read(void *context, const char *name, int *value)
{
	guest_activation_snapshot_mock_t *m = context;
	unsigned int i = m->read_calls++;
	assert(m->active && i < 2);
	m->read_names[i] = name;
	if (i == 0) {
		assert(strcmp(name, "wl_radio_x") == 0 ||
		       strcmp(name, "rt_radio_x") == 0);
		if (m->radio_status)
			return m->radio_status;
		*value = m->radio_value;
	} else {
		assert(strcmp(name, "wl_mode_x") == 0 ||
		       strcmp(name, "rt_mode_x") == 0);
		if (m->mode_status)
			return m->mode_status;
		*value = m->mode_value;
	}
	return 0;
}
static int guest_activation_snapshot_mock_end(void *context)
{
	guest_activation_snapshot_mock_t *m = context;
	assert(m->active);
	m->active = 0;
	m->end_calls++;
	return m->end_status;
}
static int
guest_activation_snapshot_mock_read_ap_mode(void *context, int *is_ap_mode)
{
	guest_activation_snapshot_mock_t *m = context;

	assert(m->active && m->read_calls == 2);
	m->ap_mode_calls++;
	if (m->ap_mode_status)
		return m->ap_mode_status;
	*is_ap_mode = m->ap_mode_value;
	return 0;
}

static const wireless_guest_activation_snapshot_ops_t
guest_activation_snapshot_mock_ops = {
	guest_activation_snapshot_mock_begin,
	guest_activation_snapshot_mock_read,
	guest_activation_snapshot_mock_read_ap_mode,
	guest_activation_snapshot_mock_end
};

static void test_guest_activation_radio_and_mode_share_one_snapshot(void)
{
	guest_activation_snapshot_mock_t m = {
		0, 0, 0, 0, 2, 4, 0, 0, 0, 0, { NULL, NULL }, 0, 0, 0
	};
	int radio_on = -1, mode_x = -1;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 1, &radio_on, &mode_x) == 0);
	assert(m.begin_calls == 1 && m.end_calls == 1 && m.read_calls == 2);
	assert(!m.active && strcmp(m.read_names[0], "wl_radio_x") == 0);
	assert(strcmp(m.read_names[1], "wl_mode_x") == 0);
	assert(radio_on == 2 && mode_x == 4);
	memset(&m, 0, sizeof(m));
	m.radio_value = 1;
	m.mode_value = 2;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 0, &radio_on, &mode_x) == 0);
	assert(strcmp(m.read_names[0], "rt_radio_x") == 0);
	assert(strcmp(m.read_names[1], "rt_mode_x") == 0);
	assert(radio_on == 1 && mode_x == 2);
}

static void
test_guest_activation_ap_mode_shares_radio_generation(void)
{
	guest_activation_snapshot_mock_t m;
	int radio_on = -1, mode_x = -1, is_ap_mode = -1;

	memset(&m, 0, sizeof(m));
	m.radio_value = 1;
	m.mode_value = 2;
	m.ap_mode_value = 1;
	assert(wireless_guest_activation_snapshot_read_extended_with(
		&guest_activation_snapshot_mock_ops, &m, 0, 1,
		&radio_on, &mode_x, &is_ap_mode) == 0);
	assert(m.begin_calls == 1 && m.read_calls == 2 &&
	       m.ap_mode_calls == 1 && m.end_calls == 1 && !m.active);
	assert(strcmp(m.read_names[0], "rt_radio_x") == 0);
	assert(strcmp(m.read_names[1], "rt_mode_x") == 0);
	assert(radio_on == 1 && mode_x == 2 && is_ap_mode == 1);

	/* A wan_route_x read failure invalidates the entire activation snapshot. */
	memset(&m, 0, sizeof(m));
	m.radio_value = 1;
	m.mode_value = 4;
	m.ap_mode_status = EACCES;
	radio_on = mode_x = is_ap_mode = 9;
	assert(wireless_guest_activation_snapshot_read_extended_with(
		&guest_activation_snapshot_mock_ops, &m, 0, 1,
		&radio_on, &mode_x, &is_ap_mode) == EACCES);
	assert(m.begin_calls == 1 && m.read_calls == 2 &&
	       m.ap_mode_calls == 1 && m.end_calls == 1 && !m.active);
	assert(radio_on == 0 && mode_x == 0 && is_ap_mode == 0);

	/* Required mode snapshots reject missing output/reader callbacks. */
	assert(wireless_guest_activation_snapshot_read_extended_with(
		&guest_activation_snapshot_mock_ops, &m, 0, 1,
		&radio_on, &mode_x, NULL) == EINVAL);
	{
		wireless_guest_activation_snapshot_ops_t incomplete =
			guest_activation_snapshot_mock_ops;
		incomplete.read_ap_mode = NULL;
		assert(wireless_guest_activation_snapshot_read_extended_with(
			&incomplete, &m, 0, 1,
			&radio_on, &mode_x, &is_ap_mode) == EINVAL);
	}
}

static void test_guest_activation_snapshot_failures_discard_partial_state(void)
{
	guest_activation_snapshot_mock_t m;
	int radio_on, mode_x;
	memset(&m, 0, sizeof(m));
	m.radio_status = EACCES;
	radio_on = mode_x = 9;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 1, &radio_on, &mode_x) == EACCES);
	assert(m.begin_calls == 1 && m.read_calls == 1 && m.end_calls == 1);
	assert(!m.active && radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	m.mode_status = EBUSY;
	m.end_status = EIO;
	radio_on = mode_x = 9;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 0, &radio_on, &mode_x) == EBUSY);
	assert(m.read_calls == 2 && m.end_calls == 1);
	assert(radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	m.mode_value = 5;
	radio_on = mode_x = 9;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 0, &radio_on, &mode_x) == EINVAL);
	assert(m.end_calls == 1 && radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	m.mode_value = -1;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 0, &radio_on, &mode_x) == EINVAL);
	assert(radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	m.end_status = EACCES;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 1, &radio_on, &mode_x) == EACCES);
	assert(m.read_calls == 2 && m.end_calls == 1);
	assert(radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	m.begin_status = EBUSY;
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 1, &radio_on, &mode_x) == EBUSY);
	assert(m.read_calls == 0 && m.end_calls == 0);
	assert(radio_on == 0 && mode_x == 0);

	memset(&m, 0, sizeof(m));
	assert(wireless_guest_activation_snapshot_read_with(
		&guest_activation_snapshot_mock_ops, &m, 2, &radio_on, &mode_x) == EINVAL);
	assert(m.begin_calls == 0 && m.read_calls == 0 && m.end_calls == 0);
}

static void
test_guest_activation_unknown_link_state_requires_rollback(void)
{
	assert(!wireless_guest_activation_unknown_requires_rollback(0, -EIO));
	assert(!wireless_guest_activation_unknown_requires_rollback(1, 0));
	assert(wireless_guest_activation_unknown_requires_rollback(1, -EIO));
	assert(wireless_guest_activation_unknown_requires_rollback(1, -EACCES));
}

static void
test_guest_activation_policy_blocked_state_rolls_back(void)
{
	assert(wireless_guest_activation_policy_rollback_required(EIO, 0, 2, 0, 0));
	assert(wireless_guest_activation_policy_rollback_required(0, 0, 2, EACCES, 0));
	assert(!wireless_guest_activation_policy_rollback_required(0, 0, 2, 0, 0));
	assert(!wireless_guest_activation_policy_rollback_required(0, 1, 1, 0, 0));
	assert(!wireless_guest_activation_policy_rollback_required(0, 1, 3, 0, 0));
	assert(wireless_guest_activation_policy_rollback_required(0, 0, 2, 0, 1));
	assert(wireless_guest_activation_policy_rollback_required(0, 1, 1, 0, 1));
	assert(wireless_guest_activation_policy_rollback_required(0, 1, 3, 0, 1));
	assert(wireless_guest_activation_policy_rollback_required(0, 0, 2, -EIO, 0));
	assert(!wireless_guest_activation_policy_rollback_required(0, 1, 2, 0, 1));
	/* An allowed AP policy leaves link-state handling to the normal probe. */
	assert(!wireless_guest_activation_policy_rollback_required(0, 1, 2, EACCES, 0));
	assert(wireless_guest_activation_policy_rollback_required(0, 1, -1, 0, 0));
	assert(wireless_guest_activation_policy_rollback_required(0, 1, 5, 0, 0));
}

static void
test_guest_vif_must_be_down_when_main_ap_is_down(void)
{
	/* Main down + guest confirmed down is a harmless enable no-op. */
	assert(!wireless_guest_main_ap_down_requires_rollback(0, 0, 0));
	assert(!wireless_guest_main_ap_down_requires_rollback(1, 0, 0));

	/* A stale live guest VIF or an unknown VIF state must fail closed. */
	assert(wireless_guest_main_ap_down_requires_rollback(0, 0, 1));
	assert(wireless_guest_main_ap_down_requires_rollback(0, -EIO, 0));
	assert(wireless_guest_main_ap_down_requires_rollback(0, -EACCES, 1));

	/* Main AP up continues through the normal guest-state/error contract. */
	assert(!wireless_guest_main_ap_down_requires_rollback(1, -EIO, 0));
}

static void
test_shared_guest_isolation_failure_rolls_back_all_guest_bands(void)
{
	/*
	 * Enabling and disabling a single band both reapply the shared policy.
	 * A failure must therefore be handled globally, not gated by guest_on.
	 */
	assert(!wireless_guest_shared_isolation_failure_requires_global_rollback(0));
	assert(wireless_guest_shared_isolation_failure_requires_global_rollback(EIO));
	assert(wireless_guest_shared_isolation_failure_requires_global_rollback(-EIO));
	assert(wireless_guest_shared_isolation_failure_requires_global_rollback(-EACCES));

	assert(wireless_guest_restart_isolation_rollback_mask(1, 1, -EIO) ==
	       (WIRELESS_GUEST_RESTART_ROLLBACK_2G |
		WIRELESS_GUEST_RESTART_ROLLBACK_5G));
	assert(wireless_guest_restart_isolation_rollback_mask(1, 0, -EIO) ==
	       WIRELESS_GUEST_RESTART_ROLLBACK_2G);
	assert(wireless_guest_restart_isolation_rollback_mask(0, 1, -EIO) ==
	       WIRELESS_GUEST_RESTART_ROLLBACK_5G);
}

static void
test_router_guest_bridge_isolation_failure_rolls_back_requested_ap(void)
{
	/* AP mode is handled by the separate shared ebtables transaction. */
	assert(!wireless_guest_router_isolation_failure_requires_rollback(1, 1, -EIO));
	/* An isolation-disabled guest is not taken down for this setting. */
	assert(!wireless_guest_router_isolation_failure_requires_rollback(0, 0, -EIO));
	/* A successful state read or bridge update is safe. */
	assert(!wireless_guest_router_isolation_failure_requires_rollback(0, 1, 0));
	assert(wireless_guest_router_isolation_failure_requires_rollback(0, 1, -EIO));
	assert(wireless_guest_router_isolation_failure_requires_rollback(0, 1, -EACCES));
}

static void
test_guest_isolation_nvram_flags_fail_closed_and_keep_legacy_truthiness(void)
{
	int enabled = 7;

	assert(wireless_guest_isolation_nvram_flag_status(0, 0, &enabled) == 0);
	assert(enabled == 0);
	assert(wireless_guest_isolation_nvram_flag_status(0, 1, &enabled) == 0);
	assert(enabled == 1);
	assert(wireless_guest_isolation_nvram_flag_status(0, 2, &enabled) == 0);
	assert(enabled == 1);
	assert(wireless_guest_isolation_nvram_flag_status(0, -1, &enabled) == 0);
	assert(enabled == 1);
	assert(wireless_guest_isolation_nvram_flag_status(EIO, 1, &enabled) == EIO);
	assert(enabled == 0);
	assert(wireless_guest_isolation_nvram_flag_status(EACCES, 1, &enabled) == EACCES);
	assert(enabled == 0);
	assert(wireless_guest_isolation_nvram_flag_status(0, 1, NULL) == EINVAL);
}


static void
test_unknown_ap_dhcp_state_is_reported_and_dropped(void)
{
	wireless_guest_isolation_status_t status;
	int configured_dhcp_enabled = 1;
	int i_need_dhcp = 1;
	int dhcp_read_status;

	wireless_guest_isolation_status_reset(&status);
	dhcp_read_status = wireless_guest_isolation_nvram_flag_status(
		EIO, configured_dhcp_enabled, &i_need_dhcp);
	wireless_guest_isolation_status_record(
		&status, "read AP DHCP server state for guest isolation",
		dhcp_read_status);

	/* Unknown keeps the strict drop-all INPUT policy and remains observable. */
	assert(dhcp_read_status == EIO);
	assert(i_need_dhcp == 0);
	assert(status.first_status == EIO);
	assert(strcmp(status.first_operation,
		      "read AP DHCP server state for guest isolation") == 0);
	assert(wireless_guest_isolation_status_result(&status) == -EIO);
}

static void
test_absent_guest_bridge_port_cleanup_is_idempotent(void)
{
	assert(wireless_guest_bridge_detach_status(0) == 0);
	/* SIOCGIFINDEX reports -ENODEV when this candidate port is absent. */
	assert(wireless_guest_bridge_detach_status(-ENODEV) == 0);
	assert(wireless_guest_bridge_detach_status(-EIO) == -EIO);
	assert(wireless_guest_bridge_detach_status(-EACCES) == -EACCES);
}

static void
test_guest_bridge_membership_preserves_syscall_errno(void)
{
	/* Adds must fail closed; an absent optional port is idempotent only on delete. */
	assert(wireless_radio_bridge_membership_operation_status(1, -1, EACCES) ==
		-EACCES);
	assert(wireless_radio_bridge_membership_operation_status(1, -1, ENODEV) ==
		-ENODEV);
	assert(wireless_radio_bridge_membership_operation_status(0, -1, ENODEV) ==
		0);
	assert(wireless_radio_bridge_membership_operation_status(0, -1, EACCES) ==
		-EACCES);
}

static void
test_guest_bridge_detach_preserves_syscall_errno(void)
{
	/* Socket/ioctl failures use -1 plus errno, not a negative errno result. */
	assert(wireless_guest_bridge_detach_status(
		wireless_radio_bridge_membership_operation_status(0, -1, EACCES)) ==
		-EACCES);
	assert(wireless_guest_bridge_detach_status(
		wireless_radio_bridge_membership_operation_status(0, -1, ENODEV)) ==
		0);
	assert(wireless_guest_bridge_detach_status(
		wireless_radio_bridge_membership_operation_status(0, -1, 0)) ==
		-EIO);
	/* An already-absent interface is idempotent even in the direct form. */
	assert(wireless_radio_bridge_membership_operation_status(0, -ENODEV, 0) ==
		0);
}

static void
test_failed_local_guest_rollback_escalates_globally(void)
{
	assert(!wireless_guest_rollback_failure_requires_global_rollback(0, 0));
	assert(wireless_guest_rollback_failure_requires_global_rollback(0, 1));
	assert(wireless_guest_rollback_failure_requires_global_rollback(2, 3));
	assert(!wireless_guest_rollback_failure_requires_global_rollback(3, 2));
}

static void
test_rt_guest_cleanup_always_cleans_both_bridge_candidates(void)
{
	const unsigned int both = WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP |
		WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER;
	unsigned int mask = 0U;

	/* The current selector cannot identify a stale pre-transition bridge. */
	assert(wireless_guest_rt_bridge_cleanup_mask(0, 1, &mask) == 0);
	assert(mask == both);
	assert(wireless_guest_rt_bridge_cleanup_mask(0, 0, &mask) == 0);
	assert(mask == both);

	/* Unknown mode still cleans both candidates and keeps the read error. */
	assert(wireless_guest_rt_bridge_cleanup_mask(EIO, 0, &mask) == 0);
	assert(mask == both);
	assert(wireless_guest_rt_bridge_cleanup_mask(-EACCES, 1, &mask) == 0);
	assert(mask == both);

	assert(wireless_guest_rt_bridge_cleanup_mask(0, 2, &mask) == -EINVAL);
	assert(mask == 0U);
	assert(wireless_guest_rt_bridge_cleanup_mask(0, 1, NULL) == -EINVAL);
}

static void
test_guest_ipv6_input_allows_only_neighbor_and_router_discovery(void)
{
	assert(WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION == 133);
	assert(WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_SOLICITATION == 135);
	assert(WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_ADVERTISEMENT == 136);
	assert(wireless_guest_isolation_ipv6_control_type_allowed(133));
	assert(wireless_guest_isolation_ipv6_control_type_allowed(135));
	assert(wireless_guest_isolation_ipv6_control_type_allowed(136));

	/* Do not admit router advertisements, echo requests or redirects. */
	assert(!wireless_guest_isolation_ipv6_control_type_allowed(134));
	assert(!wireless_guest_isolation_ipv6_control_type_allowed(128));
	assert(!wireless_guest_isolation_ipv6_control_type_allowed(129));
	assert(!wireless_guest_isolation_ipv6_control_type_allowed(137));
	assert(!wireless_guest_isolation_ipv6_control_type_allowed(58));
}

static void
test_ebtables_setup_failure_requires_rollback_of_enabled_guest_aps(void)
{
	assert(!wireless_guest_isolation_ebtables_rollback_required(0U, 0U, 1U));
	assert(!wireless_guest_isolation_ebtables_rollback_required(0x11U, 2U, 2U));
	assert(wireless_guest_isolation_ebtables_rollback_required(0x01U, 0U, 1U));
	assert(wireless_guest_isolation_ebtables_rollback_required(0x10U, 3U, 4U));
	assert(!wireless_guest_isolation_ebtables_rollback_required(0x11U, 4U, 3U));
}

static void
test_startup_rollback_tracks_only_interfaces_started_here(void)
{
	assert(wireless_guest_startup_rollback_candidate(0, 1));
	assert(!wireless_guest_startup_rollback_candidate(1, 1));
	assert(!wireless_guest_startup_rollback_candidate(0, 0));
	assert(!wireless_guest_startup_rollback_candidate(1, 0));
}

static void
test_bridge_startup_rollback_includes_preexisting_aps_on_isolation_failure(void)
{
	/* Preserve pre-existing APs for unrelated bridge startup failures. */
	assert(!wireless_guest_bridge_startup_rollback_candidate(1, 1, 0));
	assert(wireless_guest_bridge_startup_rollback_candidate(0, 1, 0));
	assert(!wireless_guest_bridge_startup_rollback_candidate(0, 0, 0));

	/* An isolation failure must roll back any possibly active guest AP. */
	assert(wireless_guest_bridge_startup_rollback_candidate(1, 0, -EIO));
	assert(wireless_guest_bridge_startup_rollback_candidate(1, 1, -EIO));
	assert(wireless_guest_bridge_startup_rollback_candidate(0, 0, -EACCES));
}

static void
test_wireless_restart_isolation_failure_rolls_back_all_guest_bands(void)
{
	assert(wireless_guest_restart_isolation_rollback_mask(1, 1, 0) == 0);
	assert(wireless_guest_restart_isolation_rollback_mask(1, 0, 0) == 0);
	assert(wireless_guest_restart_isolation_rollback_mask(0, 1, 0) == 0);

	/* One-radio restarts still roll back all available guest APs on failure. */
	assert(wireless_guest_restart_isolation_rollback_mask(1, 1, -EIO) ==
	       (WIRELESS_GUEST_RESTART_ROLLBACK_2G |
		WIRELESS_GUEST_RESTART_ROLLBACK_5G));
	assert(wireless_guest_restart_isolation_rollback_mask(1, 1, -EACCES) ==
	       (WIRELESS_GUEST_RESTART_ROLLBACK_2G |
		WIRELESS_GUEST_RESTART_ROLLBACK_5G));
	assert(wireless_guest_restart_isolation_rollback_mask(1, 0, -EIO) ==
	       WIRELESS_GUEST_RESTART_ROLLBACK_2G);
	assert(wireless_guest_restart_isolation_rollback_mask(0, 1, -EIO) ==
	       WIRELESS_GUEST_RESTART_ROLLBACK_5G);
}

static void
test_interface_flag_read_errors_are_not_reported_as_down(void)
{
	int is_up = 7;

	/* Generic socket/ioctl errors are unknown, never a false DOWN result. */
	assert(wireless_guest_isolation_link_state(-1, EACCES, ENODEV,
						   0x1, &is_up) == -EIO);
	assert(is_up == 7);

	/* ENODEV is the expected absent optional VIF during boot. */
	assert(wireless_guest_isolation_link_state(-1, ENODEV, ENODEV,
						   0x1, &is_up) == 0);
	assert(is_up == 0);
	assert(wireless_guest_isolation_link_state(0, 0, ENODEV,
						   0x1, &is_up) == 0);
	assert(is_up == 0);
	assert(wireless_guest_isolation_link_state(0x1, 0, ENODEV,
						   0x1, &is_up) == 0);
	assert(is_up == 1);
	assert(wireless_guest_isolation_link_state(0, 0, ENODEV,
						   0x1, NULL) == -EINVAL);
}

static void
test_null_status_is_fail_safe(void)
{
	assert(wireless_guest_isolation_status_result(NULL) == -EIO);
	assert(wireless_guest_isolation_control_result(1, NULL) == -EIO);
}

static void
test_guest_bridge_isolation_stages_while_down(void)
{
	assert(wireless_guest_isolation_bridge_port_status(-1, ENOENT, 0, 0) == 0);
	assert(wireless_guest_isolation_bridge_port_status(0, ENOENT, 0, 0) == 0);
	assert(wireless_guest_isolation_bridge_port_status(-1, ENOENT, 0, 1) == -1);
	assert(wireless_guest_isolation_bridge_port_status(-1, ENOENT, -EIO, 0) == -1);
	assert(wireless_guest_isolation_bridge_port_status(-1, EACCES, 0, 0) == -1);
}

static void
test_ebtables_enable_requires_confirmed_module_presence(void)
{
	assert(wireless_guest_isolation_module_presence_error(1) == 0);
	assert(wireless_guest_isolation_module_presence_error(0) == ENODEV);
	assert(wireless_guest_isolation_module_presence_error(-EACCES) == EACCES);
	assert(wireless_guest_isolation_module_presence_error(-EIO) == EIO);
}

static void
test_ebtables_disable_preserves_unknown_module_state(void)
{
	assert(wireless_guest_isolation_ebtables_disable_action(1) ==
	       WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_AND_UNLOAD);
	assert(wireless_guest_isolation_ebtables_disable_action(0) ==
	       WIRELESS_GUEST_EBTABLES_DISABLE_NONE);
	assert(wireless_guest_isolation_ebtables_disable_action(-EACCES) ==
	       WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY);
	assert(wireless_guest_isolation_ebtables_disable_action(-EIO) ==
	       WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY);
}

static void
test_module_unload_boolean_result_is_normalized(void)
{
	wireless_guest_isolation_status_t status;

	wireless_guest_isolation_status_reset(&status);
	assert(wireless_guest_isolation_module_unload_status(1) == 0);
	assert(wireless_guest_isolation_module_unload_status(0) == -EIO);

	errno = 0;
	wireless_guest_isolation_status_record(&status, "module unload",
		wireless_guest_isolation_module_unload_status(0));
	assert(status.first_status == -EIO);
	assert(status.first_errno == EIO);
	assert(status.failure_count == 1);
	assert(wireless_guest_isolation_status_result(&status) == -EIO);
	assert(errno == EIO);
}

static void
test_guest_rollback_down_status_preserves_first_errno(void)
{
	assert(wireless_radio_interface_rollback_down_status(0, 0, 0) == 0);
	assert(wireless_radio_interface_rollback_down_status(0, ENODEV, 0) == 0);
	assert(wireless_radio_interface_rollback_down_status(0, -1, EACCES) == -EACCES);
	assert(wireless_radio_interface_rollback_down_status(0, -1, 0) == -EIO);
	assert(wireless_radio_interface_rollback_down_status(0, EBUSY, 0) == -EBUSY);
	assert(wireless_radio_interface_rollback_down_status(-EIO, -1, EACCES) == -EIO);
	assert(wireless_radio_interface_rollback_down_status(-EACCES, 0, 0) == 0);
}

static void
test_guest_activation_status_preserves_wif_control_errno(void)
{
	assert(wireless_radio_shutdown_operation_status(0, 0) == 0);
	assert(wireless_radio_shutdown_operation_status(-1, EACCES) == -EACCES);
	assert(wireless_radio_shutdown_operation_status(-1, 0) == -EIO);
	assert(wireless_radio_shutdown_operation_status(EINVAL, 0) == -EINVAL);
	assert(wireless_radio_shutdown_operation_status(-EBUSY, 0) == -EBUSY);
}

int
main(void)
{
	test_guest_isolation_snapshot_reads_one_generation();
	test_guest_isolation_snapshot_releases_lock_on_read_failure();
	test_guest_isolation_snapshot_rejects_malformed_read_and_close_failure();
	test_guest_isolation_snapshot_begin_failure_does_not_read_or_close();
	test_empty_and_success_status();
	test_guest_bridge_isolation_stages_while_down();
	test_ebtables_enable_requires_confirmed_module_presence();
	test_ebtables_disable_preserves_unknown_module_state();
	test_module_unload_boolean_result_is_normalized();
	test_first_failure_and_independent_later_operations();
	test_positive_system_wait_status_is_a_failure();
	test_later_failures_do_not_replace_first_error();
	test_control_result_preserves_changed_boolean_only_on_success();
	test_fail_closed_rollback_attempts_every_step();
	test_fail_closed_rollback_success_and_invalid_ops();
	test_interface_flag_read_errors_are_not_reported_as_down();
	test_unknown_guest_link_state_still_requests_down();
	test_guest_rollback_down_status_preserves_first_errno();
	test_guest_activation_status_preserves_wif_control_errno();
	test_guest_activation_radio_and_mode_share_one_snapshot();
	test_guest_activation_ap_mode_shares_radio_generation();
	test_guest_activation_snapshot_failures_discard_partial_state();
	test_guest_activation_unknown_link_state_requires_rollback();
	test_guest_activation_policy_blocked_state_rolls_back();
	test_guest_vif_must_be_down_when_main_ap_is_down();
	test_router_guest_bridge_isolation_failure_rolls_back_requested_ap();
	test_guest_isolation_nvram_flags_fail_closed_and_keep_legacy_truthiness();
	test_unknown_ap_dhcp_state_is_reported_and_dropped();
	test_absent_guest_bridge_port_cleanup_is_idempotent();
	test_guest_bridge_membership_preserves_syscall_errno();
	test_guest_bridge_detach_preserves_syscall_errno();
	test_failed_local_guest_rollback_escalates_globally();
	test_rt_guest_cleanup_always_cleans_both_bridge_candidates();
	test_guest_ipv6_input_allows_only_neighbor_and_router_discovery();
	test_ebtables_setup_failure_requires_rollback_of_enabled_guest_aps();
	test_startup_rollback_tracks_only_interfaces_started_here();
	test_bridge_startup_rollback_includes_preexisting_aps_on_isolation_failure();
	test_wireless_restart_isolation_failure_rolls_back_all_guest_bands();
	test_shared_guest_isolation_failure_rolls_back_all_guest_bands();
	test_null_status_is_fail_safe();
	puts("Wireless guest LAN isolation status aggregation: PASS");
	return 0;
}
