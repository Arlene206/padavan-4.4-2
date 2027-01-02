#!/usr/bin/env python3
"""Check DHCPv6 daemon launch, readiness and rollback contracts."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
NET6_SOURCE = (ROOT / "trunk/user/rc/src/net6.c").read_text(encoding="utf-8")
HEADER = (ROOT / "trunk/user/rc/src/rc.h").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/dhcp6c_callback_generation_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/dhcp6c_callback_generation.c").read_text(encoding="utf-8")
DETACHED_POLICY = (ROOT / "trunk/user/rc/src/detached_daemon_start_policy.h").read_text(encoding="utf-8")
DETACHED_TEST = (ROOT / "trunk/user/rc/src/tests/detached_daemon_start_policy.c").read_text(encoding="utf-8")

def function_body(source, signature):
    """Return a C function body while ignoring braces in comments and literals."""
    signature_start = source.index(signature)
    opening = source.index("{", signature_start)
    depth = 0
    state = "code"
    quote = ""
    index = opening

    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""

        if state == "code":
            if char == "/" and next_char == "*":
                state = "block_comment"
                index += 2
                continue
            if char == "/" and next_char == "/":
                state = "line_comment"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "quoted":
            if char == "\\":
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line_comment":
            if char == "\n":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 2
                continue

        index += 1

    raise AssertionError(f"unterminated C function body: {signature}")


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
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in rollback_body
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
preflight_failure = body.index("if (presence_status != 0)", decision)
preflight_unlock = body.index(
    "unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);",
    preflight_failure,
)
preflight_return = body.index("return -1;", preflight_unlock)
generation = body.index("dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained)", decision)
assert (
    lock < scan < release < decision < preflight_failure < preflight_unlock
    < preflight_return < generation
)
assert "dhcp6c_callback_session_advance(" not in body[preflight_failure:preflight_return]
lock_policy = function_body(POLICY, "dhcp6c_callback_session_lock_with(")
assert "if (st.st_mode & S_ISUID)" in lock_policy
assert "lock_mode |= S_ISUID;" in lock_policy
assert lock_policy.index("if (!locked)") < lock_policy.index("fchmod(fd, lock_mode)")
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
assert "if (write_operation(path, lock_fd, next) != 0)" in POLICY
assert "*retain_lock = 1;" in POLICY
assert "dhcp6c_callback_session_invalidate_with(" not in POLICY
assert "test_generation_publish_failure_preserves_old_callback_authority" in TEST
assert "test_generation_publish_failure_preserves_old_callback_authority();" in TEST
assert "test_generation_advance_isolates_callback_errno();" in TEST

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
assert "retaining callback session lock: callback generation transition failed" in body
assert "int callback_lock_retained = 0;" in stop_body
assert "if (callback_lock_retained)" in stop_body
assert "retaining callback session lock: callback generation could not be advanced after client stop" in stop_body
assert "client stopped but callback generation advance failed" in stop_body
assert "cannot advance callback generation after startup failure" in SOURCE
assert "cannot advance callback generation after client start failure" in SOURCE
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
assert "ignoring callback while previous generation transition remains unconfirmed" in SOURCE
assert SOURCE.count("dhcp6c_callback_session_unlock_safe(session_fd)") == 6
assert SOURCE.count("dhcp6c_callback_session_unlock(session_fd)") == 0

wan_start = SOURCE.index("int wan6_up(")
wan_end = SOURCE.index("static int" + chr(10) + "wan6_down_internal(", wan_start)
wan_body = SOURCE[wan_start:wan_end]
assert "start_dhcp6c_with_settings(" in wan_body
assert "startup_snapshot.wan_dhcp_enabled" in wan_body
assert "startup_snapshot.dns6_auto" in wan_body
assert "startup_snapshot.lan6_auto" in wan_body
assert "if (dhcp6_client_started)" in wan_body
assert "dhcp6_client_started = 1" not in wan_body
assert "int start_dhcp6c(char *wan_ifname, int *client_started);" in HEADER
assert "int start_dhcp6c(char *wan_ifname);" not in HEADER


# stop_dhcp6c() returns negative status for callback-session/daemon failures.
# Its errno must survive both lock-failure logging and unlock/log cleanup.
assert "static int\ndhcp6c_callback_negative_status_errno(int status, int operation_errno)" in POLICY
assert "return operation_errno > 0 ? operation_errno : EIO;" in POLICY
assert "test_negative_status_errno_uses_operation_errno_or_eio" in TEST
assert "test_negative_status_errno_uses_operation_errno_or_eio();" in TEST

stop_body_compact = "".join(stop_body.split())
lock_failure = stop_body_compact.index("if(session_fd<0){")
lock_errno_capture = stop_body_compact.index(
    "saved_errno=dhcp6c_callback_negative_status_errno(-1,errno);", lock_failure
)
lock_failure_log = stop_body_compact.index(
    'logmessage("DHCPv6WANClient","cannotlockcallbacksessionbeforestop(errno=%d)",saved_errno);',
    lock_errno_capture,
)
lock_errno_restore = stop_body_compact.index("errno=saved_errno;", lock_failure_log)
lock_failure_return = stop_body_compact.index("return-1;", lock_errno_restore)
assert lock_failure < lock_errno_capture < lock_failure_log < lock_errno_restore < lock_failure_return

stop_kill = stop_body_compact.index("stop_status=kill_services(svcs,16,0);")
stop_errno_capture = stop_body_compact.index(
    "stop_errno=dhcp6c_callback_negative_status_errno(stop_status,errno);",
    stop_kill,
)
stop_final_log = stop_body_compact.index(
    'logmessage("DHCPv6WANClient","clientstoporcallback-lockreleaseincomplete(status=%d,stop_errno=%d,unlock_errno=%d)",stop_status,stop_errno,unlock_errno);',
    stop_errno_capture,
)
stop_errno_restore = stop_body_compact.index(
    "if(stop_status<0)errno=stop_errno;", stop_final_log
)
stop_return = stop_body_compact.index("returnstop_status;", stop_errno_restore)
assert stop_kill < stop_errno_capture < stop_final_log < stop_errno_restore < stop_return

# Both public WAN lifecycle callers add their own diagnostic; retain negative
# stop errno across those logs as well.
wan_up_compact = "".join(wan_body.split())
up_stop = wan_up_compact.index("status=stop_dhcp6c();")
up_failure = wan_up_compact.index("if(status!=0){", up_stop)
up_errno = wan_up_compact.index(
    "stop_errno=dhcp6c_callback_negative_status_errno(status,errno);", up_failure
)
up_log = wan_up_compact.index(
    'logmessage("WANIPv6","failedtostoppreviousDHCPv6clienton%s(status=%d)",wan_ifname,status);',
    up_errno,
)
up_restore = wan_up_compact.index("if(status<0)errno=stop_errno;", up_log)
up_return = wan_up_compact.index("returnstatus;", up_restore)
assert up_stop < up_failure < up_errno < up_log < up_restore < up_return

wan_down_start = SOURCE.index("static int" + chr(10) + "wan6_down_internal(", wan_start)
wan_down_compact = "".join(SOURCE[wan_down_start:].split())
down_stop = wan_down_compact.index("stop_status=stop_dhcp6c();")
down_failure = wan_down_compact.index("if(stop_status!=0){", down_stop)
down_errno = wan_down_compact.index(
    "stop_errno=stop_status>0?stop_status:(errno>0?errno:EIO);",
    down_failure,
)
down_log = wan_down_compact.index(
    'logmessage("WANIPv6","refusingIPv6teardownwhileDHCPv6client/callbackremainsactiveon%s(status=%d)",wan_ifname?wan_ifname:"(unknown)",stop_status);',
    down_errno,
)
down_restore = wan_down_compact.index("errno=stop_errno;", down_log)
down_return = wan_down_compact.index("returnstop_status;", down_restore)
assert down_stop < down_failure < down_errno < down_log < down_restore < down_return


# Preserve errno on configuration/preflight failures and callback-lock cleanup.
callback_start_contract = "".join(body.split())

ifname_failure = callback_start_contract.index("if(ifname_status!=0){")
ifname_capture = callback_start_contract.index("saved_errno=ifname_status>0?ifname_status:EIO;", ifname_failure)
ifname_log = callback_start_contract.index('logmessage("DHCPv6WANClient","refusingclientstartupforinvalidinterfacetoken(status=%d)",ifname_status);', ifname_capture)
ifname_restore = callback_start_contract.index("errno=saved_errno;", ifname_log)
ifname_return = callback_start_contract.index("return-1;", ifname_restore)
assert ifname_failure < ifname_capture < ifname_log < ifname_restore < ifname_return

settings_failure = callback_start_contract.index("if(settings_status!=0){")
settings_capture = callback_start_contract.index("saved_errno=settings_status>0?settings_status:EIO;", settings_failure)
settings_log = callback_start_contract.index('logmessage("DHCPv6WANClient","refusingstartupwithinvalidDHCPv6configurationsnapshot(status=%d)",settings_status);', settings_capture)
settings_restore = callback_start_contract.index("errno=saved_errno;", settings_log)
settings_return = callback_start_contract.index("return-1;", settings_restore)
assert settings_failure < settings_capture < settings_log < settings_restore < settings_return

start_lock = callback_start_contract.index("session_fd=dhcp6c_callback_session_lock_owner(&generation,1);")
start_lock_failure = callback_start_contract.index("if(session_fd<0){", start_lock)
start_lock_capture = callback_start_contract.index("saved_errno=dhcp6c_callback_negative_status_errno(-1,errno);", start_lock_failure)
start_lock_log = callback_start_contract.index('logmessage("DHCPv6WANClient","cannotlockcallbacksessionbeforestartup(errno=%d)",saved_errno);', start_lock_capture)
start_lock_restore = callback_start_contract.index("errno=saved_errno;", start_lock_log)
start_lock_return = callback_start_contract.index("return-1;", start_lock_restore)
assert start_lock < start_lock_failure < start_lock_capture < start_lock_log < start_lock_restore < start_lock_return

session_failed_at = callback_start_contract.index("session_failed:")
success_unlock = callback_start_contract.rindex(
    "unlock_status=dhcp6c_callback_session_unlock_safe(session_fd);",
    0, session_failed_at
)
success_unlock_failure = callback_start_contract.index("if(unlock_status!=0){", success_unlock)
success_unlock_capture = callback_start_contract.index("saved_errno=dhcp6c_callback_negative_status_errno(-1,errno);", success_unlock_failure)
success_unlock_log = callback_start_contract.index('logmessage("DHCPv6WANClient","cannotreleasecallbacksessionlockafterclientstart(errno=%d)",saved_errno);', success_unlock_capture)
success_unlock_restore = callback_start_contract.index("errno=saved_errno;", success_unlock_log)
success_unlock_return = callback_start_contract.index("return-1;", success_unlock_restore)
assert success_unlock < success_unlock_failure < success_unlock_capture < success_unlock_log < success_unlock_restore < success_unlock_return


# The public start_dhcp6c() wrapper converts positive validation statuses to
# -1; preserve those statuses across its own diagnostics.
public_start = SOURCE.index("int start_dhcp6c(char *wan_ifname, int *client_started)")
public_end = SOURCE.index("int stop_dhcp6c(void)", public_start)
public_start_body = "".join(SOURCE[public_start:public_end].split())

public_ifname_failure = public_start_body.index("if(ifname_status!=0){")
public_ifname_capture = public_start_body.index("saved_errno=ifname_status>0?ifname_status:EIO;", public_ifname_failure)
public_ifname_log = public_start_body.index('logmessage("DHCPv6WANClient","refusingclientstartupforinvalidinterfacetoken(status=%d)",ifname_status);', public_ifname_capture)
public_ifname_restore = public_start_body.index("errno=saved_errno;", public_ifname_log)
public_ifname_return = public_start_body.index("return-1;", public_ifname_restore)
assert public_ifname_failure < public_ifname_capture < public_ifname_log < public_ifname_restore < public_ifname_return

public_settings_failure = public_start_body.index("if(settings_status!=0){")
public_settings_capture = public_start_body.index("saved_errno=settings_status>0?settings_status:EIO;", public_settings_failure)
public_settings_log = public_start_body.index('logmessage("DHCPv6WANClient","cannotreadDHCPv6clientconfigurationflags;refusingstartup(status=%d)",settings_status);', public_settings_capture)
public_settings_restore = public_start_body.index("errno=saved_errno;", public_settings_log)
public_settings_return = public_start_body.index("return-1;", public_settings_restore)
assert public_settings_failure < public_settings_capture < public_settings_log < public_settings_restore < public_settings_return


# full_restart_ipv6 records the first error and errno for every lifecycle
# operation, including the early DHCPv6 stop gate.
restart_start = NET6_SOURCE.index("full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)")
restart_end = NET6_SOURCE.index("int ipv6_from_string(", restart_start)
restart_body = "".join(NET6_SOURCE[restart_start:restart_end].split())
legacy_restart_body = function_body(NET6_SOURCE, "full_restart_ipv6(int ipv6_type_old)")
assert "return full_restart_ipv6_with_forwarding(ipv6_type_old, 1);" in legacy_restart_body
assert "intrestart_status=0,restart_errno=0,operation_status,operation_errno,lock_release_status;" in restart_body
restart_stop = restart_body.index("operation_status=stop_dhcp6c();")
restart_capture = restart_body.index("operation_errno=errno;", restart_stop)
restart_gate = restart_body.index(
    "if(!ipv6_restart_may_continue_after_dhcp6c_stop(operation_status))",
    restart_capture,
)
restart_record = restart_body.index(
    "rc_service_start_record_first_failure(&restart_status,&restart_errno,operation_status,operation_errno);",
    restart_gate,
)
restart_log = restart_body.index(
    'logmessage(LOGNAME,"IPv6restartrefused:cannotstopDHCPv6client(status=%d);preservingexistingIPv6/WANservices",operation_status);',
    restart_record,
)
restart_unlock = restart_body.index(
    "lock_release_status=dnsmasq_lifecycle_lock_release(dnsmasq_lock);",
    restart_log,
)
restart_unlock_capture = restart_body.index("operation_errno=errno;", restart_unlock)
restart_restore = restart_body.index(
    "rc_service_lifecycle_restore_errno(restart_errno);", restart_unlock_capture
)
restart_return = restart_body.index("returnrestart_status;", restart_restore)
assert (
    restart_stop < restart_capture < restart_gate < restart_record
    < restart_log < restart_unlock < restart_unlock_capture
    < restart_restore < restart_return
)
assert "restart_status=rc_first_service_start_status(" not in restart_body
assert "restart_errno=rc_service_start_status_with_errno(" not in restart_body



# Startup rollback retains the first stop errno independently of later procfs
# scans, while the DHCPv6 caller logs that secondary errno and restores primary.
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in DETACHED_POLICY
assert "detached_daemon_start_rollback_with_ops_and_errno(" in DETACHED_POLICY
grace_start = DETACHED_POLICY.index("detached_daemon_start_rollback_with_grace_ops_and_errno(")
grace_end = DETACHED_POLICY.index("Preserve the original grace rollback API", grace_start)
grace_body = "".join(DETACHED_POLICY[grace_start:grace_end].split())
base_call = grace_body.index("detached_daemon_start_rollback_with_ops_and_errno(")
late_stop = grace_body.index("status=stop(context);")
late_capture = grace_body.index("status_errno=status!=0?(status>0?status:(errno>0?errno:EIO)):0;", late_stop)
late_assign = grace_body.index("stop_errno=status_errno;", late_capture)
scan_after_stop = grace_body.index("final_state=scan(context,&scan_error);", late_assign)
stop_output = grace_body.index("*stop_errno_out=stop_errno;", scan_after_stop)
assert base_call < late_stop < late_capture < late_assign < scan_after_stop < stop_output
assert "test_initial_stop_errno_survives_grace_inventory_scans" in DETACHED_TEST
assert "test_initial_stop_errno_survives_grace_inventory_scans();" in DETACHED_TEST
assert "stop_errno == EBUSY" in DETACHED_TEST

pptpd_recovery_start = DETACHED_TEST.index(
    "test_pptpd_recovery_keeps_primary_errno_when_child_remains"
)
pptpd_recovery_end = DETACHED_TEST.index(chr(10) + "static void", pptpd_recovery_start)
pptpd_recovery = "".join(
    DETACHED_TEST[pptpd_recovery_start:pptpd_recovery_end].split()
)
assert "intstop_status=0;" in pptpd_recovery
assert "intstop_errno=0;" in pptpd_recovery
assert "intscan_error=0;" in pptpd_recovery
assert "detached_daemon_start_rollback_with_ops_and_errno(" in pptpd_recovery
assert "&stop_status,&stop_errno,&final_state,&scan_error" in pptpd_recovery

recover_start = SOURCE.index("static int\ndhcp6c_start_failure_recover(")
recover_end = SOURCE.index("\nstatic int\nstart_dhcp6c_with_settings(", recover_start)
recover_body = "".join(SOURCE[recover_start:recover_end].split())
assert "intstop_status=0,stop_errno=0,scan_error=0;" in recover_body
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in recover_body
assert "&stop_status,&stop_errno,&final_state,&scan_error" in recover_body
assert "stop_status=%d,stop_errno=%d" in recover_body
assert "errno=saved_errno;" in recover_body





# Successful environment cleanup must not leak errno set by an injected
# successful unset callback into DHCPv6 readiness/startup decisions.
environment_clear = function_body(POLICY, "dhcp6c_callback_environment_clear(")
environment_compact = "".join(environment_clear.split())
environment_error = environment_compact.index("if(first_errno!=0){")
environment_success_errno = environment_compact.index("errno=0;return0;", environment_error)
assert environment_error < environment_success_errno
assert "fake_unsetenv_success_with_errno" in TEST
assert "test_environment_cleanup_success_discards_callback_errno" in TEST
assert "test_environment_cleanup_success_discards_callback_errno();" in TEST


# Callback I/O adapters must not treat stale errno as a new callback failure:
# clear it before each injected operation, map errno-less failure to EIO, and
# clear it after successful callbacks.
read_retry_start = POLICY.index("dhcp6c_callback_read_retry_with(")
write_retry_start = POLICY.index("dhcp6c_callback_write_retry_with(", read_retry_start)
write_retry_end = POLICY.index("/* Keep the operation failure primary", write_retry_start)
read_retry = "".join(POLICY[read_retry_start:write_retry_start].split())
write_retry = "".join(POLICY[write_retry_start:write_retry_end].split())
assert "errno=0;count=read_operation(fd,buffer,length);" in read_retry
assert "if(count>=0){errno=0;returncount;}" in read_retry
assert "if(errno<=0)errno=EIO;" in read_retry
assert "errno=0;count=write_operation(fd,buffer,length);" in write_retry
assert "if(count>=0){errno=0;returncount;}" in write_retry
assert "if(errno<=0)errno=EIO;" in write_retry
assert "test_retry_callbacks_do_not_reuse_stale_errno" in TEST
assert "test_retry_callbacks_do_not_reuse_stale_errno();" in TEST

advance_start = POLICY.index("dhcp6c_callback_session_advance_with(")
advance_end = POLICY.index("\nstatic int\ndhcp6c_callback_generation_matches(", advance_start)
advance_body = "".join(POLICY[advance_start:advance_end].split())
generation_next = advance_body.index("errno=0;if(dhcp6c_callback_generation_next(")
write_callback = advance_body.index("errno=0;if(write_operation(", generation_next)
advance_success = advance_body.index("*generation=next;errno=0;return0;", write_callback)
assert generation_next < write_callback < advance_success
assert "*retain_lock=1;" in advance_body
assert "dhcp6c_callback_session_invalidate" not in advance_body
advance_source = function_body(SOURCE, "dhcp6c_callback_session_advance(int fd,")
poison_begin = advance_source.index("dhcp6c_callback_session_lock_mark_poisoned(fd, 1)")
advance_call = advance_source.index("dhcp6c_callback_session_advance_with(")
poison_clear = advance_source.index("dhcp6c_callback_session_lock_mark_poisoned(fd, 0)")
assert poison_begin < advance_call < poison_clear
assert "test_generation_advance_isolates_callback_errno" in TEST
assert "test_generation_advance_isolates_callback_errno();" in TEST

# Session lock release preserves the first syscall error and leaves a clean
# errno on success, even when the caller entered with unrelated errno state.
unlock_start = POLICY.index("static int\ndhcp6c_callback_session_unlock(")
unlock_end = POLICY.index("\n#endif /* PADAVAN_DHCP6C_CALLBACK_GENERATION_POLICY_H */", unlock_start)
unlock_body = "".join(POLICY[unlock_start:unlock_end].split())
assert "errno=0;if(fcntl(fd,F_SETLK,&file_lock)!=0)" in unlock_body
assert "errno=0;if(close(fd)!=0&&result==0)" in unlock_body
assert "if(result!=0)errno=saved_errno;elseerrno=0;returnresult;" in unlock_body
assert "test_session_unlock_success_clears_errno" in TEST
assert "test_session_unlock_success_clears_errno();" in TEST

# An absent callback-state file is a valid initial generation when explicitly
# allowed; that successful probe must not return the open(ENOENT) errno.
read_start = POLICY.index("dhcp6c_callback_session_read_with(")
read_end = POLICY.index("\nstatic int\ndhcp6c_callback_session_lock_with(", read_start)
read_body = "".join(POLICY[read_start:read_end].split())
missing_state = read_body.index("if(errno==ENOENT&&allow_missing){*generation=0;errno=0;return0;}")
read_close = read_body.index("if(close(fd)!=0){")
read_close_errno = read_body.index("if(errno<=0)errno=EIO;", read_close)
read_success_errno = read_body.index("errno=0;return0;", read_close_errno)
assert missing_state >= 0
assert read_close < read_close_errno < read_success_errno
assert "errno=EDOM;fd=dhcp6c_callback_session_lock(path,&generation,1);" in "".join(TEST.split())
assert "assert(errno==0);" in "".join(TEST.split())

# Owner-lock reuse and a successful injected lock callback both return a clean
# errno, regardless of stale state left by the caller or lock implementation.
owner_start = POLICY.index("dhcp6c_callback_session_owner_lock_with(")
owner_end = POLICY.index("\n/*\n * Publish the generation", owner_start)
owner_body = "".join(POLICY[owner_start:owner_end].split())
retained_success = owner_body.index("*generation=retained_generation;errno=0;returnretained_fd;")
lock_call = owner_body.index("fd=lock_operation(path,generation,allow_empty);", retained_success)
lock_success = owner_body.index("if(fd>=0)errno=0;returnfd;", lock_call)
assert retained_success < lock_call < lock_success
assert "errno = ERANGE;" in TEST
assert "assert(errno==0);" in "".join(TEST.split())

# When a locked session read fails, preserve that primary read error before
# attempting the best-effort F_UNLCK; cleanup must not replace its errno.
lock_start = POLICY.index("dhcp6c_callback_session_lock_with(")
lock_end = POLICY.index("\nstatic int\ndhcp6c_callback_session_lock(", lock_start)
lock_body = "".join(POLICY[lock_start:lock_end].split())
failed_locked = lock_body.index("failed_locked:")
primary_capture = lock_body.index("saved_errno=errno>0?errno:EIO;", failed_locked)
unlock_attempt = lock_body.index("file_lock.l_type=F_UNLCK;errno=0;(void)fcntl(fd,F_SETLK,&file_lock);", primary_capture)
primary_restore = lock_body.index("errno=saved_errno;failed:", unlock_attempt)
assert failed_locked < primary_capture < unlock_attempt < primary_restore
assert "test_session_lock_read_failure_errno_survives_unlock_cleanup" in TEST
assert "test_session_lock_read_failure_errno_survives_unlock_cleanup();" in TEST

# The initial token write intentionally observes lstat(ENOENT) before rename;
# a successful atomic publication must not leak that expected ENOENT to callers.
write_start = POLICY.index("dhcp6c_callback_session_write_with(")
write_end = POLICY.index("\nstatic int\ndhcp6c_callback_session_write(", write_start)
write_body = "".join(POLICY[write_start:write_end].split())
lstat_expected_missing = write_body.index("}elseif(errno!=ENOENT){gotofailed;}")
rename_success = write_body.index("if(rename(temporary_path,path)!=0)gotofailed;")
write_errno_reset = write_body.index("errno=0;return0;", rename_success)
assert lstat_expected_missing < rename_success < write_errno_reset
assert "test_session_state_write_first_publication_clears_expected_enoent" in TEST
assert "test_session_state_write_first_publication_clears_expected_enoent();" in TEST

# The final stop diagnostic distinguishes the primary daemon-stop errno from
# a secondary lock-release errno, and the latter is initialized on success.
stop_decl = stop_body_compact.index(
    "intsession_fd,stop_status,stop_errno,unlock_status,saved_errno;"
)
unlock_init = stop_body_compact.index("intunlock_errno=0;", stop_decl)
final_log = stop_body_compact.index(
    "clientstoporcallback-lockreleaseincomplete(status=%d,stop_errno=%d,unlock_errno=%d)",
    unlock_init,
)
assert stop_decl < unlock_init < final_log
assert "stop_errno, unlock_errno" in SOURCE



# dhcp6c_main() must keep a failed snapshot/lease operation primary when the
# callback session unlock also fails. Unlock failure by itself remains fatal.
callback_body = function_body(SOURCE, "int dhcp6c_main(")
callback_compact = "".join(callback_body.split())
assert "intdns_status,dns_errno,settings_status,lan_addr_status,unlock_errno;" in callback_compact
# The poison read failure, stale-generation, non-DHCPv6, settings snapshot,
# and final callback paths capture unlock errno. The persistent-poison branch
# has its own explicit unlock-failure diagnostic.
assert callback_compact.count(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;"
) == 5
assert callback_compact.count(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);"
) == 6

poison_read = callback_compact.index(
    "if(dhcp6c_callback_session_lock_is_poisoned("
)
poison_argument = callback_compact.index("&callback_lock_poisoned", poison_read)
poison_read_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);", poison_read
)
poison_read_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;",
    poison_read_unlock,
)
poison_read_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(saved_errno,unlock_errno);",
    poison_read_errno,
)
poison_read_return = callback_compact.index("return-1;", poison_read_primary)
poison_gate = callback_compact.index("if(callback_lock_poisoned){", poison_read_return)
poison_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);", poison_gate
)
poison_unlock_failure = callback_compact.index(
    "if(unlock_status!=0){", poison_unlock
)
poison_unlock_errno = callback_compact.index(
    "unlock_errno=errno>0?errno:EIO;", poison_unlock_failure
)
poison_unlock_return = callback_compact.index("return-1;", poison_unlock_errno)
poison_ignored_return = callback_compact.index("return0;", poison_unlock_return)
stale_generation = callback_compact.index(
    "if(!dhcp6c_callback_generation_matches("
)
assert (
    poison_read < poison_argument < poison_read_unlock < poison_read_errno
    < poison_read_primary < poison_read_return < poison_gate < poison_unlock
    < poison_unlock_failure < poison_unlock_errno < poison_unlock_return
    < poison_ignored_return < stale_generation
)
stale_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);",
    stale_generation,
)
stale_unlock_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;",
    stale_unlock,
)
stale_unlock_failure = callback_compact.index(
    "if(unlock_status!=0){", stale_unlock_errno
)
stale_unlock_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(0,unlock_errno);",
    stale_unlock_failure,
)
stale_unlock_return = callback_compact.index("return-1;", stale_unlock_primary)
stale_ignored_return = callback_compact.index("return0;", stale_unlock_return)
snapshot_after_stale = callback_compact.index(
    "settings_status=wan6_read_dhcp_callback_snapshot(",
    stale_ignored_return,
)
assert (
    stale_generation < stale_unlock < stale_unlock_errno
    < stale_unlock_failure < stale_unlock_primary
    < stale_unlock_return < stale_ignored_return < snapshot_after_stale
)
assert "cannot release callback session lock after rejecting stale callback" in callback_body

non_dhcp = callback_compact.index("if(ipv6_type!=IPV6_NATIVE_DHCP6){")
non_dhcp_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);",
    non_dhcp,
)
non_dhcp_unlock_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;",
    non_dhcp_unlock,
)
non_dhcp_failure = callback_compact.index(
    "if(unlock_status!=0){", non_dhcp_unlock_errno
)
non_dhcp_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(0,unlock_errno);",
    non_dhcp_failure,
)
non_dhcp_failure_return = callback_compact.index("return-1;", non_dhcp_primary)
non_dhcp_ignored_return = callback_compact.index("return0;", non_dhcp_failure_return)
lan_publication = callback_compact.index("lan6_auto=callback_snapshot.lan6_auto;", non_dhcp_ignored_return)
assert (
    non_dhcp < non_dhcp_unlock < non_dhcp_unlock_errno
    < non_dhcp_failure < non_dhcp_primary
    < non_dhcp_failure_return < non_dhcp_ignored_return < lan_publication
)
assert "cannot release callback session lock for non-DHCPv6 callback" in callback_body

snapshot_failure = callback_compact.index("if(settings_status!=0){")
snapshot_capture = callback_compact.index("saved_errno=settings_status;", snapshot_failure)
snapshot_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);", snapshot_capture
)
snapshot_unlock_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;", snapshot_unlock
)
snapshot_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(saved_errno,unlock_errno);",
    snapshot_unlock_errno,
)
snapshot_return = callback_compact.index("return-1;", snapshot_primary)
assert snapshot_failure < snapshot_capture < snapshot_unlock < snapshot_unlock_errno < snapshot_primary < snapshot_return

callback_unlock = callback_compact.rindex(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);"
)
callback_unlock_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;", callback_unlock
)
callback_failure = callback_compact.index("if(callback_status<0){", callback_unlock_errno)
callback_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(saved_errno,unlock_errno);",
    callback_failure,
)
callback_return = callback_compact.index("returncallback_status;", callback_primary)
callback_unlock_only = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(0,unlock_errno);", callback_return
)
assert callback_unlock < callback_unlock_errno < callback_failure < callback_primary < callback_return < callback_unlock_only
assert "callback operation and session lock release failed" in callback_body
assert "test_primary_operation_errno_survives_cleanup_failure" in TEST
assert "test_primary_operation_errno_survives_cleanup_failure();" in TEST



# Every early exit that has already acquired the callback session lock must
# report failed unlocks and normalize errno; stale and non-DHCPv6 callbacks
# must not silently lose diagnostics on those paths.
stale_generation = callback_compact.index(
    "if(!dhcp6c_callback_generation_matches("
)
stale_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);",
    stale_generation,
)
stale_unlock_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;",
    stale_unlock,
)
stale_failure = callback_compact.index("if(unlock_status!=0){", stale_unlock_errno)
stale_log = callback_compact.index(
    'logmessage("DHCPv6WANClient","cannotreleasecallbacksessionlockafterrejectingstalecallback(unlock_errno=%d)",unlock_errno);',
    stale_failure,
)
stale_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(0,unlock_errno);", stale_log
)
stale_return = callback_compact.index("return-1;", stale_primary)
assert stale_generation < stale_unlock < stale_unlock_errno < stale_failure < stale_log < stale_primary < stale_return

non_native = callback_compact.index("if(ipv6_type!=IPV6_NATIVE_DHCP6){")
non_native_unlock = callback_compact.index(
    "unlock_status=dhcp6c_callback_session_unlock(callback_fd);", non_native
)
non_native_errno = callback_compact.index(
    "unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0;", non_native_unlock
)
non_native_failure = callback_compact.index("if(unlock_status!=0){", non_native_errno)
non_native_log = callback_compact.index(
    'logmessage("DHCPv6WANClient","cannotreleasecallbacksessionlockfornon-DHCPv6callback(ipv6_type=%d,unlock_errno=%d)",ipv6_type,unlock_errno);',
    non_native_failure,
)
non_native_primary = callback_compact.index(
    "errno=dhcp6c_callback_primary_errno(0,unlock_errno);", non_native_log
)
non_native_return = callback_compact.index("return-1;", non_native_primary)
assert non_native < non_native_unlock < non_native_errno < non_native_failure < non_native_log < non_native_primary < non_native_return
assert "dhcp6c_callback_primary_errno(0, EIO)" in TEST



# DHCPv6 get_duid() prefers any existing DUID_FILE over a newly detected
# hardware identity. Purge the previous DUID before deciding whether a
# WAN-specific MAC override is available, so clearing that override cannot
# silently keep the old client identifier.
duid_reset = body.index("if (config_file_unlink_staged(duid_file) != 0)")
duid_override = body.index("if (ether_atoe(wan_hwaddr_snapshot, ea))")
assert duid_reset < duid_override
assert body.count("if (config_file_unlink_staged(duid_file) != 0)") == 1
assert "test_duid_reset_removes_previous_identity_and_accepts_missing_file" in Path(
    "trunk/user/rc/src/tests/dhcp6c_config_file.c"
).read_text()

print("DHCPv6 start readiness and rollback contract: PASS")
