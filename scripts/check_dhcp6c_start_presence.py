#!/usr/bin/env python3
"""Check DHCPv6 daemon launch, readiness and rollback contracts."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
HEADER = (ROOT / "trunk/user/rc/src/rc.h").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/dhcp6c_callback_generation_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/dhcp6c_callback_generation.c").read_text(encoding="utf-8")
DETACHED_POLICY = (ROOT / "trunk/user/rc/src/detached_daemon_start_policy.h").read_text(encoding="utf-8")
DETACHED_TEST = (ROOT / "trunk/user/rc/src/tests/detached_daemon_start_policy.c").read_text(encoding="utf-8")

start = SOURCE.index("static int\nstart_dhcp6c_with_settings(")
end = SOURCE.index("int start_dhcp6c(char *wan_ifname, int *client_started)", start)
body = SOURCE[start:end]

assert '#include "detached_daemon_start_policy.h"' in SOURCE
assert '#include <process_inventory.h>' in SOURCE
assert '#include "service_wait_policy.h"' in SOURCE
assert 'process_inventory_scan("dhcp6c", &snapshot)' in SOURCE
assert "snapshot.error > 0 ? snapshot.error : EIO" in SOURCE
assert "process_snapshot_release(&snapshot)" in SOURCE
assert "return service_wait_seconds(seconds);" in SOURCE
assert "detached_daemon_start_postcondition_with_ops(" in SOURCE
rollback_start = SOURCE.index("static int\ndhcp6c_start_failure_recover(")
rollback_end = SOURCE.index("\nstatic int\nstart_dhcp6c_with_settings(", rollback_start)
rollback_body = SOURCE[rollback_start:rollback_end]
assert "detached_daemon_start_rollback_with_grace_ops(" in rollback_body
assert "dhcp6c_start_wait" in rollback_body
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in rollback_body
assert "3U" in rollback_body
assert "detached_daemon_start_rollback_with_ops(" not in rollback_body
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in SOURCE
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in SOURCE
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in SOURCE
assert "PROCESS_PRESENCE_ABSENT" in SOURCE[SOURCE.index("dhcp6c_start_failure_recover("):]

assert "detached_daemon_start_postcondition_with_ops(" in DETACHED_POLICY
assert "detached_daemon_start_rollback_with_ops(" in DETACHED_POLICY
for case in ("test_late_child_after_initial_rollback_is_stopped",
             "test_rollback_grace_requires_absence_to_remain_stable",
             "test_late_child_that_resists_retry_remains_reported_running",
             "test_rollback_grace_unknown_or_wait_error_never_confirms_absence"):
    assert case in DETACHED_TEST and case + "();" in DETACHED_TEST

for case in ("test_running_process_is_required_after_launcher",
             "test_delayed_daemon_appearance_is_accepted",
             "test_absent_child_times_out",
             "test_unknown_inventory_fails_closed",
             "test_running_child_after_failed_cleanup_keeps_primary_status"):
    assert case in DETACHED_TEST and case + "();" in DETACHED_TEST

assert body.index("if (!client_started)") < body.index("*client_started = 0;")
lock = body.index("session_fd = dhcp6c_callback_session_lock_owner(&generation, 1);")
scan = body.index('process_inventory_scan("dhcp6c", &process_snapshot)')
release = body.index("process_snapshot_release(&process_snapshot)", scan)
decision = body.index("dhcp6c_start_presence_status(", release)
generation = body.index("dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained)", decision)
launch = body.index('launch_status = eval("/sbin/dhcp6c", "-D", "LL", wan_ifname)', generation)
env_cleanup = body.index("dhcp6c_callback_environment_clear(", launch)
readiness = body.index("start_status = dhcp6c_start_postcondition();", env_cleanup)
readiness_failure = body.index("if (start_status != 0)", readiness)
stop_required = body.index("client_stop_required = 1;", readiness_failure)
failure_gate = body.index("if (start_status != 0)", stop_required)
invalidate = body.index("dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained)", failure_gate)
rollback = body.index("dhcp6c_start_failure_recover(", failure_gate)
unlock = body.index("unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);", failure_gate)
assert lock < scan < release < decision < generation < launch < env_cleanup < readiness < readiness_failure < stop_required < failure_gate < invalidate < rollback < unlock
assert "saved_errno = errno > 0 ? errno :" in body[readiness_failure:failure_gate]
assert "client_final_presence != PROCESS_PRESENCE_ABSENT" in body[rollback:unlock]
assert "*client_started = dhcp6c_callback_start_owns_client( launch_status, 0, 0);" in " ".join(body.split())
body_compact = " ".join(body.split())
assert "client_stop_status = kill_services" not in body
assert "PROCESS_PRESENCE_RUNNING" in body[decision:generation]
assert "refusing duplicate client start" in body[decision:generation]
assert "is_absent == 1 && is_running == 0" in POLICY
assert "is_absent == 0 && is_running == 1" in POLICY
assert "is_absent == 0 && is_running == 0" in POLICY
assert "scan_error > 0 ? scan_error : EIO" in POLICY
assert "test_start_preflight_requires_a_proven_absent_client" in TEST
assert "dhcp6c_start_presence_status(0, 1, 0) == EBUSY" in TEST
assert "dhcp6c_start_presence_status(0, 0, EACCES) == EACCES" in TEST
assert "dhcp6c_callback_start_owns_client(0, 1, EIO) == 1" in TEST
assert "dhcp6c_callback_start_owns_client(0, 1, 0) == 0" in TEST
assert "dhcp6c_callback_start_owns_client(-1, 0, 0) == 0" in TEST
assert "dhcp6c_callback_session_advance_with(" in POLICY
assert "dhcp6c_callback_session_invalidate_with(" in POLICY
assert "if (dhcp6c_callback_session_invalidate_with(path, unlink_operation) != 0)" in POLICY
assert "*retain_lock = 1;" in POLICY
for case in ("test_generation_publish_failure_removes_old_callback_authority",
             "test_generation_invalidation_retries_eintr_with_a_bound",
             "test_unlink_failure_retains_lock_against_waiting_callbacks"):
    assert case in TEST and case + "();" in TEST

start_failure = body[failure_gate:]
assert start_failure.index("if (callback_lock_retained)") < start_failure.index(
    "unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);"
)
session_failure = body[body.index("session_failed:"):]
assert session_failure.index("if (callback_lock_retained)") < session_failure.index(
    "unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);"
)
stop_start = SOURCE.index("int stop_dhcp6c(void)", start)
stop_body = SOURCE[stop_start:]
assert "int callback_lock_retained = 0;" in body
assert "retaining callback session lock: stale token could not be invalidated" in body
assert "int callback_lock_retained = 0;" in stop_body
assert "if (callback_lock_retained)" in stop_body
assert "retaining callback session lock: token invalidation failed after client stop" in stop_body
assert stop_body.index("if (callback_lock_retained)") < stop_body.index(
    "dhcp6c_callback_session_unlock_safe(session_fd)"
)
assert "static int dhcp6c_callback_session_poisoned;" in SOURCE
assert "static int dhcp6c_callback_session_retained_fd = -1;" in SOURCE
assert "dhcp6c_callback_session_lock_owner(unsigned long *generation, int allow_empty)" in SOURCE
assert "dhcp6c_callback_session_owner_lock_with(" in SOURCE
assert "dhcp6c_callback_session_owner_lock_with(" in POLICY
assert "test_owner_lock_reuses_retained_fd_and_rejects_unowned_poison" in TEST
assert "test_owner_lock_reuses_retained_fd_and_rejects_unowned_poison();" in TEST
assert "dhcp6c_callback_session_retained_fd = fd;" in SOURCE
assert "*generation = retained_generation;" in POLICY
assert "return retained_fd;" in POLICY
assert "if (fd == dhcp6c_callback_session_retained_fd)" in SOURCE
assert SOURCE.count("dhcp6c_callback_session_lock_owner(&generation, 1)") == 2
assert "dhcp6c_callback_session_unlock_safe(int fd)" in SOURCE
assert "if (dhcp6c_callback_session_poisoned)" in SOURCE
assert "ignoring callback while previous generation invalidation remains unconfirmed" in SOURCE
assert SOURCE.count("dhcp6c_callback_session_unlock_safe(session_fd)") == 6
assert SOURCE.count("dhcp6c_callback_session_unlock(session_fd)") == 0

wan_start = SOURCE.index("int wan6_up(")
wan_end = SOURCE.index("int wan6_down(", wan_start)
wan_body = SOURCE[wan_start:wan_end]
assert "start_dhcp6c_with_settings(" in wan_body
assert "startup_snapshot.wan_dhcp_enabled" in wan_body
assert "startup_snapshot.dns6_auto" in wan_body
assert "startup_snapshot.lan6_auto" in wan_body
assert "if (dhcp6_client_started)" in wan_body
assert "dhcp6_client_started = 1" not in wan_body
assert "int start_dhcp6c(char *wan_ifname, int *client_started);" in HEADER
assert "int start_dhcp6c(char *wan_ifname);" not in HEADER

print("DHCPv6 start readiness and rollback contract: PASS")
