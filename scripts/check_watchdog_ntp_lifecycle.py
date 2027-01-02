#!/usr/bin/env python3
"""Source and call-path contract for watchdog NTP single-instance refresh."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        next_ch = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and next_ch == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and next_ch == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state == "string" or state == "char":
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and next_ch == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


watchdog = read("trunk/user/rc/src/watchdog.c")
wait_policy = read("trunk/user/rc/src/service_wait_policy.h")
wait_test = read("trunk/user/rc/src/tests/service_wait_policy.c")
policy = read("trunk/user/rc/src/watchdog_ntp_policy.h")
test = read("trunk/user/rc/src/tests/watchdog_ntp_policy.c")
common = read("trunk/user/rc/src/common_ex.c")
lifecycle = read("trunk/user/rc/src/service_lifecycle_policy.h")
lifecycle_test = read("trunk/user/rc/src/tests/service_lifecycle_policy.c")
httpd_policy = read("trunk/user/rc/src/watchdog_httpd_probe_policy.h")
httpd_test = read("trunk/user/rc/src/tests/watchdog_httpd_probe_policy.c")
workflow = read(".github/workflows/watchdog-signal-stability.yml")

assert '#include "watchdog_ntp_policy.h"' in watchdog
assert "return previous_stop_status == 0;" in policy
for token in (
    "watchdog_ntp_refresh_should_launch(0)",
    "watchdog_ntp_refresh_should_launch(-1)",
    "watchdog_ntp_refresh_should_launch(1)",
    "watchdog_ntp_refresh_should_launch(EBUSY)",
    "watchdog_ntp_refresh_should_launch(EIO)",
    "test_ntp_server_selector_rotates_after_every_attempt",
    "watchdog_ntp_read_server_pair(fake_ntp_nvram_get, &fake",
    "test_ntp_server_pair_copies_cache_before_next_read",
    "test_ntp_server_pair_failure_clears_partial_snapshot",
    "test_ntp_missing_keys_preserve_legacy_fallbacks",
    "test_ntp_resolver_rejects_unterminated_inputs_before_mutation",
    "test_ntp_overlong_server_is_rejected_without_truncation",
    "test_schedule_snapshot_copies_all_values_before_next_read",
    "test_schedule_snapshot_missing_keys_keep_disabled_defaults",
    "test_schedule_snapshot_read_failure_clears_partial_state",
    "test_schedule_snapshot_rejects_overlong_schedule_without_truncation",
    "test_schedule_snapshot_requires_exact_enable_tokens",
    "test_schedule_snapshot_skips_disabled_and_unready_schedule_reads",
    "watchdog_ntp_resolve_server_pair",
    "watchdog NTP stop-before-start policy: PASS",
):
    assert token in test, token

refresh = function_body(watchdog, "refresh_ntp(void)")
stop_call = refresh.index("stop_status = kill_services(svcs, 3, 1);")
gate = refresh.index("if (!watchdog_ntp_refresh_should_launch(stop_status))")
failure_body = function_body(
    refresh, "if (!watchdog_ntp_refresh_should_launch(stop_status))"
)
snapshot_begin = refresh.index("if (nvram_transaction_begin(&transaction) != 0)")
server_read = refresh.index("watchdog_ntp_read_server_pair(")
snapshot_end = refresh.index("end_status = nvram_transaction_end(&transaction);")
resolve = refresh.index("watchdog_ntp_resolve_server_pair(")
stop_call = refresh.index("stop_status = kill_services(svcs, 3, 1);")
launch = refresh.index('result = eval("/usr/sbin/ntpd"')
launch_errno_reset = refresh.rfind("errno = 0;", 0, launch)
launch_errno_capture = refresh.index("saved_errno = errno;", launch)
assert launch_errno_reset >= 0
assert not refresh[launch_errno_reset + len("errno = 0;"):launch].strip()
assert launch < launch_errno_capture
assert snapshot_begin < server_read < snapshot_end < resolve < stop_call < launch
assert 'nvram_safe_get("ntp_server0")' not in refresh
assert 'nvram_safe_get("ntp_server1")' not in refresh
assert "preserving the running ntpd" in refresh
assert "watchdog_ntp_next_server_index(ntpc_server_idx," in refresh
assert "ntpc_server_idx = next_ntpc_server_idx;" in refresh
assert "if (result == 0)" not in refresh
assert "Previous ntpd instance did not stop" in failure_body
assert "return stop_status;" in failure_body
assert "eval(" not in failure_body
assert refresh.count("kill_services(svcs, 3, 1)") == 1

# Every refresh abort restores its operation-specific errno after logging.
begin_failure = function_body(
    refresh, "if (nvram_transaction_begin(&transaction) != 0)"
)
begin_log = begin_failure.index("logmessage(")
begin_restore = begin_failure.index(
    "rc_service_lifecycle_restore_errno(saved_errno);"
)
begin_return = begin_failure.index("return saved_errno;")
assert (
    "saved_errno = errno > 0 ? errno : EIO;" in begin_failure
    and begin_log < begin_restore < begin_return
)

snapshot_failure_start = refresh.index("if (snapshot_status != 0)")
snapshot_failure_log = refresh.index("logmessage(", snapshot_failure_start)
snapshot_failure_diagnostic = refresh.index(
    "Cannot read a complete NTP server snapshot", snapshot_failure_log
)
snapshot_failure_restore = refresh.index(
    "rc_service_lifecycle_restore_errno(snapshot_status);",
    snapshot_failure_diagnostic,
)
snapshot_failure_return = refresh.index(
    "return snapshot_status;", snapshot_failure_restore
)
assert (
    snapshot_failure_start < snapshot_failure_log
    < snapshot_failure_diagnostic < snapshot_failure_restore
    < snapshot_failure_return
)

resolve_failure_start = refresh.index(
    "if (snapshot_status != 0)", resolve
)
resolve_failure_log = refresh.index("logmessage(", resolve_failure_start)
resolve_failure_diagnostic = refresh.index(
    "NTP server configuration is invalid", resolve_failure_log
)
resolve_failure_restore = refresh.index(
    "rc_service_lifecycle_restore_errno(snapshot_status);",
    resolve_failure_diagnostic,
)
resolve_failure_return = refresh.index(
    "return snapshot_status;", resolve_failure_restore
)
assert (
    resolve_failure_start < resolve_failure_log
    < resolve_failure_diagnostic < resolve_failure_restore
    < resolve_failure_return
)

stop_errno_capture = failure_body.index(
    "saved_errno = rc_service_start_failure_errno(stop_status, errno);"
)
stop_log = failure_body.index("logmessage(")
stop_restore = failure_body.index(
    "rc_service_lifecycle_restore_errno(saved_errno);"
)
stop_return = failure_body.index("return stop_status;")
assert stop_errno_capture < stop_log < stop_restore < stop_return

fallback_reset = refresh.index("ntpc_server_idx = 0;")
fallback_failure = refresh.index(
    "if (watchdog_ntp_next_server_index(", fallback_reset
)
fallback_errno = refresh.index("errno = EINVAL;", fallback_failure)
fallback_return = refresh.index("return EINVAL;", fallback_errno)
assert fallback_errno < fallback_return

launch_errno = refresh.index("saved_errno = errno;", launch)
launch_log = refresh.index("logmessage(", launch_errno)
launch_restore = refresh.index("errno = saved_errno;", launch_log)
launch_return = refresh.index("return result;", launch_restore)
assert launch < launch_errno < launch_log < launch_restore < launch_return


assert "watchdog_ntp_copy_server_value" in policy
assert "return errno > 0 ? errno : EIO;" in policy
assert "return ENAMETOOLONG;" in policy
assert "watchdog_ntp_read_server_pair" in policy
assert "watchdog_ntp_bounded_string_length" in policy
assert "memchr(value, '\\0', value_size)" in policy
assert "watchdog_ntp_resolve_server_pair" in policy

stop = function_body(
    common, "kill_services(char* svc_name[], int wtimeout, int forcekill)"
)
assert "result = service_lifecycle_stop(svc_name, wtimeout, forcekill, &ops, NULL);" in stop
assert "return result;" in stop
assert "SERVICE_LIFECYCLE_FORCE_WAIT_SECONDS 3" in lifecycle
assert "service_lifecycle_wait_for_exit" in lifecycle
assert "if (!forcekill || result != SERVICE_LIFECYCLE_TIMEOUT)" in lifecycle
assert "test_nonforced_timeout_blocks_followup" in lifecycle_test
assert "service_lifecycle_stop(names, 1, 0, &fake_ops, &context) ==" in lifecycle_test
assert "SERVICE_LIFECYCLE_TIMEOUT" in lifecycle_test
assert "SERVICE_LIFECYCLE_UNKNOWN" in lifecycle_test
assert "test_unknown_before_kill_blocks_kill" in lifecycle_test

paths = (
    ".github/workflows/watchdog-signal-stability.yml",
    "trunk/user/rc/src/watchdog.c",
    "trunk/user/busybox/busybox-1.24.x/networking/ntpd.c",
    "trunk/user/rc/src/watchdog_process_executable_policy.h",
    "trunk/user/rc/src/tests/watchdog_process_executable_policy.c",
    "trunk/user/rc/src/watchdog_httpd_probe_policy.h",
    "trunk/user/rc/src/tests/watchdog_httpd_probe_policy.c",
    "trunk/user/rc/src/watchdog_signal_policy.h",
    "trunk/user/rc/src/tests/watchdog_signal_policy.c",
    "trunk/user/rc/src/watchdog_ntp_policy.h",
    "trunk/user/rc/src/tests/watchdog_ntp_policy.c",
    "trunk/user/rc/src/common_ex.c",
    "trunk/user/rc/src/service_lifecycle_policy.h",
    "trunk/user/rc/src/tests/service_lifecycle_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/net_wifi.c",
    "trunk/user/rc/src/service_wait_policy.h",
    "trunk/user/rc/src/tests/service_wait_policy.c",
    "trunk/user/rc/src/Makefile",
    "trunk/user/rc/Makefile",
    "scripts/check_watchdog_ntp_lifecycle.py",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
push_paths = {
    line.strip()[2:].strip('"')
    for line in push_filters.splitlines()
    if line.strip().startswith("- ")
}
pull_request_paths = {
    line.strip()[2:].strip('"')
    for line in pr_filters.splitlines()
    if line.strip().startswith("- ")
}
assert push_paths == pull_request_paths, (
    "push/pull_request path-filter mismatch: "
    f"push-only={sorted(push_paths - pull_request_paths)}, "
    f"pull_request-only={sorted(pull_request_paths - push_paths)}"
)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path


_schedule_policy = read("trunk/user/rc/src/watchdog_ntp_policy.h")
_schedule_test = read("trunk/user/rc/src/tests/watchdog_ntp_policy.c")
assert "watchdog_ntp_schedule_snapshot_read" in _schedule_policy
assert "snapshot->ntp_ready && snapshot->reboot_enabled" in _schedule_policy
assert "snapshot->ntp_ready && snapshot->ss_enabled" in _schedule_policy
assert _schedule_policy.index('snapshot->ntp_ready = strcmp(ntp_ready, "1") == 0;') < _schedule_policy.index('context, "reboot_schedule"')
assert _schedule_policy.index('snapshot->reboot_enabled = strcmp(reboot_enable, "1") == 0;') < _schedule_policy.index('context, "reboot_schedule"')
assert 'fake.values[0] = "1"; fake.values[1] = "1"; fake.values[2] = "0";' in _schedule_test
assert 'fake.statuses[3] = -1; fake.statuses[4] = -1;' in _schedule_test
assert 'CHECK(fake.calls == 3);' in _schedule_test
_schedule_read = function_body(
    watchdog, "watchdog_read_schedule_snapshot(struct watchdog_ntp_schedule_snapshot *snapshot)"
)
assert "nvram_transaction_begin(&transaction)" in _schedule_read
assert "watchdog_ntp_schedule_snapshot_read(" in _schedule_read
assert "nvram_transaction_end(&transaction)" in _schedule_read
assert "end_status != 0" in _schedule_read
assert "memset(snapshot, 0, sizeof(*snapshot))" in _schedule_read
_schedule = function_body(watchdog, "svc_timecheck(void)")
assert "watchdog_read_schedule_snapshot(&schedule)" in _schedule
assert "schedule.reboot_enabled && schedule.ntp_ready" in _schedule
assert "schedule.ss_enabled && schedule.ntp_ready" in _schedule
assert 'nvram_match("reboot_schedule_enable"' not in _schedule
assert 'nvram_match("ss_schedule_enable"' not in _schedule
assert 'nvram_match("ntp_ready"' not in _schedule
assert 'nvram_safe_get("reboot_schedule")' not in _schedule
assert 'nvram_safe_get("ss_schedule")' not in _schedule
assert "deferring both actions" in _schedule
for marker in (
    "test_schedule_snapshot_copies_all_values_before_next_read",
    "test_schedule_snapshot_missing_keys_keep_disabled_defaults",
    "test_schedule_snapshot_read_failure_clears_partial_state",
    "test_schedule_snapshot_rejects_overlong_schedule_without_truncation",
    "test_schedule_snapshot_requires_exact_enable_tokens",
    "test_schedule_snapshot_skips_disabled_and_unready_schedule_reads",
):
    assert marker in _schedule_test


print("Watchdog NTP and scheduled-action snapshot contracts: PASS")


# NTP step completion and persistent readiness publication must fail closed.
from pathlib import Path as _WatchdogPath
_ntp_root = _WatchdogPath(__file__).resolve().parents[1]
_ntp_rc = _ntp_root / "trunk/user/rc/src"
_ntp_watchdog = (_ntp_rc / "watchdog.c").read_text()
_ntp_dispatcher = (_ntp_rc / "rc.c").read_text()
_ntp_router_policy = (_ntp_rc / "init_router_result_policy.h").read_text()
_ntp_router_test = (_ntp_rc / "tests/init_router_result_policy.c").read_text()
_ntp_policy = (_ntp_rc / "watchdog_ntp_policy.h").read_text()
_ntp_test = (_ntp_rc / "tests/watchdog_ntp_policy.c").read_text()
assert "watchdog_ntp_step_has_offset" in _ntp_policy
assert "watchdog_ntp_ready_retry_required" in _ntp_policy
assert "test_ntp_step_requires_nonempty_offset" in _ntp_test
assert "test_ntp_ready_publication_retries_only_after_a_real_step" in _ntp_test
_ntpc_ready = function_body(_ntp_watchdog, "ntpc_ready_handler(void)")
_ntpc_handler = function_body(_ntp_watchdog, "ntpc_handler(void)")
_ntpc_updated = function_body(_ntp_watchdog, "is_ntpc_updated(void)")
assert "watchdog_nvram_read_int_status(" in _ntpc_ready
assert "watchdog_ntp_ready_decision(" in _ntpc_ready
assert "status = service_wait_seconds(5);" in _ntpc_ready
_ready_retry_wait = _ntpc_ready.index("status = service_wait_seconds(5);")
_ready_retry_failure = _ntpc_ready.index("if (status != 0)", _ready_retry_wait)
_ready_retry_return = _ntpc_ready.index("return;", _ready_retry_failure)
_ready_retry_publish = _ntpc_ready.index('status = nvram_set_int("ntp_ready", 1);')
assert _ready_retry_wait < _ready_retry_failure < _ready_retry_return < _ready_retry_publish
assert "NTP readiness settle retry failed; retaining ntp_ready clear" in _ntpc_ready
assert "sleep(" not in _ntpc_ready
assert 'nvram_get_int("ntpc_counter")' not in _ntpc_ready
assert 'nvram_get_int("ntp_ready")' not in _ntpc_ready
assert "watchdog_nvram_read_int_status(" in _ntpc_handler
assert 'nvram_get_int("ntp_period")' not in _ntpc_handler
assert "watchdog_nvram_read_int_status(" in _ntpc_updated
assert 'nvram_get_int("ntpc_counter")' not in _ntpc_updated
assert "test_ntp_ready_decision_requires_both_checked_reads" in _ntp_test
_ntpc_updated_callback = function_body(
    _ntp_watchdog, "ntpc_updated_main(int argc, char *argv[])")
_ntp_settle_wait = _ntpc_updated_callback.index("ready_status = service_wait_seconds(5);")
_wait_failure = _ntpc_updated_callback.index("if (ready_status != 0)", _ntp_settle_wait)
_wait_failure_return = _ntpc_updated_callback.index(
    "return watchdog_ntp_step_publish_status(counter_status, ready_status);",
    _wait_failure,
)
assert 'watchdog_nvram_read_int_status(\n\t\t"ntpc_counter", 0, &ntpc_counter)' in _ntpc_updated_callback
assert "watchdog_ntp_counter_advance(\n\t\tntpc_counter, &next_counter)" in _ntpc_updated_callback
assert 'nvram_get_int("ntpc_counter")' not in _ntpc_updated_callback
assert "test_ntp_counter_advance_rejects_corruption_and_saturates" in _ntp_test
assert "test_deferred_wanup_requires_checked_deadline" in _ntp_test
_inet_handler = function_body(_ntp_watchdog, "inet_handler(int is_ap_mode)")
assert 'watchdog_nvram_read_int_status(\n\t\t\t"deferred_wanup_t", 0, &deferred_wanup)' in _inet_handler
assert "watchdog_deferred_wanup_due(" in _inet_handler
assert 'nvram_get_int("deferred_wanup_t")' not in _inet_handler
assert _inet_handler.index("watchdog_nvram_read_int_status(") < _inet_handler.index("notify_rc(\"deferred_wan_connect\")")
assert "watchdog_wan_ip_available(" in _inet_handler
assert "watchdog_lan_ip_available(" in _inet_handler
assert "has_wan_ip4(" not in _inet_handler
assert "has_lan_ip4(" not in _inet_handler
assert "cannot determine WAN IPv4 address; retrying next watchdog cycle" in _inet_handler
assert "cannot determine LAN IPv4 address; retrying next watchdog cycle" in _inet_handler
assert "watchdog_wan_gateway_available(" in _inet_handler
assert "watchdog_lan_gateway_available(" in _inet_handler
assert _inet_handler.index("watchdog_wan_ip_available(") < _inet_handler.index("watchdog_wan_gateway_available(")
assert _inet_handler.index("watchdog_lan_ip_available(") < _inet_handler.index("watchdog_lan_gateway_available(")
assert "has_wan_gw4()" not in _inet_handler
assert "has_lan_gw4()" not in _inet_handler
assert "cannot read WAN gateway; retrying next watchdog cycle" in _inet_handler
assert "cannot read LAN gateway; retrying next watchdog cycle" in _inet_handler
assert "test_ntp_ip_lookup_status_distinguishes_no_address_from_errors" in _ntp_test
assert "watchdog_ntp_ip_lookup_status(" in _ntp_policy
assert "test_ntp_gateway_status_distinguishes_absent_and_failed_reads" in _ntp_test
_wan_gateway_reader = function_body(_ntp_watchdog, "watchdog_wan_gateway_available(int *available)")
_lan_gateway_reader = function_body(_ntp_watchdog, "watchdog_lan_gateway_available(int *available)")
assert 'get_wan_unit_value_copy_status(\n\t\t0, "gateway"' in _wan_gateway_reader
assert "watchdog_ntp_gateway_status(" in _wan_gateway_reader
assert 'nvram_get_checked("lan_gateway_t", &gateway)' in _lan_gateway_reader
assert "rc_wan_nvram_read_status(api_result, saved_errno)" in _lan_gateway_reader
assert "watchdog_ntp_gateway_status(" in _lan_gateway_reader


assert "watchdog_ntp_step_publish_status" in _ntp_policy
assert "test_ntp_step_publication_status_preserves_first_failure" in _ntp_test
_counter_publish = _ntpc_updated_callback.index('counter_status = nvram_set_int_temp("ntpc_counter"')
_ready_publish = _ntpc_updated_callback.index('ready_status = nvram_set_int("ntp_ready", 1)')
_status_return = _ntpc_updated_callback.rindex(
    "return watchdog_ntp_step_publish_status(counter_status, ready_status);"
)
assert _ntpc_updated_callback.index("if (!watchdog_ntp_step_has_offset(offset))") < _counter_publish
assert _counter_publish < _ntp_settle_wait < _wait_failure < _wait_failure_return
assert _wait_failure_return < _ready_publish < _status_return
assert "sleep(5);" not in _ntpc_updated_callback
assert "leaving ntp_ready clear" in _ntpc_updated_callback
assert "return ready_status;" not in _ntpc_updated_callback

# A failed shell launch/wait or missing wget must not masquerade as a dead HTTPD.
_httpd_probe_policy_test = "test_probe_command_execution_failure_skips_httpd_dead_decision"
assert "watchdog_httpd_probe_command_status" in httpd_policy
assert _httpd_probe_policy_test in httpd_test
assert "watchdog HTTPD probe safety policy: PASS" in httpd_test

_httpd_probe = function_body(watchdog, "httpd_check_v2()")
_httpd_command = _httpd_probe.index("probe_command_result = doSystem(")
_httpd_command_errno = _httpd_probe.index("probe_command_errno = errno;", _httpd_command)
_httpd_command_policy = _httpd_probe.index("watchdog_httpd_probe_command_status(", _httpd_command_errno)
_httpd_command_log = _httpd_probe.index("cannot execute or wait for HTTPD probe", _httpd_command_policy)
_httpd_command_cleanup = _httpd_probe.index("goto probe_cleanup;", _httpd_command_log)
_httpd_probe_loop = _httpd_probe.index("httpd_live = 0;", _httpd_command_cleanup)
assert (
    _httpd_command
    < _httpd_command_errno
    < _httpd_command_policy
    < _httpd_command_log
    < _httpd_command_cleanup
    < _httpd_probe_loop
)
_httpd_wait = _httpd_probe.index("if (i + 1 < 3 && service_wait_seconds(1) != 0)")
_httpd_wait_log = _httpd_probe.index("HTTPD probe wait failed", _httpd_wait)
_httpd_wait_cleanup = _httpd_probe.index("goto probe_cleanup;", _httpd_wait_log)
_httpd_dead = _httpd_probe.index("probe_result = 0;", _httpd_wait_cleanup)
assert _httpd_wait < _httpd_wait_log < _httpd_wait_cleanup < _httpd_dead
assert "sleep(1);" not in _httpd_probe
assert "probe_result = 1;" in _httpd_probe[_httpd_wait:_httpd_wait_cleanup]

# The shared helper preserves unslept remainder and bounds repeated EINTR.
assert "SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy
assert "seconds = remaining;" in wait_policy
assert "test_sleep_eintr_retries_use_unslept_remainder" in wait_test
assert "test_repeated_sleep_eintr_is_bounded" in wait_test
assert "Compile and run bounded service-wait EINTR regression" in workflow
assert "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/watchdog-service-wait" in workflow

assert "ntpc_ready_handler();" in _ntp_watchdog
assert _ntp_watchdog.rindex("ntpc_ready_handler();") < _ntp_watchdog.rindex("svc_timecheck();")
assert "ntp_ready_publish_error != status" in _ntp_watchdog
assert "NTP readiness publication recovered" in _ntp_watchdog

# Boot must invalidate the previous boot's persistent NTP-ready flag and
# temporary NTP-step counter before watchdog or user autostart can trust time.
_ntp_nvram_setup = function_body(_ntp_dispatcher, "nvram_convert_misc_values(void)")
_ntp_init_router = function_body(_ntp_dispatcher, "init_router(void)")
_counter_reset = _ntp_nvram_setup.index('ntpc_counter_reset_status = nvram_set_temp("ntpc_counter", "0000000000");')
_ready_reset = _ntp_nvram_setup.index('ntp_ready_reset_status = nvram_set_int("ntp_ready", 0);')
_reset_gate = _ntp_nvram_setup.index("if (!init_router_ntp_state_reset_succeeded(")
assert _counter_reset < _ready_reset < _reset_gate
assert "int ntpc_counter_reset_status, ntp_ready_reset_status;" in _ntp_nvram_setup
# nvram_convert_misc_values() reports the concrete NVRAM failure and restores
# its errno; init_router() maps that nonzero status to a fatal PID 1 result.
_reset_log = _ntp_nvram_setup.index(
    "Router initialization stopped: cannot reset per-boot NTP readiness state",
    _reset_gate,
)
_reset_errno = _ntp_nvram_setup.index(
    "rc_service_lifecycle_restore_errno(ntp_reset_errno);", _reset_log
)
_reset_return = _ntp_nvram_setup.index("return ntp_reset_status;", _reset_errno)
assert _reset_gate < _reset_log < _reset_errno < _reset_return
# init_router propagates the NVRAM setup failure before boot services and autostart.
_setup_call = _ntp_init_router.index("nvram_setup_status = nvram_convert_misc_values();")
_setup_gate = _ntp_init_router.index("if (nvram_setup_status != 0)", _setup_call)
_ready_section = _ntp_init_router.index("// system ready")
_autostart = _ntp_init_router.index('system("/usr/bin/copyscripts.sh")')
assert _setup_call < _setup_gate < _ready_section < _autostart
assert "return INIT_ROUTER_RESULT_FATAL;" in _ntp_init_router[_setup_gate:_ready_section]
assert "init_router_ntp_state_reset_succeeded" in _ntp_router_policy
assert "init_router_ntp_state_reset_succeeded" in _ntp_router_test
assert _ntp_dispatcher.count('nvram_set_int("ntp_ready", 0)') == 1
assert "#endif /* PADAVAN_INIT_ROUTER_RESULT_POLICY_H */" in _ntp_router_policy

# A watchdog launcher daemonizes before it publishes its PID. Every failure
# after launching must roll back the late child, not just return to callers.
_start_stop = function_body(_ntp_watchdog, "watchdog_start_rollback_stop(void *context)")
_start_scan = function_body(_ntp_watchdog, "watchdog_start_rollback_scan(void *context, int *scan_error)")
_start_rollback = function_body(_ntp_watchdog, "watchdog_rollback_failed_start(int start_status, int start_errno,")
_start_watchdog = function_body(_ntp_watchdog, "start_watchdog(void)")
assert '#include "detached_daemon_start_policy.h"' in _ntp_watchdog
assert 'watchdog_process_signal_instances(SIGTERM' in _start_stop
assert 'watchdog_process_signal_instances(SIGKILL' in _start_stop
assert 'service_wait_seconds(3)' in _start_stop
assert 'service_wait_seconds(1)' in _start_stop
assert 'kill_services(' not in _start_stop
assert 'watchdog_process_scan(&snapshot, scan_error)' in _start_scan
assert 'process_snapshot_release(&snapshot)' in _start_scan
assert 'detached_daemon_start_rollback_with_grace_ops(' in _start_rollback
assert 'watchdog_start_rollback_wait' in _start_rollback
assert 'PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS' in _start_rollback
assert '3U' in _start_rollback
_start_rollback_wait = function_body(
    _ntp_watchdog, "watchdog_start_rollback_wait(void *context, unsigned int seconds)"
)
assert 'return service_wait_seconds(seconds);' in _start_rollback_wait
assert 'detached_daemon_start_rollback_with_ops(' not in _start_rollback
assert 'watchdog_start_rollback_stop' in _start_rollback
assert 'watchdog_start_rollback_scan' in _start_rollback
assert 'errno = saved_errno;' in _start_rollback
assert _start_watchdog.count('watchdog_rollback_failed_start(') == 6
_ready_scan = function_body(_ntp_watchdog, "watchdog_process_ready_scan(int *scan_error)")
_ready_scan_compact = "".join(_ready_scan.split())
assert 'process_pidfile_read_identity(WD_PID_FILE,"watchdog",&identity)' in _ready_scan_compact
assert 'process_presence_start_pidfile_ready(state,match)' in _ready_scan_compact
assert _start_watchdog.count('watchdog_process_scan(&snapshot, &scan_error)') == 1
assert 'watchdog_process_ready_scan(&scan_error)' in _start_watchdog
for marker in (
    'launch_errno, launch_errno, "launcher"',
    'wait_status, wait_errno, "initial readiness wait"',
    '-1, scan_error, "process inventory"',
    '-1, EIO, "invalid process inventory state"',
    'wait_status, wait_errno, "retry readiness wait"',
    '-1, ETIMEDOUT, "readiness timeout"',
):
    assert marker in _start_watchdog, marker
_action_start = _start_watchdog.index(
    "action = process_presence_start_action_for_state(presence);"
)
_abort_gate_end = _start_watchdog.index("already_running =", _action_start)
_abort_gate = _start_watchdog[_action_start:_abort_gate_end]
assert "if (action == PROCESS_PRESENCE_START_ABORT)" in _abort_gate
assert "return -1;" in _abort_gate
assert "if (!already_running)" in _start_watchdog


# Scheduled radio/guest state is committed only after a durable PID 1 queue
# acceptance. Queue failures must preserve the previous state so the next
# watchdog tick retries the transition.
_schedule_notifier = function_body(
    _ntp_watchdog, "watchdog_queue_state_notification(int *current_state, int requested_state,"
)
_schedule = function_body(_ntp_watchdog, "svc_timecheck(void)")
assert "notify_rc_status(event_name)" in _schedule_notifier
assert "watchdog_notification_state_commit(" in _schedule_notifier
assert _schedule_notifier.index("notify_rc_status(event_name)") < _schedule_notifier.index(
    "watchdog_notification_state_commit("
)
assert "will retry" in _schedule_notifier
# Wireless state sampling moved into one status-bearing per-band helper.
# It must use checked radio/guest readers and only queue verified transitions.
_wireless_schedule = function_body(
    _ntp_watchdog,
    "watchdog_wireless_band_timecheck(int is_5g, int radio_item, int guest_item)",
)
_wireless_schedule_compact = "".join(_wireless_schedule.split())
assert "wireless_watchdog_schedule_snapshot_status(" in _wireless_schedule_compact
assert "status=radio_status;" in _wireless_schedule_compact
assert "status=guest_status;" in _wireless_schedule_compact
assert "wireless_radio_schedule_state_status(" not in _wireless_schedule
assert "wireless_guest_allowed_status(" not in _wireless_schedule
assert "watchdog_wireless_state_change(" in _wireless_schedule

# The new reader captures the radio and guest schedules through one checked
# NVRAM transaction and evaluates both at one shared local minute.
_wireless_source = read("trunk/user/rc/src/net_wifi.c")
_wireless_snapshot = function_body(
    _wireless_source, "wireless_watchdog_schedule_snapshot_status(int is_5g,")
_wireless_snapshot_compact = "".join(_wireless_snapshot.split())
assert _wireless_snapshot_compact.count("nvram_transaction_begin(&transaction)") == 1
assert _wireless_snapshot_compact.count("nvram_transaction_end(&transaction)") == 1
assert "wireless_apcli_snapshot_binary_flag(&transaction,radio_key,&radio_enabled)" in _wireless_snapshot_compact
assert _wireless_snapshot_compact.count("wireless_watchdog_schedule_read_value(&transaction,") == 7
assert "wireless_radio_schedule_read_value(&transaction," not in _wireless_snapshot_compact
assert "wireless_guest_schedule_band_keys(is_5g,&guest_enabled_key,&guest_date_key,&guest_weekday_key,&guest_weekend_key)" in _wireless_snapshot_compact
assert "wireless_watchdog_schedule_read_value(&transaction,guest_enabled_key,guest_enabled_value,sizeof(guest_enabled_value))" in _wireless_snapshot_compact
assert "watchdog_wireless_guest_enable_status(guest_read_status,guest_parse_status)" in _wireless_snapshot_compact
assert "rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,&transaction,guest_enabled_key" not in _wireless_snapshot_compact
assert "wireless_guest_schedule_read_value(&transaction," not in _wireless_snapshot_compact
assert _wireless_snapshot_compact.count("wireless_guest_schedule_time_allowed(") == 2
assert _wireless_snapshot_compact.count("if(time(&now)==(time_t)-1)") == 1
assert _wireless_snapshot_compact.count("localtime(&now)") == 1
assert _wireless_snapshot_compact.count("weekday,hour,minute") == 2
assert "wireless_watchdog_schedule_snapshot_resolve(" in _wireless_snapshot_compact
_wireless_policy = read("trunk/user/rc/src/wireless_radio_policy.h")
_wireless_test = read("trunk/user/rc/src/tests/wireless_radio_policy.c")
assert "wireless_watchdog_schedule_snapshot_resolve" in _wireless_policy
assert "test_watchdog_schedule_snapshot_resolve_keeps_radio_and_guest_status_separate" in _wireless_test
assert "watchdog_queue_state_notification(&svcStatus[radio_item]" in _wireless_schedule
assert "watchdog_queue_state_notification(&svcStatus[guest_item]" in _wireless_schedule
for lossy in (
    "get_enabled_radio_wl(",
    "get_enabled_radio_rt(",
    "is_guest_allowed_wl(",
    "is_guest_allowed_rt(",
):
    assert lossy not in _wireless_schedule
assert "preserving cached state" in _wireless_schedule
assert "watchdog_nvram_read_int_status(reload_key, 0, &reload_marker)" in _wireless_schedule
assert "watchdog_wireless_reload_marker_status(" in _wireless_schedule
assert "nvram_match(reload_key" not in _wireless_schedule
assert "if (reload_required)" in _wireless_schedule
assert "notify_rc(" not in _schedule
_schedule_policy = read("trunk/user/rc/src/watchdog_signal_policy.h")
_schedule_test = read("trunk/user/rc/src/tests/watchdog_signal_policy.c")
assert "watchdog_notification_state_commit" in _schedule_policy
assert "test_scheduled_state_commits_only_after_pid1_accepts_notification" in _schedule_test


# A dedicated standard signal identifies each Wi-Fi band. Avoid shared NVRAM
# selector state: concurrent 2.4/5 GHz events must remain independently pending.
_wifi_signal_policy = read("trunk/user/rc/src/watchdog_signal_policy.h")
_wifi_signal_test = read("trunk/user/rc/src/tests/watchdog_signal_policy.c")
_wifi_notify = function_body(_ntp_watchdog, "notify_watchdog_wifi(int is_5ghz)")
assert "watchdog_wifi_signal_number(is_5ghz)" in _wifi_notify
assert "watchdog_wifi_notification_error(" in _wifi_notify
assert _wifi_notify.count("process_pidfile_signal(") == 2
assert _wifi_notify.index("process_pidfile_signal(") < _wifi_notify.index(
    "start_status = start_watchdog();"
) < _wifi_notify.rindex("process_pidfile_signal(")
assert "signal_errno == ENOENT || signal_errno == ESRCH" in _wifi_notify
assert "errno = operation_error;" in _wifi_notify
assert "return operation_error;" in _wifi_notify
assert "watchdog_wifi_notification_error(" in _wifi_signal_policy
assert "test_wifi_notification_restarts_missing_watchdog_and_retries_signal" in _wifi_signal_test
assert "nvram_set_int_temp" not in _wifi_notify
assert "wd_notify_id" not in _ntp_watchdog
assert "return is_5ghz ? SIGUSR2 : SIGUSR1;" in _wifi_signal_policy
assert "test_wifi_band_signals_are_independent" in _wifi_signal_test
assert "case SIGUSR1:" in _wifi_signal_policy
assert "case SIGUSR2:" in _wifi_signal_policy
assert "WD_PENDING_WIFI2_STATE" in _wifi_signal_policy
assert "WD_PENDING_WIFI5_STATE" in _wifi_signal_policy


# Each receiver is band-specific and performs no selector read or other
# persistent-state lookup before dispatching its own cached-state update.
_wifi2_dispatch = function_body(_ntp_watchdog, "watchdog_on_wifi2_signal(void)")
_wifi5_dispatch = function_body(_ntp_watchdog, "watchdog_on_wifi5_signal(void)")
assert "update_svc_status_wifi2();" in _wifi2_dispatch
assert "update_svc_status_wifi5();" in _wifi5_dispatch
assert "nvram_" not in _wifi2_dispatch
assert "nvram_" not in _wifi5_dispatch


# Firmware-update stop_misc() removes ntpd only as a watchdog-owned one-shot
# client. Rollback restores the scheduler, not a separate persistent NTP daemon.
_ntp_services = read("trunk/user/rc/src/services.c")
_ntpd_source = read("trunk/user/busybox/busybox-1.24.x/networking/ntpd.c")
_ntp_stop_misc = function_body(_ntp_services, "stop_misc(void)")
_ntp_lifecycle_policy = read("trunk/user/rc/src/service_lifecycle_policy.h")
_ntp_refresh = function_body(_ntp_watchdog, "refresh_ntp(void)")
_ntp_handler = function_body(_ntp_watchdog, "ntpc_handler(void)")
_ntp_inet = function_body(_ntp_watchdog, "inet_handler(int is_ap_mode)")
_ntp_tick = function_body(_ntp_watchdog, "watchdog_on_timer(void)")
_ntp_watchdog_main = function_body(_ntp_watchdog, "watchdog_main(int argc, char *argv[])")
_ntp_restore_misc = function_body(
    _ntp_dispatcher, "firmware_update_restore_misc_services(int restore_detect_wan)"
)
_ntpd_compact = " ".join(_ntpd_source.split())

assert 'char *supervisor_svcs[] = { "gpio_btn", "watchdog", NULL };' in _ntp_stop_misc
assert 'char *dependent_svcs[] = { "ntpd", "detect_wan", NULL };' in _ntp_stop_misc
assert "service_lifecycle_dependent_stop_allowed(int prerequisite_stop_status)" in _ntp_lifecycle_policy
assert "return prerequisite_stop_status == SERVICE_LIFECYCLE_STOPPED;" in _ntp_lifecycle_policy
_ntp_supervisor_call = "supervision_stop_status = kill_services(supervisor_svcs, 4, 1);"
_ntp_dependency_gate = "if (service_lifecycle_dependent_stop_allowed(supervision_stop_status))"
assert _ntp_supervisor_call in _ntp_stop_misc
assert _ntp_dependency_gate in _ntp_stop_misc
assert _ntp_stop_misc.index(_ntp_supervisor_call) < _ntp_stop_misc.index(_ntp_dependency_gate)
_ntp_allow_start = _ntp_stop_misc.index(_ntp_dependency_gate)
_ntp_else_start = _ntp_stop_misc.index("} else {", _ntp_allow_start)
_ntp_skipdb_start = _ntp_stop_misc.index("#if defined(APP_SKIPDBV2)", _ntp_else_start)
_ntp_allow_branch = _ntp_stop_misc[_ntp_allow_start:_ntp_else_start]
_ntp_deferred_branch = _ntp_stop_misc[_ntp_else_start:_ntp_skipdb_start]
assert "kill_services(dependent_svcs, 4, 1)" in _ntp_allow_branch
assert "kill_services(detect_wan_svcs, 4, 1)" in _ntp_deferred_branch
assert "kill_services(dependent_svcs, 4, 1)" not in _ntp_deferred_branch
assert _ntp_stop_misc.index("record_service_stop_status(&stop_status, &stop_errno,") < _ntp_allow_start
assert 'result = eval("/usr/sbin/ntpd", "-qt", "-S", NTPC_DONE_SCRIPT, "-p", ntp_server);' in _ntp_refresh
assert _ntp_watchdog.count('eval("/usr/sbin/ntpd"') == 1
assert "Quit after clock is set" in _ntpd_source
assert _ntpd_compact.count("if (option_mask32 & OPT_q) {") == 2
assert 'run_script("step", offset); /* We were only asked to set time once. Done. */ exit(0);' in _ntpd_compact
assert 'run_script("step", offset); exit(0);' in _ntpd_compact
assert "static int ntpc_timer = -1;" in _ntp_watchdog
assert "ntp_period < 1" in _ntp_handler
assert "ntpc_timer = (ntpc_timer + 1) % ntp_period;" in _ntp_handler
assert "if (ntpc_timer == 0)" in _ntp_handler
assert "refresh_ntp();" in _ntp_handler
assert "ntpc_handler();" in _ntp_inet
assert "inet_handler(is_ap_mode);" in _ntp_tick
assert "start_watchdog();" in _ntp_restore_misc
assert 'eval("/usr/sbin/ntpd"' not in _ntp_restore_misc
assert "wd_alarmtimer(WD_NORMAL_PERIOD, 0)" in _ntp_watchdog_main
assert "watchdog_on_timer();" in _ntp_watchdog_main
assert "one-shot" in _ntp_restore_misc and '"-qt"' in _ntp_restore_misc
print("Firmware-update NTP rollback contract: PASS")
