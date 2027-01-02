#!/usr/bin/env python3
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
    raise AssertionError(f"unterminated function: {signature}")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


source = (ROOT / "trunk/user/frp/frp.sh").read_text()
shared_helper = (ROOT / "trunk/user/shared/scripts/process_lifecycle.sh").read_text()
shared_makefile = (ROOT / "trunk/user/shared/Makefile").read_text()
test = (ROOT / "trunk/user/frp/tests/frp_lifecycle.sh").read_text()
cron_test = (ROOT / "trunk/user/frp/tests/frp_crontab.sh").read_text()
services = (ROOT / "trunk/user/rc/src/services.c").read_text()
service_status_policy = (ROOT / "trunk/user/rc/src/service_start_status.h").read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()
rc_makefile = (ROOT / "trunk/user/rc/Makefile").read_text()
stop_test = (ROOT / "trunk/user/frp/tests/frp_stop.sh").read_text()
lock_test = (ROOT / "trunk/user/frp/tests/frp_lock.sh").read_text()
busybox_config = (ROOT / "trunk/configs/boards/busybox.config").read_text()
web_ex = (ROOT / "trunk/user/httpd/src/web_ex.c").read_text()
script_policy = (ROOT / "trunk/user/httpd/src/httpd_script_policy.h").read_text()
script_policy_test = (ROOT / "trunk/user/httpd/src/tests/httpd_script_policy.c").read_text()
copy_scripts = (ROOT / "trunk/user/scripts/files/usr/bin/copyscripts.sh").read_text()
copy_scripts_test = (ROOT / "trunk/user/scripts/tests/copyscripts_ca_status.sh").read_text()
frp_ui = (ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_frp.asp").read_text()
workflow = (ROOT / ".github/workflows/frp-lifecycle.yml").read_text()
frp_makefile = (ROOT / "trunk/user/frp/Makefile").read_text()
frp_download_helper = (ROOT / "trunk/user/frp/frp_download.sh").read_text()
frp_download_test = (ROOT / "trunk/user/frp/tests/frp_download.sh").read_text()
frp_extract_helper = (ROOT / "trunk/user/frp/frp_extract.sh").read_text()
frp_extract_test = (ROOT / "trunk/user/frp/tests/frp_extract.sh").read_text()

require("FRP_VER := 0.60.0" in frp_makefile and
        "FRP_URL_BASE := https://github.com/fatedier/frp/releases/download" in frp_makefile and
        "FRP_URL := $(FRP_URL_BASE)/v$(FRP_VER)/$(FRP_NAME).tar.gz" in frp_makefile and
        "FRP_SHA256 := ad7fc34df2e951a8de187ed7ae667dcb85bae68009f33a2a607da1b8a4caea1e" in frp_makefile,
        "FRP package source must remain pinned to its release version and HTTPS URL")
require("FRP_VER := 0.60.0" in frp_makefile and
        "FRP_URL_BASE := https://github.com/fatedier/frp/releases/download" in frp_makefile and
        "FRP_URL := $(FRP_URL_BASE)/v$(FRP_VER)/$(FRP_NAME).tar.gz" in frp_makefile and
        "FRP_SHA256 := ad7fc34df2e951a8de187ed7ae667dcb85bae68009f33a2a607da1b8a4caea1e" in frp_makefile,
        "FRP package source must remain pinned to its release version and HTTPS URL")
require("all: extra_test" in frp_makefile and
        "extra_test: download_test" in frp_makefile and
        "all: download_test extra_test" not in frp_makefile and
        ".PHONY: all download_test extra_test clean romfs" in frp_makefile,
        "FRP archive download must complete before extraction, including parallel make");
require('FRP_NAME="$(FRP_NAME)" FRP_URL="$(FRP_URL)" FRP_SHA256="$(FRP_SHA256)" /bin/sh "$(THISDIR)/frp_download.sh"' in frp_makefile,
        "FRP Makefile must delegate download/cache handling to the checked helper")
require("--no-check-certificate" not in frp_makefile + frp_download_helper,
        "FRP release download must not disable TLS certificate verification")
for marker in ('case "$FRP_NAME" in', 'case "$FRP_URL" in', 'case "$FRP_SHA256" in',
               "*[!0123456789abcdef]*", '[ "${#FRP_SHA256}" -ne 64 ]', "command -v sha256sum",
               'sha256sum "$1"', 'frp_archive_digest_matches "$archive"',
               'frp_archive_digest_matches "$frp_stage"', "https://?*",
               "umask 077", 'mktemp "./.$FRP_NAME.tar.gz.XXXXXX"',
               'wget -t5 --timeout=20 --https-only -O "$frp_stage" "$FRP_URL"',
               'tar -tzf "$frp_stage"', 'mv -f "$frp_stage" "$archive"', "frp_cleanup_stage"):
    require(marker in frp_download_helper, f"FRP archive helper omits {marker}")
require("frp_cleanup_stage" in frp_download_helper and "trap" in frp_download_helper and
        frp_download_helper.index('case "$FRP_URL" in') <
        frp_download_helper.index('if [ ! -L "$archive" ]'),
        "FRP URL downgrade must be rejected before cache lookup and staging must be cleaned")
for marker in ("partial-transfer", "corrupt-download", "protected referent", "../escape",
               "FRP_TEST_SHA256", "FRP_WRONG_SHA256",
               "FRP cached archive with the wrong checksum is redownloaded: PASS",
               "FRP malformed checksum is rejected before cache access: PASS",
               "FRP downloaded archive with the wrong checksum is rejected: PASS",
               "FRP cached and staged archives require the pinned SHA-256: PASS",
               "FRP successful but invalid downloads are rejected before cache publication: PASS",
               "FRP archive name traversal is rejected: PASS",
               "FRP partial downloads are not published and retry succeeds: PASS",
               "FRP archive cache is validated, reused and corrupt cache replaced: PASS",
               "FRP symlinked cache is replaced without touching referent: PASS",
               "FRP download requires HTTPS and Wget certificate verification: PASS"):
    require(marker in frp_download_test, f"FRP archive download regression omits {marker}")
require("run: sh trunk/user/frp/tests/frp_download.sh" in workflow and
        "run: sh -n trunk/user/frp/tests/frp_download.sh" in workflow and
        "run: sh -n trunk/user/frp/frp_download.sh" in workflow,
        "FRP workflow must syntax-check and execute the archive download regression")
require('FRP_NAME="$(FRP_NAME)" FRP_ARCHIVE="$(FRP_NAME).tar.gz" FRP_SHA256="$(FRP_SHA256)" /bin/sh "$(THISDIR)/frp_extract.sh"' in frp_makefile,
        "FRP package extraction must use the staged extraction helper")
for marker in (': "${FRP_SHA256:?FRP_SHA256 is required for package extraction}"',
               'command -v sha256sum',
               'sha256sum "$1"',
               'frp_archive_digest_matches "$frp_archive_snapshot"',
               'cat "$frp_archive" > "$frp_archive_snapshot"',
               'tar -tzf "$frp_archive_snapshot"',
               'tar -xzf "$frp_archive_snapshot" -C "$frp_stage"',
               'frp_staged_digest_line=$(sha256sum "$frp_staged_package/$frp_binary")',
               'frp_existing_digest_line=$(sha256sum "$frp_target/$frp_binary")',
               '[ "$frp_existing_digest" = "$frp_staged_digest" ]',
               'mv -nT "$frp_staged_package" "$frp_target"',
               '[ -e "$frp_staged_package" ] || [ -L "$frp_staged_package" ]',
               '*"/../"*', '*"/./"*', 'if [ -L "$frp_target" ]; then',
               'for frp_binary in frpc frps; do',
               '[ -f "$frp_staged_package/$frp_binary" ]',
               '[ ! -L "$frp_staged_package/$frp_binary" ]',
               '[ -s "$frp_staged_package/$frp_binary" ]',
               "trap 'frp_cleanup_stage' 0"):
    require(marker in frp_extract_helper, f"FRP extraction helper omits {marker}")
frp_idempotence_case = frp_extract_test.partition("# Reuse a previously published directory")[2].partition(
    'echo "FRP existing package reuse requires the pinned digest: PASS"')[0]
require('cp "$repo_root/trunk/user/frp/frp_download.sh" "$fixture_dir/frp_download.sh"' in frp_extract_test and
        'archive_sha256=$(sha256sum "$archive"' in frp_extract_test and
        frp_extract_test.count('FRP_SHA256="$archive_sha256"') >= 8 and
        'FRP extraction rechecks the pinned archive digest: PASS' in frp_extract_test and
        'FRP extraction uses one verified archive snapshot across both tar passes: PASS' in frp_extract_test and
        'FRP final publish refuses a raced symlink directory: PASS' in frp_extract_test and
        '[ "$1" = "-nT" ]' in frp_extract_test and
        'FRP_RACE_REPLACEMENT="$alternate_archive"' in frp_extract_test and
        'FRP_SHA256="$archive_sha256"' in frp_idempotence_case and
        '[ "$(wc -l < "$tar_log")" -eq 2 ]' in frp_idempotence_case and
        'frp_staged_digest' in frp_extract_helper and
        'make --no-print-directory' not in frp_idempotence_case and
        'copy_helpers "$failed_work"' in frp_extract_test and
        'copy_helpers "$unsafe_work"' in frp_extract_test,
        "FRP existing-package reuse must compare both binaries against the verified archive snapshot")
for marker in ("FRP extraction publishes a complete package: PASS",
               "FRP existing package reuse verifies pinned binary content: PASS",
               "FRP existing package substitution is rejected: PASS",
               "FRP existing package reuse requires the pinned digest: PASS",
               "FRP failed extraction leaves no partial package: PASS",
               "FRP extraction retry after failure: PASS",
               "FRP archive traversal is rejected before extraction: PASS",
               "FRP incomplete existing package is preserved and rejected: PASS",
               "FRP symlinked package path is rejected: PASS"):
    require(marker in frp_extract_test, f"FRP extraction regression omits {marker}")
require("run: sh -n trunk/user/frp/frp_extract.sh" in workflow and
        "run: sh -n trunk/user/frp/tests/frp_extract.sh" in workflow and
        "run: sh trunk/user/frp/tests/frp_extract.sh" in workflow,
        "FRP workflow must syntax-check and run the atomic extraction regression")

check = function_body(source, "check_frp ()")
require(check.count("frp_notify_pid1") == 1 and "frp_start" not in check,
        "check_frp must queue one PID1 restart instead of launching FRPS directly")
require("/sbin/notify_frp" in function_body(source, "frp_notify_pid1()"),
        "FRP watchdog must use the fixed PID1 notification applet")
require(check.count("need_start=1") == 2,
        "check_frp must aggregate the frpc and frps missing states")
require(check.index('if [ "$frpc_enable" = "1" ]') <
        check.index('if [ "$frps_enable" = "1" ]') <
        check.index('if [ "$need_start" = "1" ]') <
        check.index("frp_notify_pid1"),
        "the two service states must be checked before a single restart")
require('if [ "$result_net" = "1" ]' in check,
        "FRP restart must remain gated on successful WAN reachability")

autostart_source = (ROOT / "trunk/user/scripts/files/usr/bin/autostart.sh").read_text()
autostart_nvram_read = function_body(autostart_source, "autostart_nvram_read()")
autostart = function_body(autostart_source, "frp_autostart()")
require('if _autostart_nvram_value=$(nvram get_checked "$_autostart_nvram_key"); then' in autostart_nvram_read and
        'return "$_autostart_nvram_status"' in autostart_nvram_read and
        'if _frp_enable_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable); then' in autostart and
        'return "$_frp_enable_status"' in autostart and
        'MQ==:MQ==' in autostart and 'MQ==:MA==' in autostart and
        'MA==:MQ==' in autostart and 'MA==:MA==' in autostart and
        '[ "$frp_client_enabled" = "1" ] || [ "$frp_server_enabled" = "1" ]' in autostart and
        'autostart_nvram_read frpc_enable' not in autostart and
        'autostart_nvram_read frps_enable' not in autostart,
        "boot must derive both FRP role selectors from one atomic NVRAM transaction")
require("frp_launch" in autostart and
        "/sbin/notify_frp" in function_body(autostart_source, "frp_launch()") and
        "/usr/bin/frp.sh start" not in autostart_source and
        "if [ $(nvram get frpc_enable) = 1 ]" not in autostart_source,
        "FRP boot activation must enter the PID1 authorization gate for either role")
autostart_test = (ROOT / "trunk/user/frp/tests/frp_autostart.sh").read_text()
for marker in ("client-only configuration", "server-only configuration",
               "both services enabled", "both services disabled",
               "TEST_NVRAM_SNAPSHOT_FAIL=1", "snapshot read failure status",
               "get_snapshot_checked", "one transaction"):
    require(marker in autostart_test, f"FRP autostart regression omits {marker}")

cron = function_body(source, "frp_manage_watchdog_cron()")
for marker in ("add|remove|check", "A-Za-z0-9_.-", "FRP_CRONTAB_DIR", "FRP_CRON_ROOT",
               "frp_create_private_stage_dir", "frp_cron_stage_dir", "set -C", "umask 077",
               "awk -v managed=", "chmod 0600", 'mv -fT "$frp_cron_tmp" "$frp_cron_file"', "rmdir",
               "frp_validate_cron_directory", "stat -c '%u %a'",
               "stat -c '%u %a %h'", "frp_cron_uid", "0022",
               'if [ "$frp_cron_action" = "check" ]; then',
               '[ "$3" = 1 ]'):
    require(marker in cron, f"managed FRP crontab transaction omits {marker}")
require("sed -i '/frp/d'" not in source and "cat >> /etc/storage/cron/crontabs/" not in source,
        "FRP must not delete arbitrary cron entries using substring matching")
require('FRP_WATCHDOG_CRON=' in source and
        'awk -v managed="$FRP_WATCHDOG_CRON"' in cron,
        "FRP watchdog cleanup must match only its exact managed line")
start = function_body(source, "frp_start ()")
disabled_guard = 'if [ "$frpc_enable" = "0" ] && [ "$frps_enable" = "0" ]; then'
require(disabled_guard in start and
        start.index(disabled_guard) < start.index("frp_prepare_start_config") and
        "frp_close" in start[start.index(disabled_guard):start.index("frp_prepare_start_config")],
        "a start request with both FRP roles disabled must clean up without running user code")
prepare_start = function_body(source, "frp_prepare_start_config()")
prepare_executables = function_body(source, "frp_preflight_enabled_executables()")
watchdog_check_start = prepare_start.index("frp_manage_watchdog_cron check")
config_prepare_start = prepare_start.index("frp_run_script prepare")
require(prepare_start.index("frp_preflight_enabled_executables") <
        watchdog_check_start < config_prepare_start and
        'return "$frp_cron_check_status"' in
        prepare_start[watchdog_check_start:config_prepare_start],
        "FRP must validate watchdog destination before publishing replacement configs")
require('frp_service_executable_path "$frp_executable_service"' in
        function_body(source, "frp_require_service_executable()") and
        '[ -L "$frp_executable_path" ]' in
        function_body(source, "frp_require_service_executable()") and
        '[ ! -f "$frp_executable_path" ]' in
        function_body(source, "frp_require_service_executable()") and
        '[ ! -x "$frp_executable_path" ]' in
        function_body(source, "frp_require_service_executable()") and
        'return 127' in function_body(source, "frp_require_service_executable()") and
        'for frp_executable_service in frpc frps; do' in prepare_executables and
        'frpc:1:*|frps:*:1' in prepare_executables and
        'return "$frp_executable_status"' in prepare_executables and
        prepare_start.index("frp_preflight_enabled_executables") <
        prepare_start.index("frp_run_script prepare"),
        "FRP must preflight only enabled executable binaries before config publication or teardown")
launch_prepared = function_body(source, "frp_launch_prepared()")
restart = function_body(source, "frp_restart ()")
require(prepare_start.index("frp_run_script prepare") >= 0 and
        start.index("frp_prepare_start_config") < start.index("frp_stop_daemons") <
        start.index("frp_launch_prepared"),
        "FRP start must preflight config before stopping owned daemons")
restart_prepare = restart.index("frp_prepare_start_config")
restart_close = restart.index("frp_close", restart_prepare)
require(restart_prepare >= 0 and restart_close > restart_prepare and
        restart.index("frp_launch_prepared") > restart_close,
        "FRP restart must preflight before removing watchdog or stopping daemons")
require(launch_prepared.index("frp_run_script launch") <
        launch_prepared.index("frp_wait_started") <
        launch_prepared.index("frp_manage_watchdog_cron add"),
        "FRP launch must verify bounded readiness before publishing watchdog")
launch_failure_start = launch_prepared.index("if frp_run_script launch")
launch_wait_start = launch_prepared.index("if frp_wait_started; then")
require(launch_wait_start > launch_failure_start,
        "FRP readiness branch must follow launch-failure handling")
launch_failure = launch_prepared[launch_failure_start:launch_wait_start]
require('frp_launch_status=$?' in launch_failure and
        'frp_stop_daemons || logger' in launch_failure and
        'return "$frp_launch_status"' in launch_failure and
        'frp_prepare_status=$?' in prepare_start and
        '保留现有守护进程和watchdog' in prepare_start,
        "FRP launch failure must roll back partial roles and preflight failure must preserve current service")
require('FRP_TEST_FRPC="$test_root/frpc"' in cron_test and
        'FRP_TEST_FRPS="$test_root/frps"' in cron_test and
        'chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"' in cron_test and
        'frp_service_executable_path()' in cron_test,
        "FRP crontab lifecycle fixture must provide executable client/server image fixtures")
require("FRP launcher failure rolls back partially started roles and preserves exit status: PASS" in test and
        "FRP restart preflight preserves healthy daemons on config and watchdog failures: PASS" in test and
        "restart ignored a failed watchdog crontab preflight" in test and
        "WATCHDOG_CHECK_STATUS=73" in test and
        "FRP crontab preflight validates without publishing changes: PASS" in cron_test and
        "FRP enabled-role executable preflight preserves live daemons and ignores disabled peers: PASS" in test and
        'chmod 600 "$FRP_TEST_FRPC"' in test and 'chmod 600 "$FRP_TEST_FRPS"' in test and
        'unavailable_action in start restart' in test and
        "TEST_NVRAM_SNAPSHOT='MQ==:MQ==:cm9vdA=='" in test and
        'frpc_enable=1\nfrps_enable=1\n\n# Restart must finish config/NVRAM/filesystem preflight' in test,
        "FRP lifecycle regression must cover preflight matrix and restore the both-enabled fixture before subsequent restart checks")
wait_started = function_body(source, "frp_wait_started()")
require("FRP_START_WAIT_ATTEMPTS=5" in source and
        "frp_service_running frpc" in wait_started and
        "frp_service_running frps" in wait_started and
        "if sleep 1; then" in wait_started and
        'frp_start_sleep_status=$?' in wait_started and
        'return "$frp_start_sleep_status"' in wait_started,
        "FRP readiness polling must fail immediately and preserve status when backoff sleep fails")
require("if frp_wait_started; then" in launch_prepared and
        'frp_start_wait_status=$?' in launch_prepared and
        'return "$frp_start_wait_status"' in launch_prepared and
        "frp_stop_daemons || logger" in launch_prepared,
        "FRP readiness wait failure must retain its status and roll back partial daemon launch")
require("FRP readiness backoff failure propagates status and cleans partial launch: PASS" in
        (ROOT / "trunk/user/frp/tests/frp_lifecycle.sh").read_text(),
        "FRP lifecycle regression must cover readiness backoff failure rollback")
close = function_body(source, "frp_close ()")
require("frp_manage_watchdog_cron remove" in close,
        "disabling both services must remove the exact managed watchdog")
services = (ROOT / "trunk/user/rc/src/services.c").read_text()
restart_services = function_body(services, "int restart_frp(void)")
start_services = function_body(services, "int start_frp(void)")
frps_authorization = function_body(services, "services_frps_start_authorization_status(void)")
require('service_enabled_mode_status("FRP server", "frps_enable",' in frps_authorization and
        'services_protected_listener_start_status("FRPS")' in frps_authorization and
        "services_stop_frps()" in frps_authorization and
        'eval("/usr/bin/frp.sh", "stop-server")' in services and
        'eval("/usr/bin/frp.sh","start")' in start_services and
        "services_frps_start_authorization_status()" in start_services and
        "services_frps_start_authorization_status()" in restart_services and
        "services_stop_frps," in services,
        "FRPS start/restart must be gated and stopped on firewall revocation")
for service_name, action in (("start_frp", "start"), ("restart_frp", "restart")):
    service_body = function_body(services, f"int {service_name}(void)")
    launch = service_body.index(f'eval("/usr/bin/frp.sh","{action}")')
    failure_gate = service_body.index("if (status != 0)", launch)
    normalize = service_body.index("failure_errno = launch_attempted ?", failure_gate)
    launch_errno = service_body.index(
        "rc_service_eval_failure_errno(status, errno)", normalize
    )
    authorization_errno = service_body.index(
        "rc_service_start_failure_errno(status, errno)", launch_errno
    )
    restore_errno = service_body.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", authorization_errno
    )
    normalized_return = service_body.index("return failure_errno;", restore_errno)
    success_return = service_body.index("return 0;", normalized_return)
    require(launch < failure_gate < normalize < launch_errno <
            authorization_errno < restore_errno < normalized_return < success_return,
            f"{service_name} must return an errno-style failure")
    require("return status;" not in service_body,
            f"{service_name} must not leak a raw eval wait status")
require('eval("/usr/bin/frp.sh","restart")' in restart_services and
        "FRP restart failed" in restart_services and
        'eval("/usr/bin/frp.sh","stop")' not in restart_services and
        'eval("/usr/bin/frp.sh","start")' not in restart_services,
        "RC restart must delegate stop/start to one serialized launcher action")
require('eval("/usr/bin/frp.sh","stop")' in services and
        'eval("/usr/bin/frp.sh","start")' in services,
        "RC stop/start must use the installed FRP launcher")
rc = (ROOT / "trunk/user/rc/src/rc.c").read_text()
firmware_frp_start = function_body(rc, "firmware_update_start_frp(void)")
require("start_frp()" in firmware_frp_start and '/usr/bin/frp.sh start' not in firmware_frp_start and
        'if (!strcmp(base, "notify_frp"))' in rc and
        "notify_rc_status(RCN_RESTART_FRP)" in rc and
        "int start_frp(void);" in rc_header and
        "$(LN) rc $(ROMFSDIR)/sbin/notify_frp" in rc_makefile and
        "CONFIG_FIRMWARE_INCLUDE_FRPS" in rc_makefile,
        "FRP boot/watchdog/rollback must converge on PID1 authorization")
require('strcmp(entry->d_name, RCN_RESTART_FRP) == 0' in rc and
        "rc_notify_merge_action_result(action_result, restart_frp())" in rc and
        "int restart_frp(void);" in rc_header and "int stop_frp(void);" in rc_header,
        "PID 1 must dispatch the FRP restart notification")
variables = (ROOT / "trunk/user/httpd/src/variables.c").read_text()
variables_normalized = " ".join(variables.split())
for marker in ('{"frpc_enable", "", NULL, EVM_RESTART_FRP}',
               '{"frps_enable", "", NULL, EVM_RESTART_FRP}',
               '{"scripts.frp_script.sh", "File", NULL, EVM_RESTART_FRP}',
               '{EVM_RESTART_FRP, EVT_RESTART_FRP, RCN_RESTART_FRP, 0}'):
    require(" ".join(marker.split()) in variables_normalized,
            f"HTTPD FRP persistence mapping omits {marker}")
ui = (ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_frp.asp").read_text()
require('value="FrpConf;"' in ui and
        'name="scripts.frp_script.sh"' in ui and
        'name="frpc_enable"' in ui and 'name="frps_enable"' in ui,
        "FRP UI must expose both enable flags and the persisted custom script")
copy_scripts = (ROOT / "trunk/user/scripts/files/usr/bin/copyscripts.sh").read_text()
require('seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in copy_scripts and
        'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in copy_scripts and
        'copyscripts_enforce_existing_mode=${4:-0}' in copy_scripts and
        copy_scripts.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2,
        "FRP boot seeding must use exclusive storage publication and enforce mode 0700")
frp_template = (ROOT / "trunk/user/frp/frp_script.sh").read_text()
frp_config_test = (ROOT / "trunk/user/frp/tests/frp_config.sh").read_text()
frp_cron_test = (ROOT / "trunk/user/frp/tests/frp_crontab.sh").read_text()
frp_enable_snapshot = function_body(frp_template, "frp_read_enable_selectors()")
require('frp_enable_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable) || return $?' in frp_enable_snapshot and
        'MQ==:MQ==' in frp_enable_snapshot and 'MQ==:MA==' in frp_enable_snapshot and
        'MA==:MQ==' in frp_enable_snapshot and 'MA==:MA==' in frp_enable_snapshot and
        "if frp_read_enable_selectors; then" in frp_template and
        'exit "$frp_enable_read_status"' in frp_template and
        'nvram get_checked' not in frp_enable_snapshot,
        "FRP runner must use one atomic role snapshot and reject malformed selectors")
for marker in ("TEST_NVRAM_SNAPSHOT_FAIL=1", "MQ==:-", "MQ==:Mg==",
               "get_snapshot_checked",
               "FRP role selectors use one atomic NVRAM snapshot and reject invalid fields: PASS"):
    require(marker in frp_config_test, f"FRP config snapshot regression omits {marker}")

require('frpc -c "$frp_runtime_dir/myfrpc.ini"' in frp_template and
        'frps -c "$frp_runtime_dir/myfrps.ini"' in frp_template,
        "persistent FRP script must retain both client and server launch paths")

pair_publish = function_body(frp_template, "frp_publish_enabled_configs()")
staged_publish = function_body(frp_template, "frp_publish_staged_config()")
rollback_pair = function_body(frp_template, "frp_rollback_config_pair()")
require('mv -fT "$frp_stage_path" "$frp_config_target"' in staged_publish,
        "FRP staged config publication must reject a destination-directory race")
for marker in (
        'mv -fT "$frp_client_backup" "$frp_client_target"',
        'mv -fT "$frp_server_backup" "$frp_server_target"'):
    require(marker in rollback_pair,
            "FRP config rollback must not move a recovery file inside a raced destination directory")
require("FRP config publication rejects destination-directory races and preserves rollback backup: PASS" in frp_config_test,
        "FRP config regression must inject the production paired-publish destination race")
pair_transaction_start = pair_publish.index("frp_pair_transaction_active=1")
for marker in (
        '[ -n "$frp_client_tmp" ]',
        'frp_validate_config_target "$frp_client_target"',
        '[ -n "$frp_server_tmp" ]',
        'frp_validate_config_target "$frp_server_target"',
        'frp_backup_dir=$(frp_create_private_stage_dir',
        'chmod 0700 "$frp_backup_dir"',
        'frp_client_backup="$frp_backup_dir/client.previous"',
        'frp_server_backup="$frp_backup_dir/server.previous"'):
    require(pair_publish.index(marker) < pair_transaction_start,
            f"FRP pair rollback must remain inactive until preflight and backup setup complete ({marker})")
require(pair_publish.index("frp_pair_transaction_active=0") < pair_transaction_start and
        pair_publish.index("frp_preserve_config_backups=0") < pair_transaction_start and
        pair_publish.index("frp_preserve_config_backups=1") > pair_transaction_start,
        "FRP pair rollback state must activate only after preflight and private backup setup")
for marker in ("missing client stage", "missing server stage",
               "FRP invalid paired-stage preflight preserves both last-good configs: PASS"):
    require(marker in frp_config_test,
            f"FRP config regression omits invalid-stage rollback guard ({marker})")
cron_test = (ROOT / "trunk/user/frp/tests/frp_crontab.sh").read_text()
for marker in ("frp_start", "frp_close", "operator", "path-traversal",
               "symlink crontab", "atomic rename failure", "mode 0600",
                "FRP crontab publisher rejects a directory race: PASS",
               "FRP script runner rejects symlink and non-regular targets: PASS",
               "failed launch script", "overlong username", "Removing a missing watchdog",
               "disabled start executed the custom FRP script",
               "server-only start did not execute exactly one prepare and launch phase",
               'FRP_PROC_ROOT="$test_root/proc"',
               'mkdir -p "$FRP_CRONTAB_DIR" "$FRP_PROC_ROOT"',
               "world-writable crontab directory", "world-writable cron root",
               "world-writable cron parent", "world-writable existing crontab",
               "hard-linked existing crontab",
               "wrong-owner crontab directory", "wrong-owner existing crontab",
               "FRP crontab ownership, directory and hard-link checks fail closed: PASS"):
    require(marker in cron_test, f"FRP managed crontab regression omits {marker}")


base64_validation = function_body(source, "frp_base64_field_is_canonical()")
for marker in ("frp_base64_length % 4", "frp_base64_payload", "A|Q|g|w",
               "A|E|I|M|Q|U|Y|c|g|k|o|s|w|0|4|8"):
    require(marker in base64_validation,
            f"FRP Base64 canonical validation omits {marker}")
refresh = function_body(source, "frp_refresh_nvram_state()")
require('frp_base64_field_is_canonical "$frp_state_username" || return 1' in refresh and
        'frp_state_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable http_username) || return $?' in refresh and
        'frp_state_frpc=' in refresh and 'frp_state_frps=' in refresh and
        'frp_state_username=' in refresh and 'base64 -d' in refresh and
        'MQ==' in refresh and 'MA==' in refresh and '|| return $?' in refresh,
        "mutable FRP role and cron state must be decoded from one transactionally consistent snapshot")
lifecycle_snapshot_test = (ROOT / "trunk/user/frp/tests/frp_lifecycle.sh").read_text()
for marker in ("TEST_NVRAM_SNAPSHOT_FAIL=1", "snapshot frpc_enable frps_enable http_username",
               "invalid FRP state snapshot", "cm9vdA=", "cm9vdA===",
               "cm9vdB==", "YQ==", "YWI=", "YWJj",
               "frp_base64_field_is_canonical \"$canonical_base64\"",
               "noncanonical Base64 field was accepted", "YR==", "YWJ="):
    require(marker in lifecycle_snapshot_test,
            f"FRP lifecycle atomic-snapshot regression omits {marker}")

lock_prepare = function_body(source, "frp_lifecycle_lock_prepare()")
for marker in ("stat -c '%u %a'", "stat -c '%u %a %h'", "set -C",
               'frp_lock_parent_dir="${frp_lock_dir%/*}"',
               'stat -c \'%u %a\' "$frp_lock_parent_dir"',
               '[ -L "$frp_lock_parent_dir" ]', '[ "$2" != 1777 ]',
               '[ -L "$frp_lock_dir" ]', '[ "$2" != 700 ]',
               '[ -L "$frp_lock_file" ]', '[ "$2" != 600 ]', '[ "$3" != 1 ]'):
    require(marker in lock_prepare, f"FRP lifecycle lock path validation omits {marker}")
lock_execute = function_body(source, "frp_lifecycle_lock_execute()")
for marker in ("flock -n 9", "frp_lock_wait_seconds", "exec 9>&-",
               "生命周期锁FD 9已被占用", "等待生命周期锁超时",
               "if sleep 1; then", "frp_lock_sleep_status=$?",
               'return "$frp_lock_sleep_status"', "等待生命周期锁时sleep失败"):
    require(marker in lock_execute, f"FRP lifecycle lock execution omits {marker}")
require(lock_execute.index("flock -n 9") < lock_execute.index('"$@"') <
        lock_execute.rindex('exec 9>&-'),
        "FRP lifecycle lock must enclose the complete operation and release afterward")
lock_action = function_body(source, "frp_lifecycle_locked_action()")
require("frp_refresh_nvram_state" in lock_action and
        "frp_close" in lock_action and
        "frp_start" in lock_action and "frp_restart" in lock_action and
        "check_frp" in lock_action,
        "start/stop/restart/watchdog actions must share one refreshed locked dispatcher")
lock_run = function_body(source, "frp_lifecycle_lock_run()")
require("frp_lifecycle_lock_prepare" in lock_run and
        "command -v flock" not in lock_run and
        "frp_lifecycle_lock_execute" in lock_run and
        "start|stop|restart|C" in lock_run,
        "every external FRP lifecycle action must use the real flock invocation without optional ash builtins")
require('command() { return 127; }' in lock_test and
        "status required the optional command builtin" in lock_test and
        'flock() { return 127; }' in lock_test and
        "missing flock status changed" in lock_test,
        "FRP lock regression must cover ash without command builtin and missing flock")
dev_init = (ROOT / "trunk/user/scripts/files/sbin/dev_init.sh").read_text()
dev_init_test = (ROOT / "trunk/user/scripts/tests/dev_init_boot_policy.sh").read_text()
lock_parent_line = 'required_dir 1777 /var/lock || exit 1'
lock_namespace_line = 'required_dir 700 /var/lock/frp || exit 1'
mdev_line = 'mdev -s || exit 1'
require(lock_parent_line in dev_init and lock_namespace_line in dev_init and mdev_line in dev_init and
        dev_init.index(lock_parent_line) < dev_init.index(lock_namespace_line) < dev_init.index(mdev_line),
        "PID1 must reserve FRP's private lifecycle lock namespace below sticky /var/lock before mdev")
require('frp_lock_dir_line=$(grep -nF' in dev_init_test and
        '"$frp_lock_dir_line" -lt "$mdev_scan_line"' in dev_init_test and
        '"-p /var/lock/frp"' in dev_init_test and
        '"700 /var/lock/frp"' in dev_init_test,
        "dev_init regression must verify FRP lock directory creation and pre-coldplug ordering")
require('name: Check and run PID1 pre-coldplug lock namespace regression' in workflow and
        'sh trunk/user/scripts/tests/dev_init_boot_policy.sh' in workflow,
        "FRP workflow must execute PID1 lock namespace regression")

run_script = function_body(source, "frp_run_script()")
require('/bin/sh "$frp_script_path" "$@" 9>&-' in run_script,
        "operator script and daemon children must not retain the launcher lock descriptor")
for marker in ("stable private inode", "symlink lock path", "hard-linked lock path",
               "contended lock action", "action failure status", "inherited lock FD 9",
               "lock retry sleep failure", "shared-directory lock squatting",
               "pre-created lock namespace file", "non-sticky lock parent",
               "FRP lifecycle lock rejects shared-directory lock squatting and unsafe parents: PASS",
               "FRP lifecycle lock aborts failed backoff without spinning or leaking FD 9: PASS"):
    require(marker in lock_test, f"FRP lifecycle lock regression omits {marker}")

network = function_body(source, "check_net()")
require("if /bin/ping " in network and "== " not in network,
        "WAN probe must use a POSIX if/status check")
require(network.index('logger -t "frp"') < network.index("return 2"),
        "WAN failure log must not be unreachable after return")

for marker in (
    'expect_check_notify "both enabled services missing" 1',
    'expect_check_notify "client missing" 1',
    'expect_check_notify "server missing" 1',
    'expect_check_notify "both services alive" 0',
    'expect_check_notify "all services disabled" 0',
    'expect_check_notify "WAN unavailable" 0',
    "FRP asynchronous daemon startup uses bounded readiness",
    "Partial startup times out",
    "wrong-config process is not alive FRPC",
    "argv-matching impostor executable is not FRPC",
):
    require(marker in test, f"missing asynchronous lifecycle regression: {marker}")


paths = (
    ".github/workflows/frp-lifecycle.yml",
    "trunk/user/frp/frp.sh",
    "trunk/user/frp/Makefile",
    "trunk/user/frp/frp_download.sh",
    "trunk/user/frp/frp_extract.sh",
    "trunk/user/frp/tests/frp_download.sh",
    "trunk/user/frp/tests/frp_extract.sh",
    "trunk/user/frp/tests/frp_lifecycle.sh",
    "trunk/user/frp/tests/frp_crontab.sh",
    "trunk/user/frp/tests/frp_stop.sh",
    "trunk/user/frp/tests/frp_lock.sh",
    "trunk/user/frp/tests/frp_autostart.sh",
    "trunk/user/frp/tests/frp_config.sh",
    "trunk/user/scripts/files/sbin/dev_init.sh",
    "trunk/user/scripts/tests/dev_init_boot_policy.sh",
    "trunk/user/scripts/files/usr/bin/autostart.sh",
    "trunk/user/frp/frp_script.sh",
    "trunk/user/scripts/files/usr/bin/copyscripts.sh",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/Makefile",
    "trunk/user/httpd/src/variables.c",
    "trunk/user/www/n56u_ribbon_fixed/Advanced_frp.asp",
    "scripts/check_frp_lifecycle.py",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pull_filters = filters.split("  pull_request:", 1)
for path in paths:
    token = f'      - "{path}"'
    require(push_filters.count(token) == 1 and pull_filters.count(token) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")

run_script = function_body(source, "frp_run_script()")
require('[ -L "$frp_script_path" ]' in run_script and
        '[ ! -f "$frp_script_path" ]' in run_script and
        '/bin/sh "$frp_script_path" "$@" 9>&-' in run_script,
        "FRP runner must refuse symlink/non-regular custom scripts before root execution")

# Shutdown/reboot must stop both daemons regardless of their enable flags.
close = function_body(source, "frp_close ()")
require("frp_manage_watchdog_cron remove" in close and
        "frp_stop_daemons" in close and "frp_close_status" in close and
        "frpc_enable" not in close and "frps_enable" not in close,
        "FRP close must remove its watchdog and stop exact owned processes, independent of enable flags")
require("frp_any_running" in source and "frp_service_pids" in source and
        "frp_process_matches" in source and
        'frp_match_status="$frp_match_proc_dir/status"' in source and
        '[ "$frp_match_euid" = "0" ] || return 1' in source and
        'kill "-$frp_signal" "$frp_signal_pid"' in source and
        "killall" not in source and "pidof frpc" not in source and "pidof frps" not in source,
        "FRP shutdown and watchdog must validate root effective UID with exact argv identity and never broad comm-name signals")
executable_path = function_body(source, "frp_service_executable_path()")
require("'/usr/bin/frpc'" in executable_path and "'/usr/bin/frps'" in executable_path,
        "FRP process identity must bind each role to its installed executable path")
require("FRP_PROCESS_LIFECYCLE_LIB='/usr/lib/process_lifecycle.sh'" in source and "process_lifecycle.sh" in shared_makefile and "pl_process_start_time" in shared_helper,
        "FRP must use the shared installed PID-generation validator")
executable_match = function_body(source, "frp_proc_executable_matches()")
for marker in ('[ -L "$1" ] || return 1',
               '[ "$1" -ef "$2" ]',
               'frp_proc_exe_links=$(stat -L -c \'%h\' "$1" 2>/dev/null)',
               '[ -d "${1%/exe}" ] && return 2',
               '[ "$frp_proc_exe_links" -gt 0 ] 2>/dev/null || return 2',
               'return 1',
               '*) return 2 ;;'):
    require(marker in executable_match, f"FRP executable matcher omits {marker}")
process_match = function_body(source, "frp_process_matches()")
for marker in ('frp_match_proc_dir="$FRP_PROC_ROOT/$frp_match_pid"',
               'frp_match_exe_path="$frp_match_proc_dir/exe"',
               'frp_proc_executable_matches "$frp_match_exe_path" "$frp_match_executable"',
               'frp_match_cmdline="$frp_match_proc_dir/cmdline"',
               'frp_match_lf_count=$(LC_ALL=C wc -l < "$frp_match_cmdline" 2>/dev/null)',
               'case "$frp_match_lf_count" in', '*) return 1 ;;',
               "frp_match_sentinel=$(printf", "frp_match_cmdline_frame=$(",
               "LC_ALL=C tr '\\000' '\\n'", 'printf \'%s\' "$frp_match_sentinel"',
               'frp_match_cmdline_text=${frp_match_cmdline_frame%', "frp_match_newline=",
               'sub(/^.*\\//, "", executable)', 'executable != expected',
               '$0 != "-c"', '$0 != config', "NR == 3",
               'frp_match_status="$frp_match_proc_dir/status"',
               'frp_match_euid=$(awk', '$1 == "Uid:"', "NF != 5",
               "print $3", '[ "$frp_match_euid" = "0" ] || return 1',
               'pl_process_start_time "$frp_match_pid" "$frp_match_service"',
               "frp_match_start_before", "frp_match_start_after",
               '[ "$frp_match_start_before" = "$frp_match_start_after" ] || return 1',
               "frp_match_start_time", "frp_match_expected_start",
               '[ "$frp_match_start_time" = "$frp_match_expected_start" ] || return 1', "return 2"):
    require(marker in process_match, f"FRP process identity check omits {marker}")
require(process_match.index('. "$FRP_PROCESS_LIFECYCLE_LIB"') <
        process_match.index('frp_match_start_before=$(pl_process_start_time') <
        process_match.index('frp_proc_executable_matches "$frp_match_exe_path"') <
        process_match.index('frp_match_euid=$(awk') <
        process_match.index('frp_match_start_after=$(pl_process_start_time') <
        process_match.index('[ "$frp_match_start_before" = "$frp_match_start_after" ]'),
        "FRP executable, argv and UID metadata must be bracketed by one stable PID generation")
service_pids = function_body(source, "frp_service_pids()")
signal_body = function_body(source, "frp_signal_all()")
candidate_append = 'frp_service_candidates="${frp_service_candidates}${frp_service_candidates:+ }$frp_scan_pid:$frp_match_start_time"'
post_scan = "for frp_scan_candidate in $frp_service_candidates; do"
recheck_identity = 'frp_process_matches "$frp_scan_pid" "$frp_scan_service" "$frp_scan_start"'
vanished_only = '[ -d "$FRP_PROC_ROOT/$frp_scan_pid" ] || continue'
verified_candidates = "for frp_scan_candidate in $frp_scan_verified_pids; do"
generation_recheck = 'pl_process_start_time "$frp_scan_pid" "$frp_scan_service"'
generation_match = '[ "$frp_scan_current_start" = "$frp_scan_start" ] || return 2'
verified_output = "for frp_scan_candidate in $frp_scan_final_pids; do"
snapshot_print = 'printf \'%s %s\\n\' "$frp_scan_pid" "$frp_match_start_time"'
require(candidate_append in service_pids and post_scan in service_pids and
        recheck_identity in service_pids and vanished_only in service_pids and
        verified_candidates in service_pids and
        '. "$FRP_PROCESS_LIFECYCLE_LIB" || return 2' in service_pids and
        generation_recheck in service_pids and generation_match in service_pids and
        verified_output in service_pids and snapshot_print in service_pids and
        service_pids.index(candidate_append) < service_pids.index(post_scan) <
        service_pids.index(recheck_identity) < service_pids.index(vanished_only) <
        service_pids.index(verified_candidates) < service_pids.index(generation_recheck) <
        service_pids.index(generation_match) < service_pids.index(verified_output) <
        service_pids.index(snapshot_print) and
        'frp_process_matches "$frp_signal_pid" "$frp_signal_service" "$frp_signal_start"' in signal_body and
        "while IFS=' ' read -r frp_signal_pid frp_signal_start" in signal_body,
        "FRP snapshots must finish with a cheap PID-generation sweep before emitting records")

recheck_status = service_pids.index("frp_scan_status=$?", service_pids.index(recheck_identity))
tri_state_case = service_pids.index('case "$frp_scan_status" in', recheck_status)
mismatch_case = service_pids.index("1)", tri_state_case)
mismatch_continue = service_pids.index("continue", mismatch_case)
unknown_case = service_pids.index("2)", mismatch_continue)
unknown_vanished = service_pids.index(vanished_only, unknown_case)
unknown_return = service_pids.index("return 2", unknown_vanished)
fallback_case = service_pids.index("*)", unknown_return)
fallback_return = service_pids.index("return 2", fallback_case)
require(recheck_status < tri_state_case < mismatch_case < mismatch_continue <
        unknown_case < unknown_vanished < unknown_return < fallback_case < fallback_return,
        "FRP post-scan revalidation must skip definite PID reuse but fail closed on UNKNOWN metadata")
for marker in ("FRP_MATCH_UNREADABLE_CALL=0",
               'rm -f "$FRP_PROC_ROOT/$FRP_MATCH_REUSE_PID/status"',
               "FRP extant PID with missing revalidation metadata remains UNKNOWN: PASS"):
    require(marker in stop_test, f"FRP post-scan UNKNOWN regression missing {marker}")
require("tr -cd" not in process_match and "wc -c" not in process_match and
        process_match.index('wc -l < "$frp_match_cmdline"') <
        process_match.index("LC_ALL=C tr") <
        process_match.index('printf \'%s\' "$frp_match_sentinel"') <
        process_match.index("frp_match_cmdline_text=") <
        process_match.index('frp_match_status="$frp_match_proc_dir/status"'),
        "FRP cmdline parser must reject embedded LF before checked NUL-to-LF conversion")
require("CONFIG_WC=y" in busybox_config,
        "FRP procfs matcher requires the target BusyBox wc applet")
require("CONFIG_TEST=y" in busybox_config and "CONFIG_READLINK=y" in busybox_config,
        "FRP must retain built-in test and remain independent of the readlink applet")
require("readlink" not in source and "READLINK_CALLS=0" in test and
        "FRP unlinked executable identity remains UNKNOWN: PASS" in stop_test and
        "FRP process matching invoked unavailable readlink" in test and
        "READLINK_CALLS=0" in stop_test and "FRP_MATCH_REUSE_PID" in stop_test,
        "FRP process and stop regressions must avoid readlink and retain PID-reuse coverage")
require("readlink" not in copy_scripts and
        "copyscripts_ca_link_target_found=0" in copy_scripts and
        '"$copyscripts_ca_entry" -ef "$copyscripts_ca_candidate"' in copy_scripts and
        "COPYSCRIPTS_TEST_READLINK_CALLS=0" in copy_scripts_test and
        '"$tmp/valid-dest/certs/12345678.0" -ef "$tmp/valid-dest/certs/hash-target.pem"' in copy_scripts_test and
        '"$COPYSCRIPTS_TEST_READLINK_CALLS" -eq 0' in copy_scripts_test,
        "CApath validation must avoid disabled BusyBox readlink and prove links resolve to staged regular files")
require("# CONFIG_MKTEMP is not set" in busybox_config and "CONFIG_MKTEMP=y" not in busybox_config,
        "target BusyBox intentionally omits mktemp; FRP runtime must not depend on it")
require("mktemp" not in source and "mktemp" not in frp_template,
        "FRP router runtime launch/config scripts must not invoke the unavailable mktemp applet")

cron_allocator = function_body(source, "frp_create_private_stage_dir()")
config_allocator = function_body(frp_template, "frp_create_private_stage_dir()")
for allocator_body, owner in ((cron_allocator, "launcher"), (config_allocator, "config publisher")):
    for marker in ('[ -d "$frp_stage_parent" ] && [ ! -L "$frp_stage_parent" ]',
                   'while [ "$frp_stage_attempt" -lt 16 ]',
                   'frp_stage_candidate="$frp_stage_parent/.$frp_stage_prefix.${$}.$frp_stage_attempt"',
                   '(umask 077; mkdir "$frp_stage_candidate")',
                   "printf '%s"):
        require(marker in allocator_body, f"FRP {owner} allocator omits {marker}")
cron_stage = function_body(source, "frp_manage_watchdog_cron()")
require("stat -c '%d' \"$FRP_CRON_ROOT\"" in cron_stage and
        "stat -c '%d' \"$FRP_CRONTAB_DIR\"" in cron_stage and
        'case "$frp_cron_root_device" in \'\'|*[!0-9]*) exit 1 ;; esac' in cron_stage and
        'case "$frp_crontab_device" in \'\'|*[!0-9]*) exit 1 ;; esac' in cron_stage and
        'frp_create_private_stage_dir "$FRP_CRONTAB_DIR" "frp-crontab-target"' in cron_stage and
        'rmdir "$frp_cron_target_probe_dir"' in cron_stage and
        'frp_create_private_stage_dir "$FRP_CRON_ROOT" "frp-crontab"' in cron_stage and
        'frp_cron_tmp="$frp_cron_stage_dir/entry"' in cron_stage and
        'rmdir "$frp_cron_stage_dir"' in cron_stage and
        '( set -C; : > "$frp_cron_tmp" )' in cron_stage and
        'mv -fT "$frp_cron_tmp" "$frp_cron_file"' in cron_stage,
        "managed crontab must prove target writability and same-device atomic staging")
require('FRP_PROCESS_LIFECYCLE_LIB="$repo_root/trunk/user/shared/scripts/process_lifecycle.sh"' in frp_cron_test,
        "FRP crontab host test must use the checked-out process lifecycle helper")
require("private crontab stage allocation failure" in frp_cron_test and
        "occupied PID/attempt candidate" in frp_cron_test and
        "cross-device crontab staging was accepted" in frp_cron_test and
        "unwritable crontab destination was accepted by preflight" in frp_cron_test and
        "FRP crontab private staging uses bounded exclusive mkdir allocation: PASS" in frp_cron_test,
        "FRP crontab regression must cover allocator collision and fail-closed allocation errors")
require("Uid:" in test and "frp_effective_uid=${4:-0}" in test and
        "non-root exact-argv process was not a definite identity mismatch" in test and
        "newline-injected argv was accepted as the exact FRPC command" in stop_test and
        "newline-injected decoy process received a signal" in stop_test,
        "FRP stop regression must keep newline bytes distinct from NUL argv boundaries")
require("TR_FAIL=1" in stop_test and 'return 74' in stop_test and
        'if frp_close; then fail "stop accepted a failed cmdline transformation"; fi' in stop_test and
        'failed cmdline transformation allowed a process signal' in stop_test,
        "FRP stop regression must prove procfs transformation failures block all signals")
service_pids = function_body(source, "frp_service_pids()")
service_running = function_body(source, "frp_service_running()")
any_running = function_body(source, "frp_any_running()")
locked_action = function_body(source, "frp_lifecycle_locked_action()")
lock_run = function_body(source, "frp_lifecycle_lock_run()")
require(locked_action.index('if [ "$1" = "status" ]') <
        locked_action.index("frp_refresh_nvram_state") and
        "frp_any_running" in locked_action and
        "1) return 3" in locked_action and
        "*) return 4" in locked_action,
        "FRP status must query exact process identity without relying on NVRAM and preserve UNKNOWN")
locked_action = function_body(source, "frp_lifecycle_locked_action()")
require('if [ "$1" = "stop-server" ]' in locked_action and
        locked_action.index('if [ "$1" = "stop-server" ]') < locked_action.index("frp_refresh_nvram_state") and
        "stop-server" in lock_run and "start|stop|restart|C|status|stop-server" in lock_run and
        "frp_signal_all TERM frps" in function_body(source, "frp_stop_server_daemon()") and
        "frp_signal_all KILL frps" in function_body(source, "frp_stop_server_daemon()"),
        "FRPS selective stop must be locked, role-scoped and NVRAM-independent")
full_stop = locked_action[locked_action.index('if [ "$1" = "stop" ]'):locked_action.index("frp_refresh_nvram_state")]
require('http_username=$(nvram get_checked http_username)' in full_stop and
        'http_username=' in full_stop and
        'frp_close' in full_stop and
        'return $?' in full_stop and
        full_stop.index('if [ "$1" = "stop" ]') == 0,
        "full FRP stop must bypass unreadable role selectors and still stop exact owned daemons")
require("FRP explicit stop cleans owned daemons despite unreadable NVRAM selectors: PASS" in
        (ROOT / "trunk/user/frp/tests/frp_lifecycle.sh").read_text(),
        "FRP lifecycle regression must cover NVRAM-independent full daemon stop")
require("start|stop|restart|C|status" in lock_run and
        'frp_lifecycle_locked_action status' in lock_run and
        'frp_lifecycle_lock_execute "$frp_lock_file" 30' in lock_run and
        "0|3|4) return" in lock_run and
        'frp_lock_file=$(frp_lifecycle_lock_path) || return 4' in lock_run and
        'frp_lifecycle_lock_prepare "$frp_lock_file"' in lock_run and
        'command -v flock' not in lock_run and
        "*) return 4" in lock_run,
        "FRP public status must serialize and map every lock/setup error to UNKNOWN")
require('case "${1:-}" in\nstart|stop|restart|C|status|stop-server)' in source,
        "FRP command dispatcher must expose the status action")
for marker in ("locked status query did not preserve RUNNING",
               "locked status query did not preserve ABSENT",
               "locked status query mapped UNKNOWN incorrectly",
               "lock path failure did not map to UNKNOWN",
               "FRP rollback status distinguishes RUNNING, ABSENT and UNKNOWN under lifecycle lock: PASS"):
    require(marker in stop_test, f"FRP rollback status regression omits {marker}")
wait_stopped = function_body(source, "frp_wait_stopped()")
require("return 2" in service_pids and "frp_scan_status" in service_pids and
        'frp_running_pids=$(frp_service_pids "$1") || return $?' in service_running and
        "frp_running_status" in any_running,
        "FRP process scanner must propagate UNKNOWN instead of treating failed reads as ABSENT")
require("if ! sleep 1;" in wait_stopped and "return 2" in wait_stopped and
        'case "$frp_wait_status" in' in wait_stopped,
        "FRP bounded stop wait must classify sleep/inventory errors as UNKNOWN")
signal_body = function_body(source, "frp_signal_all()")
require("frp_process_matches" in signal_body and
        'kill "-$frp_signal" "$frp_signal_pid"' in signal_body and
        "frp_signal_ready_targets" in signal_body and
        "while IFS=' ' read -r frp_signal_service frp_signal_pid frp_signal_start frp_signal_extra" in signal_body and
        signal_body.index('for frp_signal_service in frpc frps; do') <
        signal_body.index('frp_signal_snapshot=$(frp_service_pids "$frp_signal_service")') <
        signal_body.index("frp_signal_ready_targets=") <
        signal_body.index('frp_process_matches "$frp_signal_pid" "$frp_signal_service" "$frp_signal_start"') <
        signal_body.index('kill "-$frp_signal" "$frp_signal_pid"'),
        "FRP must inventory and revalidate both roles before signalling any daemon")
require("killall" not in frp_template and "pidof" not in frp_template,
        "persistent FRP config script must not signal by broad process name")
stop_daemons = function_body(source, "frp_stop_daemons()")
require("frp_signal_all TERM" in stop_daemons and "frp_wait_stopped 5" in stop_daemons and
        "frp_signal_all KILL" in stop_daemons and "frp_wait_stopped 2" in stop_daemons and
        'case "$frp_term_wait_status" in' in stop_daemons and
        "1) ;;" in stop_daemons and "拒绝升级SIGKILL" in stop_daemons and
        stop_daemons.index('case "$frp_term_wait_status" in') < stop_daemons.index("frp_signal_all KILL"),
        "FRP owned-daemon stop must escalate only after a verified TERM timeout")
stop = function_body(services, "int stop_frp(void)")
start = function_body(services, "int start_frp(void)")
restart = function_body(services, "int restart_frp(void)")
frps_authorization = function_body(
    services, "services_frps_start_authorization_status(void)"
)
require("status != 0" in stop and "FRP stop failed" in stop and "return status;" in stop,
        "RC stop wrapper must report FRP command failures")

# FRP stop callbacks deliberately preserve raw command status and normalized errno separately.
frps_containment_stop = function_body(services, "services_stop_frps(void)")
stop_record = function_body(services, "record_service_stop_status(int *first_status, int *first_errno,")
stop_group = function_body(services, "stop_services_internal(int stopall, int stop_usb_printer)")
stop_errno_policy = function_body(service_status_policy, "rc_service_stop_failure_errno(int status, int operation_errno)")
for callback, command, label in (
    (frps_containment_stop, 'eval("/usr/bin/frp.sh", "stop-server")', "FRPS containment"),
    (stop, 'eval("/usr/bin/frp.sh","stop")', "FRP aggregate shutdown"),
):
    command_at = callback.index(command)
    errno_at = callback.index("operation_errno = errno;", command_at)
    failure_at = callback.index("failure_errno = rc_service_stop_failure_errno(status, operation_errno);", errno_at)
    restore_at = callback.index("errno = failure_errno;", failure_at)
    return_at = callback.index("return status;", restore_at)
    require(callback.index("errno = 0;") < command_at < errno_at < failure_at < restore_at < return_at,
            f"{label} must preserve raw status and normalize errno in order")
require("int operation_errno = errno;" in stop_record and
        "*first_status = status;" in stop_record and
        "*first_errno = rc_service_stop_failure_errno(status, operation_errno);" in stop_record and
        "errno = *first_errno;" in stop_record,
        "FRP stop aggregate must retain first raw status and matching errno")
require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "FRP", stop_frp());' in stop_group,
        "FRP shutdown must flow through the status-plus-errno stop aggregate")
require("RC_SERVICE_STOP_INVOKE(operation_status, operation);" in services and
        "errno = 0;" in service_status_policy and
        "(status_lvalue) = (operation);" in service_status_policy and
        "operation_errno > 0 ? operation_errno : EIO" in stop_errno_policy,
        "stop callback invocation must clear stale errno and use a positive errno fallback")
require("services_stop_frps," in services,
        "FRPS firewall containment must use the raw-status/errno callback contract")
require('service_enabled_mode_status("FRP server", "frps_enable",' in frps_authorization and
        'services_protected_listener_start_status("FRPS")' in frps_authorization and
        "services_stop_frps()" in frps_authorization and
        'eval("/usr/bin/frp.sh", "stop-server")' in services,
        "FRPS selector and firewall authorization failures must trigger role-scoped containment")
require("services_frps_start_authorization_status()" in start and
        'eval("/usr/bin/frp.sh","start")' in start and
        "status != 0" in start and "FRP start failed" in start and
        "return failure_errno;" in start and "return status;" not in start and
        "return 0;" in start,
        "RC FRP start must authorize FRPS and return normalized launch failures")
require("services_frps_start_authorization_status()" in restart and
        'eval("/usr/bin/frp.sh","restart")' in restart and
        "FRP restart failed" in restart and
        'eval("/usr/bin/frp.sh","stop")' not in restart and
        'eval("/usr/bin/frp.sh","start")' not in restart,
        "RC restart must authorize FRPS and preserve the serialized launcher action")
for marker in ("locked FRPS-only stop failed", "read NVRAM before stopping",
               "FRPS-only stop killed outbound FRPC", "UNKNOWN FRPC",
               "UNKNOWN server identity before signalling"):
    require(marker in stop_test, f"FRPS selective stop regression omits {marker}")
for marker in ("frp_notify_pid1", "watchdog launched or prepared FRP without passing through PID1",
               "PID1 notification failure", "missing roles and queues one PID1 notification"):
    require(marker in test, f"FRP watchdog notification regression omits {marker}")
require(workflow.count('      - "trunk/user/rc/Makefile"\n') == 2,
        "FRP workflow must run for rc applet packaging changes")
require("FRP_SCAN_REUSE_EXEC_CALLS=0" in stop_test and
        "FRP_SCAN_REUSE_EXEC_CALLS=$((FRP_SCAN_REUSE_EXEC_CALLS + 1))" in stop_test and
        '[ "$FRP_SCAN_REUSE_EXEC_CALLS" -eq 2 ]' in stop_test,
        "FRP late-reuse fixture must mutate an earlier PID only during the second-pass verification")
for marker in ("FRPC survived stop", "FRPS survived stop",
               "KILL escalation", "stubborn FRPS", "failed cron removal",
               "five-plus-two poll bound", "same-name decoys",
               "argv-matching impostor executable",
               "FRP identical-command PID reuse is rejected before signalling: PASS",
               "FRP cross-role UNKNOWN inventory blocks partial signalling: PASS",
               "FRP_MATCH_REUSE_CALL=4",
               "FRP process metadata remains bound to one PID generation: PASS",
               "FRP full procfs scan final generation sweep rejects late PID reuse: PASS",
               "FRP missing process-generation metadata remains UNKNOWN: PASS",
               "trailing empty argv was accepted as an exact FRPC command",
               "trailing empty argv was not rejected as a definite argv mismatch",
               "name-based killall was invoked",
               "unavailable proc root was not UNKNOWN",
               "matching executable with missing cmdline was not UNKNOWN",
               "non-root exact-argv process was not a definite identity mismatch",
               "non-root lookalike process received a lifecycle signal",
               "matching executable with missing status was not UNKNOWN",
               "missing status metadata allowed a process signal",
               "UNKNOWN post-TERM inventory",
               "sleep failure triggered SIGKILL escalation"):
    require(marker in stop_test, f"FRP stop regression omits {marker}")

# FRP private configuration must not be exposed as a world-readable script.
require("# The persistent FRP script contains tokens and dashboard credentials." in copy_scripts and
        'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in copy_scripts and
        'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in copy_scripts and
        'copyscripts_enforce_existing_mode=${4:-0}' in copy_scripts and
        copy_scripts.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2,
        "boot must use exclusive no-follow FRP publication and enforce mode 0700 without overwriting user content")
frp_seed_body = function_body(copy_scripts, "seed_storage_file() {")
trusted_storage_loop = 'for copyscripts_trusted_dir in "$copyscripts_storage_parent" "$copyscripts_storage_root"; do'
require('copyscripts_storage_uid=$(id -u)' in frp_seed_body and
        trusted_storage_loop in frp_seed_body and
        "copyscripts_trusted_dir_info=$(stat -c '%u %a'" in frp_seed_body and
        'copyscripts_trusted_dir_mode=$((0$2))' in frp_seed_body and
        '[ $((copyscripts_trusted_dir_mode & 0022)) -ne 0 ]' in frp_seed_body and
        frp_seed_body.index(trusted_storage_loop) <
        frp_seed_body.index('if [ -e "$copyscripts_destination_path" ]'),
        "FRP seed must validate owner and write permissions on both storage path components before touching credentials")
require("copyscripts sensitive storage parent and root trust enforcement: PASS" in copy_scripts_test and
        "group/world-writable FRP storage root was accepted" in copy_scripts_test and
        "group/world-writable FRP storage parent was accepted" in copy_scripts_test,
        "copyscripts regression must reject writable parent and storage root")
require("HTTPD_FILE_TYPE_PRIVATE_SCRIPT" in script_policy and
        "httpd_script_file_mode" in script_policy and "0700" in script_policy and
        "httpd_script_file_read_allowed" in script_policy and
        'strcmp(name, "frp_script.sh")' in script_policy,
        "HTTPD must apply FRP-specific private-script read, write and mode policy")
upload_policy = (ROOT / "trunk/user/httpd/src/httpd_upload_file.h").read_text()
upload_writer = function_body(web_ex, "write_textarea_to_file(")
staging_helper = function_body(upload_policy, "httpd_upload_create_staging(")
publish_helper = function_body(upload_policy, "httpd_upload_publish_staged(")
require('httpd_script_file_type(file_name)' in upload_writer and
        'get_login_private_key_access()' in upload_writer and
        'httpd_script_file_mode(file_type)' in upload_writer and
        'file_type == HTTPD_FILE_TYPE_PRIVATE_SCRIPT' in upload_writer and
        'httpd_upload_target_is_regular_or_missing(real_path)' in upload_writer and
        'httpd_upload_create_staging(real_path, temp_path' in upload_writer and
        'httpd_upload_publish_staged(&temp_fp, temp_path, real_path, NULL)' in upload_writer and
        'O_NOFOLLOW' in upload_policy and
        'snprintf(path, path_size, "%s.upload.XXXXXX", destination)' in staging_helper and
        'fchmod(fd, S_IRUSR | S_IWUSR)' in staging_helper and
        'httpd_upload_sync_close(stream, ops)' in publish_helper and
        'rename_fn(staging_path, destination_path)' in publish_helper,
        "HTTPD must stage FRP scripts through the shared private, no-follow atomic uploader and preserve mode 0700")
dump = function_body(web_ex, "dump_file(webs_t wp, char *filename)")
require('STORAGE_SCRIPTS_DIR "/frp_script.sh"' in dump and
        "httpd_script_file_read_allowed" in dump and
        "get_login_private_key_access()" in dump,
        "FRP script dump must hide credentials from off-LAN peers, including HTTPS sessions")
hook = function_body(web_ex, "static int login_state_hook")
require("function login_private_key_access()" in hook and
        "get_login_private_key_access()" in hook,
        "UI must receive the trusted-network-only secret access state")
require("login_private_key_access()" in frp_ui and
        "textarea_scripts_enabled(0)" in frp_ui and
        "仅LAN/VPN可查看和修改" in frp_ui,
        "FRP UI must disable the secret script editor outside the trusted LAN/VPN")
for marker in ("HTTPD_FILE_TYPE_PRIVATE_SCRIPT", "httpd_script_file_type",
               "httpd_script_file_mode", "httpd_script_file_read_allowed",
               "frp_script.sh", "0700", "0755"):
    require(marker in script_policy_test,
            f"HTTPD policy regression omits FRP private-script contract {marker}")

runtime_dir = function_body(frp_template, "frp_prepare_runtime_dir()")
require('[ -L "$frp_check_dir" ]' in runtime_dir and
        'ls -lnd "$frp_check_dir"' in runtime_dir and
        '[ "$3" = "$frp_expected_owner" ]' in runtime_dir and
        'chmod 700 "$frp_check_dir"' in runtime_dir,
        "FRP runtime directory must reject symlinks/non-root ownership and enforce mode 0700")
validate_credentials = function_body(frp_template, "frp_validate_credentials()")
validate_published = function_body(frp_template, "frp_validate_published_config()")
require("CHANGE_ME_TO_A_UNIQUE_RANDOM_TOKEN" in validate_credentials and
        "CHANGE_ME_TO_A_UNIQUE_PASSWORD" in validate_credentials and
        '${#frp_token}' in validate_credentials and
        '${#frp_dashboard_password}' in validate_credentials,
        "FRP must fail closed on sample credentials and short/unsafe values")
require('frp_script_mode=${1:-start}' in frp_template and
        'prepare|launch)' in frp_template and
        '[ "$#" -eq 2 ] || exit 2' in frp_template and
        'if [ "$frp_script_mode" = "prepare" ]; then' in frp_template and
        'if [ "$frp_script_mode" = "launch" ]; then' in frp_template,
        "FRP script must retain default mode and expose strict prepare/launch operations")
require("stat -c '%u %a %h'" in validate_published and
        '[ "$2" = 600 ]' in validate_published and
        '[ "$3" = 1 ]' in validate_published,
        "FRP launch mode must require private single-link published configs")
launch_mode = frp_template[frp_template.index('if [ "$frp_script_mode" = "launch" ]; then'):]
require('frp_validate_published_config "$frp_runtime_dir/myfrpc.ini" 0' in launch_mode and
        'frp_validate_published_config "$frp_runtime_dir/myfrps.ini" 0' in launch_mode and
        launch_mode.index('frp_validate_published_config "$frp_runtime_dir/myfrpc.ini" 0') <
        launch_mode.index('frpc -c "$frp_runtime_dir/myfrpc.ini"'),
        "FRP launch must validate enabled config files before starting either daemon")
client_stage = function_body(frp_template, "frp_stage_client_config()")
server_stage = function_body(frp_template, "frp_stage_server_config()")
for body, name, role in ((client_stage, "myfrpc.ini", "client"),
                         (server_stage, "myfrps.ini", "server")):
    require(f'frp_create_private_stage_dir "$frp_runtime_dir" "frp-{role}-stage"' in body and
            f'frp_{role}_tmp="$frp_{role}_stage_dir/{name}"' in body and
            'chmod 0600' in body and 'cat > "$frp_' in body,
            f"FRP {name} must be written inside an exclusive mode-0700 stage directory")
backup_stage = function_body(frp_template, "frp_publish_enabled_configs()")
require('frp_create_private_stage_dir "$frp_runtime_dir" "frp-config-backup"' in backup_stage,
        "FRP paired-config rollback directory must use the bounded private mkdir allocator")
publish = function_body(frp_template, "frp_publish_staged_config()")
require("frp_validate_config_target" in publish and
        'mv -fT "$frp_stage_path" "$frp_config_target"' in publish and
        '[ ! -L "$frp_stage_path" ]' in publish,
        "FRP config publication must reject unsafe targets and atomically rename a private staged file")
publish_pair = function_body(frp_template, "frp_publish_enabled_configs()")
rollback_pair = function_body(frp_template, "frp_rollback_config_pair()")
require("frp_client_backup" in publish_pair and "frp_server_backup" in publish_pair and
        "frp_rollback_config_pair" in publish_pair and
        publish_pair.index("frp_publish_staged_config") < publish_pair.rindex("frp_publish_staged_config"),
        "FRP client/server configs must publish through one pair transaction with rollback")
require('[ -n "$frp_client_backup" ] && [ -e "$frp_client_backup" ]' in rollback_pair and
        '[ -n "$frp_server_backup" ] && [ -e "$frp_server_backup" ]' in rollback_pair and
        "frp_pair_transaction_active=1" in publish_pair and
        "frp_preserve_config_backups=1" in publish_pair and
        "frp_rollback_config_pair" in function_body(frp_template, "frp_cleanup_config_stages()") and
        'rmdir "$frp_client_stage_dir"' in function_body(frp_template, "frp_cleanup_config_stages()") and
        'rmdir "$frp_server_stage_dir"' in function_body(frp_template, "frp_cleanup_config_stages()"),
        "FRP pair rollback and EXIT cleanup must restore old files and retain backups if recovery fails")
for marker in ("FRP private runtime directory and credential config publication: PASS",
               "FRP launch mode revalidates config ownership, privacy and link count: PASS",
               "Exclusive mkdir allocation retries collisions",
               "private staging allocation failure",
               "FRP private backup allocation failure preserves both live configs: PASS",
               "FRP paired second-rename failure restores existing last-good configs: PASS",
               "FRP paired second-rename failure removes originally absent configs: PASS",
               "FRP interrupted publication restores private backup on EXIT: PASS",
               "FRP failed rollback retains private recovery backups: PASS",
               "FRP rejects symlink and non-regular runtime paths: PASS"):
    require(marker in frp_config_test, f"FRP config regression omits {marker}")
print("FRP asynchronous restart, private credential storage and workflow contracts: PASS")
