#!/usr/bin/env python3
"""Source and call-path contract for GPIO button daemon startup supervision."""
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
        elif state in ("string", "char"):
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


gpio = read("trunk/user/rc/src/gpio_btn.c")
btn_action = read("trunk/user/rc/src/btn_action.c")
factory_reset_policy = read("trunk/user/rc/src/factory_reset_policy.h")
factory_reset_test = read("trunk/user/rc/src/tests/factory_reset_policy.c")
storage_script = read("trunk/user/scripts/files/sbin/mtd_storage.sh")
policy = read("trunk/user/rc/src/gpio_btn_daemon_policy.h")
signal_policy = read("trunk/user/rc/src/gpio_btn_signal_policy.h")
signal_test = read("trunk/user/rc/src/tests/gpio_btn_daemon_policy.c")
lock_policy = read("trunk/user/rc/src/gpio_btn_instance_lock_policy.h")
lock_test = read("trunk/user/rc/src/tests/gpio_btn_instance_lock_policy.c")
wait_policy = read("trunk/user/rc/src/service_wait_policy.h")
process_inventory = read("trunk/user/shared/src/process_inventory.h")
test = read("trunk/user/rc/src/tests/gpio_btn_daemon_policy.c")
timing_policy = read("trunk/user/rc/src/gpio_btn_timing_policy.h")
timing_test = read("trunk/user/rc/src/tests/gpio_btn_timing_policy.c")
services = read("trunk/user/rc/src/services.c")
header = read("trunk/user/rc/src/rc.h")
wan_toggle_policy = read("trunk/user/rc/src/wan_button_toggle_policy.h")
wan_toggle_test = read("trunk/user/rc/src/tests/wan_button_toggle_policy.c")
dispatcher = read("trunk/user/rc/src/rc.c")
shutils = read("trunk/user/shared/src/shutils.c")
shutils_header = read("trunk/user/shared/src/shutils.h")
makefile = read("trunk/user/rc/src/Makefile")
package_makefile = read("trunk/user/rc/Makefile")
workflow = read(".github/workflows/gpio-btn-lifecycle.yml")

assert '#include "gpio_btn_daemon_policy.h"' in gpio
assert '#include "service_start_status.h"' in gpio
assert '#include "gpio_btn_timing_policy.h"' in gpio
assert "#include \"process_inventory.h\"" in policy
assert "#define GPIO_BTN_START_WAIT_ATTEMPTS 4" in policy
assert "daemon_presence == PROCESS_PRESENCE_RUNNING" in policy
assert "daemon_presence == PROCESS_PRESENCE_ABSENT" in policy
assert "return EIO;" in policy
assert "PROCESS_PRESENCE_UNKNOWN" in process_inventory
assert "process_snapshot_release" in process_inventory

presence_helper = function_body(gpio, "gpio_btn_process_presence(int *scan_error)")
assert 'process_inventory_scan("gpio_btn", &snapshot)' in presence_helper
assert "*scan_error = snapshot.error;" in presence_helper
assert presence_helper.index("*scan_error = snapshot.error;") < presence_helper.index("process_snapshot_release(&snapshot)")

start = function_body(gpio, "int start_gpio_btn(void)")
existing = start.index("presence = gpio_btn_process_presence(&scan_error);")
preflight_status = start.index("gpio_btn_start_preflight_scan_status(", existing)
running_gate = start.index("presence == PROCESS_PRESENCE_RUNNING", preflight_status)
running_ready = start.index("gpio_btn_wait_for_ready(0)", running_gate)
absent_gate = start.index("presence == PROCESS_PRESENCE_ABSENT", running_ready)
invalid_state_gate = start.index("presence != PROCESS_PRESENCE_UNKNOWN", absent_gate)
preflight_wait = start.index("status = gpio_btn_startup_wait();", invalid_state_gate)
launch = start.index('launch_status = eval("/sbin/gpio_btn");')
assert (
    existing < preflight_status < running_gate < running_ready < absent_gate <
    invalid_state_gate < preflight_wait < launch
)
launch_errno_reset = start.rindex("errno = 0;", 0, launch)
launch_errno_capture = start.index("launch_errno = errno;", launch)
launch_error = start.index("if (launch_status != 0)", launch)
launch_failure_errno = start.index(
    "start_errno = rc_service_eval_failure_errno(launch_status, launch_errno);",
    launch_error,
)
assert launch_errno_reset < launch < launch_errno_capture < launch_error < launch_failure_errno
assert "(launch_status > 0 ? launch_status : EIO)" not in start
service_wait = function_body(gpio, "static int\ngpio_btn_service_wait(void *context, unsigned int seconds)\n{")
startup_wait = function_body(gpio, "gpio_btn_startup_wait(void)")
assert '#include "service_wait_policy.h"' in gpio
assert "return service_wait_seconds(seconds);" in service_wait
assert "gpio_btn_start_wait_status_with(" in startup_wait
assert "gpio_btn_service_wait" in startup_wait
assert "SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy
assert "seconds = remaining;" in wait_policy

ready_wait = function_body(gpio, "gpio_btn_wait_for_ready(int wait_for_startup)")
ready_compact = "".join(ready_wait.split())
assert "gpio_btn_process_presence(&scan_error)" in ready_wait
assert "gpio_btn_start_scan_retryable_unknown(presence,scan_error)" in ready_compact
assert "gpio_btn_instance_lock_probe(GPIO_BTN_READY_LOCK_FILE,&ready)" in ready_compact
assert "gpio_btn_start_readiness_status(0,presence,ready)" in ready_compact
assert "attempt+1<GPIO_BTN_START_WAIT_ATTEMPTS" in ready_compact
assert "errno=ETIMEDOUT;" in ready_compact
assert "gpio_btn_startup_wait()" in ready_wait

launch_ready = start.index("status = gpio_btn_wait_for_ready(1);", launch_error)
ready_error = start.index("if (status != 0)", launch_ready)
ready_errno = start.index("start_errno = errno > 0 ? errno : status;", ready_error)
ready_recover = start.index("status = gpio_btn_start_failure_recover(status, start_errno);", ready_errno)
ready_log = start.index('logmessage("gpio_btn", "Button daemon did not publish readiness', ready_recover)
ready_return = start.index("return status;", ready_log)
assert launch_error < launch_ready < ready_error < ready_errno < ready_recover < ready_log < ready_return
assert "gpio_btn_start_failure_status(status, start_errno)" in start
failure_recover = start.index("status = gpio_btn_start_failure_recover(status, start_errno);", launch_error)
failure_normalize = start.index("status = gpio_btn_start_failure_status(status, start_errno);", failure_recover)
failure_log = start.index('logmessage("gpio_btn", "Failed to launch button service', failure_normalize)
failure_return = start.index("return status;", failure_log)
assert failure_recover < failure_normalize < failure_log < failure_return
assert start.count("gpio_btn_start_failure_recover(status, start_errno)") == 2
assert "gpio_btn_start_failure_status" in policy
assert "test_negative_launcher_failure_uses_saved_errno" in test
assert "test_negative_launcher_failure_uses_saved_errno() == 0" in test
assert "test_eval_launcher_exit_status_is_not_errno" in test
assert "test_eval_launcher_exit_status_is_not_errno() == 0" in test
assert "rc_service_eval_failure_errno(17, 0) == EIO" in test
assert "gpio_btn_start_readiness_status" in policy
assert "test_ready_lock_is_required_for_a_running_daemon" in test
assert "gpio_btn_instance_lock_probe_with_ops" in lock_policy
assert "test_probe_distinguishes_ready_from_unready_lock" in lock_test
assert "test_probe_rejects_symlink_and_bad_arguments" in lock_test

boot_start = function_body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
boot_compact = "".join(boot_start.split())
assert "intgpio_btn_start_status,gpio_btn_start_errno;" in boot_compact
assert "errno=0;gpio_btn_start_status=start_gpio_btn();gpio_btn_start_errno=errno;" in boot_compact
assert (
    "start_status=rc_service_start_status_with_errno("
    "start_status,gpio_btn_start_status,gpio_btn_start_errno);"
) in boot_compact
assert "rc_first_service_start_status(start_status,start_gpio_btn())" not in boot_compact
assert "if (presence == PROCESS_PRESENCE_UNKNOWN)" in ready_wait
assert start.count("gpio_btn_start_failure_recover(status, start_errno)") == 2
rollback_stop = function_body(gpio, "gpio_btn_start_rollback_stop(void *context)")
rollback_scan = function_body(gpio, "gpio_btn_start_rollback_scan(void *context, int *scan_error)")
rollback = function_body(gpio, "gpio_btn_start_failure_recover(int failure_status, int failure_errno)")
assert 'kill_services(service_names, 3, 1)' in rollback_stop
assert 'strcmp((const char *)context, "gpio_btn")' in rollback_stop
assert 'gpio_btn_process_presence(scan_error)' in rollback_scan
assert 'detached_daemon_start_rollback_with_grace_ops(' in rollback
assert 'gpio_btn_start_rollback_stop' in rollback
assert 'gpio_btn_start_rollback_scan' in rollback
assert 'gpio_btn_service_wait' in rollback
assert 'PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS' in rollback
assert '3U' in rollback
assert 'errno = saved_errno;' in rollback
assert "sleep(" not in start
assert "pids(" not in start
assert "return status;" in start
assert "Button daemon did not publish readiness" in start
assert "Cannot verify button daemon state" in start

main = function_body(gpio, "int btn_main(int argc, char *argv[])")
main_compact = "".join(main.split())
assert "static int gpio_btn_ready_lock_fd = -1;" in gpio
assert 'GPIO_BTN_READY_LOCK_FILE "/tmp/gpio_btn.ready"' in gpio
assert main_compact.index("daemon(0,0)") < main_compact.index(
    "gpio_btn_instance_lock_acquire(GPIO_BTN_INSTANCE_LOCK_FILE,&gpio_btn_instance_lock_fd)"
) < main_compact.index("fd=btn_uevent_init()") < main_compact.index(
    "memset(&btn_ev,0,sizeof(btn_ev))"
) < main_compact.index(
    "gpio_btn_instance_lock_acquire(GPIO_BTN_READY_LOCK_FILE,&gpio_btn_ready_lock_fd)"
) < main_compact.index('logmessage("gpio_btn","servicestarted.")')
assert "Cannot publish button daemon readiness" in main
signal_setup = function_body(
    gpio,
    "gpio_btn_signal_setup_operation(void *context,"
)
signal_gate = main.index("signal_status = gpio_btn_signal_setup_status_with(")
signal_failure = main.index("if (signal_status != 0)", signal_gate)
signal_return = main.index("return EXIT_FAILURE;", signal_failure)
daemon_start = main.index("if (daemon(0, 0) < 0)")
assert signal_gate < signal_failure < signal_return < daemon_start
assert "sigemptyset(&sa.sa_mask)" not in main
assert "sigaction(SIGTERM, &sa, NULL)" not in main
assert "sigaction(SIGINT, &sa, NULL)" not in main
assert "return sigemptyset(&sa->sa_mask);" in signal_setup
assert "return sigaction(SIGTERM, sa, NULL);" in signal_setup
assert "return sigaction(SIGINT, sa, NULL);" in signal_setup
assert "gpio_btn_signal_setup_status_with(" in signal_policy
assert "error = errno > 0 ? errno : EIO;" in signal_policy
assert "test_signal_setup_runs_all_required_operations" in signal_test
assert "test_signal_setup_failure_stops_before_daemonization" in signal_test
assert main.index("daemon(0, 0)") < main.index("fd = btn_uevent_init()")
assert main.index("fd = btn_uevent_init()") < main.index('logmessage("gpio_btn", "service started.")')
socket_init = function_body(gpio, "static int btn_uevent_init(void)")
assert "socket(PF_NETLINK" in socket_init
assert "bind(fd," in socket_init
assert "setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO" in socket_init
assert "tv.tv_usec = GPIO_BTN_HOLD_INTERVAL_US;" in socket_init
assert "exit(1);" in socket_init
assert "exit(EXIT_FAILURE);" in socket_init

# eval() waits for the initial exec'd rc process, while daemon() detaches its
# child. The caller therefore needs an independent process-presence check.
assert '#define eval(cmd, args...)' in shutils_header
assert "_eval(argv, NULL, 0, NULL)" in shutils_header
eval_body = function_body(shutils, "_eval(char *const argv[], char *path, int timeout, int *ppid)")
eval_compact = " ".join(eval_body.split())
wait_policy_source = Path("trunk/user/shared/src/shutils_sync_wait_policy.h").read_text()
wait_policy = function_body(wait_policy_source, "shutils_sync_waitpid_with_retry(")
wait_adapter = function_body(shutils, "static pid_t\nshutils_waitpid_call(")
wait_status_source = Path(
    "trunk/user/shared/src/shutils_eval_wait_status_policy.h"
).read_text()
wait_status_body = function_body(
    wait_status_source, "shutils_eval_wait_status_result("
)
assert '#include "shutils_eval_wait_status_policy.h"' in shutils
assert "shutils_sync_waitpid_with_retry( pid, &status, shutils_waitpid_call, NULL)" in eval_compact
assert "waitpid(pid, &status, 0)" not in eval_compact
assert "return waitpid(child_pid, status, options);" in wait_adapter
assert "process_io_retry_interrupted(&interruptions)" in wait_policy
assert "return shutils_eval_wait_status_result(status);" in eval_body
assert "if (WIFEXITED(wait_status))" in wait_status_body
assert "return WEXITSTATUS(wait_status);" in wait_status_body
assert "errno = EIO;" in wait_status_body and "return EIO;" in wait_status_body
assert "daemon(0, 0)" in main

services_start = function_body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
gpio_btn_start_call = "gpio_btn_start_status = start_gpio_btn();"
gpio_btn_start_at = services_start.index(gpio_btn_start_call)
gpio_btn_start_clear = services_start.rfind("errno = 0;", 0, gpio_btn_start_at)
gpio_btn_start_capture = services_start.index(
    "gpio_btn_start_errno = errno;", gpio_btn_start_at
)
gpio_btn_start_merge = services_start.index(
    "start_status = rc_service_start_status_with_errno(",
    gpio_btn_start_capture,
)
assert (
    gpio_btn_start_clear < gpio_btn_start_at
    < gpio_btn_start_capture < gpio_btn_start_merge
)
assert (
    "start_status, gpio_btn_start_status, gpio_btn_start_errno);"
    in services_start[gpio_btn_start_merge:]
)
assert "int  start_gpio_btn(void);" in header
assert '"gpio_btn"' in dispatcher
assert "gpio_btn.o" in makefile
assert '$(LN) rc $(ROMFSDIR)/sbin/gpio_btn' in package_makefile

for marker in (
    "test_running_daemon_satisfies_start",
    "test_missing_daemon_fails_start",
    "test_launcher_error_is_preserved",
    "test_unknown_inventory_fails_closed",
    "test_startup_wait_status_preserves_interruption",
    "PROCESS_PRESENCE_UNKNOWN",
    "GPIO button daemon startup and signal setup fail-closed policies: PASS",
):
    assert marker in test, marker

# The initial press is tick one: include the full 700-799 ms bucket and exclude 800 ms.
assert "#define GPIO_BTN_HOLD_INTERVAL_US 100000" in timing_policy
assert "#define GPIO_BTN_SHORT_MAX_COUNT 8" in timing_policy
update = function_body(gpio, "static void btn_update_press_count")
assert "gpio_btn_elapsed_count(sec, nsec)" in update
assert "gpio_btn_reset_press_count(count)" in update
assert "gpio_btn_long_press_count(count)" in update
press = function_body(gpio, "static void btn_ev_handle")
assert "gpio_btn_elapsed_count(0, 0)" in press
release = function_body(gpio, "static void btn_released_handle")
assert "gpio_btn_short_press_count(count)" in release
assert "gpio_btn_long_press_count(count)" in release
assert "gpio_btn_reset_press_count(count)" in release
assert "CANCEL_COUNT" not in gpio and "LONG_COUNT" not in gpio and "RESET_COUNT" not in gpio
for marker in (
    "test_short_press_deadline",
    "699999999LL",
    "700000000LL",
    "799999999LL",
    "800000000LL",
    "gpio_btn_elapsed_count(2, 999999999LL)",
    "gpio_btn_elapsed_count(3, 0)",
    "gpio_btn_elapsed_count(4, 999999999LL)",
    "gpio_btn_elapsed_count(5, 0)",
    "test_clock_delta_normalization_and_saturation",
    "GPIO button hold timing and threshold policy: PASS",
):
    assert marker in timing_test, marker
assert "gpio_btn_timing_policy.c" in workflow

# A failed flash erase must not commit the NVRAM reset marker or signal PID 1.
assert '#include "factory_reset_policy.h"' in btn_action
erase_storage_body = function_body(dispatcher, "int\nerase_storage(void)")
erase_storage_compact = "".join(erase_storage_body.split())
assert "intwait_status,command_errno,status;" in erase_storage_compact
assert "errno=0;" in erase_storage_compact
assert 'wait_status=doSystem("/sbin/mtd_storage.sh%s","erase");' in erase_storage_compact
assert "command_errno=errno;" in erase_storage_compact
assert "status=rc_service_system_command_status(wait_status,command_errno);" in erase_storage_compact
assert "if(status!=0)errno=status;" in erase_storage_compact
assert "returnstatus;" in erase_storage_compact
assert erase_storage_compact.index("wait_status=doSystem(") < erase_storage_compact.index("command_errno=errno;") < erase_storage_compact.index("rc_service_system_command_status(") < erase_storage_compact.index("returnstatus;")
assert "int erase_storage(void);" in header

reset_restore = function_body(btn_action, "btn_reset_restore_rstats(void)")
assert "start_status = start_rstats();" in reset_restore
assert 'nvram_match("rstats_enable", "1")' not in reset_restore
assert "if (start_status != 0)" in reset_restore
reset_action = function_body(btn_action, "int\nbtn_reset_action(void)")
storage_call = reset_action.index("storage_status = erase_storage();")
storage_gate = reset_action.index("factory_reset_storage_allows_nvram(storage_status)")
nvram_call = reset_action.index("nvram_status = erase_nvram();")
reboot_gate = reset_action.index("factory_reset_results_allow_reboot(storage_status, nvram_status)")
exit_call = reset_action.index("exit_status = sys_exit();")
assert storage_call < storage_gate < nvram_call < reboot_gate < exit_call
assert reset_action.count("btn_reset_restore_rstats();") == 3
assert "return storage_status;" in reset_action
assert "return nvram_status;" in reset_action
assert "return exit_status;" in reset_action

mode_gate = function_body(btn_action, "ez_action_router_mode_allowed(")
assert "get_ap_mode_status(&is_ap_mode)" in mode_gate
assert "wan_button_router_action_status(" in mode_gate
assert "if (status != 0)" in mode_gate
assert "cannot determine router/AP mode; skipping WAN button action" in mode_gate
assert "test_router_mode_gate_requires_a_successful_checked_read" in wan_toggle_test
assert "wan_button_router_action_status" in wan_toggle_policy
for action, label in (
    ("ez_action_wan_down(void)", "WAN disconnect"),
    ("ez_action_wan_reconnect(void)", "WAN reconnect"),
    ("ez_action_wan_toggle(void)", "WAN toggle"),
):
    action_body = function_body(btn_action, action)
    assert 'ez_action_router_mode_allowed("' + label + '")' in action_body
    assert "get_ap_mode()" not in action_body

wan_toggle_action = function_body(btn_action, "ez_action_wan_toggle(void)")
assert '#include "wan_button_toggle_policy.h"' in btn_action
assert "char wan_ifname[IFNAMSIZ];" in wan_toggle_action
assert "get_man_ifname(0)" not in wan_toggle_action
assert 'get_wan_unit_value_copy_status(\n\t\t0, "ifname"' in wan_toggle_action
assert "wan_button_toggle_decide_checked_interface(" in wan_toggle_action
assert "errno ? errno : EIO" in wan_toggle_action
assert "get_interface_flags(wan_ifname)" in wan_toggle_action
assert "is_interface_up(" not in wan_toggle_action
assert wan_toggle_action.index("get_wan_unit_value_copy_status(") < wan_toggle_action.index("get_interface_flags(wan_ifname)")
assert wan_toggle_action.index("get_interface_flags(wan_ifname)") < wan_toggle_action.index("wan_button_toggle_decide_checked_interface(")
assert "ifname_read_status == 0 && wan_ifname[0]" in wan_toggle_action
assert "ifname_read_status, wan_ifname, probe_status" in wan_toggle_action
assert "wan_button_toggle_decide_checked_interface" in wan_toggle_policy
assert "ifname_read_status != 0" in wan_toggle_policy
assert "ifname[0] == '\\0'" in wan_toggle_policy
assert "test_checked_ifname_absence_is_distinct_from_nvram_read_failure" in wan_toggle_test
assert wan_toggle_action.index("if (status != 0)") < wan_toggle_action.index("stop_wan();")
assert wan_toggle_action.index("if (status != 0)") < wan_toggle_action.index("full_restart_wan();")
assert "probe_status == ENODEV || probe_status == ENXIO" in wan_toggle_policy
for marker in (
    "test_verified_interface_state_selects_one_action",
    "test_only_absent_interface_errors_keep_reconnect_semantics",
    "test_probe_errors_suppress_both_wan_actions",
    "test_invalid_output_is_rejected",
    "WAN button toggle fail-closed policy: PASS",
):
    assert marker in wan_toggle_test, marker
assert "wan_button_toggle_policy.c" in workflow
# Do not discard the final status of state-changing WAN/shutdown button actions.
usb_remove_action = function_body(btn_action, "ez_action_usb_saferemoval(int port)")
assert "status = safe_remove_usb_device(port, NULL);" in usb_remove_action
assert 'ez_action_log_failure("USB safe removal", status);' in usb_remove_action
assert "static void\nez_action_log_failure(" in btn_action
script_action = function_body(btn_action, "ez_action_user_script(int script_param)")
script_presence = script_action.index(
    "status = check_if_file_exist_status(ez_script, &script_exists);"
)
script_probe_error = script_action.index("if (status != 0)", script_presence)
script_probe_log = script_action.index(
    'ez_action_log_failure("user button script inspection", status);',
    script_probe_error,
)
script_probe_return = script_action.index("return;", script_probe_log)
script_absent_gate = script_action.index("if (!script_exists)", script_probe_return)
script_launch = script_action.index('status = doSystem("%s %d", ez_script, script_param);')
assert (
    script_presence < script_probe_error < script_probe_log < script_probe_return
    < script_absent_gate < script_launch
)
assert "check_if_file_exist(ez_script)" not in script_action
assert 'ez_action_log_failure("user button script", status);' in script_action
result_logger = function_body(btn_action, "ez_action_log_failure(")
assert "if (status != 0)" in result_logger
assert '"Button action %s failed (status=%d)"' in result_logger
for action, signature, call in (
    ("WAN disconnect", "ez_action_wan_down(void)", "status = stop_wan();"),
    ("WAN reconnect", "ez_action_wan_reconnect(void)", "status = full_restart_wan();"),
):
    action_body = function_body(btn_action, signature)
    assert call in action_body
    assert 'ez_action_log_failure("' + action + '", status);' in action_body
toggle_action = function_body(btn_action, "ez_action_wan_toggle(void)")
assert toggle_action.count("ez_action_log_failure(") == 2
assert toggle_action.count("status = stop_wan();") == 1
assert toggle_action.count("status = full_restart_wan();") == 1
shutdown_action = function_body(btn_action, "ez_action_shutdown(void)")
assert "status = sys_stop();" in shutdown_action
assert 'ez_action_log_failure("shutdown", status);' in shutdown_action

long_event = function_body(btn_action, "void\nbtn_event_long(int btn_id)")
assert "case 15: // Reset settings" in long_event
assert "btn_reset_action();" in long_event
assert "erase_nvram();" not in long_event and "erase_storage();" not in long_event
reset_release = function_body(gpio, "static void btn_released_handle")
assert "reset_status = btn_reset_action();" in reset_release
assert "if (reset_status != 0)" in reset_release
assert "LED_CONTROL(LED_PWR, get_state_led_pwr());" in reset_release

for marker in (
    "test_storage_failure_blocks_nvram_reset",
    "test_both_persistent_steps_gate_reboot",
    "Factory reset fail-closed sequencing policy: PASS",
):
    assert marker in factory_reset_test, marker

erase_start = storage_script.index("func_erase()")
erase_end = storage_script.index("\nfunc_reset()", erase_start)
erase_script = storage_script[erase_start:erase_end]
erase_branch_start = storage_script.index("\nerase)\n")
erase_branch_end = storage_script.index("\nreset)\n", erase_branch_start)
erase_case = storage_script[erase_branch_start:erase_branch_end]
assert "func_stop_apps" in erase_script
assert "mtd_write erase" in erase_script
assert "result=1" in erase_script
assert "func_erase" in erase_case
assert "exit $result" in storage_script

paths = (
    ".github/workflows/gpio-btn-lifecycle.yml",
    "trunk/user/rc/src/gpio_btn.c",
    "trunk/user/rc/src/gpio_btn_instance_lock_policy.h",
    "trunk/user/rc/src/tests/gpio_btn_instance_lock_policy.c",
    "trunk/user/rc/src/btn_action.c",
    "trunk/user/rc/src/wan_button_toggle_policy.h",
    "trunk/user/rc/src/tests/wan_button_toggle_policy.c",
    "trunk/user/rc/src/factory_reset_policy.h",
    "trunk/user/rc/src/tests/factory_reset_policy.c",
    "trunk/user/scripts/files/sbin/mtd_storage.sh",
    "trunk/user/rc/src/gpio_btn_daemon_policy.h",
    "trunk/user/rc/src/gpio_btn_signal_policy.h",
    "trunk/user/rc/src/tests/gpio_btn_daemon_policy.c",
    "trunk/user/rc/src/gpio_btn_timing_policy.h",
    "trunk/user/rc/src/tests/gpio_btn_timing_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/service_lifecycle_policy.h",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/Makefile",
    "trunk/user/rc/Makefile",
    "trunk/user/shared/src/pids.c",
    "trunk/user/shared/src/shutils.c",
    "trunk/user/shared/src/shutils.h",
    "trunk/user/shared/src/shutils_eval_wait_status_policy.h",
    "scripts/check_gpio_btn_lifecycle.py",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

misc_stop_source = (ROOT / "trunk/user/rc/src/services.c").read_text()
lifecycle_policy = (ROOT / "trunk/user/rc/src/service_lifecycle_policy.h").read_text()
gpio_source = (ROOT / "trunk/user/rc/src/gpio_btn.c").read_text()
dispatcher_source = (ROOT / "trunk/user/rc/src/rc.c").read_text()

skipdb_start = function_body(misc_stop_source, "int\nstart_skipdbv2(void)")
misc_stop = function_body(misc_stop_source, "stop_misc(void)")
shutdown = function_body(dispatcher_source, "shutdown_router(int level)")
button_signal_handler = function_body(gpio_source, "static void sig_handle(int signum)")

assert 'char *supervisor_svcs[] = { "gpio_btn", "watchdog", NULL };' in misc_stop
assert 'char *dependent_svcs[] = { "ntpd", "detect_wan", NULL };' in misc_stop
assert "int supervision_stop_status;" in misc_stop
assert "int stop_status = 0;" in misc_stop
assert "int stop_errno = 0;" in misc_stop
assert "errno = 0;" in misc_stop
assert "supervision_stop_status = kill_services(supervisor_svcs, 4, 1);" in misc_stop
assert "record_service_stop_status(&stop_status, &stop_errno," in misc_stop
assert "service_lifecycle_dependent_stop_allowed(supervision_stop_status)" in misc_stop
assert "service_lifecycle_dependent_stop_allowed(int prerequisite_stop_status)" in lifecycle_policy
assert "return prerequisite_stop_status == SERVICE_LIFECYCLE_STOPPED;" in lifecycle_policy
_allow_gate = misc_stop.index("service_lifecycle_dependent_stop_allowed(supervision_stop_status)")
_else_gate = misc_stop.index("} else {", _allow_gate)
_skipdb_gate = misc_stop.index("#if defined(APP_SKIPDBV2)", _else_gate)
_allow_stop = misc_stop[_allow_gate:_else_gate]
_deferred_stop = misc_stop[_else_gate:_skipdb_gate]
assert "kill_services(dependent_svcs, 4, 1)" in _allow_stop
assert "kill_services(detect_wan_svcs, 4, 1)" in _deferred_stop
assert "kill_services(dependent_svcs, 4, 1)" not in _deferred_stop
assert misc_stop.index("record_service_stop_status(&stop_status, &stop_errno,") < _allow_gate
assert 'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "SkipDBv2", stop_skipdbv2())' in misc_stop
assert "errno = stop_errno;" in misc_stop
assert "return stop_status;" in misc_stop
assert '#if defined(APP_SKIPDBV2)\nint start_skipdbv2(void);\n#endif' in header
assert 'optional_daemon_start_status("SkipDBv2", "skipd")' in skipdb_start
assert 'doSystem("/usr/sbin/skipd -d /etc/storage/db")' in skipdb_start
assert "process_presence_start_postcondition" in skipdb_start
assert "sigaction(SIGTERM, sa, NULL)" in gpio_source
assert "running = 0;" in button_signal_handler
assert "misc_stop_status = stop_misc();" in shutdown
assert "misc_stop_status == 0" in shutdown
assert shutdown.index("misc_stop_status = stop_misc();") < shutdown.index("storage_persistence_complete")

misc_restore = function_body(dispatcher_source, "firmware_update_restore_misc_services(int restore_detect_wan)")
firmware_update = function_body(dispatcher_source, "flash_firmware(void)")
assert "int saved_errno = errno;" in misc_restore
assert "watchdog_status = start_watchdog();" in misc_restore
assert "button_status = start_gpio_btn();" in misc_restore
assert "#if defined(APP_SKIPDBV2)" in misc_restore
assert "skipdb_status = start_skipdbv2();" in misc_restore
assert "if (skipdb_status != 0)" in misc_restore
assert "firmware update abort could not restore SkipDBv2" in misc_restore
assert "if (watchdog_status != 0)" in misc_restore
assert "if (button_status != 0)" in misc_restore
assert "errno = saved_errno;" in misc_restore
assert "if (restore_detect_wan)" in misc_restore
assert "start_detect_wan_if_absent();" in misc_restore
assert "firmware update abort could not restore WAN gateway ARP checker" in misc_restore
assert 'process_inventory_scan("detect_wan", &snapshot)' in firmware_update
assert "restore_detect_wan = (presence == PROCESS_PRESENCE_RUNNING);" in firmware_update

# stop_misc() may partially stop the group even when it returns an error.
# Every abort after that attempt must restore both watchdog and button daemon.
misc_stop_pos = firmware_update.index("misc_stop_status = stop_misc();")
post_misc = firmware_update[misc_stop_pos:]
assert post_misc.count("firmware_update_restore_misc_services(restore_detect_wan);") == 4
assert "start_watchdog()" not in firmware_update
assert post_misc.index("if (misc_stop_status != 0)") < post_misc.index("firmware_update_restore_misc_services(restore_detect_wan);")
assert post_misc.index("if (!storage_persistence_complete") < post_misc.index("firmware_update_restore_misc_services(restore_detect_wan);", post_misc.index("if (!storage_persistence_complete"))
assert post_misc.index("if (service_wait_seconds(1) != 0)") < post_misc.index("firmware_update_restore_misc_services(restore_detect_wan);", post_misc.index("if (service_wait_seconds(1) != 0)"))
assert post_misc.index("if (flash_status != 0)") < post_misc.index("firmware_update_restore_misc_services(restore_detect_wan);", post_misc.index("if (flash_status != 0)"))
print("GPIO button lifecycle and firmware-abort recovery contracts: PASS")
