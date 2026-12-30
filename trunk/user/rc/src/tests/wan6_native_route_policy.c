#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

#include "wan6_native_route_policy.h"
#include "service_start_status.h"

struct fake_route_backend {
	int status[WAN6_NATIVE_ROUTE_COUNT];
	int delete_errno[WAN6_NATIVE_ROUTE_COUNT];
	enum wan6_native_route_kind calls[WAN6_NATIVE_ROUTE_COUNT * 2];
	unsigned int call_count;
};

static int
fake_delete_route(void *opaque, enum wan6_native_route_kind kind)
{
	struct fake_route_backend *fake =
		(struct fake_route_backend *)opaque;

	assert(fake != NULL);
	assert(kind >= WAN6_NATIVE_ROUTE_STATIC_GATEWAY);
	assert(kind < WAN6_NATIVE_ROUTE_COUNT);
	assert(fake->call_count <
	       sizeof(fake->calls) / sizeof(fake->calls[0]));
	fake->calls[fake->call_count++] = kind;
	if (fake->delete_errno[kind] > 0)
		errno = fake->delete_errno[kind];
	return fake->status[kind];
}

static void
test_eval_wait_status_is_not_an_errno(void)
{
	assert(rc_service_eval_failure_errno(0, EBUSY) == 0);
	assert(rc_service_eval_failure_errno(1, 0) == EIO);
	assert(rc_service_eval_failure_errno(256, 0) == EIO);
	assert(rc_service_eval_failure_errno(512, 0) == EIO);
	assert(rc_service_eval_failure_errno(256, ENOENT) == ENOENT);
	assert(rc_service_eval_failure_errno(-1, EACCES) == EACCES);
	assert(rc_service_eval_failure_errno(-1, 0) == EIO);
}

static void
test_failed_adds_do_not_claim_preexisting_routes(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));

	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_GATEWAY, EEXIST) == EEXIST);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_DEFAULT, EPERM) == EPERM);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_DHCP_FALLBACK, EEXIST) == EEXIST);
	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, NULL) == 0);
	assert(fake.call_count == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 0);
}

static void
test_rollback_deletes_only_successfully_added_routes_in_reverse_order(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));

	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_GATEWAY, 0) == 0);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_DEFAULT, EEXIST) == EEXIST);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_DHCP_FALLBACK, 0) == 0);

	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, NULL) == 0);
	assert(fake.call_count == 2);
	assert(fake.calls[0] == WAN6_NATIVE_ROUTE_DHCP_FALLBACK);
	assert(fake.calls[1] == WAN6_NATIVE_ROUTE_STATIC_GATEWAY);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 0);
}

static void
test_rollback_attempts_all_routes_and_keeps_failed_deletes_retryable(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;
	int rollback_status;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_GATEWAY, 0) == 0);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_STATIC_DEFAULT, 0) == 0);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_DHCP_FALLBACK, 0) == 0);

	fake.status[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = EIO;
	fake.status[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = EACCES;
	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, &rollback_status) == EIO);
	assert(rollback_status == EIO);
	assert(fake.call_count == 3);
	assert(fake.calls[0] == WAN6_NATIVE_ROUTE_DHCP_FALLBACK);
	assert(fake.calls[1] == WAN6_NATIVE_ROUTE_STATIC_DEFAULT);
	assert(fake.calls[2] == WAN6_NATIVE_ROUTE_STATIC_GATEWAY);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 1);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 1);

	fake.status[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = 0;
	fake.status[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = 0;
	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.call_count == 5);
	assert(fake.calls[3] == WAN6_NATIVE_ROUTE_DHCP_FALLBACK);
	assert(fake.calls[4] == WAN6_NATIVE_ROUTE_STATIC_GATEWAY);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 0);
}

static void
test_rollback_preserves_first_negative_errno_across_later_deletes(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;
	int rollback_status;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));
	state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = 1;
	state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] = 1;
	state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = 1;
	fake.status[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = -1;
	fake.delete_errno[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = ENOSPC;
	fake.delete_errno[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] = ERANGE;
	fake.status[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = -1;
	fake.delete_errno[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = EACCES;
	errno = EDOM;

	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, &rollback_status) == -1);
	assert(rollback_status == -1);
	assert(errno == ENOSPC);
	assert(fake.call_count == 3);
	assert(fake.calls[0] == WAN6_NATIVE_ROUTE_DHCP_FALLBACK);
	assert(fake.calls[1] == WAN6_NATIVE_ROUTE_STATIC_DEFAULT);
	assert(fake.calls[2] == WAN6_NATIVE_ROUTE_STATIC_GATEWAY);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 1);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 1);
}

static void
test_rollback_positive_first_status_controls_errno(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;
	int rollback_status;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));
	state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = 1;
	state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] = 1;
	state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = 1;
	fake.status[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = EIO;
	fake.delete_errno[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] = ERANGE;
	fake.status[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = -1;
	fake.delete_errno[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = ENOSPC;

	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, &rollback_status) == EIO);
	assert(rollback_status == EIO);
	assert(errno == EIO);
	assert(fake.call_count == 3);
	assert(state.added[WAN6_NATIVE_ROUTE_DHCP_FALLBACK] == 1);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 1);
}

static void
test_rollback_last_delete_failure_preserves_its_errno(void)
{
	struct wan6_native_route_state state;
	struct fake_route_backend fake;
	int rollback_status;

	memset(&state, 0, sizeof(state));
	memset(&fake, 0, sizeof(fake));
	state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = 1;
	state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] = 1;
	fake.delete_errno[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] = ERANGE;
	fake.status[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = -1;
	fake.delete_errno[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] = ENOSPC;

	assert(wan6_native_route_rollback(
		&state, fake_delete_route, &fake, &rollback_status) == -1);
	assert(rollback_status == -1);
	assert(errno == ENOSPC);
	assert(fake.call_count == 2);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_DEFAULT] == 0);
	assert(state.added[WAN6_NATIVE_ROUTE_STATIC_GATEWAY] == 1);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct wan6_native_route_state state;

	memset(&state, 0, sizeof(state));
	assert(wan6_native_route_note_add(
		NULL, WAN6_NATIVE_ROUTE_STATIC_GATEWAY, 0) == EINVAL);
	assert(wan6_native_route_note_add(
		&state, WAN6_NATIVE_ROUTE_COUNT, 0) == EINVAL);
	assert(wan6_native_route_rollback(
		NULL, fake_delete_route, NULL, NULL) == EINVAL);
	assert(wan6_native_route_rollback(
		&state, NULL, NULL, NULL) == EINVAL);
}

static void
test_negative_errno_style_status_normalization(void)
{
	errno = 0;
	assert(rc_service_start_status_errno(-EHOSTUNREACH, errno) == EHOSTUNREACH);
	assert(rc_service_start_status_errno(-1, ENOSPC) == ENOSPC);
	assert(rc_service_start_status_errno(EACCES, ENOSPC) == EACCES);
	assert(rc_service_start_status_errno(INT_MIN, ENOSPC) == EIO);
}


int
main(void)
{
	test_eval_wait_status_is_not_an_errno();
	test_failed_adds_do_not_claim_preexisting_routes();
	test_rollback_deletes_only_successfully_added_routes_in_reverse_order();
	test_rollback_attempts_all_routes_and_keeps_failed_deletes_retryable();
	test_rollback_preserves_first_negative_errno_across_later_deletes();
	test_rollback_positive_first_status_controls_errno();
	test_rollback_last_delete_failure_preserves_its_errno();
	test_invalid_arguments_fail_closed();
	test_negative_errno_style_status_normalization();
	return 0;
}
