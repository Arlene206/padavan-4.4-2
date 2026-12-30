#!/usr/bin/env python3
"""Check Adbyby dnsmasq hosts cleanup and its regression workflow."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/adbyby/adbyby.sh"
TEST = ROOT / "trunk/user/adbyby/tests/hosts_config_preservation.sh"
DNSMASQ_TEST = ROOT / "trunk/user/adbyby/tests/dnsmasq_output_publication.sh"
FIREWALL_TEST = ROOT / "trunk/user/adbyby/tests/firewall_snapshot.sh"
IP_RULE_TEST = ROOT / "trunk/user/adbyby/tests/ip_rule_nvram_preflight.sh"
WORKFLOW = ROOT / ".github/workflows/adbyby-config-stability.yml"
SERVICE = ROOT / "trunk/user/rc/src/services.c"
SERVICE_STATUS = ROOT / "trunk/user/rc/src/service_start_status.h"
SERVICE_STATUS_TEST = ROOT / "trunk/user/rc/src/tests/service_start_status.c"
LIFECYCLE_TEST = ROOT / "trunk/user/adbyby/tests/lifecycle_lock.sh"
STOP_TEST = ROOT / "trunk/user/adbyby/tests/adbyby_stop_postcondition.sh"
START_TEST = ROOT / "trunk/user/adbyby/tests/adbyby_start_postcondition.sh"
RULES_TEST = ROOT / "trunk/user/adbyby/tests/rules_download.sh"
EXTERNAL_TEST = ROOT / "trunk/user/adbyby/tests/external_downloads.sh"
CUSTOM_CONFIG_TEST = ROOT / "trunk/user/adbyby/tests/custom_config_transaction.sh"
ANTI_AD_TEST = ROOT / "trunk/user/adbyby/tests/anti_ad_download.sh"
HOST_LIST_TEST = ROOT / "trunk/user/adbyby/tests/host_list_download.sh"
HOST_DEFAULT = ROOT / "trunk/user/adbyby/adbyby_host.sh"
ADBYBY_MAKEFILE = ROOT / "trunk/user/adbyby/Makefile"
BUSYBOX_CONFIG = ROOT / "trunk/configs/boards/busybox.config"
HOST_UI = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_adbyby.asp"
HOST_ACTION = ROOT / "trunk/user/www/n56u_ribbon_fixed/Ad_action.asp"
HTTPD_VARIABLES = ROOT / "trunk/user/httpd/src/variables.c"
COPY_SCRIPTS = ROOT / "trunk/user/scripts/files/usr/bin/copyscripts.sh"


def fail(message):
    print(f"Adbyby hosts configuration contract: FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def require(condition, message):
    if not condition:
        fail(message)


def function_body(source, name):
    match = re.search(rf"(?ms)^{re.escape(name)}\s*\(\)\s*\{{(.*?)^\}}", source)
    if not match:
        fail(f"missing function {name}()")
    return match.group(1)


source = SOURCE.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
dnsmasq_test = DNSMASQ_TEST.read_text(encoding="utf-8")
firewall_test = FIREWALL_TEST.read_text(encoding="utf-8")
ip_rule_test = IP_RULE_TEST.read_text(encoding="utf-8")
workflow = WORKFLOW.read_text(encoding="utf-8")
service = SERVICE.read_text(encoding="utf-8")
service_status = SERVICE_STATUS.read_text(encoding="utf-8")
service_status_test = SERVICE_STATUS_TEST.read_text(encoding="utf-8")
lifecycle_test = LIFECYCLE_TEST.read_text(encoding="utf-8")
stop_test = STOP_TEST.read_text(encoding="utf-8")
start_test = START_TEST.read_text(encoding="utf-8")
rules_test = RULES_TEST.read_text(encoding="utf-8")
custom_config_test = CUSTOM_CONFIG_TEST.read_text(encoding="utf-8")
external_test = EXTERNAL_TEST.read_text(encoding="utf-8")
anti_ad_test = ANTI_AD_TEST.read_text(encoding="utf-8")
host_list_test = HOST_LIST_TEST.read_text(encoding="utf-8")
host_default = HOST_DEFAULT.read_text(encoding="utf-8")
adbyby_makefile = ADBYBY_MAKEFILE.read_text(encoding="utf-8")
host_ui = HOST_UI.read_text(encoding="utf-8")
host_action = HOST_ACTION.read_text(encoding="utf-8")
httpd_variables = HTTPD_VARIABLES.read_text(encoding="utf-8")
copy_scripts = COPY_SCRIPTS.read_text(encoding="utf-8")
helper = function_body(source, "adbyby_remove_generated_hosts_config")
hosts_ads = function_body(source, "hosts_ads")
del_dns = function_body(source, "del_dns")
refresh_nvram_state = function_body(source, "adbyby_refresh_nvram_state")
lock_prepare = function_body(source, "adbyby_lifecycle_lock_prepare")
lock_execute = function_body(source, "adbyby_lifecycle_lock_execute")
locked_action = function_body(source, "adbyby_lifecycle_locked_action")
lock_run = function_body(source, "adbyby_lifecycle_lock_run")
valid_url = function_body(source, "adbyby_valid_https_url")
valid_md5 = function_body(source, "adbyby_valid_md5")
md5_file = function_body(source, "adbyby_md5_file")
manifest_digest = function_body(source, "adbyby_manifest_digest")
custom_recovery = function_body(source, "adbyby_recover_custom_config_transaction")
custom_prepare_match = re.search(r"(?ms)^adbyby_prepare_custom_config_files\(\)[ \t]*\n\((.*?)^\)", source)
if not custom_prepare_match:
    fail("missing subshell function adbyby_prepare_custom_config_files()")
custom_prepare = custom_prepare_match.group(1)
download_https = function_body(source, "adbyby_download_https_200")
add_rules = function_body(source, "add_rules")
active_add_rules = "\n".join(line for line in add_rules.splitlines() if not line.lstrip().startswith("#"))
user_cache = function_body(source, "adbyby_user_rules_cache_is_usable")
prepare_user_rules = function_body(source, "adbyby_prepare_user_rules")
prepare_user_transaction = function_body(source, "adbyby_prepare_user_rules_transaction")
anti_ad_validate = function_body(source, "adbyby_validate_dnsmasq_fragment")
anti_ad_cache = function_body(source, "adbyby_anti_ad_cache_is_usable")
prepare_anti_ad = function_body(source, "adbyby_prepare_anti_ad")
prepare_anti_ad_transaction = function_body(source, "adbyby_prepare_anti_ad_transaction")
anti_ad = function_body(source, "anti_ad")
anti_ad_remove = function_body(source, "adbyby_remove_anti_ad_fragment")
anti_ad_cleanup = function_body(source, "adbyby_cleanup_dnsmasq_ad_dir")
host_validator = function_body(source, "adbyby_validate_hosts_file")
host_cache = function_body(source, "adbyby_hosts_cache_is_usable")
host_transaction_match = re.search(r"(?ms)^adbyby_prepare_hosts_transaction\(\)[ \t]*\n\((.*?)^\)", source)
if not host_transaction_match:
    fail("missing subshell function adbyby_prepare_hosts_transaction()")
host_transaction = host_transaction_match.group(1)
add_dns = function_body(source, "add_dns")
del_dns = function_body(source, "del_dns")
start = function_body(source, "adbyby_start")
updater = function_body(source, "adbyby_uprules")
publisher = function_body(source, "adbyby_publish_started_service")
add_rule = function_body(source, "add_rule")
static_ip_count = function_body(source, "adbyby_read_static_ip_rules_count")
ip_rule = function_body(source, "ip_rule")
wan_fragment = function_body(source, "adbyby_publish_wan_dnsmasq_fragment")
stage_creator = function_body(source, "adbyby_create_private_stage_dir")
blockip_refresh = function_body(source, "adbyby_refresh_blockip_set")
refresh_match = re.search(r"(?ms)^adbyby_refresh_managed_rules\(\)[ \t]*\n\((.*?)^\)", source)
if not refresh_match:
    fail("missing subshell function adbyby_refresh_managed_rules()")
refresh_rules = refresh_match.group(1)
recovery = function_body(source, "adbyby_recover_managed_rules")
restore_rule_file = function_body(source, "adbyby_restore_managed_rule_file")
action_runner_match = re.search(
    r"(?ms)^static int\s+adbyby_run_action\s*\(\s*const char \*action\s*\)\s*\{(.*?)^\}",
    service,
)
if not action_runner_match:
    fail("missing C function adbyby_run_action(const char *action)")
action_runner = action_runner_match.group(1)
stop_match = re.search(r"(?ms)int\s+stop_adbyby\s*\(\s*void\s*\)\s*\{(.*?)^\}", service)
start_match = re.search(r"(?ms)int\s+start_adbyby\s*\(\s*void\s*\)\s*\{(.*?)^\}", service)
restart_match = re.search(r"(?ms)int\s+restart_adbyby\s*\(\s*void\s*\)\s*\{(.*?)^\}", service)
update_match = re.search(r"(?ms)int\s+update_adb\s*\(\s*void\s*\)\s*\{(.*?)^\}", service)
if not all((stop_match, start_match, restart_match, update_match)):
    fail("missing an Adbyby RC lifecycle wrapper")
stop_adbyby = stop_match.group(1)
start_adbyby = start_match.group(1)
restart_adbyby = restart_match.group(1)
update_adb = update_match.group(1)

launch_at = action_runner.index('launch_status = eval("/usr/bin/adbyby.sh", action);')
errno_clear_at = action_runner.rfind("errno = 0;", 0, launch_at)
errno_capture_at = action_runner.index("launch_errno = errno;", launch_at)
success_gate_at = action_runner.index("if (launch_status == 0)", errno_capture_at)
normalize_at = action_runner.index(
    "failure_errno = rc_service_eval_failure_errno(", success_gate_at
)
log_at = action_runner.index("logmessage(", normalize_at)
errno_restore_at = action_runner.index("errno = failure_errno;", log_at)
failure_return_at = action_runner.index("return failure_errno;", errno_restore_at)
require(
    errno_clear_at < launch_at < errno_capture_at < success_gate_at
    < normalize_at < log_at < errno_restore_at < failure_return_at
    and "return launch_status;" not in action_runner,
    "Adbyby launch adapter must normalize wait status and restore errno after diagnostics",
)
require(
    "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status
    and "test_eval_child_exit_status_is_not_errno" in service_status_test
    and "rc_service_eval_failure_errno(1, 0) == EIO" in service_status_test
    and "rc_service_eval_failure_errno(17, 0) == EIO" in service_status_test
    and "rc_service_eval_failure_errno(127, 0) == EIO" in service_status_test
    and "rc_service_eval_failure_errno(255, 0) == EIO" in service_status_test,
    "shared GNU89 service-status regression must cover launcher child exit mapping",
)
require('return adbyby_run_action("stop");' in stop_adbyby,
        "Adbyby stop must normalize launcher wait status")
require(
    start_adbyby.index("adbyby_start_authorization_status();")
    < start_adbyby.index('return adbyby_run_action("start");'),
    "Adbyby start must retain protected-listener authorization before launch",
)
require('return adbyby_run_action("restart");' in restart_adbyby,
        "Adbyby restart must normalize launcher wait status")
require('return adbyby_run_action("updateadb");' in update_adb,
        "Adbyby update must normalize launcher wait status")

require("adbyby_prepare_custom_config_files" in active_add_rules and "grep -v" not in active_add_rules and
        "return 1" in add_rules,
        "add_rules must publish local rule inputs through the checked configuration transaction")
require("ADBYBY_STORAGE_DIR" in source and "adbyby_create_private_stage_dir" in custom_prepare and
        "grep -v '^!'" in custom_prepare and "grep -v '^$'" in custom_prepare and
        "adbyby_custom_filter_status" in custom_prepare,
        "custom configs must filter each storage input in private staging and distinguish no-match from hard errors")
require(".custom-config-transaction" in custom_prepare and ".previous" in custom_prepare and
        "adbyby_recover_custom_config_transaction" in custom_prepare and
        "mv -f" in custom_prepare and "cp -p" in custom_recovery and
        "absent)" in custom_recovery,
        "five custom rule outputs need journaled rollback and interrupted-transaction recovery")
for marker in ("first grep failure was accepted", "second grep failure was accepted",
               "publication rename failure was accepted", "interrupted transaction recovery failed",
               "assert_outputs_unchanged", "comment-only input was not accepted as empty"):
    require(marker in custom_config_test, f"custom config transaction regression omits {marker}")
require("custom_config_transaction.sh" in workflow and
        "sh trunk/user/adbyby/tests/custom_config_transaction.sh" in workflow,
        "Adbyby workflow must run the custom config transaction regression")
require('case "$adbyby_enable" in' in refresh_nvram_state and
        "''|0|1)" in refresh_nvram_state and
        "Invalid adbyby_enable selector; refusing to change service state." in refresh_nvram_state and
        "return 22" in refresh_nvram_state and
        all(f"$(nvram get_checked {key}) || return $?" in refresh_nvram_state for key in (
            "adbyby_enable", "adbyby_ip_x", "adbyby_rules_x", "adbyby_set",
            "http_username", "adbyby_update", "adbyby_update_hour", "adbyby_update_min")) and
        not any(f"$(nvram get {key})" in refresh_nvram_state for key in (
            "adbyby_enable", "adbyby_ip_x", "adbyby_rules_x", "adbyby_set",
            "http_username", "adbyby_update", "adbyby_update_hour", "adbyby_update_min")),
        "Adbyby must reject invalid enable values and preserve checked NVRAM backend read errors")
require("Adbyby invalid enable selectors preserve existing service: PASS" in lifecycle_test and
        "Adbyby restart preserves existing daemon on checked selector read failure: PASS" in lifecycle_test,
        "Adbyby lifecycle regression must cover malformed selectors and checked NVRAM failures without process side effects")

require("/etc/storage/dnsmasq/dnsmasq.conf" in helper and
        "$PROG_PATH/hosts" in helper,
        "the helper default must target the generated Adbyby hosts file")
require('adbyby_hosts_entry="addn-hosts=$adbyby_hosts_file"' in helper,
        "cleanup target must be the exact Adbyby addn-hosts directive")
require("sed 's/" in helper and r"\\&/g" in helper,
        "the full path must be escaped before use as a BRE pattern")
require(r'sed -i "/^$adbyby_escaped_hosts_entry\$/d"' in helper,
        "cleanup must use an anchored exact-line match")
require("sed -i '/hosts/d'" not in source and 'sed -i "/hosts/d"' not in source,
        "unbounded /hosts/d deletion remains")
require(hosts_ads.count("adbyby_remove_generated_hosts_config") == 2,
        "hosts_ads must remove the managed entry both on fail-closed and publication paths")
require(del_dns.count("adbyby_remove_generated_hosts_config") == 1,
        "del_dns must call the scoped cleanup helper exactly once")
append_index = hosts_ads.find('>> "$ADBYBY_HOSTS_CONFIG_FILE"')
require(append_index >= 0 and
        hosts_ads.index("adbyby_remove_generated_hosts_config") < append_index,
        "hosts_ads must clean the old entry before appending the replacement")
require("return 1" in hosts_ads[:append_index],
        "hosts_ads must fail closed when it cannot remove the prior entry")

require("ADBYBY_HOST_LIST_FILE" in source and "/etc/storage/adbyby_host.sh" in source,
        "the configured host-list path must remain the persistent storage file")
require("ADBYBY_HOST_SOURCE_MAX_BYTES=4194304" in source and
        "ADBYBY_HOST_TOTAL_MAX_BYTES=16777216" in source and
        "ADBYBY_HOST_MAX_SOURCES=16" in source,
        "host-list downloads need explicit per-source, aggregate and source-count bounds")
require("adbyby_download_https_200" in host_transaction and
        "ADBYBY_HOST_SOURCE_MAX_BYTES" in host_transaction,
        "every configured host source must use the shared CA-verified HTTPS/HTTP-200 downloader")
require("while IFS= read -r adbyby_hosts_url" in host_transaction and
        '"$adbyby_hosts_url"' in host_transaction,
        "host source URLs must be read one line at a time and quoted as a single argument")
require('adbyby_create_private_stage_dir "$PROG_PATH" .adbyby-hosts' in host_transaction and
        'adbyby_hosts_stage="$ADBYBY_PRIVATE_STAGE_DIR"' in host_transaction and
        "umask 077" in host_transaction,
        "host downloads require unique private staging on the destination filesystem")
require("adbyby_validate_hosts_file" in host_transaction and
        "ADBYBY_HOST_TOTAL_MAX_BYTES" in host_transaction and
        "LC_ALL=C sort" in host_transaction and "uniq " in host_transaction and
        'mv -f "$adbyby_hosts_stage/hosts.next" "$adbyby_hosts_destination"' in host_transaction,
        "all sources must be syntactically validated, size-aggregated, deduplicated and atomically published")
require("[ ! -L" in host_transaction and "chmod 0644" in host_transaction,
        "the published host file must reject symlinks and have a readable mode")
require("adbyby_validate_hosts_file" in host_cache and
        '[ -s "$PROG_PATH/hosts" ]' in host_cache,
        "last-good fallback must be a non-empty validated regular host file")
require("adbyby_prepare_hosts_transaction" in hosts_ads and
        "adbyby_hosts_cache_is_usable" in hosts_ads and
        "保留并继续使用上一次完整列表" in hosts_ads,
        "failed refreshes must preserve and continue using a valid last-good list")
require("curl -k" not in hosts_ads and "/tmp/host.txt" not in source and
        "hostlist.txt" not in source,
        "legacy insecure/shared host download scratch paths must be removed")
require("/^adbyby_create_private_stage_dir()/,/^}/p" in host_list_test,
        "host-list test must load the shared private staging allocator")
require("grep -v '^#' /etc/storage/adbyby_host.sh" not in source and
        "rm -rf $PROG_PATH/hosts" not in source,
        "the updater must not split URLs with shell word splitting or delete the live list first")
for marker in ("URL splitting", "TLS, redirect and HTTP failures",
               "Invalid schemes and whitespace", "missing firmware CA",
               "Malformed and oversized", "Aggregate size", "last-good fallback",
               "publication failure", "stale /tmp/host.txt",
               "configured hosts URL splitting, bounded HTTPS"):
    require(marker.lower() in host_list_test.lower(),
            f"host-list regression misses: {marker}")
require("https://cdn.jsdelivr.net/gh/VeleSila/yhosts/hosts" in host_default,
        "the ROMFS default host-list URL is missing")
require('$(ROMFSINST) /etc_ro/adbyby_host.sh' in adbyby_makefile,
        "the default host-list template is not installed into ROMFS")
require('name="scripts.adbyby_host.sh"' in host_ui and
        'nvram_dump("scripts.adbyby_host.sh","")' in host_ui and
        'name="hosts_ad"' in host_ui,
        "the Adbyby UI no longer exposes the stored source list and enable toggle")
require('{"scripts.adbyby_host.sh", "File", NULL, EVM_RESTART_ADBYBY}' in httpd_variables,
        "HTTPD must persist the configured host source list as a file and restart Adbyby")
require('seed_storage_file "/etc_ro/adbyby_host.sh" "/etc/storage/adbyby_host.sh" 755' in copy_scripts,
        "boot-time default seeding must preserve the operator's configured host list")
require("<% adbyby_action(); %>" in host_action,
        "manual Adbyby action dispatch endpoint is missing")
require("adbyby_publish_started_service" in start and
        "adbyby_publish_started_service" in updater and
        "hosts_ads" in publisher and "F) hosts_ads" in locked_action,
        "startup, updater and locked manual refresh must all use the same host-list transaction")
firewall_present = function_body(source, "adbyby_firewall_rules_present")
reload_rule = function_body(source, "reload_rule")
require("iptables-save" in firewall_present and
        "if adbyby_firewall_snapshot=$(iptables-save); then" in firewall_present and
        "return 1" in firewall_present and "return 2" in firewall_present and
        "grep ADBYBY" in firewall_present,
        "firewall inventory must distinguish an absent chain from an unreadable snapshot")
require("if add_dns" in publisher and "adbyby_firewall_rules_present" in publisher and
        "if ! iptables-save | grep ADBYBY" not in publisher and
        "hosts_ads" in publisher and "adbyby_restart_dhcpd" in publisher and
        'if [ "$adbyby_publish_with_cron" = "1" ]' in publisher and "add_cron" in publisher,
        "startup publication must fail closed on unknown firewall state before hosts, dnsmasq or cron stages")
require("del_rule || return $?" in reload_rule and
        "adbyby_firewall_rules_present" in reload_rule and
        '1) add_rule ;;' in reload_rule,
        "firewall reload must preserve cleanup errors and add rules only after a successful snapshot proves absence")
require("adbyby_publish_failure_status=$?" in publisher and
        "adbyby_rollback_failed_start" in start and
        "adbyby_rollback_failed_start" in updater and
        'return "$adbyby_start_status"' in start and
        'return "$adbyby_update_status"' in updater,
        "post-launch stage errors must be preserved and trigger rollback for start and update")
require("ADBYBY_MAX_STATIC_IP_RULES=64" in source and
        "nvram get adbybyip_staticnum_x" in static_ip_count and
        "return \"$adbyby_static_ip_read_status\"" in static_ip_count and
        "${#adbyby_static_ip_rules_count}" in static_ip_count and "$ADBYBY_MAX_STATIC_IP_RULES" in static_ip_count and "return 22" in static_ip_count,
        "per-client NVRAM count must preserve backend errors and enforce the UI limit of 64")
require("adbyby_read_static_ip_rules_count || return $?" in add_rule and
        add_rule.index("adbyby_read_static_ip_rules_count || return $?") < add_rule.index("$ipt_n -N ADBYBY") and
        "num=\"$adbyby_static_ip_rules_count\"" in ip_rule and
        'nvram get "adbybyip_ip_x$j") || return $?' in ip_rule and
        'nvram get "adbybyip_ip_road_x$j") || return $?' in ip_rule and
        "seq 1" not in ip_rule and "expr \"$i\" - 1" not in ip_rule,
        "per-client policy must be validated before add_rule creates the firewall chain and use checked, bounded NVRAM iteration")
for marker in ("NVRAM count read failure", "malformed rule count",
               "rule count above the UI limit", "overflowing rule count",
               "64-rule boundary", "invalid per-client selector",
               "Adbyby per-client NVRAM count bounds and fail-closed firewall preflight"):
    require(marker in ip_rule_test, f"per-client rule regression misses: {marker}")
del_rule = function_body(source, "del_rule")
require("adbyby_del_rule_status=0" in del_rule and
        'return "$adbyby_del_rule_status"' in del_rule and
        "防火墙规则清理不完整" in del_rule,
        "del_rule must retain restore-snapshot cleanup errors after attempting kernel cleanup")
require("Adbyby firewall snapshot cleanup failure remains visible: PASS" in firewall_test and
        "snapshot-remove-attempted" in firewall_test,
        "del_rule snapshot cleanup status must be covered by the firewall regression")

require('logger -t "adbyby"' in del_dns,
        "del_dns must log a failed managed-entry cleanup")
require("adbyby_del_dns_status=0" in del_dns and
        'return "$adbyby_del_dns_status"' in del_dns,
        "del_dns must return the first cleanup failure")
cleanup_steps = (
    "sed -i '/dnsmasq-adbyby/d'",
    "adbyby_remove_generated_hosts_config",
    "rm -f /tmp/dnsmasq.d/dnsmasq-adbyby.conf",
    'adbyby_cleanup_dnsmasq_ad_dir "$ADBYBY_DNSMASQ_AD_DIR"',
    "rm -f /tmp/adbyby_host.conf",
)
require(all(step in del_dns for step in cleanup_steps) and
        [del_dns.index(step) for step in cleanup_steps] ==
        sorted(del_dns.index(step) for step in cleanup_steps),
        "del_dns must attempt every independent cleanup stage in order")
require("adbyby_del_dns_step_status=$?" in del_dns and
        "Adbyby DNS cleanup preserves first error and attempts all stages: PASS" in lifecycle_test,
        "del_dns failure propagation must be regression-tested at each cleanup stage")

busybox_config = BUSYBOX_CONFIG.read_text()
require("CONFIG_WC=y" in busybox_config and "CONFIG_TR=y" in busybox_config,
        "target BusyBox must provide wc and tr for unambiguous /proc cmdline matching")
require("CONFIG_STAT=y" in busybox_config and "CONFIG_FEATURE_STAT_FORMAT=y" in busybox_config,
        "Adbyby identity checks must use available BusyBox stat; the unrelated readlink applet may be enabled")
require("# CONFIG_MKTEMP is not set" in busybox_config and
        not re.search(r"\bmktemp\s+", source),
        "Adbyby runtime must not depend on the target-disabled temporary-file applet")
for marker in ("umask 077", 'while [ "$adbyby_stage_attempt" -lt 32 ]',
               'mkdir "$adbyby_stage_candidate" 2>/dev/null',
               '[ -e "$adbyby_stage_candidate" ] || [ -L "$adbyby_stage_candidate" ]',
               'chmod 0700 "$adbyby_stage_candidate"',
               'ADBYBY_PRIVATE_STAGE_DIR="$adbyby_stage_candidate"'):
    require(marker in stage_creator, f"private stage allocator omits {marker}")
require("adbyby_create_private_stage_dir /tmp adbyby-blockip" in blockip_refresh and
        '"$adbyby_blockip_stage_dir/blockip.restore"' in blockip_refresh,
        "blockip replacement must stage its restore stream in a private directory")

file_identity = function_body(source, "adbyby_read_file_identity")
mem_shell_identity = function_body(source, "adbyby_mem_shell_executable_matches")
process_start_time = function_body(source, "adbyby_read_process_start_time")
mem_identity = function_body(source, "adbyby_mem_process_identity")
mem_snapshot_once = function_body(source, "adbyby_mem_process_snapshot_once")
mem_snapshot = function_body(source, "adbyby_mem_process_snapshot")
mem_stop = function_body(source, "adbyby_stop_mem_helper")
close = function_body(source, "adbyby_close")
require("adbyby_close_status=0" in close and
        'return "$adbyby_close_status"' in close,
        "adbyby_close must preserve the first failure after independent cleanup")
close_steps = ("if del_rule; then", "if del_cron; then", "if del_dns; then")
require(all(step in close for step in close_steps) and
        [close.index(step) for step in close_steps] ==
        sorted(close.index(step) for step in close_steps),
        "adbyby_close must attempt firewall, cron and DNS cleanup in order")
require('if [ "$adbyby_close_dns_status" -eq 0 ]; then' in close and
        "if adbyby_restart_dhcpd; then" in close and
        "Skipping DHCP service restart because Adbyby DNS cleanup was incomplete." in close,
        "dnsmasq restart must be gated on successful DNS cleanup")
require("Adbyby close attempts independent cleanup and preserves first error: PASS" in lifecycle_test,
        "Adbyby close cleanup aggregation must be failure-injection tested")


require('if adbyby_stop_mem_helper; then' in close and
        "Adbyby内存辅助脚本清理失败" in close,
        "Adbyby close must aggregate the identity-bound memory-helper cleanup result")
require('grep -Fqx "$PROG_PATH/admem.sh"' in mem_identity and
        "'admem.sh'" in mem_identity and
        'wc -l < "$adbyby_mem_identity_dir/cmdline"' in mem_identity and
        'case "$adbyby_mem_newline_count" in' in mem_identity and
        mem_identity.count('adbyby_read_process_start_time "$adbyby_mem_pid"') == 2 and
        mem_identity.index('adbyby_mem_start_before=$(adbyby_read_process_start_time "$adbyby_mem_pid")') <
        mem_identity.rindex('adbyby_mem_arguments=$(tr') <
        mem_identity.index('adbyby_mem_shell_executable_matches "$adbyby_mem_identity_dir/exe"') <
        mem_identity.index('adbyby_mem_start_after=$(adbyby_read_process_start_time "$adbyby_mem_pid")') and
        '[ "$adbyby_mem_start_after" = "$adbyby_mem_start_before" ] || return 2' in mem_identity and
        'adbyby_read_file_identity "$adbyby_mem_identity_dir/cwd"' in mem_identity and
        'adbyby_read_file_identity "$PROG_PATH"' in mem_identity and
        'start_time = $20' in process_start_time and
        "adbyby_mem_relative=1" in mem_identity and
        "readlink" not in mem_identity,
        "memory-helper identity must bind argv, shell executable inode and cwd between matching procfs start_time samples")
require("for adbyby_mem_shell in" in mem_shell_identity and
        "/bin/sh /bin/ash /bin/bash /bin/dash /bin/busybox" in mem_shell_identity and
        'adbyby_read_file_identity "$1"' in mem_shell_identity and
        'adbyby_read_file_identity "$adbyby_mem_shell"' in mem_shell_identity and
        "readlink" not in mem_shell_identity,
        "memory-helper executable allowlist must compare shell inode identities without readlink")
require("adbyby_mem_process_identity" in mem_snapshot_once and
        "ADBYBY_PROC_ROOT" in mem_snapshot_once and
        "LC_ALL=C ls -1" in mem_snapshot_once and
        "while IFS= read -r adbyby_mem_scan_pid" in mem_snapshot_once and
        "adbyby_procfs_stat_is_adbyby" in mem_snapshot_once and
        "adbyby_mem_process_ids" in mem_snapshot_once and
        "adbyby_mem_process_snapshot_once" in mem_snapshot and
        mem_snapshot.count("adbyby_mem_process_snapshot_once") == 2,
        "memory-helper inventory must verify every numeric procfs task and confirm ABSENT with two complete scans")
require("adbyby_mem_process_snapshot" in mem_stop and
        'adbyby_mem_process_identity "$adbyby_mem_pid"' in mem_stop and
        'kill -KILL "$adbyby_mem_pid"' in mem_stop and
        'adbyby_mem_current_start" = "$adbyby_mem_expected_start' in mem_stop,
        "memory-helper stop must revalidate PID/start_time before signalling and verify post-state")
require("Adbyby memory-helper ignores empty non-candidate cmdline without exe: PASS" in stop_test and
        "Adbyby memory-helper exact argv/executable identity and decoy rejection: PASS" in stop_test and
        "Adbyby memory-helper newline-containing argv cannot spoof exact path: PASS" in stop_test and
        "Adbyby memory-helper matching argv with missing exe metadata fails closed: PASS" in stop_test and
        "Adbyby memory-helper malformed proc metadata fails closed: PASS" in stop_test and
        "Adbyby memory-helper PID reuse blocks stale signalling: PASS" in stop_test and
        "Adbyby memory-helper revalidates PID identity across argv/exe reads: PASS" in stop_test and
        "Adbyby memory-helper inventory rejects malformed non-candidate proc metadata: PASS" in stop_test and
        "Adbyby memory-helper empty procfs inventory fails closed: PASS" in stop_test,
        "memory-helper stop must test exact identity, malformed candidate/non-candidate metadata, empty inventories and PID reuse")
require("stop_mem_helper" in lifecycle_test and
        "Adbyby close attempts independent cleanup and preserves first error: PASS" in lifecycle_test,
        "close regression must inject memory-helper cleanup failure while retaining first-error order")
require("ps | grep admem.sh" not in source and "kill -9 $(ps" not in source,
        "Adbyby close must not signal processes by a spoofable command-name substring")

require("adbyby_refresh_nvram_state" in firewall_test and
        'get|get_checked)' in firewall_test,
        "firewall host fixture must initialize launcher state through the checked NVRAM interface")

require("stat -c '%u %a %h'" in lock_prepare and '[ -L "$adbyby_lock_file" ]' in lock_prepare,
        "lifecycle lock validates owner, mode, links and symlink state")
require('"$2" != 600' in lock_prepare and '"$3" != 1' in lock_prepare,
        "lifecycle lock rejects permissive or hard-linked files")
require("flock -n 9" in lock_execute and "exec 9>&-" in lock_execute,
        "lifecycle lock uses bounded FD locking and closes FD 9")
require("rm -f" not in lock_prepare,
        "lifecycle lock inode must remain stable")
require('ADBYBY_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"' in source,
        "managed downloads must use the firmware CA bundle compiled into curl")
require("https://" in valid_url and "grep -Eq" in valid_url and "2048" in valid_url and
        "return 1" in valid_url,
        "configured third-party sources must be bounded, whitespace-free HTTPS URLs")
for option in ("--proto '=https'", "--max-filesize", "--limit-rate 512k",
               "--connect-timeout 5", "--max-time 30", "--retry 3",
               '[ "$adbyby_download_status" = 200 ]'):
    require(option in download_https, f"shared HTTPS downloader omits {option}")
require("wc -c" in download_https and "adbyby_download_max_bytes" in download_https,
        "shared downloader must enforce a post-transfer byte cap")
require("[[:xdigit:]]" in manifest_digest and r"\\{32\\}" in manifest_digest,
        "manifest parser must accept only complete hexadecimal MD5 fields")
require("32" in valid_md5 and "0123456789abcdefABCDEF" in valid_md5,
        "MD5 values must be exactly 32 hexadecimal characters")
require("md5sum" in md5_file and "[ ! -L \"$1\" ]" in md5_file and "[ -s \"$1\" ]" in md5_file,
        "local and staged rules must be regular, non-symlink, non-empty files before hashing")
for option in ("--cacert", "--fail", "--connect-timeout 5", "--max-time 30",
               "--retry 3", "--write-out '%{http_code}'", '[ "$adbyby_download_status" = 200 ]'):
    require(option in download_https, f"managed HTTPS fetch omits {option}")
require("-k" not in download_https and "--insecure" not in download_https,
        "managed rule downloads must retain TLS certificate verification")
require("adbyby_valid_https_url" in download_https and
        "[ -r \"$ADBYBY_CA_BUNDLE\" ]" in download_https and "[ -s \"$ADBYBY_CA_BUNDLE\" ]" in download_https,
        "managed fetch must apply the strict HTTPS URL validator and require the firmware trust store")
for marker in ("umask 077", "adbyby_create_private_stage_dir /tmp adbyby-rules",
                "adbyby_recover_managed_rules ||", "adbyby_rules_cache_is_usable",
                "adbyby_manifest_digest", "adbyby_lazy_downloaded", "adbyby_video_downloaded",
                "adbyby_rule_name.previous", "adbyby_rule_name.state",
                ".rules-transaction", "transaction.next", "mv -f"):
    require(marker in refresh_rules, f"managed update transaction is missing: {marker}")
require(refresh_rules.index("adbyby_recover_managed_rules ||") <
        refresh_rules.index("adbyby_rules_cache_is_usable"),
        "interrupted managed-rule publication must be recovered before checking or using the cache")
require("stat -c '%u %a %h'" in recovery and
        '[ ! -L "$adbyby_recovery_marker" ]' in recovery and
        'rm -f "$adbyby_recovery_marker"' in recovery and
        "adbyby_restore_managed_rule_file" in recovery,
        "recovery marker must be private, non-symlink and removed only after both restores")
for marker in ('adbyby_recovery_suffix=${adbyby_recovery_stage#/tmp/adbyby-rules.}',
               'adbyby_recovery_pid=${adbyby_recovery_suffix%%.*}',
               'adbyby_recovery_attempt=${adbyby_recovery_suffix#*.}',
               '0|[1-9]|[12][0-9]|3[01]',
               '/tmp/adbyby-rules.$adbyby_recovery_pid.$adbyby_recovery_attempt'):
    require(marker in recovery, f"recovery journal path validation omits {marker}")
require("present|absent" in restore_rule_file and
        'adbyby_create_private_stage_dir "$DATA_PATH" ".$adbyby_restore_name.restore"' in restore_rule_file and
        'mv -f "$adbyby_restore_tmp" "$adbyby_restore_target"' in restore_rule_file,
        "recovery must safely restore present files atomically and remove previously absent files")
require("return 0" in refresh_rules and "保留现有规则" in refresh_rules,
        "remote fetch/manifest/digest failures must preserve a usable cached pair")
for marker in ("Simulate abrupt shell termination", "interrupted lazy publication was not rolled back",
               "interrupted video publication was not restored", "recovery did not restore the previously absent lazy file",
               "symlinked recovery marker was accepted", "safe video snapshot",
               "invalid transaction stage path was accepted",
               "incomplete recovery journal was discarded",
               "incomplete recovery changed the live lazy file",
               "repaired recovery journal retry failed"):
    require(marker.lower() in rules_test.lower(),
            f"managed rule-pair recovery regression misses: {marker}")
require("adbyby_refresh_managed_rules" in add_rules and "return 1" in add_rules,
        "add_rules must stop processing when no safe managed rule state exists")
require("adbyby_prepare_user_rules" in add_rules and "return 1" in add_rules and
        "user2.txt" not in source and "curl -k" not in add_rules,
        "third-party rule failures must gate publication and never use shared insecure downloads")
require("user.txt" in user_cache and "[ ! -L" in user_cache and "[ -s" in user_cache,
        "last-good user rules cache must be a non-empty regular non-symlink file")
require("umask 077" in prepare_user_rules,
        "third-party user-rule staging must set a private umask before creating the stage directory")
for marker in ("adbyby_create_private_stage_dir /tmp adbyby-user-rules",
               "adbyby_download_https_200", "1048576", "user.next",
               "rule-", "chmod 0644", "mv -f", "user.bin"):
    require(marker in prepare_user_transaction, f"third-party user-rule transaction omits {marker}")
require("adbyby_user_rules_cache_is_usable" in prepare_user_transaction and
        "保留上一次完整规则" in prepare_user_transaction and "return 0" in prepare_user_transaction,
        "failed third-party fetches must preserve a last-good user.txt cache")
for command in (
        'adbyby_user_rules_count=$(nvram get adbybyrules_staticnum_x 2>/dev/null) || return $?',
        'adbyby_user_rule_url=$(nvram get "adbybyrules_x$adbyby_user_rule_index" 2>/dev/null) || return $?',
        'adbyby_user_rule_enabled=$(nvram get "adbybyrules_road_x$adbyby_user_rule_index" 2>/dev/null) || return $?'):
    require(command in prepare_user_transaction,
            "third-party user-rule NVRAM read failures must not become empty/disabled values")
count_zero_strip = prepare_user_transaction.index(
        'while [ "${adbyby_user_rules_count#0}" != "$adbyby_user_rules_count" ]; do')
count_length_guard = prepare_user_transaction.index(
        'if [ "${#adbyby_user_rules_count}" -gt 2 ] ||')
count_numeric_guard = prepare_user_transaction.index(
        '[ "$adbyby_user_rules_count" -gt 32 ]')
require(count_zero_strip < count_length_guard < count_numeric_guard and
        '[ -n "$adbyby_user_rules_count" ] || adbyby_user_rules_count=0' in prepare_user_transaction,
        "user-rule count must normalize leading zeroes and bound decimal length before test(1) comparison")
for marker in ("oversized user rule count replaced last-good rules",
               "oversized user rule count invalidated compiled cache",
               "leading-zero user rule count was rejected",
               "partial output replaced last-good rules",
               "base-rule grep error replaced last-good rules",
               "base-rule grep error status changed"):
    require(marker in external_test, f"user-rule transaction regression omits {marker}")
require("for filter_failure in remote-uncomment remote-filter sort" in external_test and
        "test_grep_failure=" in external_test and "test_sort_failure=" in external_test and
        "base-uncomment" in external_test and "return 2" in external_test,
        "partial-output fault injection must cover remote grep/sort and local base-rule grep failures")
require("if grep " in prepare_user_transaction and
        "adbyby_user_rule_uncommented" in prepare_user_transaction and
        "adbyby_user_rule_sorted" in prepare_user_transaction and
        " | grep " not in prepare_user_transaction and " | sort " not in prepare_user_transaction,
        "remote user-rule transformations must be separately staged and their command statuses checked")
require("if grep " in prepare_user_transaction and
        "base.uncommented" in prepare_user_transaction and "base.filtered" in prepare_user_transaction and
        '[ "$adbyby_filter_status" -eq 1 ] || return "$adbyby_filter_status"' in prepare_user_transaction,
        "base-rule filtering must accept grep no-match but abort on read/processing errors")
require("adbyby_prepare_user_rules_transaction" in prepare_user_rules,
        "user-rule staging must isolate umask and cleanup in a subshell")
require('ADBYBY_DNSMASQ_AD_DIR="/etc/storage/dnsmasq-adbyby.d"' in source and
        'ADBYBY_ANTI_AD_FILE="$ADBYBY_DNSMASQ_AD_DIR/anti-ad-for-dnsmasq.conf"' in source,
        "anti-AD fragment path must remain the persistent dnsmasq include")
require("adbyby_valid_https_url" in prepare_anti_ad_transaction and
        "adbyby_download_https_200" in prepare_anti_ad_transaction and
        "16777216" in prepare_anti_ad_transaction,
        "anti-AD must use the shared bounded HTTPS/CA/status downloader")
require('adbyby_create_private_stage_dir "$adbyby_anti_ad_dir" .anti-ad' in prepare_anti_ad_transaction and
        "adbyby_anti_ad_dir" in prepare_anti_ad_transaction and
        "mv -f" in prepare_anti_ad_transaction and "chmod 0644" in prepare_anti_ad_transaction,
        "anti-AD staging must share the target filesystem and publish by rename")
require("[ ! -L" in prepare_anti_ad_transaction and "[ ! -L" in anti_ad_cache,
        "anti-AD must reject symlink and non-regular cache destinations")
for marker in ("address=", "253", "63", "512", "16777216", "count < 1"):
    require(marker in anti_ad_validate, f"anti-AD validator omits {marker}")
require("adbyby_anti_ad_cache_is_usable" in anti_ad and
        "anti_ad_count" in anti_ad and "保留上一次有效规则" in anti_ad,
        "anti-AD update failures must retain valid last-good data and count")
require("curl -k" not in anti_ad and "adbyby_prepare_anti_ad" in anti_ad,
        "anti-AD must not use insecure direct downloads")
require("adbyby_remove_anti_ad_fragment" in anti_ad and
        'rm -f "$adbyby_remove_file"' in anti_ad_remove and
        "nvram set anti_ad_count=0" in anti_ad,
        "disabling anti-AD must remove the live fragment and reset its count")
require('adbyby_anti_ad_enabled=$(nvram get anti_ad 2>/dev/null) || return $?' in anti_ad and
        'adbyby_anti_ad_url=$(nvram get anti_ad_link 2>/dev/null) || return $?' in anti_ad,
        "anti-AD must propagate toggle/URL NVRAM read failures without disabling or masking policy")
require('adbyby_cleanup_enabled=$(nvram get anti_ad 2>/dev/null) || return $?' in anti_ad_cleanup,
        "stop cleanup must preserve anti-AD state when the NVRAM toggle read fails")
disabled_anti_ad_branch = anti_ad.split(
    'if [ "$adbyby_anti_ad_enabled" != "1" ]; then', 1)[1].split(
    "\n\tfi", 1)[0]
require(
    disabled_anti_ad_branch.index(
        'adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"') <
    disabled_anti_ad_branch.index("nvram set anti_ad_count=0"),
    "disabled anti-AD must remove the persistent include before publishing a zero count")
anti_ad_remove_failure = anti_ad.split(
    'if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then', 1)[1].split(
    '\n\t\t\tfi', 1)[0]
require("return 1" in anti_ad_remove_failure,
        "anti-AD must propagate failure to unlink an untrusted include target")
require("adbyby_cleanup_dnsmasq_ad_dir" in del_dns and
        "adbyby_anti_ad_cache_is_usable" in anti_ad_cleanup and
        "ADBYBY_ANTI_AD_FILE" in anti_ad_cleanup and
        "adbyby_keep_anti_ad" in anti_ad_cleanup,
        "stop cleanup must retain only a verified enabled anti-AD last-good fragment")
add_dns_anti_ad_branch = add_dns.split("if ! anti_ad; then", 1)[1].split("\n\tfi", 1)[0]
require("if ! anti_ad; then" in add_dns and
        'if [ -e "$ADBYBY_ANTI_AD_FILE" ] || [ -L "$ADBYBY_ANTI_AD_FILE" ]; then' in add_dns_anti_ad_branch and
        "return 1" in add_dns_anti_ad_branch and
        "继续处理其他dnsmasq规则" in add_dns_anti_ad_branch and
        "awk" in add_dns,
        "optional anti-AD failures may continue only after the persistent include path is absent")
require("rm -f /etc/storage/dnsmasq-adbyby.d/*" not in del_dns,
        "stop cleanup must not unconditionally delete the anti-AD last-good file")
require("adbyby_publish_wan_dnsmasq_fragment" in ip_rule and ' > "$WAN_FILE"' not in ip_rule,
        "per-client Plus+ rules must not redirect root writes into the persistent WAN DNSMasq file")
require("adbyby_dnsmasq_output_is_replaceable" in wan_fragment and
        "adbyby_create_private_stage_dir" in wan_fragment and
        "adbyby_publish_dnsmasq_stage" in wan_fragment and
        "adbyby_discard_dnsmasq_stage" in wan_fragment and
        "mktemp" not in wan_fragment and "mktemp" not in add_dns,
        "per-client Plus+ WAN fragment must use no-follow validation and private atomic staging")
for marker in ("mktemp unavailable regression", "did not skip symlink/directory collisions",
               "first free collision slot", "mode 0700", "restore the caller umask",
               "bounded collision budget", "without mktemp"):
    require(marker in dnsmasq_test, f"DNSMasq staging regression misses: {marker}")
for marker in ("http_redirect", "malformed", "bad_label", "empty", "missing CA bundle",
               "destination symlink", "anti-AD wrapper accepted a failed unlink",
               "failed unlink did not preserve the symlink fixture",
               "disabled anti-AD wrapper accepted a failed unlink",
               "disabled anti-AD changed count after a failed unlink",
               "NVRAM anti-AD toggle read failure",
               "NVRAM anti-AD URL read failure",
               "stop cleanup must preserve anti-AD state on NVRAM read failure",
               "unremovable non-regular target reported success",
               "disabled anti-AD fragment remained active", "enabled last-good",
               "stop cleanup", "publication failure", "last-good count",
               "Adbyby anti-ad HTTPS fragment validation"):
    require(marker in anti_ad_test, f"anti-AD regression misses: {marker}")
for marker in ("Query delimiters", "Invalid schemes and whitespace",
               "TLS, redirect and HTTP failures", "Response size", "last-good",
               "Adbyby HTTPS-only third-party URL validation"):
    require(marker in external_test, f"third-party download regression misses: {marker}")
require("if ! add_rules" in start and "return 1" in start,
        "normal start must not launch the daemon after managed rule preparation fails")
require("if ! add_rules" in updater and "return 1" in updater,
        "update/restart must not relaunch after managed rule preparation fails")
require('1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100\\n' in start_test and
        'ADBYBY_TEST_PIDOF_MODE" = delayed' in start_test and
        'ADBYBY_TEST_ABSENT_POLLS"' in start_test and
        'rm -rf "$ADBYBY_PROC_ROOT/123"' in start_test and
        "[ \"$(event_count 'sleep:1')\" -eq 2 ]" in start_test,
        "Adbyby startup fixture must model a delayed complete procfs identity, not leave a stale RUNNING task")
process_identity = function_body(source, "adbyby_process_identity")
process_start_time = function_body(source, "adbyby_read_process_start_time")
process_snapshot = function_body(source, "adbyby_process_snapshot")
procfs_stat_match = function_body(source, "adbyby_procfs_stat_is_adbyby")
procfs_snapshot = function_body(source, "adbyby_procfs_process_snapshot")
stop_daemon = function_body(source, "adbyby_stop_daemon")
process_state = function_body(source, "adbyby_process_state")
require("if adbyby_pid_output=$(pidof adbyby 2>/dev/null); then" in process_snapshot
        and "adbyby_pid_status=$?" in process_snapshot,
        "pidof result must be captured safely under errexit")
require("printf '%s\\n' \"$adbyby_pid_output\"" in process_snapshot and
        "printf '%s\\\\n' \"$adbyby_pid_output\"" not in process_snapshot,
        "pidof output validation must write a real newline, not a literal backslash-n")
require('adbyby_procfs_process_snapshot' in process_snapshot and
        'while IFS= read -r adbyby_scan_pid' in procfs_snapshot and
        'adbyby_scan_root="${ADBYBY_PROC_ROOT:-/proc}"' in procfs_snapshot and
        'LC_ALL=C ls -1 "$adbyby_scan_root"' in procfs_snapshot and
        'adbyby_procfs_stat_is_adbyby "$adbyby_scan_pid" "$adbyby_scan_dir/stat"' in procfs_snapshot and
        'adbyby_validate_process_candidates "$adbyby_scan_records"' in procfs_snapshot and
        'adbyby_procfs_stat_contents=$(cat "$adbyby_procfs_stat_file" 2>/dev/null)' in procfs_stat_match and
        'printf \'%s\\n\' "$adbyby_procfs_stat_contents" | awk' in procfs_stat_match and
        'count < 20' in procfs_stat_match and
        'fields[20] !~ /[1-9]/' in procfs_stat_match and
        'pidof is a hint, not a complete process inventory' in process_snapshot and
        'adbyby_procfs_first_status' in process_snapshot and
        process_snapshot.count('adbyby_procfs_process_snapshot') == 2 and
        'case "$adbyby_pid_status" in' in process_snapshot,
        "both pidof success and status 1 must be checked against two complete, strict procfs identity scans")
require("procfs-hidden-success" in stop_test and
        "procfs discovers Adbyby omitted from successful pidof output without signalling decoys: PASS" in stop_test and
        "procfs-hidden" in stop_test and
        "procfs discovers and stops a live Adbyby omitted by pidof: PASS" in stop_test and
        "incomplete procfs inventory fails closed despite readable PID 1: PASS" in stop_test and
        "incomplete-procfs-inventory" in stop_test,
        "Adbyby stop regression must cover partial successful/empty pidof and incomplete procfs inventories")
identity_initial_stat = process_identity.index(
        'adbyby_read_process_start_time "$adbyby_identity_pid"'
)
identity_exe = process_identity.index('adbyby_read_file_identity "$adbyby_identity_dir/exe"')
identity_recheck_stat = process_identity.rindex(
        'adbyby_read_process_start_time "$adbyby_identity_pid"'
)
require('start_time = $20' in process_start_time and
        process_identity.count('adbyby_read_process_start_time "$adbyby_identity_pid"') == 2 and
        identity_initial_stat < identity_exe < identity_recheck_stat and
        '[ "$adbyby_identity_recheck_start" = "$adbyby_identity_start" ] || return 2' in process_identity and
        'adbyby_read_file_identity "$PROG_PATH/adbyby"' in process_identity and
        '[ "$adbyby_identity_exe" = "$adbyby_expected_exe" ] || return 1' in process_identity and
        "readlink" not in process_identity and
        'ADBYBY_PROC_ROOT' in source,
        "Adbyby process identity must bind executable inode between matching pre/post procfs start_time samples")
require("stat -L -c '%d:%i'" in file_identity and
        'case "$adbyby_file_identity" in' in file_identity and
        not re.search(r'\breadlink\s+["$]', source),
        "Adbyby identity must use validated device/inode tokens and not invoke readlink")
require("READLINK_CALLS_FILE" in stop_test and
        "ADBYBY_TEST_LINK_RACE_PID=791" in stop_test and
        "ADBYBY_TEST_LINK_RACE_PID=329" in stop_test and
        "stat -L -c '%d:%i'" in stop_test and
        "/usr/bin/readlink" not in stop_test,
        "Adbyby process-stop regression must cover missing readlink and PID reuse during executable identity reads")
process_validation = function_body(source, "adbyby_validate_process_candidates")
require('adbyby_scan_records=' in procfs_snapshot and
        'adbyby_scan_records="$adbyby_scan_records $adbyby_scan_pid:$adbyby_scan_identity"' in procfs_snapshot and
        'adbyby_validate_process_candidates "$adbyby_scan_records"' in procfs_snapshot and
        'adbyby_process_identity "$adbyby_validation_pid"' in process_validation and
        '[ "$adbyby_current_start" = "$adbyby_saved_start" ] || return 2' in process_validation and
        'adbyby_process_ids="$adbyby_verified_ids"' in process_validation and
        'adbyby_pids="$adbyby_verified_pids"' in process_validation and
        'adbyby_stop_process_ids="$adbyby_process_ids"' in stop_daemon and
        'adbyby_process_identity "$adbyby_stop_pid"' in stop_daemon and
        '[ "$adbyby_current_start" = "$adbyby_stop_start" ]' in stop_daemon and
        'kill -TERM "$adbyby_stop_pid"' in stop_daemon and
        "killall" not in stop_daemon,
        "Adbyby must publish only a fully revalidated PID set and revalidate PID/start_time before each direct signal")
require("Multiple validated PIDs are signalled individually" in stop_test and
        "kill:-TERM 123" in stop_test and "kill:-TERM 456" in stop_test and
        "ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID=456" in stop_test and
        "ADBYBY_TEST_SCAN_REUSE_TARGET_PID=123" in stop_test and
        "Adbyby full-scan PID generation revalidation blocks partial signal snapshots: PASS" in stop_test and
        "same-name decoys with another executable are not signalled: PASS" in stop_test and
        "unverifiable process metadata blocks signal and cleanup: PASS" in stop_test and
        "PID replacement during identity sampling remains UNKNOWN and is not signalled: PASS" in stop_test and
        "mixed PID/executable observations were accepted" in stop_test and
        "mixed-pid-executable-snapshot" in stop_test,
        "Adbyby stop regressions must cover multi-PID, decoy, unknown metadata and PID reuse")

require("adbyby_close ||" in updater and
        updater.index("adbyby_close ||") < updater.index("addscripts"),
        "rule update must abort before staging when daemon stop is unverified")
require("rule update continued after Adbyby stop failure" in stop_test and
        "adbyby_uprules" in stop_test,
        "stop regression must cover the updateadb stop gate")
for fixed_path in ("/tmp/local-md5.json", "/tmp/md5.json", "/tmp/lazy.txt", "/tmp/video.txt"):
    require(fixed_path not in source, f"predictable shared staging path remains: {fixed_path}")
for marker in ("TLS outage", "redirect", "HTTP failure", "partial/corrupt body",
               "second rename failure", "Missing CA", 
               "Adbyby private HTTPS staging, digest validation, cache fallback and publication rollback"):
    require(marker in rules_test, f"rule download regression misses: {marker}")

verify_cleanup = function_body(source, "adbyby_verify_rule_cleanup")
del_rule = function_body(source, "del_rule")
require("iptables-save" in verify_cleanup and
        "ipset list -name" in verify_cleanup and
        "adbyby_esc adbyby_wan blockip" in verify_cleanup and
        "adbyby_verify_rule_cleanup" in del_rule and
        'return "$adbyby_del_rule_status"' in del_rule and
        '^-A [^ ]+ -j ADBYBY' in verify_cleanup and
        'bare Adbyby jump was reported clean' in firewall_test and
        '^-A [^ ]+ .* -j ADBYBY' in verify_cleanup,
        "Adbyby teardown must verify iptables/ipset absence and propagate UNKNOWN or residual kernel state")
for marker in ("confirmed absent firewall/ipset state was not idempotent",
               "surviving Adbyby iptables chain was reported clean",
               "surviving Adbyby ipset was reported clean",
               "iptables post-state read failure was reported clean"):
    require(marker in firewall_test, f"firewall teardown regression misses: {marker}")

reset_nvram = function_body(source, "adbyby_reset_transient_nvram_state")
require(all(entry in reset_nvram for entry in (
            "adbyby_adb=0", "adbybyip_mac_x_0=", "adbybyip_ip_x_0=",
            "adbybyip_name_x_0=", "adbybyip_ip_road_x_0=",
            "adbybyrules_x_0=", "adbybyrules_road_x_0=")) and
        'nvram set "$adbyby_reset_entry"' in reset_nvram and
        'return "$adbyby_reset_status"' in reset_nvram,
        "transient NVRAM reset must cover all legacy fields and preserve the first write failure")
require('if [ "$adbyby_action" = "stop" ]; then' in locked_action and
        "adbyby_close" in locked_action and
        'return "$adbyby_stop_prepare_status"' in locked_action,
        "stop must always attempt teardown and preserve an earlier NVRAM preparation failure")
require("adbyby_refresh_nvram_state || return $?" in locked_action and
        "adbyby_reset_transient_nvram_state || return $?" in locked_action,
        "non-stop actions must fail closed on NVRAM read or write errors")

for marker in ("start ignored a failed transient NVRAM reset",
               "stop skipped cleanup after transient NVRAM reset failure",
               "stop skipped cleanup after NVRAM read failure"):
    require(marker in lifecycle_test,
            f"lifecycle regression misses NVRAM error handling: {marker}")
require("updateadb" in lock_run and "restart" in lock_run,
        "restart and update use lifecycle lock")
require('G)' in locked_action and
        'if [ "$adbyby_enable" != "1" ]; then' in locked_action and
        'RUNNING) adbyby_uprules' in locked_action and
        'ABSENT)' in locked_action and
        'updateadb) adbyby_uprules' in locked_action,
        "scheduled G refresh must not relaunch a disabled, absent or unknown daemon; RC updateadb remains gated")
restart_authorization = restart_adbyby.index(
    "adbyby_start_authorization_status();"
)
restart_dispatch = restart_adbyby.index(
    'return eval("/usr/bin/adbyby.sh", "restart");'
)
require(restart_authorization < restart_dispatch,
        "RC restart must authorize the protected listener before the script's atomic lifecycle invocation")
require('"$PROG_PATH/adbyby" 9>&- >/dev/null 2>&1 &' in source and "restart_dhcpd 9>&-" in source,
        "detached daemon and DHCP children close FD 9")
for marker in ("lifecycle transitions interleaved", "updateadb did not dispatch updater",
               "symlink lock accepted", "hard-linked lock accepted",
               "Adbyby lifecycle serialization, bounded lock"):
    require(marker in lifecycle_test, f"lifecycle test misses: {marker}")

for marker in (
    "addn-hosts=/etc/storage/custom-hosts",
    "addn-hosts=/tmp/adbyby/hosts-backup",
    "hostsdir=/etc/dnsmasq/hosts",
    "conf-file=/etc/storage/dnsmasq.d/hosts.conf",
    "address=/hosts.example/192.0.2.10",
    "Metacharacters in the configured file name",
    "idempotent",
    "Adbyby exact managed addn-hosts cleanup",
):
    require(marker in test, f"host regression is missing case: {marker}")

paths = (
    ".github/workflows/adbyby-config-stability.yml",
    "trunk/user/adbyby/adbyby.sh",
    "trunk/user/adbyby/tests/hosts_config_preservation.sh",
    "trunk/user/adbyby/tests/lifecycle_lock.sh",
    "trunk/user/adbyby/tests/adbyby_stop_postcondition.sh",
    "trunk/user/adbyby/tests/rules_download.sh",
    "trunk/user/adbyby/tests/external_downloads.sh",
    "trunk/user/adbyby/tests/anti_ad_download.sh",
    "trunk/user/adbyby/tests/host_list_download.sh",
    "trunk/user/adbyby/tests/dnsmasq_output_publication.sh",
    "trunk/configs/boards/busybox.config",
    "trunk/user/adbyby/adbyby_host.sh",
    "trunk/user/adbyby/Makefile",
    "trunk/user/www/n56u_ribbon_fixed/Advanced_adbyby.asp",
    "trunk/user/www/n56u_ribbon_fixed/Ad_action.asp",
    "trunk/user/httpd/src/variables.c",
    "trunk/user/scripts/files/usr/bin/copyscripts.sh",
    "trunk/user/adbyby/tests/firewall_snapshot.sh",
    "trunk/user/adbyby/tests/ip_rule_nvram_preflight.sh",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/service_start_status.h",
    "trunk/user/rc/src/tests/service_start_status.c",
    "scripts/check_adbyby_hosts_config.py",
)
filters = workflow.split("jobs:", 1)[0]
require("  pull_request:" in filters, "pull_request path filter is missing")
push_filters, pull_filters = filters.split("  pull_request:", 1)
for path in paths:
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")

for command in (
    "sh -n trunk/user/adbyby/adbyby.sh",
    "sh -n trunk/user/adbyby/tests/hosts_config_preservation.sh",
    "sh -n trunk/user/adbyby/tests/lifecycle_lock.sh",
    "sh -n trunk/user/adbyby/tests/adbyby_stop_postcondition.sh",
    "sh -n trunk/user/adbyby/tests/rules_download.sh",
    "sh -n trunk/user/adbyby/tests/external_downloads.sh",
    "sh -n trunk/user/adbyby/tests/anti_ad_download.sh",
    "sh -n trunk/user/adbyby/tests/host_list_download.sh",
    "sh -n trunk/user/adbyby/tests/dnsmasq_output_publication.sh",
    "sh trunk/user/adbyby/tests/hosts_config_preservation.sh",
    "sh trunk/user/adbyby/tests/lifecycle_lock.sh",
    "sh trunk/user/adbyby/tests/adbyby_stop_postcondition.sh",
    "sh trunk/user/adbyby/tests/rules_download.sh",
    "sh trunk/user/adbyby/tests/external_downloads.sh",
    "sh trunk/user/adbyby/tests/anti_ad_download.sh",
    "sh trunk/user/adbyby/tests/host_list_download.sh",
    "sh trunk/user/adbyby/tests/dnsmasq_output_publication.sh",
    "sh trunk/user/adbyby/tests/firewall_snapshot.sh",
    "python3 scripts/check_adbyby_hosts_config.py",
):
    require(command in workflow, f"workflow omits required command: {command}")

print("Adbyby managed, third-party, anti-AD and configured hosts downloads, dnsmasq cleanup, producer chain and CI integration contracts: PASS")
