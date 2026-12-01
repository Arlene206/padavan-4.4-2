#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "vpn_client_pppd_start_policy.h"

struct pppd_probe_fixture {
	enum process_presence states[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	int scan_errors[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	int wait_results[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int wait_seconds[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int presence_calls;
	unsigned int wait_calls;
};

static enum process_presence
fixture_pppd_presence(void *opaque, int *scan_error)
{
	struct pppd_probe_fixture *fixture =
		(struct pppd_probe_fixture *)opaque;
	unsigned int index = fixture->presence_calls++;

	if (index >= PROCESS_PRESENCE_START_PROBE_ATTEMPTS)
		return PROCESS_PRESENCE_UNKNOWN;
	if (scan_error)
		*scan_error = fixture->scan_errors[index];
	return fixture->states[index];
}

static int
fixture_pppd_wait(unsigned int seconds, void *opaque)
{
	struct pppd_probe_fixture *fixture =
		(struct pppd_probe_fixture *)opaque;
	unsigned int index = fixture->wait_calls++;

	if (index >= PROCESS_PRESENCE_START_PROBE_ATTEMPTS)
		return EIO;
	fixture->wait_seconds[index] = seconds;
	return fixture->wait_results[index];
}

static void
test_delayed_identity_appearance_is_accepted(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_ABSENT;
	fixture.states[2] = PROCESS_PRESENCE_RUNNING;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == 0);
	assert(failure_status == 0);
	assert(fixture.presence_calls == 3U);
	assert(fixture.wait_calls == 3U);
	assert(fixture.wait_seconds[0] ==
	       PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	assert(fixture.wait_seconds[1] ==
	       PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
	assert(fixture.wait_seconds[2] ==
	       PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
}

static void
test_missing_identity_times_out(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++i)
		fixture.states[i] = PROCESS_PRESENCE_ABSENT;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == ETIMEDOUT);
	assert(fixture.presence_calls ==
	       PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	assert(fixture.wait_calls == PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static void
test_unknown_identity_fails_closed_with_errno(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EACCES;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EACCES);
	assert(fixture.presence_calls == 1U);
	assert(fixture.wait_calls == 1U);
	assert(errno == EACCES);
}

static void
test_wait_error_and_invalid_arguments_fail_closed(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.wait_results[0] = EINTR;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EINTR);
	assert(fixture.presence_calls == 0U);
	assert(fixture.wait_calls == 1U);

	assert(vpn_client_pppd_start_policy_wait_for_identity(
		NULL, fixture_pppd_wait, &fixture, &failure_status) == -1);
	assert(failure_status == EINVAL);
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, NULL, &fixture, &failure_status) == -1);
	assert(failure_status == EINVAL);
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_invalid_process_state_is_not_treated_as_running(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = (enum process_presence)99;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EIO);
}

int
main(void)
{
	test_delayed_identity_appearance_is_accepted();
	test_missing_identity_times_out();
	test_unknown_identity_fails_closed_with_errno();
	test_wait_error_and_invalid_arguments_fail_closed();
	test_invalid_process_state_is_not_treated_as_running();
	puts("VPN client detached pppd identity readiness regression: PASS");
	return 0;
}
