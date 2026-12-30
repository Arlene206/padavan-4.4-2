#!/usr/bin/env python3
"""Source, package, trust-store and RC contracts for AliDDNS API transport."""

from pathlib import Path
import re
import tarfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "trunk/user/aliddns/aliddns.sh"
TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_api_transport.sh"
IPV4_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_ipv4_lookup.sh"
IPV6_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_ipv6_lookup.sh"
NSLOOKUP_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_nslookup_lifecycle.sh"
CUSTOM_SCRIPT_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_custom_script_lifecycle.sh"
LIFECYCLE_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_lifecycle.sh"
BUSYBOX_CONFIG_PATH = ROOT / "trunk/configs/boards/busybox.config"
FLOCK_SOURCE_PATH = ROOT / "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c"
BUSYBOX_MV_SOURCE_PATH = ROOT / "trunk/user/busybox/busybox-1.24.x/coreutils/mv.c"
CA_BOOTSTRAP_TEST_PATH = ROOT / "trunk/user/aliddns/tests/copyscripts_ca_bootstrap.sh"
HMAC_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_hmac_sha1.sh"
HMAC_SOURCE_PATH = ROOT / "trunk/user/aliddns/src/aliddns-hmac-sha1.c"
SESSION_SOURCE_PATH = ROOT / "trunk/user/aliddns/src/aliddns-session.c"
HMAC_MAKEFILE_PATH = ROOT / "trunk/user/aliddns/src/Makefile"
HMAC_IO_TEST_PATH = ROOT / "trunk/user/aliddns/tests/aliddns_hmac_io.c"
LIBSSL_MAKEFILE_PATH = ROOT / "trunk/libs/libssl/Makefile"
WORKFLOW_PATH = ROOT / ".github/workflows/aliddns-api-transport.yml"
IPV4_HELPER_PATH = ROOT / "trunk/user/aliddns/aliddns-ipv4.sh"
DDNS_SCRIPT_PATH = ROOT / "trunk/user/aliddns/ddns_script.sh"
PACKAGE_PATH = ROOT / "trunk/user/aliddns/Makefile"
USER_MAKEFILE_PATH = ROOT / "trunk/user/Makefile"
LIBS_MAKEFILE_PATH = ROOT / "trunk/libs/Makefile"
LIBCURL_MAKEFILE_PATH = ROOT / "trunk/libs/libcurl/Makefile"
CERT_ARCHIVE_PATH = ROOT / "trunk/user/scripts/files/etc_ro/certs.tgz"
COPY_SCRIPTS_PATH = ROOT / "trunk/user/scripts/files/usr/bin/copyscripts.sh"
AUTOSTART_PATH = ROOT / "trunk/user/scripts/files/usr/bin/autostart.sh"
CA_STATUS_TEST_PATH = ROOT / "trunk/user/scripts/tests/copyscripts_ca_status.sh"
AUTOSTART_STATUS_TEST_PATH = ROOT / "trunk/user/scripts/tests/autostart_optional_start_status.sh"
PROCESS_LIFECYCLE_WORKFLOW_PATH = ROOT / ".github/workflows/process-lifecycle-regression.yml"
RC_PATH = ROOT / "trunk/user/rc/src/rc.c"
SERVICES_PATH = ROOT / "trunk/user/rc/src/services.c"
SERVICE_STATUS_PATH = ROOT / "trunk/user/rc/src/service_start_status.h"
SERVICE_STATUS_TEST_PATH = ROOT / "trunk/user/rc/src/tests/service_start_status.c"
VARIABLES_PATH = ROOT / "trunk/user/httpd/src/variables.c"

source = SOURCE_PATH.read_text()
test = TEST_PATH.read_text()
ipv4_test = IPV4_TEST_PATH.read_text()
ipv6_test = IPV6_TEST_PATH.read_text()
nslookup_test = NSLOOKUP_TEST_PATH.read_text()
custom_script_test = CUSTOM_SCRIPT_TEST_PATH.read_text()
lifecycle_test = LIFECYCLE_TEST_PATH.read_text()
busybox_config = BUSYBOX_CONFIG_PATH.read_text()
flock_source = FLOCK_SOURCE_PATH.read_text()
busybox_mv_source = BUSYBOX_MV_SOURCE_PATH.read_text()
ca_bootstrap_test = CA_BOOTSTRAP_TEST_PATH.read_text()
ca_status_test = CA_STATUS_TEST_PATH.read_text()
autostart_status_test = AUTOSTART_STATUS_TEST_PATH.read_text()
process_lifecycle_workflow = PROCESS_LIFECYCLE_WORKFLOW_PATH.read_text()
hmac_test = HMAC_TEST_PATH.read_text()
hmac_source = HMAC_SOURCE_PATH.read_text()
session_source = SESSION_SOURCE_PATH.read_text()
hmac_makefile = HMAC_MAKEFILE_PATH.read_text()
hmac_io_test = HMAC_IO_TEST_PATH.read_text()
libssl_makefile = LIBSSL_MAKEFILE_PATH.read_text()
workflow = WORKFLOW_PATH.read_text()
ipv4_helper = IPV4_HELPER_PATH.read_text()
ddns_script = DDNS_SCRIPT_PATH.read_text()
package = PACKAGE_PATH.read_text()
user_makefile = USER_MAKEFILE_PATH.read_text()
libs_makefile = LIBS_MAKEFILE_PATH.read_text()
libcurl_makefile = LIBCURL_MAKEFILE_PATH.read_text()
copy_scripts = COPY_SCRIPTS_PATH.read_text()
autostart = AUTOSTART_PATH.read_text()
rc = RC_PATH.read_text()
services = SERVICES_PATH.read_text()
service_status = SERVICE_STATUS_PATH.read_text()
service_status_test = SERVICE_STATUS_TEST_PATH.read_text()
variables = VARIABLES_PATH.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"AliDDNS API transport contract: FAIL: {message}")


def function_body(text: str, signature: str) -> str:
    start = text.find(signature)
    require(start >= 0, f"missing function {signature}")
    opening = text.find("{", start)
    require(opening >= 0, f"missing opening brace for {signature}")
    closing = text.find("\n}", opening + 1)
    require(closing >= 0, f"missing closing brace for {signature}")
    return text[opening + 1:closing]


urlencode = function_body(source, "urlencode() {")
enc = function_body(source, "enc() {")
send_request = function_body(source, "send_request() {")
record_id_validator = function_body(source, "aliddns_record_id_is_numeric() {")
query_record_info = function_body(source, "query_recordInfo() {")
query_recordid = function_body(source, "query_recordid() {")
update_record = function_body(source, "update_record() {")
add_record = function_body(source, "add_record() {")
response_ok = function_body(source, "aliddns_response_ok() {")
nvram_writer = function_body(source, "aliddns_nvram_write_checked() {")
update_failed = function_body(source, "aliddns_update_failed() {")
hmac_helper = function_body(source, "aliddns_hmac_sha1() {")
info = function_body(source, "arDdnsInfo() {")
update = function_body(source, "arDdnsUpdate() {")
ddns_check = function_body(source, "arDdnsCheck() {")
nslookup = function_body(source, "aliddns_nslookup() {")
nslookup4 = function_body(source, "arNslookup() {")
nslookup6 = function_body(source, "arNslookup6() {")
lifecycle_lock_path = function_body(source, "aliddns_lifecycle_lock_path() {")
lifecycle_lock_prepare = function_body(source, "aliddns_lifecycle_lock_prepare() {")
lifecycle_lock_execute = function_body(source, "aliddns_lifecycle_lock_execute() {")
lifecycle_control_start = function_body(source, "aliddns_lifecycle_control_start() {")
lifecycle_locked_action = function_body(source, "aliddns_lifecycle_locked_action() {")
lifecycle_lock_run = function_body(source, "aliddns_lifecycle_lock_run() {")

action_requires_config = function_body(source, "aliddns_action_requires_config() {")
require('stop|status)' in action_requires_config and
        'return 1' in action_requires_config and '*) return 0' in action_requires_config and
        'if aliddns_action_requires_config "$ACTION"; then\n\taliddns_enable_initialize' in source and
        'if aliddns_action_requires_config "$ACTION" && [ "$aliddns_enable" != "0" ] ; then' in source and
        'if aliddns_action_requires_config "$ACTION" && [ ! -z "$(echo $scriptfilepath' in source and
        'if aliddns_action_requires_config "$ACTION"; then\n\tinitconfig' in source,
        "stop and status must bypass NVRAM initialization, helper provisioning and initconfig")
status_action = lifecycle_locked_action.split('status)', 1)[1].split('start|restart)', 1)[0]
require("aliddns_find_keeper_pids" in status_action and
        "ALIDDNS_KEEPER_PIDS" in status_action and
        "return 0" in status_action and "return 3" in status_action and
        "return 4" in status_action,
        "status must map the exact keeper inventory to RUNNING/ABSENT/UNKNOWN")

require("0|3|4) return" in lifecycle_lock_run and
        "*) return 4" in lifecycle_lock_run and
        'aliddns_lifecycle_lock_path)" || return 4' in lifecycle_lock_run and
        'aliddns_lifecycle_lock_prepare "$aliddns_lock_file"' in lifecycle_lock_run and
        "command -v flock" not in lifecycle_lock_run,
        "status must fail closed through the actual flock call without optional ash builtins")
require('command() { return 127; }' in lifecycle_test and
        "AliDDNS status required the optional command builtin" in lifecycle_test and
        'flock() { return 127; }' in lifecycle_test and
        "AliDDNS missing flock status changed" in lifecycle_test,
        "AliDDNS lifecycle regression must cover ash without command builtin and absent flock")
require("start|stop|restart|check|status)" in source,
        "public dispatcher must route status through the lifecycle lock")
keeper_nonmatch_status = function_body(source, "aliddns_keeper_nonmatch_status() {")
keeper_pid_matches = function_body(source, "aliddns_keeper_pid_matches() {")
find_keeper_pids = function_body(source, "aliddns_find_keeper_pids() {")
keeper_collect_matches = function_body(source, "aliddns_keeper_collect_matches() {")
interval_normalize = function_body(source, "aliddns_interval_normalize() {")
retry_count_normalize = function_body(source, "aliddns_retry_count_normalize() {")
ttl_default = function_body(source, "aliddns_ttl_default() {")
enable_initialize = function_body(source, "aliddns_enable_initialize() {")
keeper_loop = function_body(source, "aliddns_keep () {")
stop_keeper = function_body(source, "aliddns_stop_keeper() {")
keeper_start = function_body(source, "aliddns_start_keeper() {")
keeper_group_isolated = function_body(source, "aliddns_keeper_group_isolated() {")
keeper_group_members = function_body(source, "aliddns_keeper_group_members_snapshot() {")
keeper_group_member_match = function_body(source, "aliddns_keeper_group_has_original_member() {")
keeper_stop_refresh = function_body(source, "aliddns_keeper_stop_refresh_pending() {")
keeper_stop_signal = function_body(source, "aliddns_keeper_stop_signal_pending() {")
keeper_close = function_body(source, "aliddns_close () {")
lifecycle_check = function_body(source, "aliddns_check () {")
lifecycle_control_start = function_body(source, "aliddns_lifecycle_control_start() {")
action_runner = function_body(
    services, "aliddns_run_action(const char *action)"
)
stop_service = function_body(services, "int stop_aliddns(void){")
start_service = function_body(services, "int start_aliddns(void){")
restart_service = function_body(services, "int restart_aliddns(void){")

require('ALIDDNS_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"' in source and
        '--cacert "$ALIDDNS_CA_BUNDLE"' in send_request,
        "AliDNS must use the fixed firmware CA bundle explicitly")
ca_trust = function_body(source, "aliddns_ca_bundle_is_trusted() {")
require("stat -c '%u %a'" in ca_trust and "stat -c '%u %a %h'" in ca_trust and
        "id -u" in ca_trust and
        '[ -L "$aliddns_ca_ssl_dir" ]' in ca_trust and
        '[ -L "$aliddns_ca_certs_dir" ]' in ca_trust and
        '[ -L "$ALIDDNS_CA_BUNDLE" ]' in ca_trust and
        '[ ! -f "$ALIDDNS_CA_BUNDLE" ]' in ca_trust and
        '[ ! -s "$ALIDDNS_CA_BUNDLE" ]' in ca_trust and
        '[ ! -r "$ALIDDNS_CA_BUNDLE" ]' in ca_trust and
        '[ $((aliddns_ca_dir_mode & 0022)) -ne 0 ]' in ca_trust and
        '[ $((aliddns_ca_bundle_mode & 0022)) -ne 0 ]' in ca_trust,
        "AliDNS CA trust validation must enforce real parent directories, owner, mode, link count and regular non-empty leaf")
require("if ! aliddns_ca_bundle_is_trusted; then" in send_request and
        send_request.index("if ! aliddns_ca_bundle_is_trusted; then") <
        send_request.index("if response=$(curl"),
        "AliDNS must validate the CA trust store before curl")
require("https://alidns.aliyuncs.com/?" in send_request and
        "http://alidns.aliyuncs.com/?" not in send_request and
        "--proto '=https'" in send_request,
        "signed AliDNS requests must use the official HTTPS endpoint only")
require("--fail --silent --show-error" in send_request and
        "--connect-timeout 5" in send_request and "--max-time 20" in send_request and
        "--write-out '\\n%{http_code}'" in send_request and
        '2[0-9][0-9]' in send_request,
        "transport must bound connection/total time and accept only HTTP 2xx")
require("-k" not in send_request and "--insecure" not in send_request and
        "curl -L" not in send_request and "--location" not in send_request,
        "signed requests must not disable TLS checks or forward credentials through redirects")
require("--config -" in send_request and 'url = "$request_url"' in send_request,
        "credential-bearing AliDNS URL must be delivered through curl stdin rather than argv")
require("while :" in urlencode and "IFS= read -r value" in urlencode and
        "LC_ALL=C" in urlencode and
        '[a-zA-Z0-9._~-]' in urlencode and
        "printf '%%%02X'" in urlencode and
        'printf \'%%0A\'' in urlencode and
        'printf \'%s\' "$1" | urlencode' in enc and
        "read -n" not in urlencode and "read -d" not in urlencode and
        not re.search(r"(^|[\s|])od([\s]|$)", urlencode),
        "AliDNS encoder must use POSIX read and preserve bytes without optional BusyBox ash features")
require('if [ -z "${BASH_VERSION:-}" ]; then' not in test and
        "exec bash" not in test and
        "test_encode" not in test and
        "expected_signature_url=$(enc \"$expected_signature\")" in test and
        "a%20b%2Fc%2Bd%3De%26f%25g~%20quote%5Cslash%22" in test and
        "%E6%B5%8B%E8%AF%95" in test and "line%0Abreak" in test and
        "AccessKeyId=test-access%26key" in test and
        "SubDomain=rec%26RR%3DTXT%20%22back%5Cslash.example.com%26DomainName%3Dother" in test and
        "DomainName=example.com%26DomainName%3Dother" in test and
        "TTL=600%26Type%3DTXT" in test and
        "record-info request accepted a query-injecting record ID" in test and
        "record-update request accepted a query-injecting record ID" in test and
        "valid numeric record ID was not retained" in test,
        "AliDDNS fixture must test RFC3986 values and decimal RecordId boundaries")
require('access_key_id_encoded=$(enc "$aliddns_ak")' in send_request and
        'args="AccessKeyId=$access_key_id_encoded&Action=$1&Format=json&$2&Version=2015-01-09"' in send_request and
        'case "$1" in' in record_id_validator and
        '*[!0-9]*' in record_id_validator and
        'aliddns_record_id_is_numeric "$1" || return 1' in query_record_info and
        'aliddns_record_id_is_numeric "$1" || return 1' in update_record and
        'RecordId=$1' in query_record_info and
        'RecordId=$1' in update_record and
        'subdomain_encoded=$(enc "$name.$domain")' in query_recordid and
        'SubDomain=$subdomain_encoded' in query_recordid and
        'rr_encoded=$(enc "$name")' in update_record and
        'ttl_encoded=$(enc "$aliddns_ttl")' in update_record and
        'RR=$rr_encoded' in update_record and 'TTL=$ttl_encoded' in update_record and
        'domain_encoded=$(enc "$domain")' in add_record and
        'DomainName=$domain_encoded' in add_record and
        'rr_encoded=$(enc "$name")' in add_record and
        'ttl_encoded=$(enc "$aliddns_ttl")' in add_record and
        'RR=$rr_encoded' in add_record and 'TTL=$ttl_encoded' in add_record and
        '$name1' not in query_recordid + update_record + add_record and
        'signing_input="GET&%2F&$(enc "$args")"' in send_request and
        'hash=$(printf \'%s\\000%s\' "$aliddns_sk&" "$signing_input" | aliddns_hmac_sha1)' in send_request and
        "openssl dgst" not in send_request and "-hmac" not in send_request,
        "API parameters and canonical HMAC-SHA1 bytes must stay unchanged without putting the secret in OpenSSL argv")
require(hmac_helper.strip() == "/usr/bin/aliddns-hmac-sha1" and
        "openssl dgst" not in hmac_helper,
        "HMAC wrapper must invoke exactly the fixed ROMFS helper without exposing the secret in argv")
require('ALIDDNS_HMAC_MAX_EINTR_RETRIES 8U' in hmac_source and
        'ALIDDNS_HMAC_READ(STDIN_FILENO' in hmac_source and
        'ALIDDNS_HMAC_WRITE(fd, buffer + offset' in hmac_source and
        'aliddns_hmac_retry_interrupted(&read_interruptions)' in hmac_source and
        'aliddns_hmac_retry_interrupted(&interruptions)' in hmac_source and
        'written = write(' not in hmac_source and
        'input_length = read(' not in hmac_source,
        "HMAC stdin and stdout must use the bounded EINTR retry policy")
require('ALIDDNS_HMAC_MAX_EINTR_RETRIES + 1U' in hmac_io_test and
        'read_always_eintr = 1' in hmac_io_test and
        'write_always_eintr = 1' in hmac_io_test and
        'write_zero = 1' in hmac_io_test and
        'partial writes' in hmac_io_test and
        'aliddns-hmac-io' in hmac_test,
        "HMAC I/O regression must exercise bounded persistent EINTR, partial I/O and zero-progress writes")
require('main(void)' in hmac_source and
        'EVP_MAC_fetch(NULL, "HMAC", NULL)' in hmac_source and
        'OSSL_MAC_PARAM_DIGEST' in hmac_source and
        'EVP_MAC_init(mac_context, key, key_length' in hmac_source and
        'EVP_MAC_update(mac_context' in hmac_source and
        'EVP_MAC_final(mac_context' in hmac_source and
        'EVP_EncodeBlock' in hmac_source and
        'key_length >= sizeof(key)' in hmac_source and
        'OPENSSL_cleanse(key, sizeof(key))' in hmac_source,
        "HMAC helper must stream NUL-framed stdin into OpenSSL 3 EVP_MAC-SHA1, bound/cleanse the key and return base64")
require('PKG_NAME:=aliddns' in package and
        'SRC_DIR:=./src' in package and
        'TARGET_CFLAGS += -I$(STAGING_DIR)/include' in package and
        'TARGET_LDFLAGS += -L$(STAGING_DIR)/lib' in package and
        '$(INSTALL_BIN) $(PKG_BUILD_DIR)/aliddns-hmac-sha1 $(ROMFSDIR)/usr/bin/aliddns-hmac-sha1' in package and
        'all: $(EXEC)' in hmac_makefile and '-lcrypto' in hmac_makefile and
        'dir_y += libssl' in ' '.join(libs_makefile.split()) and
        'PKG_VERSION:=3.0.21' in libssl_makefile and
        'DESTDIR="$(STAGING_DIR)"' in libssl_makefile and
        'install_sw install_ssldirs' in libssl_makefile,
        "HMAC helper must build against the staged OpenSSL 3 libcrypto and be installed into ROMFS")
require('aliddns-hmac-sha1.c' in test and
        'aliddns_hmac_sha1() {' in test and
        '$TEST_DIR/aliddns-hmac-sha1' in test and
        'expected_signature=' in test and
        'expected_signature_url=$(enc "$expected_signature")' in test,
        "API transport fixture must compile and run the real HMAC helper and check its computed signature")
require('RFC 2202' in hmac_test and
        'AccessKeySecret absent from HMAC helper argv and environment: PASS' in hmac_test and
        'input-boundary regression: PASS' in hmac_test and
        'openssl dgst -sha1 -hmac' in hmac_test,
        "HMAC host regression must compare legacy byte output, RFC 2202, process argv/env and failure boundaries")

require('"RequestId"[[:space:]]*:' in response_ok and
        '"Code"[[:space:]]*:' in response_ok,
        "API responses must include a request ID and must reject API error codes")
require('response=$(query_recordid)' in info and
        'if ! aliddns_response_ok "$response"; then' in info and
        'response=$(query_recordInfo "$aliddns_record_id")' in info,
        "record detail lookup must propagate transport and API failures")
require('query_ok=0' in update and
        'if [ "$request_status" -eq 0 ] && aliddns_response_ok "$response"; then' in update and
        'if [ "$query_ok" != "1" ]; then' in update,
        "failed record discovery must never be treated as a valid empty record set")
require("return 2" in info and '"$info_status" -eq 2' in ddns_check,
        "valid empty-record responses must remain distinguishable from transport/API failures")
require('aliddns_nvram_write_checked aliddns_last_act' in update_failed and
        'return "$aliddns_update_status"' in update_failed and
        '更新失败状态未能保存' in update_failed and
        len(re.findall(r'aliddns_update_failed\s*\n\s*return \$\?', update)) == 6,
        "AliDDNS failed-state persistence must be checked and propagated to all callers")
require('[ "$#" -eq 2 ]' in nvram_writer and
        'nvram set "$1=$2"' in nvram_writer and
        'return "$aliddns_nvram_status"' in nvram_writer,
        "AliDDNS NVRAM writer must validate arguments and propagate persistence failures")
require('response=$(add_record)' in update and
        'response=$(update_record "$aliddns_record_id")' in update and
        update.index('response=$(update_record "$aliddns_record_id")') <
        update.index('aliddns_nvram_write_checked aliddns_record_id') <
        update.index('aliddns_nvram_write_checked aliddns_last_act') and
        'nvram set aliddns_record_id=' not in update and
        'nvram set aliddns_last_act=' not in update and
        update.index('aliddns_nvram_write_checked aliddns_last_act') <
        update.index('logger -t "【AliDDNS动态域名】" "成功更新： $hostIP"'),
        "updates/additions must check both success-state writes before reporting completion")

require('--with-openssl=$(STAGING_DIR)' in libcurl_makefile and
        '--with-ca-bundle=/etc/ssl/certs/ca-certificates.crt' in libcurl_makefile,
        "curl must remain linked to OpenSSL and the configured CA bundle path")
require('ifeq ($(CONFIG_FIRMWARE_INCLUDE_ALIDDNS),y)\nLIBS_INCLUDE_LIBCURL=y\nendif' in libs_makefile and
        'ifneq ($(filter y,$(CONFIG_FIRMWARE_INCLUDE_CURL) $(CONFIG_FIRMWARE_INCLUDE_ALIDDNS)),)' in libcurl_makefile,
        "enabling AliDDNS must build and install its required curl CLI")
require('$(ROMFSINST) -p +x $(THISDIR)/aliddns.sh /usr/bin/aliddns.sh' in package and
        'dir_$(CONFIG_FIRMWARE_INCLUDE_ALIDDNS)' in user_makefile,
        "AliDDNS firmware package and feature gate must remain intact")

require('install_ca_trust_store() {' in copy_scripts and
        '${COPYSCRIPTS_CERT_ARCHIVE:-/etc_ro/certs.tgz}' in copy_scripts and
        '${COPYSCRIPTS_CERT_DIR:-/etc/ssl}' in copy_scripts and
        'system("/usr/bin/copyscripts.sh")' in rc and
        'system("/usr/bin/copyscripts.sh &")' not in rc and
        rc.index('system("/usr/bin/copyscripts.sh")') < rc.index('start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0")') and
        'system("/usr/bin/autostart.sh &")' not in rc,
        "firmware startup must install the CA trust store synchronously before autostart")
autostart_nvram_read = function_body(autostart, "autostart_nvram_read()")
autostart_nvram_enabled = function_body(autostart, "autostart_nvram_enabled()")
autostart_ca_directory = function_body(autostart, "autostart_ca_directory_is_trusted()")
autostart_ca_bundle = function_body(autostart, "autostart_ca_bundle_trusted()")
autostart_ca_rejection_test = function_body(autostart_status_test, "expect_ca_path_rejected()")
require('if _autostart_nvram_value=$(nvram get_checked "$_autostart_nvram_key"); then' in autostart_nvram_read and
        'return "$_autostart_nvram_status"' in autostart_nvram_read and
        'autostart_nvram_read "$1" || return $?' in autostart_nvram_enabled and
        'if autostart_nvram_enabled aliddns_enable; then' in autostart and
        '[ ! -L "$_autostart_ca_check_path" ] && [ -d "$_autostart_ca_check_path" ]' in autostart_ca_directory and
        "stat -c '%u %a' \"$_autostart_ca_check_path\"" in autostart_ca_directory and
        '[ "$1" = "$_autostart_ca_uid" ]' in autostart_ca_directory and
        '0022' in autostart_ca_directory and
        'autostart_ca_directory_is_trusted "$_autostart_ca_parent" || return 1' in autostart_ca_bundle and
        'autostart_ca_directory_is_trusted "$_autostart_ca_cert_dir" || return 1' in autostart_ca_bundle and
        'autostart_ca_directory_is_trusted "$_autostart_ca_certs_dir" || return 1' in autostart_ca_bundle and
        '[ ! -L "$_autostart_ca_bundle" ]' in autostart_ca_bundle and
        '[ -f "$_autostart_ca_bundle" ]' in autostart_ca_bundle and
        '[ -s "$_autostart_ca_bundle" ]' in autostart_ca_bundle and
        '[ -r "$_autostart_ca_bundle" ]' in autostart_ca_bundle and
        "stat -c '%u %a %h' \"$_autostart_ca_bundle\"" in autostart_ca_bundle and
        '[ "$1" = "$_autostart_ca_uid" ] && [ "$3" = 1 ]' in autostart_ca_bundle and
        '0022' in autostart_ca_bundle and
        'if autostart_ca_bundle_trusted; then' in autostart and
        'run_optional_start "AliDDNS" /usr/bin/aliddns.sh start' in autostart and
        'AliDDNS autostart skipped: CA trust bundle is not readable or not trusted (missing, empty, linked or unsafe path)' in autostart and
        'if [ ! -L /etc/ssl/certs/ca-certificates.crt ] && [ -f /etc/ssl/certs/ca-certificates.crt ]' not in autostart and
        autostart.index('if autostart_nvram_enabled aliddns_enable; then') <
        autostart.index('if autostart_ca_bundle_trusted; then') <
        autostart.index('run_optional_start "AliDDNS" /usr/bin/aliddns.sh start') <
        autostart.index('if autostart_nvram_enabled ddnsto_enable; then'),
        "enabled AliDDNS must retain a status-checked startup gated by trusted CA parent directories and bundle metadata")
require('if grep -Fxq \'aliddns:start\' "$AUTOSTART_CALLS"; then' in autostart_ca_rejection_test and
        'AliDDNS autostart skipped: CA trust bundle is not readable or not trusted' in autostart_ca_rejection_test and
        'expect_ca_path_rejected "a symlinked CA root directory"' in autostart_status_test and
        'expect_ca_path_rejected "a symlinked CA certs directory"' in autostart_status_test and
        'expect_ca_path_rejected "a group/world-writable CA parent directory"' in autostart_status_test and
        'expect_ca_path_rejected "a group/world-writable CA root directory"' in autostart_status_test and
        'expect_ca_path_rejected "a group/world-writable CA certs directory"' in autostart_status_test and
        'expect_ca_path_rejected "a group/world-writable CA bundle"' in autostart_status_test and
        'expect_ca_path_rejected "a hard-linked CA bundle"' in autostart_status_test and
        'autostart_optional_start_status.sh' in process_lifecycle_workflow and
        'sh trunk/user/scripts/tests/autostart_optional_start_status.sh' in process_lifecycle_workflow,
        "AliDDNS autostart regression must reject unsafe CA path components, permissions and hard links in CI")
require('EVM_RESTART_ALIDDNS' in variables and
        'RCN_RESTART_ALIDDNS' in rc and
        'rc_notify_merge_action_result(action_result, restart_aliddns())' in rc and
        'int restart_aliddns(void)' in services,
        "HTTPD NVRAM changes must continue to reach the existing RC lifecycle wrapper")

require("''|*[!0-9]*)" in interval_normalize and
        '[ "${#aliddns_interval_value}" -gt 5 ]' in interval_normalize and
        'aliddns_interval_value="${aliddns_interval_value#0}"' in interval_normalize and
        'aliddns_interval_value=1' in interval_normalize and
        'aliddns_interval=$(aliddns_interval_normalize "$aliddns_interval_raw")' in source and
        'nvram set aliddns_interval="$aliddns_interval"' in source and
        r"printf '600\n'" in interval_normalize and
        r"printf '%s\n'" in interval_normalize and
        r"printf '600\\n'" not in interval_normalize and
        'sleep "$aliddns_interval"' in source,
        "AliDDNS polling interval must be a bounded positive integer passed as one sleep argument")
require('case "$1" in' in ttl_default and
        "''" in ttl_default and "600" in ttl_default and
        'aliddns_ttl=$(aliddns_ttl_default "$aliddns_ttl_raw")' in source and
        '[ "$aliddns_ttl" != "$aliddns_ttl_raw" ]' in source and
        'nvram set "aliddns_ttl=$aliddns_ttl"' in source,
        "AliDDNS TTL defaulting must quote raw NVRAM data and preserve non-empty values")
require('aliddns_ttl_default "*"' in test and
        'aliddns_ttl_default "600 300"' in test and
        'aliddns_ttl_default ""' in test,
        "AliDDNS TTL regression must cover blank, glob and whitespace values")
require("case \"$aliddns_nvram_value\" in" in enable_initialize and
        "0|1)" in enable_initialize and
        "invalid aliddns_enable selector; refusing to change keeper state" in enable_initialize and
        "return 22" in enable_initialize and
        "aliddns_enable=$aliddns_nvram_value" in enable_initialize,
        "AliDDNS startup must accept only binary enable values and fail closed on corrupt NVRAM")
require('case "$aliddns_runtime_enable" in' in keeper_loop and
        '0)' in keeper_loop and 'aliddns_close && exit 0' in keeper_loop and
        '1)' in keeper_loop and 'aliddns_start' in keeper_loop and
        'invalid runtime aliddns_enable selector; preserving the current keeper' in keeper_loop and
        'continue' in keeper_loop,
        "AliDDNS keeper must preserve itself and retry later when the runtime enable selector is invalid")
require("AliDDNS invalid enable selector preserves the current service state: PASS" in lifecycle_test,
        "AliDDNS lifecycle regression must cover corrupt enable selectors without changing NVRAM or service state")

require("echo /tmp/.aliddns.lifecycle.lock" in lifecycle_lock_path,
        "AliDDNS lifecycle must use one stable-inode lock path")
require('[ -L "$aliddns_lock_dir" ]' in lifecycle_lock_prepare and
        "stat -c '%u %a %h'" in lifecycle_lock_prepare and
        '[ "$2" != 600 ]' in lifecycle_lock_prepare and
        '[ "$3" != 1 ]' in lifecycle_lock_prepare and
        "set -C" in lifecycle_lock_prepare,
        "AliDDNS lifecycle lock must reject unsafe directories, symlinks, modes and hardlinks")
require('exec 9>>"$aliddns_lock_file"' in lifecycle_lock_execute and
        "flock -n 9" in lifecycle_lock_execute and
        '127)' in lifecycle_lock_execute and
        'return 127' in lifecycle_lock_execute and
        '[ "$aliddns_lock_attempt" -ge "$aliddns_wait_seconds" ]' in lifecycle_lock_execute and
        'exec 9>&-' in lifecycle_lock_execute,
        "AliDDNS lifecycle operations must distinguish missing flock from bounded lock contention")
require('start|stop|restart|check|status' in lifecycle_lock_run and
        'aliddns_lifecycle_lock_prepare "$aliddns_lock_file"' in lifecycle_lock_run and
        'aliddns_lifecycle_lock_execute "$aliddns_lock_file"' in lifecycle_lock_run and
        'aliddns_lifecycle_lock_run "$ACTION"' in source and
        '"$scriptfilepath" keep 9>&- &' in source and
        '"$scriptfilepath" start 9>&- &' in source,
        "public actions must use the lock and detached children must not retain FD 9")
require('aliddns_close' in lifecycle_control_start and
        'nvram set aliddns_status=0' in lifecycle_control_start and
        'aliddns_check' in lifecycle_control_start and
        'start|restart' in lifecycle_locked_action and
        'aliddns_lifecycle_control_start' in lifecycle_locked_action and
        'stop)' in lifecycle_locked_action and 'check)' in lifecycle_locked_action,
        "AliDDNS start/restart/stop/check must dispatch through the serialized action")
action_runner_compact = "".join(action_runner.split())
launch_at = action_runner_compact.index(
    'launch_status=eval("/usr/bin/aliddns.sh",action);'
)
errno_clear_at = action_runner_compact.rfind("errno=0;", 0, launch_at)
errno_capture_at = action_runner_compact.index("launch_errno=errno;", launch_at)
success_gate_at = action_runner_compact.index(
    "if(launch_status==0)", errno_capture_at
)
normalize_at = action_runner_compact.index(
    "failure_errno=rc_service_eval_failure_errno(", success_gate_at
)
log_at = action_runner_compact.index("logmessage(", normalize_at)
errno_restore_at = action_runner_compact.index("errno=failure_errno;", log_at)
failure_return_at = action_runner_compact.index(
    "returnfailure_errno;", errno_restore_at
)
require(
    errno_clear_at < launch_at < errno_capture_at < success_gate_at
    < normalize_at < log_at < errno_restore_at < failure_return_at and
    "returnlaunch_status;" not in action_runner_compact,
    "AliDDNS action adapter must return errno-style child-wait failures and restore errno after logging",
)
require(
    "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status and
    "test_eval_child_exit_status_is_not_errno" in service_status_test and
    "rc_service_eval_failure_errno(1, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(17, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(127, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(255, 0) == EIO" in service_status_test,
    "shared GNU89 regression must cover ordinary child exit statuses as EIO",
)
require('return aliddns_run_action("stop");' in stop_service,
        "AliDDNS stop must normalize child wait status")
start_compact = "".join(start_service.split())
enable_check = start_compact.index(
    'service_enabled_mode_status("AliDDNS","aliddns_enable",&aliddns_mode);'
)
disabled_return = start_compact.index("if(aliddns_mode!=1)return0;")
start_dispatch = start_compact.index('returnaliddns_run_action("start");')
require(enable_check < disabled_return < start_dispatch,
        "AliDDNS start must preserve checked NVRAM gating before launch")
require('return aliddns_run_action("restart");' in restart_service and
        'stop_aliddns();' not in restart_service and
        'start_aliddns();' not in restart_service,
        "RC restart must stay a single serialized launcher transaction through the errno adapter")

require('aliddns_expected_uid="$(id -u 2>/dev/null)" || return 2' in keeper_pid_matches and
        'aliddns_actual_uid="$(stat -c %u "$aliddns_proc_root/$aliddns_pid" 2>/dev/null)"' in keeper_pid_matches and
        'aliddns_final_uid="$(stat -c %u "$aliddns_proc_root/$aliddns_pid" 2>/dev/null)"' in keeper_pid_matches and
        '[ "$aliddns_final_uid" = "$aliddns_expected_uid" ] || return 2' in keeper_pid_matches and
        'aliddns_start_time_after="$(aliddns_keeper_read_start_time' in keeper_pid_matches and
        'aliddns_process_separator_bytes="$(LC_ALL=C tr -cd ' in keeper_pid_matches and
        'aliddns_process_separator="$(printf ' in keeper_pid_matches and
        'aliddns_process_args="$(LC_ALL=C tr ' in keeper_pid_matches and
        '[ -n "$aliddns_process_args" ] || {' in keeper_pid_matches and
        'aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"' in keeper_pid_matches and
        'case "$aliddns_process_args" in' in keeper_pid_matches and
        '$aliddns_process_separator$scriptfilepath' in keeper_pid_matches and
        'keep$aliddns_process_separator")' in keeper_pid_matches and
        'ALIDDNS_KEEPER_MATCHED_START_TIME=$aliddns_start_time_before' in keeper_pid_matches and
        '"$aliddns_pid" != "$$"' in keeper_pid_matches and
        'aliddns_proc_root' in keeper_pid_matches and
        'return 2' in keeper_pid_matches and
        'if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then' in keeper_pid_matches and
        'wc -l < "$aliddns_proc_root/$aliddns_pid/cmdline"' in keeper_pid_matches and
        'case "$aliddns_process_line_count" in' in keeper_pid_matches and
        'aliddns_nonmatch_final_uid="$(stat -c %u' in keeper_nonmatch_status and
        'aliddns_nonmatch_final_start_time="$(aliddns_keeper_read_start_time' in keeper_nonmatch_status and
        '[ "$aliddns_nonmatch_final_start_time" = "$aliddns_nonmatch_start_time" ] || return 2' in keeper_nonmatch_status,
        "keeper identity must bind exact NUL-delimited argv and revalidate PID generation before accepting malformed bytes as a non-match")
def require_revalidated_nonmatch(block: str, label: str) -> None:
    revalidate = block.find(
        'aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" '
        '"$aliddns_actual_uid" "$aliddns_start_time_before"')
    returned = block.find("return $?", revalidate)
    require(revalidate >= 0 and returned > revalidate,
            f"{label} must revalidate the same PID generation before NON-MATCH")

separator_start = keeper_pid_matches.index('[ -z "$aliddns_process_separator_bytes" ] || {')
separator_end = keeper_pid_matches.index('aliddns_process_separator="$(printf', separator_start)
require_revalidated_nonmatch(keeper_pid_matches[separator_start:separator_end],
                             "literal SOH in argv")

empty_cmdline_start = keeper_pid_matches.index('[ -n "$aliddns_process_args" ] || {')
empty_cmdline_end = keeper_pid_matches.index(
    "# A non-empty procfs cmdline read must retain its final NUL terminator.",
    empty_cmdline_start)
require_revalidated_nonmatch(keeper_pid_matches[empty_cmdline_start:empty_cmdline_end],
                             "empty cmdline")

line_count_start = keeper_pid_matches.index('case "$aliddns_process_line_count" in')
line_count_end = keeper_pid_matches.index("\n\tesac", line_count_start)
line_count_block = keeper_pid_matches[line_count_start:line_count_end]
line_count_nonmatch_start = line_count_block.index("\n\t\t*)") + 1
line_count_nonmatch_end = line_count_block.index(";;", line_count_nonmatch_start)
require_revalidated_nonmatch(
    line_count_block[line_count_nonmatch_start:line_count_nonmatch_end],
    "newline-containing argv")

argv_start = keeper_pid_matches.index('case "$aliddns_process_args" in')
argv_end = keeper_pid_matches.index("\n\tesac", argv_start)
argv_block = keeper_pid_matches[argv_start:argv_end]
truncated_start = argv_block.index("\n\t\t*)") + 1
truncated_end = argv_block.index(";;", truncated_start)
require_revalidated_nonmatch(
    argv_block[truncated_start:truncated_end],
    "unterminated procfs argv")

empty_cmdline_guard = keeper_pid_matches.index('[ -n "$aliddns_process_args" ] || {')
empty_cmdline_revalidate = keeper_pid_matches.index(
    'aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"',
    empty_cmdline_guard)
empty_cmdline_return = keeper_pid_matches.index("return $?", empty_cmdline_revalidate)
require(empty_cmdline_guard < empty_cmdline_revalidate < empty_cmdline_return,
        "empty cmdline must revalidate the same PID generation before returning NON-MATCH")
require('for aliddns_cmdline_file in "$aliddns_proc_root"/[0-9]*/cmdline' in find_keeper_pids and
        'aliddns_keeper_pid_matches "$aliddns_pid" "$aliddns_proc_root"' in find_keeper_pids and
        'ALIDDNS_KEEPER_CANDIDATE_IDS' in find_keeper_pids and
        'aliddns_keeper_pid_matches "$aliddns_scan_pid" "$aliddns_proc_root" "$aliddns_scan_start_time"' in find_keeper_pids and
        'ALIDDNS_KEEPER_PIDS=$aliddns_scan_verified_pids' in find_keeper_pids and
        '[ "$aliddns_start_time_before" = "$3" ] || return 2' in keeper_pid_matches and
        'self/cmdline' in find_keeper_pids and
        "AliDDNS full procfs scan revalidates original keeper PID generations: PASS" in lifecycle_test,
        "keeper discovery must revalidate every matched PID against its original generation after the full procfs walk")

require('[ -d "$aliddns_proc_root/$aliddns_pid" ]' in find_keeper_pids and
        '无法读取 PID' in find_keeper_pids and
        'return 1' in find_keeper_pids,
        "keeper discovery must fail closed when a live process cmdline is unreadable")
require('aliddns_keeper_pid_matches "$aliddns_pid" "$aliddns_proc_root"' in keeper_collect_matches and
        'ALIDDNS_KEEPER_MATCHING_PIDS' in keeper_collect_matches and
        '"$aliddns_match_status" -gt 1' in keeper_collect_matches and
        'aliddns_keeper_collect_matches "$aliddns_stop_pids" "$aliddns_proc_root"' in stop_keeper and
        '"$aliddns_match_status" -gt 1' in stop_keeper,
        "keeper stop revalidation must propagate UNKNOWN metadata reads instead of treating them as process exit")
require('aliddns_keeper_group_isolated "$aliddns_pid" "$aliddns_proc_root"' in stop_keeper and
        'aliddns_keeper_group_members_snapshot "$aliddns_pid" "$aliddns_proc_root"' in stop_keeper and
        'ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES' in stop_keeper and
        'ALIDDNS_KEEPER_GROUP_START_TIME=$aliddns_group_start_before' in keeper_group_isolated and
        'pid = FILENAME' in keeper_group_members and
        keeper_group_members.index(r'sub(/\/stat$/, "", pid)') < keeper_group_members.index(r'sub(/^.*\//, "", pid)') and
        'AliDDNS process-group snapshot extracts numeric PID from /proc stat path: PASS' in lifecycle_test and
        'ALIDDNS_KEEPER_GROUP_MEMBER_IDS=$aliddns_snapshot_members' in keeper_group_members and
        'aliddns_keeper_group_has_original_member' in keeper_stop_refresh and
        'aliddns_keeper_group_has_original_member' in keeper_stop_signal and
        '[ "$3" = "$aliddns_member_start" ]' in keeper_group_member_match and
        '[ "$1" = "$aliddns_member_pgid" ]' in keeper_group_member_match and
        '[ "$2" = "$aliddns_member_pgid" ]' in keeper_group_member_match and
        'refusing to signal a recycled process group' in keeper_stop_refresh and
        'kill -0 "-$aliddns_pgid"' in keeper_stop_refresh and
        'kill -"$aliddns_signal" "-$aliddns_pgid"' in keeper_stop_signal and
        'kill -"$aliddns_signal" "$aliddns_pid"' in keeper_stop_signal and
        'while [ "$aliddns_attempt" -lt 5 ]' in stop_keeper and
        'while [ "$aliddns_attempt" -lt 2 ]' in stop_keeper and
        stop_keeper.count('sleep 1 || {') == 2 and
        'graceful keeper stop wait failed' in stop_keeper and
        'post-KILL keeper wait failed' in stop_keeper and
        'ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES' in keeper_stop_refresh and
        'ALIDDNS_KEEPER_STOP_LEGACY_PIDS' in keeper_stop_refresh,
        "keeper stop must terminate the isolated worker group, preserve legacy PID-only cleanup, and retain bounded TERM/KILL postconditions")
require('"$aliddns_session_helper" "$scriptfilepath" keep' in keeper_start and
        'AliDDNS startup cleanup refuses unverified PID-reuse signals: PASS' in lifecycle_test and
        'FAIL: startup cleanup signalled a reused/unverified PID' in lifecycle_test and
        'unset -f aliddns_keeper_pid_matches aliddns_keeper_group_isolated kill sleep' in lifecycle_test and
        '. "$FUNCTIONS"' in lifecycle_test and
        'scriptfilepath="$TEST_DIR/aliddns.sh"' in lifecycle_test and
        'aliddns_keeper_group_isolated "$aliddns_start_pid" "$aliddns_proc_root" &&' in keeper_start and
        'aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root"; then' in keeper_start and
        keeper_start.count('aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root"; then') >= 2 and
        'kill -TERM "-$aliddns_start_pid"' in keeper_start and
        'kill -KILL "-$aliddns_start_pid"' in keeper_start and
        'kill -TERM "$aliddns_start_pid"' not in keeper_start and
        'kill -KILL "$aliddns_start_pid"' not in keeper_start and
        'if kill -0 "$aliddns_start_pid"' not in keeper_start and
        'setsid()' in session_source and 'getpgrp()' in session_source and
        'getsid(0)' in session_source and 'execvp(' in session_source and
        'aliddns-session' in hmac_makefile and
        'aliddns-session' in package and
        'trunk/user/aliddns/src/aliddns-session.c' in workflow and
        'AliDDNS session-group stop kills nested keeper work before returning: PASS' in lifecycle_test,
        "new AliDDNS keepers must use a packaged isolated session launcher and stop must cover nested workers")
grace_status_guard = '[ "$aliddns_start_grace_status" -eq 0 ]'
grace_count_guard = '[ "$aliddns_start_grace" -ge 1 ]'
grace_kill_command = 'kill -KILL "-$aliddns_start_pid"'
require('if sleep 1; then' in keeper_start and
        'aliddns_start_wait_status=$?' in keeper_start and
        'aliddns_start_grace_status=$?' in keeper_start and
        grace_status_guard in keeper_start and grace_count_guard in keeper_start and
        keeper_start.index(grace_status_guard) <
        keeper_start.index(grace_count_guard) <
        keeper_start.index(grace_kill_command) and
        'return "$aliddns_start_wait_status"' in keeper_start and
        'return "$aliddns_start_grace_status"' in keeper_start and
        'AliDDNS failed keeper-start cleanup refuses KILL when TERM grace sleep fails: PASS' in lifecycle_test,
        "keeper start polling must propagate failed waits and never KILL before a completed TERM grace interval")
require("AliDDNS process-group signal rejects recycled PGID without an original member: PASS" in lifecycle_test,
        "process-group stop regression must reject a recycled PGID after all original PID generations exit")
require('keeper child PID $keeper_child_pid is missing from original group snapshot' in lifecycle_test and
        'aliddns_keeper_group_members_snapshot "$ALIDDNS_STARTED_KEEPER_PID" "/proc"' in lifecycle_test and
        'cat "$KEEPER_STOP_LOG" >&2' in lifecycle_test,
        "nested-worker regression must prove the child PID is anchored and print the precise stop diagnostic")
require('KEEPER_READY="$TEST_DIR/keeper-ready"' in lifecycle_test and
        "printf '%s\\n' \"${$}\" > \"$KEEPER_READY\"" in lifecycle_test and
        'while [ ! -e "$KEEPER_READY" ]' in lifecycle_test and
        'command sleep 0.1' in lifecycle_test,
        "nested-worker stop regression must wait for the TERM-ignoring child before capturing original group members")
require('aliddns_stop_keeper' in keeper_close and
        'ps -w' not in source and 'kill_ps' not in source and
        'eval $(ps' not in source,
        "AliDDNS close must not use broad ps/grep/eval process selection")
require('aliddns_find_keeper_pids || return $?' in lifecycle_check and
        'aliddns_close || return $?' in lifecycle_check and
        'ps -w' not in lifecycle_check and
        lifecycle_control_start.index('aliddns_close || return $?') <
        lifecycle_control_start.index('nvram set aliddns_status=0'),
        "failed process discovery or stop must prevent the next keeper from starting")
for marker in (
    "AliDDNS keeper process identity matches exact script/keep argv: PASS",
               "AliDDNS status is read-only and lock-serialized with RUNNING/ABSENT/UNKNOWN: PASS",
               "direct status did not map confirmed absence to exit 3",
               "locked status did not preserve UNKNOWN exit 4",
               "lock-path failure did not map to UNKNOWN exit 4",
    "AliDDNS keeper stop uses TERM grace then bounded KILL postcondition: PASS",
    "AliDDNS interrupted TERM wait refuses premature KILL: PASS",
    "AliDDNS interrupted post-KILL wait remains an incomplete stop: PASS",
    "AliDDNS restart refuses to launch when keeper remains alive: PASS",
    "AliDDNS keeper discovery refuses incomplete /proc visibility: PASS",
        "AliDDNS cmdline read errors remain UNKNOWN and block false ABSENT stop results: PASS",
        "AliDDNS newline-containing argv cannot spoof NUL-separated keeper arguments: PASS",
        "AliDDNS trailing empty argv cannot impersonate the final keep token: PASS",
        "AliDDNS empty kernel-thread cmdline remains a definite non-match: PASS",
        "AliDDNS foreign-UID process cannot impersonate keeper identity: PASS",
        "AliDDNS PID owner change during argv sampling remains UNKNOWN: PASS",
        "AliDDNS malformed cmdline observations revalidate PID generation: PASS",
        "AliDDNS full procfs scan revalidates original keeper PID generations: PASS",
    "AliDDNS stop/status bypass configuration NVRAM bootstrap: PASS",
    "AliDDNS polling interval rejects invalid/zero values and bounds normalization: PASS",
    "AliDDNS enable and interval NVRAM read failures do not overwrite configured values: PASS",
    "AliDDNS invalid enable selector preserves the current service state: PASS",
    "AliDDNS fingerprint comparison and post-close persistence preserve last-known state: PASS",
    "AliDDNS failed close/write remains retryable and lifecycle order is close -> write -> start: PASS",
    "AliDDNS retry cancellation checks preserve state on NVRAM read errors: PASS",
    "AliDDNS retry counter rejects corrupt NVRAM and clamps to bounded cooldown: PASS",
    "AliDDNS corrupt retry counter enters the authoritative cooldown: PASS",
    "AliDDNS retry and relaunch NVRAM writes propagate backend errors: PASS",
    "AliDDNS retry lock writes and removals fail closed on filesystem errors: PASS",
):
    require(marker in lifecycle_test, f"keeper stop host regression missing marker: {marker}")
require('CONFIG_FLOCK=y' in busybox_config and
        'fd = xatoi_positive(argv[0]);' in flock_source and
        'if (flock(fd, mode) != 0)' in flock_source,
        "target BusyBox must provide descriptor-based flock used by AliDDNS")
for marker in (
    "AliDDNS lifecycle lock private inode and unsafe-file rejection: PASS",
    "AliDDNS lifecycle lock contention, bounded failure and descriptor release: PASS",
    "AliDDNS restart close/start transaction and locked action dispatch: PASS",
):
    require(marker in lifecycle_test, f"lifecycle host regression missing marker: {marker}")

ipv4_valid = function_body(source, "aliddns_ipv4_valid() {")
ipv6_valid = function_body(source, "aliddns_ipv6_valid() {")
ipv6_public_valid = function_body(source, "aliddns_ipv6_public_valid() {")
ipv4_ca_trust = function_body(ipv4_helper, "aliddns_ipv4_ca_bundle_is_trusted() {")
require('ALIDDNS_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"' in ipv4_helper and
        '--cacert "$ALIDDNS_CA_BUNDLE"' in ipv4_helper and
        "if ! aliddns_ipv4_ca_bundle_is_trusted; then" in ipv4_helper,
        "public IPv4 helper must use the firmware CA bundle only after trust validation")
require("stat -c '%u %a'" in ipv4_ca_trust and
        "stat -c '%u %a %h'" in ipv4_ca_trust and
        "id -u" in ipv4_ca_trust and
        '[ -L "$aliddns_ca_ssl_dir" ]' in ipv4_ca_trust and
        '[ -L "$aliddns_ca_certs_dir" ]' in ipv4_ca_trust and
        '[ -L "$ALIDDNS_CA_BUNDLE" ]' in ipv4_ca_trust and
        '[ ! -f "$ALIDDNS_CA_BUNDLE" ]' in ipv4_ca_trust and
        '[ ! -s "$ALIDDNS_CA_BUNDLE" ]' in ipv4_ca_trust and
        '[ ! -r "$ALIDDNS_CA_BUNDLE" ]' in ipv4_ca_trust and
        '[ $((aliddns_ca_dir_mode & 0022)) -ne 0 ]' in ipv4_ca_trust and
        '[ $((aliddns_ca_bundle_mode & 0022)) -ne 0 ]' in ipv4_ca_trust,
        "public IPv4 helper must reject untrusted CA parent and leaf metadata")
for marker in (
        "lookup succeeded with an empty CA bundle",
        "lookup succeeded with a directory CA bundle",
        "lookup succeeded with a symlink CA bundle",
        "lookup succeeded with a hard-linked CA bundle",
        "lookup succeeded with a group/world-writable CA bundle",
        "lookup succeeded with a group/world-writable CA directory",
        "lookup succeeded with a symlinked CA parent",
):
    require(marker in ipv4_test, "public IPv4 trust-store regression missing case: " + marker)
require("https://api.ipify.org" in ipv4_helper and "--proto '=https'" in ipv4_helper and
        "--ipv4" in ipv4_helper and "--connect-timeout 5" in ipv4_helper and "--max-time 15" in ipv4_helper,
        "public IPv4 helper must use bounded IPv4-only HTTPS to the plain-text provider")
require("--write-out '\\n%{http_code}'" in ipv4_helper and '[ "$http_status" = "200" ]' in ipv4_helper,
        "public IPv4 helper must reject non-200 status and strip the status trailer")
require("curl -k" not in ipv4_helper and "--insecure" not in ipv4_helper and
        "--location" not in ipv4_helper and "wget" not in ipv4_helper,
        "public IPv4 helper must not bypass TLS or follow redirects")
require("awk -F." in ipv4_helper and "NF != 4" in ipv4_helper and "($i + 0) > 255" in ipv4_helper,
        "public IPv4 helper must validate four bounded decimal octets")
for network_guard in (
        "a == 0", "a == 10", "a == 127", "a >= 224",
        "a == 100 && b >= 64 && b <= 127",
        "a == 169 && b == 254",
        "a == 172 && b >= 16 && b <= 31",
        "a == 192 && b == 0 && cc == 0 && d != 9 && d != 10",
        "a == 192 && b == 0 && cc == 2",
        "a == 192 && b == 88 && cc == 99",
        "a == 192 && b == 168",
        "a == 198 && (b == 18 || b == 19)",
        "a == 198 && b == 51 && cc == 100",
        "a == 203 && b == 0 && cc == 113",
):
    require(network_guard in ipv4_helper,
            "public IPv4 helper must reject non-global IPv4 space: " + network_guard)
for reserved_address in (
        "0.1.2.3", "10.1.2.3", "100.64.0.1", "100.127.255.254",
        "127.0.0.1", "169.254.1.1", "172.16.0.1", "172.31.255.254",
        "192.0.0.1", "192.0.2.1", "192.88.99.1", "192.168.1.1",
        "198.18.0.1", "198.19.255.254", "198.51.100.1", "203.0.113.1",
        "224.0.0.1", "240.0.0.1", "255.255.255.255",
):
    require(reserved_address in ipv4_test,
            "public IPv4 regression must cover special-use address: " + reserved_address)
require("special-address)" in ipv4_test and "globally reachable IETF anycast" in ipv4_test,
        "public IPv4 regression must test reserved responses and valid IETF anycast exception")
require("NR != 1" in ipv4_valid and "NF != 4" in ipv4_valid and
        "NR != 1" in ipv6_valid and "count >= 8" in ipv6_valid,
        "AliDDNS must validate exactly one IPv4 or syntactically valid IPv6 address")

require("/usr/bin/aliddns-ipv4.sh" in ddns_script and "arIpAddress6" in ddns_script and
        "curl -k" not in ddns_script and "--no-check-certificate" not in ddns_script and
        "http://" not in ddns_script,
        "stock ROMFS DDNS script must use the secure IPv4 helper and preserve IPv6")
ipv4_discovery = function_body(ddns_script, "arIpAddress ()")
require(
    'nvram get_checked pppoemwan_enable' in ipv4_discovery
    and '|| return $?' in ipv4_discovery
    and 'nvram get pppoemwan_enable' not in ipv4_discovery
    and 'ppp0' in ipv4_discovery,
    "stock IPv4 DDNS discovery must fail on WAN-mode NVRAM errors before choosing its source interface",
)
require("FAKE_NVRAM_STATUS=7" in ipv4_test and "pppoemwan_enable" in ipv4_test,
        "IPv4 DDNS wrapper regression must cover WAN-mode read failure")
ipv6_discovery = function_body(ddns_script, "arIpAddress6 ()")
require(
    'nvram get_checked wan0_ifname6' in ipv6_discovery
    and 'nvram get wan0_ifname6' not in ipv6_discovery
    and 'ip -6 addr show dev "$wan6_ifname"' in ipv6_discovery
    and 'case "$wan6_ifname" in' in ipv6_discovery
    and '[ "${#wan6_ifname}" -le 15 ]' in ipv6_discovery
    and '$i == "scope" && $(i + 1) == "global"' in ipv6_discovery
    and '$i == "secondary"' in ipv6_discovery
    and 'wan6_candidates=$(printf' in ipv6_discovery
    and 'aliddns_ipv6_public_valid "$wan6_candidate" || continue' in ipv6_discovery
    and 'wan6_stable_count=$((wan6_stable_count + 1))' in ipv6_discovery
    and 'wan6_temporary_count=$((wan6_temporary_count + 1))' in ipv6_discovery
    and '[ "$wan6_stable_count" -eq 1 ]' in ipv6_discovery
    and '[ "$wan6_temporary_count" -eq 1 ]' in ipv6_discovery
    and '$i == "tentative"' in ipv6_discovery
    and '$i == "deprecated"' in ipv6_discovery
    and 'aliddns_ipv6_public_valid "$wan6_address" || return 1' in ipv6_discovery
    and "ifconfig " not in ipv6_discovery,
    "stock IPv6 DDNS discovery must prefer one usable stable GUA and retain a sole temporary fallback",
)
require(
    "WAN IPv6 discovery regression" in ipv6_test
    and "FAKE_NVRAM_STATUS=7" in ipv6_test
    and "expect_success ppp0 global" in ipv6_test
    and "expect_success sit0 sit-global" in ipv6_test
    and "multiple-global" in ipv6_test
    and "privacy-multiple-global" in ipv6_test
    and "ula-and-public-stable" in ipv6_test
    and "ula-and-public-temporary" in ipv6_test
    and "only-temporary" in ipv6_test
    and "multiple-temporary" in ipv6_test
    and "expect_success ppp0 only-temporary 2001:4860::abcd" in ipv6_test
    and "deprecated-only" in ipv6_test
    and "tentative-only" in ipv6_test
    and "partial-failure" in ipv6_test
    and "aliddns_ipv6_valid" in ipv6_test
    and "documentation-2001" in ipv6_test
    and "benchmarking" in ipv6_test
    and "orchid-v1" in ipv6_test
    and "documentation-3fff" in ipv6_test
    and "ietf-reserved" in ipv6_test
    and "teredo" in ipv6_test
    and "six-to-four" in ipv6_test
    and "reserved-3f00" in ipv6_test
    and "reserved-3ffe" in ipv6_test
    and "allocated-boundary" in ipv6_test
    and "2cff::1" in ipv6_test
    and "for reserved_group in 2d00 2dff 2e00 2fff 3000 37ff 3800 3bff 3c00 3dff 3e00 3eff 3f00 3fff" in ipv6_test
    and "'2001:4:112::1'" in ipv6_test,
    "WAN IPv6 regression must cover IANA reserved ranges and globally reachable exceptions",
)
require("function parse_part(part, target, offset" in ipv6_public_valid and
        "groups[left_count + i] = 0" in ipv6_public_valid and
        "first < 8192 || first >= 11520" in ipv6_public_valid and
        "if (first == 8194)" in ipv6_public_valid and
        "if (first == 8193 && second <= 511)" in ipv6_public_valid and
        "second == 1 && third == 0" in ipv6_public_valid and
        "if (second == 3)" in ipv6_public_valid and
        "second == 4 && third == 274" in ipv6_public_valid and
        "second >= 32 && second <= 63" in ipv6_public_valid and
        "first == 8193 && second == 3512" in ipv6_public_valid,
        "WAN IPv6 public-address policy must exclude unassigned special-purpose ranges while retaining IANA global exceptions",
)
require('ddns_script_path="${ALIDDNS_DDNS_SCRIPT_PATH:-/etc/storage/ddns_script.sh}"' in ddns_check and
        '[ -L "$ddns_script_path" ]' in ddns_check and
        'arIpAddress=""' in ddns_check and
        'if ! . "$ddns_script_path"; then' in ddns_check and
        "/usr/bin/aliddns-ipv4.sh" in ddns_check and
        'hostIP=$(/usr/bin/aliddns-ipv4.sh)' in ddns_check and
        "aliddns_ipv4_valid" in ddns_check and "aliddns_ipv6_valid" in ddns_check,
        "AliDDNS check must reject symlinks and failed custom-script loads before validating addresses")
require("curl" not in nslookup and "wget" not in nslookup and "http://" not in nslookup and
        "killall" not in nslookup and
        'lookup_owner_pid=$(sh -c' in nslookup and 'lookup_candidate_dir="/tmp/arNslookup.${lookup_owner_pid}.${lookup_index}"' in nslookup and
        "umask 077" in nslookup and 'trap \'rm -rf "$lookup_dir"\' 0' in nslookup and
        'lookup_pid=$!' in nslookup and 'kill "$lookup_pid"' in nslookup and
        'kill -9 "$lookup_pid"' in nslookup and 'wait "$lookup_pid"' in nslookup and
        "lookup_remaining=5" in nslookup and "lookup_timed_out=1" in nslookup and
        "aliddns_ipv4_valid" in nslookup and "aliddns_ipv6_valid" in nslookup and
        'aliddns_nslookup 4 "$1"' in nslookup4 and 'aliddns_nslookup 6 "$1"' in nslookup6,
        "DNS fallback must isolate scratch paths, reject timeout/failed partial results, validate both families and reap only its child")
require("Concurrent calls share " in nslookup_test and "shell descendants" in nslookup_test and
        "two unique directories" in nslookup_test and "mkdir_success_dirs" in nslookup_test and
        "timed-out query leaked partial output" in nslookup_test and
        "timed-out resolver child survived cleanup" in nslookup_test and
        "unrelated resolver process" in nslookup_test and
        "invalid IPv4 candidate was not skipped" in nslookup_test and
        "invalid IPv6 candidate was not skipped" in nslookup_test and
        "AliDDNS bounded, isolated DNS lookup and strict IPv4/IPv6 lifecycle regression: PASS" in nslookup_test,
        "DNS lookup host regression must cover concurrency, timeout, cleanup and strict IPv4/IPv6")

line_break = chr(10)
push_trigger = "  push:" + line_break + "    paths:" + line_break
require(push_trigger in workflow and "  pull_request:" not in workflow,
        "AliDDNS workflow must validate pushed main commits only; PR validation is prohibited")
push_filter_block = workflow.split(push_trigger, 1)[1].split(
    line_break + line_break + "permissions:", 1
)[0]
push_filter_paths = tuple(line.strip() for line in push_filter_block.splitlines()
                          if line.strip().startswith('- "'))
require(
    '- "trunk/user/aliddns/tests/aliddns_nslookup_lifecycle.sh"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/aliddns_custom_script_lifecycle.sh"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/aliddns_lifecycle.sh"' in push_filter_paths and
    '- "trunk/configs/boards/busybox.config"' in push_filter_paths and
    '- "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/copyscripts_ca_bootstrap.sh"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/aliddns_hmac_sha1.sh"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/aliddns_hmac_io.c"' in push_filter_paths and
    '- "trunk/user/aliddns/tests/aliddns_ipv6_lookup.sh"' in push_filter_paths and
    '- "trunk/user/aliddns/src/aliddns-hmac-sha1.c"' in push_filter_paths and
    '- "trunk/user/aliddns/src/Makefile"' in push_filter_paths and
    '- "trunk/user/aliddns/aliddns.sh"' in push_filter_paths,
    "AliDDNS push trigger must cover production sources, security helpers and every host regression")


initconfig_start = source.find("initconfig () {")
initconfig_end = source.find("\n}\n\nif aliddns_action_requires_config \"$ACTION\"; then\n\tinitconfig\nfi\n", initconfig_start)
require(initconfig_start >= 0 and initconfig_end > initconfig_start,
        "could not locate persistent DDNS default-script initializer")
initconfig_body = source[initconfig_start:initconfig_end]
require('ddns_template_path="${ALIDDNS_DDNS_TEMPLATE_PATH:-/etc_ro/ddns_script.sh}"' in initconfig_body and
        'cp "$ddns_template_path" "$ddns_stage_file"' in initconfig_body and
        'chmod 755 "$ddns_stage_file"' in initconfig_body and
        'mv -f "$ddns_stage_file" "$ddns_script_path"' in initconfig_body and
        '[ ! -L "$ddns_script_path" ]' in initconfig_body and
        "trap \'rm -rf \"$ddns_stage_dir\"\' 0" in initconfig_body,
        "default initializer must seed the packaged ROMFS template through a private atomic stage and reject symlinks")
require('$(ROMFSINST) /etc_ro/ddns_script.sh' in package,
        "packaged DDNS default must be installed read-only in ROMFS")
require('ddns_script_path="/etc/storage/ddns_script.sh"' in copy_scripts and
        'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' in copy_scripts and
        'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' not in copy_scripts,
        "boot-time DDNS default must use exclusive symlink-safe publication")
trusted_directory = function_body(copy_scripts, "ensure_trusted_child_directory() {")
storage_directory = function_body(copy_scripts, "ensure_storage_subdir() {")
ca_install = function_body(copy_scripts, "install_ca_trust_store() {")
seed_stage_cleanup = function_body(copy_scripts, "cleanup_seed_storage_stage() {")
seed_storage = function_body(copy_scripts, "seed_storage_file() {")
seed_race_link = seed_storage.index('if ! ln "$copyscripts_staged_path" "$copyscripts_destination_path"; then')
seed_race_uid = seed_storage.index('copyscripts_race_uid=$(id -u)', seed_race_link)
seed_race_stat = seed_storage.index('copyscripts_race_info=$(stat -c \'%u %h\' "$copyscripts_destination_path")', seed_race_link)
seed_race_owner_check = seed_storage.index('[ "$1" != "$copyscripts_race_uid" ]', seed_race_stat)
seed_race_nlink_check = seed_storage.index('[ "$2" != 1 ]', seed_race_stat)
seed_race_chmod = seed_storage.index('! chmod "$copyscripts_file_mode" "$copyscripts_destination_path"', seed_race_link)
rc_router = function_body(rc, "init_router(void)")
rc_router_compact = "".join(rc_router.split())
require('if [ -L "$copyscripts_child_parent" ] || [ ! -d "$copyscripts_child_parent" ]; then' in trusted_directory and
        'if [ -L "$copyscripts_child_path" ]; then' in trusted_directory and
        'if ! (umask 022; mkdir "$copyscripts_child_path"); then' in trusted_directory and
        'ensure_trusted_child_directory "$copyscripts_cert_dir"' in ca_install and
        'ensure_trusted_child_directory "$copyscripts_ca_certs_dir"' in ca_install and
'ensure_trusted_child_directory "$copyscripts_cert_dir"' in ca_install and
        'ensure_trusted_child_directory "$copyscripts_ca_certs_dir"' in ca_install and
        ca_install.index('ensure_trusted_child_directory "$copyscripts_cert_dir"') <
            ca_install.index('ensure_trusted_child_directory "$copyscripts_ca_certs_dir"') <
            ca_install.index('copyscripts_ca_uid=$(id -u)') <
            ca_install.index('if [ -L "$copyscripts_ca_bundle" ]; then') <
            ca_install.index('while [ "$copyscripts_ca_stage_attempt" -lt 16 ]; do') <
            ca_install.index('tar -xzpf "$copyscripts_cert_archive" -C "$copyscripts_ca_stage_contents"') <
            ca_install.index('if [ "$copyscripts_ca_install_status" -eq 0 ]; then') <
            ca_install.index('cleanup_ca_trust_stage "$copyscripts_ca_stage_dir"') and
        'stat -c \'%u %a\' "$copyscripts_ca_checked_dir"' in ca_install and
        '[ "$1" != "$copyscripts_ca_uid" ]' in ca_install and
        '[ $((copyscripts_ca_dir_mode & 0022)) -ne 0 ]' in ca_install and
        'stat -c \'%u %a %h\' "$copyscripts_ca_entry"' in ca_install and
        '[ "$3" != 1 ]' in ca_install and
        '[ $((copyscripts_ca_entry_mode & 0022)) -ne 0 ]' in ca_install and
        "copyscripts_ca_link_target_found=0" in ca_install and
        '[ -L "$copyscripts_ca_candidate" ] && continue' in ca_install and
        '[ -f "$copyscripts_ca_candidate" ] || continue' in ca_install and
        '"$copyscripts_ca_entry" -ef "$copyscripts_ca_candidate"' in ca_install and
        "readlink" not in ca_install and
        'COPYSCRIPTS_CERT_DIR="$tmp/zero-umask-dest"' in ca_status_test and
'umask 0000; install_ca_trust_store' in ca_status_test and
'[ "$(stat -c %a "$tmp/zero-umask-dest")" = "755" ]' in ca_status_test and
"COPYSCRIPTS_TEST_READLINK_CALLS=0" in ca_status_test and
        '"$tmp/valid-dest/certs/12345678.0" -ef "$tmp/valid-dest/certs/hash-target.pem"' in ca_status_test and
        '"$COPYSCRIPTS_TEST_READLINK_CALLS" -eq 0' in ca_status_test and
        'mv -fT "$copyscripts_ca_entry" "$copyscripts_ca_destination"' in ca_install and
        '[ -L "$copyscripts_ca_certs_dir" ] || [ ! -d "$copyscripts_ca_certs_dir" ]' in ca_install and
        'if [ "$copyscripts_parent_dir" != "$copyscripts_storage_root" ]' in storage_directory and
        'ensure_trusted_child_directory "$copyscripts_directory_path"' in storage_directory and
        'ensure_storage_subdir "/etc/storage/dnsmasq.oversea"' in copy_scripts and
        'ensure_storage_subdir "/etc/storage/gfwlist"' in copy_scripts and
        'mkdir -p /etc/storage/dnsmasq.oversea' not in copy_scripts and
        'mkdir -p /etc/storage/gfwlist' not in copy_scripts and
        'tar -xzf "$copyscripts_cert_archive" -C "$copyscripts_cert_dir"' not in ca_install and
        'tar -xzpf "$copyscripts_cert_archive" -C "$copyscripts_ca_stage_contents"' in ca_install and
        'if [ -L "$copyscripts_ca_stage_bundle" ] || [ ! -f "$copyscripts_ca_stage_bundle" ] || [ ! -s "$copyscripts_ca_stage_bundle" ] || [ ! -r "$copyscripts_ca_stage_bundle" ]; then' in ca_install and
        "copyscripts_ca_status=1" in copy_scripts and
        "copyscripts_seed_status=0" in copy_scripts and
        'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' in copy_scripts and
        copy_scripts.rstrip().endswith("exit 0") and
        "int copyscripts_status, copyscripts_errno;" in rc_router and
        "int copyscripts_wait_status;" in rc_router and
        "errno = 0;" in rc_router and
        'copyscripts_wait_status = system("/usr/bin/copyscripts.sh");' in rc_router and
        "copyscripts_errno = errno;" in rc_router and
        "copyscripts_status = rc_service_system_command_status(" in rc_router and
        "copyscripts_wait_status, copyscripts_errno);" in rc_router and
        "if (copyscripts_status != 0)" in rc_router and
        "boot_services_status=rc_first_service_start_status(boot_services_status,copyscripts_status);" in rc_router_compact and
        rc_router.index("errno = 0;", rc_router.index("copyscripts_wait_status = system(") - 200) < rc_router.index("copyscripts_wait_status = system(") and
        rc_router.index("copyscripts_wait_status = system(") < rc_router.index("copyscripts_errno = errno;") <
            rc_router.index("rc_service_system_command_status(", rc_router.index("copyscripts_wait_status = system(")) <
            rc_router.index("boot_services_status = rc_first_service_start_status(", rc_router.index("copyscripts_wait_status = system(")),
        "CA extraction must validate an isolated stage and atomically publish checked CApath entries before boot readiness")
require('ensure_trusted_child_directory() {' in copy_scripts and
        'ensure_storage_subdir "/etc/storage/dnsmasq.oversea"' in copy_scripts and
        'ensure_storage_subdir "/etc/storage/gfwlist"' in copy_scripts,
        "all privileged CA/storage directory creation must use the trusted child helper")
require("# CONFIG_MKTEMP is not set" in busybox_config and
        "CONFIG_MKTEMP=y" not in busybox_config and
        "mktemp" not in copy_scripts and
        'while [ "$copyscripts_stage_attempt" -lt 16 ]; do' in seed_storage and
        '(umask 077; mkdir "$copyscripts_candidate_dir")' in seed_storage and
        'copyscripts_staged_path="$copyscripts_stage_dir/file"' in seed_storage and
        'set -C' in seed_storage and
        'ln "$copyscripts_staged_path" "$copyscripts_destination_path"' in seed_storage and
        'copyscripts_existing_uid=$(id -u)' in seed_storage and
        'stat -c \'%u %h\' "$copyscripts_destination_path"' in seed_storage and
        '[ "$2" != 1 ]' in seed_storage and
        seed_race_link < seed_race_uid < seed_race_stat < seed_race_owner_check < seed_race_nlink_check < seed_race_chmod and
        '[ "$2" != 1 ]' in seed_storage[seed_race_stat:seed_race_chmod] and
        'copyscripts_seed_status=1' in seed_storage and
        "copyscripts sensitive existing-file hard-link rejection: PASS" in ca_status_test and
        'COPYSCRIPTS_TEST_RACE_KIND=hardlink' in ca_status_test and
        "copyscripts concurrent sensitive publication hard-link rejection: PASS" in ca_status_test and
        'rm -f "$copyscripts_cleanup_stage_file"' in seed_stage_cleanup and
        'rmdir "$copyscripts_cleanup_stage_dir"' in seed_stage_cleanup and
        "copyscripts default-file staging with BusyBox mkdir (mktemp disabled): PASS" in ca_status_test,
        "privileged default-file seeding must use bounded private same-directory stages without disabled CONFIG_MKTEMP")
require("curl -k" not in initconfig_body and "--no-check-certificate" not in initconfig_body and
        "http://" not in initconfig_body,
        "new persistent default script must not contain insecure public-IP sources")
require("curl -k" not in source and "--no-check-certificate" not in source and
        "http://119.29.29.29" not in source,
        "stock AliDDNS source retains an insecure public-IP or DNS lookup")
nvram_reader = function_body(source, "aliddns_nvram_read_checked() {")
enable_initializer = function_body(source, "aliddns_enable_initialize() {")
require('nvram get_checked "$1"' in nvram_reader and
        'NVRAM read failed for $1' in nvram_reader and
        'return "$aliddns_nvram_status"' in nvram_reader,
        "AliDDNS NVRAM reads must distinguish backend errors from missing keys")
require('aliddns_nvram_read_checked aliddns_enable || return $?' in enable_initializer and
        'nvram set aliddns_enable=0' in enable_initializer and
        enable_initializer.index('nvram set aliddns_enable=0') < enable_initializer.index('aliddns_enable=0'),
        "AliDDNS must persist a missing-key default only after a successful checked read and write")
for key in ("aliddns_interval", "aliddns_ak", "aliddns_sk", "aliddns_domain",
            "aliddns_name", "aliddns_domain2", "aliddns_name2",
            "aliddns_domain6", "aliddns_name6", "aliddns_ttl", "aliddns_renum"):
    require('aliddns_nvram_read_checked ' + key + ' || exit $?' in source,
            "AliDDNS startup must fail closed on NVRAM read failure: " + key)
for key, variable in (("aliddns_name", "aliddns_name"),
                      ("aliddns_name2", "aliddns_name2"),
                      ("aliddns_name6", "aliddns_name6")):
    default_write = variable + '="www"\n\taliddns_nvram_write_checked ' + key + ' www || :'
    require(default_write in source and
            ('nvram set ' + key + '="www"') not in source,
            "AliDDNS hostname defaults must use checked, nonfatal NVRAM persistence: " + key)
require("NVRAM_HOSTNAME_WRITE_STATUS=65" in lifecycle_test and
        'aliddns_nvram_write_checked "$hostname_key" www' in lifecycle_test and
        "AliDDNS hostname defaults remain usable when NVRAM persistence fails: PASS" in lifecycle_test,
        "AliDDNS must test best-effort hostname defaults and checked persistence diagnostics")
require('if aliddns_nvram_read_checked aliddns_enable; then' in source and
        '无法读取服务开关，保留当前 keeper 并稍后重试' in source,
        "keeper must not interpret a failed service-enable read as a disable request")
require('$(ROMFSINST) -p +x $(THISDIR)/aliddns-ipv4.sh /usr/bin/aliddns-ipv4.sh' in package,
        "IPv4 helper must be installed executable in ROMFS")
require("tls-failure)" in ipv4_test and "timeout)" in ipv4_test and
        "multi-line data" in ipv4_test and
        "strict IPv4/IPv6 address validation regression: PASS" in ipv4_test,
        "public-IP regression must cover transport failures and strict address validation")

with tarfile.open(CERT_ARCHIVE_PATH, "r:gz") as archive:
    members = {
        member.name.replace("\\", "/").lstrip("./")
        for member in archive.getmembers()
        if member.isfile()
    }
if "certs/ca-certificates.crt" not in members:
    candidates = sorted(name for name in members if "cert" in name.lower() or "ca" in name.lower())
    raise SystemExit(
        "AliDDNS API transport contract: FAIL: expected CA bundle missing from cert archive; "
        f"certificate candidates: {candidates[:30]}"
    )

for marker in (
    "Missing, empty, non-regular or symlinked trust anchors fail before curl is invoked.",
    "request succeeded with a readable symlinked CA bundle",
    "curl ran with a symlinked CA bundle",
    "request succeeded with a group/world-writable CA bundle",
    "curl ran with a writable CA bundle",
    "request succeeded with a hard-linked CA bundle",
    "curl ran with a hard-linked CA bundle",
    "request succeeded with a group/world-writable CA directory",
    "curl ran with a writable CA directory",
    "request succeeded with a symlinked CA parent directory",
    "curl ran with a symlinked CA parent directory",
    "certificate verification failure was reported as success",
    "non-2xx redirect response was reported as success",
    "record update succeeded after all lookups failed",
    "API-level update error was reported as success",
    "successful update did not save the record ID",
    "AliDDNS HTTPS-only request, CA verification, timeout and HTTP-status regression: PASS",
    "AliDDNS API failure propagation and update publication regression: PASS",
):
    require(marker in test, f"host regression missing case or result marker: {marker}")

for marker in (
    "AliDDNS custom-script source failure and strict address validation regression: PASS",
    "AliDDNS ROMFS template seeding, atomic replacement and symlink rejection regression: PASS",
):
    require(marker in custom_script_test, f"custom-script host regression missing result marker: {marker}")

for marker in (
    "CA trust-store bootstrap success regression: PASS",
    "CA trust-store bootstrap failure propagation regression: PASS",
):
    require(marker in ca_bootstrap_test, f"CA bootstrap regression missing result marker: {marker}")
require("empty-output" in ca_bootstrap_test and
        "directory-output" in ca_bootstrap_test and
        "empty CA bundle was accepted" in ca_bootstrap_test and
        "directory CA bundle was accepted" in ca_bootstrap_test and
        "symlink-output" in ca_bootstrap_test and
        "symlink CA bundle was accepted" in ca_bootstrap_test and
        "pre-existing symlink CA bundle was accepted" in ca_bootstrap_test and
        "hard-linked CA bundle was accepted" in ca_bootstrap_test and
        "group/world-writable CA bundle was accepted" in ca_bootstrap_test and
        "symlink at CA bundle path was accepted" in ca_status_test,
        "CA bootstrap regression must reject empty, non-regular and symlinked trust bundles")

fingerprint = source.split("aliddns_config_fingerprint () {", 1)[1].split("\n}", 1)[0]
status_body = source.split("aliddns_get_status () {", 1)[1].split("\n}", 1)[0]
check_body = source.split("aliddns_check () {", 1)[1].split("\n}", 1)[0]
require("printf '%s\\0'" in fingerprint and "md5sum" in fingerprint,
        "configuration fingerprint must NUL-delimit fields and hash the custom script")
require("B_restart=$(aliddns_config_fingerprint /etc/storage/ddns_script.sh) || return 1" in status_body and
        'echo -n "$B_restart" | md5sum' not in status_body,
        "restart state must use one unambiguous fingerprint and fail closed on hash errors")
require("aliddns_get_status || return $?" in check_body,
        "lifecycle check must preserve the exact configuration-read error")
status_reader = function_body(source, "aliddns_get_status () {")
fingerprint_persist = function_body(source, "aliddns_persist_config_fingerprint() {")
require("aliddns_nvram_read_checked aliddns_status || return $?" in status_reader and
        "A_restart=$aliddns_nvram_value" in status_reader and
        "B_restart=$(aliddns_config_fingerprint /etc/storage/ddns_script.sh) || return 1" in status_reader and
        "needed_restart=1" in status_reader and
        "nvram set aliddns_status" not in status_reader and
        "aliddns_nvram_write_checked" not in status_reader,
        "fingerprint comparison must remain read-only until the old keeper is closed")
require('[ "$needed_restart" = "1" ] || return 0' in fingerprint_persist and
        'aliddns_nvram_write_checked aliddns_status "$B_restart" || return $?' in fingerprint_persist,
        "fingerprint persistence must use the checked writer only when a reconfiguration is pending")
restart_dispatch = function_body(source, "aliddns_check () {")
disabled_restart = restart_dispatch.split('if [ "$aliddns_enable" != "1" ] && [ "$needed_restart" = "1" ] ; then', 1)[1].split("\nfi", 1)[0]
enabled_restart = restart_dispatch.split('if [ "$needed_restart" = "1" ] ; then', 1)[1].split('\n\telse\n\t\taliddns_find_keeper_pids', 1)[0]
require("aliddns_close || return $?" in disabled_restart and
        "aliddns_persist_config_fingerprint || return $?" in disabled_restart and
        disabled_restart.index("aliddns_close") < disabled_restart.index("aliddns_persist_config_fingerprint") and
        "aliddns_close || return $?" in enabled_restart and
        "aliddns_persist_config_fingerprint || return $?" in enabled_restart and
        enabled_restart.index("aliddns_close") < enabled_restart.index("aliddns_persist_config_fingerprint") and
        enabled_restart.index("aliddns_persist_config_fingerprint") < enabled_restart.index("aliddns_start_keeper"),
        "both lifecycle branches must close before committing the fingerprint and starting the replacement")
restart_keep = function_body(source, "aliddns_keep () {")
require('aliddns_restart x' in restart_dispatch and
        not re.search(r"(?m)^\s*aliddns_restart\s*$", restart_dispatch) and
        '&& aliddns_restart x' in restart_keep and
        not re.search(r"(?m)&&\s+aliddns_restart\s*$", restart_keep),
        "missing-keeper and missing-curl recovery must enter the explicit bounded retry/cooldown mode")
update_body = function_body(source, "arDdnsUpdate() {")
require('if sleep 1; then' in update_body and
        'aliddns_retry_sleep_status=$?' in update_body and
        'return "$aliddns_retry_sleep_status"' in update_body and
        "查询重试间隔sleep失败" in update_body and
        "AliDDNS query retry backoff failure aborts before another provider request: PASS" in lifecycle_test,
        "AliDDNS query retries must abort and persist a failure when the rate-limit backoff sleep fails")
restart_cancel = function_body(source, "aliddns_restart_cancel_requested() {")
restart_loop = function_body(source, "aliddns_restart () {")
nvram_writer = function_body(source, "aliddns_nvram_write_checked() {")
require('aliddns_renum=$(aliddns_retry_count_normalize "$aliddns_renum")' in restart_loop and
        '0) aliddns_renum=1' in restart_loop and
        '1) aliddns_renum=2' in restart_loop and
        '*) aliddns_renum=3' in restart_loop and
        "expr " not in restart_loop and
        'invalid aliddns_renum retry counter; forcing bounded cooldown' in retry_count_normalize and
        "printf '2\\n'" in retry_count_normalize,
        "corrupt AliDDNS retry counters must be clamped to the backoff threshold without expr parsing")
require("aliddns_nvram_read_checked aliddns_renum || return $?" in restart_cancel and
        '[ "$aliddns_nvram_value" = "0" ]' in restart_cancel and
        "if aliddns_restart_cancel_requested; then" in restart_loop and
        "nvram get aliddns_renum" not in source,
        "retry cooldown cancellation must distinguish NVRAM failure from a zero counter")
require('nvram set "$1=$2"' in nvram_writer and
        'return "$aliddns_nvram_status"' in nvram_writer and
        'aliddns_nvram_write_checked aliddns_renum 0 || return $?' in restart_loop and
        'aliddns_nvram_write_checked aliddns_renum "$aliddns_renum" || return $?' in restart_loop and
        'aliddns_nvram_write_checked aliddns_status 0 || return $?' in restart_loop and
        "nvram set aliddns_renum" not in restart_loop and
        "nvram set aliddns_status=0" not in restart_loop,
        "retry and relaunch state writes must not be silently discarded")
lock_reader = function_body(source, "aliddns_restart_lock_read() {")
restart_loop = function_body(source, "aliddns_restart () {")
require('aliddns_restart_lock_read "$relock"' in restart_loop and
        'aliddns_restart_lock_value分钟' in restart_loop and
        'return "$aliddns_lock_read_status"' in restart_loop and
        'cat "$relock"' not in restart_loop and
        '${aliddns_lock_path%/*}' in lock_reader and
        r'\${aliddns_lock_path%/*}' not in lock_reader and
        '${aliddns_lock_path##*/}' in lock_reader and
        r'\${aliddns_lock_path##*/}' not in lock_reader and
        '[ -L "$aliddns_lock_path" ]' in lock_reader and
        '[ ! -e "$aliddns_lock_path" ]' in lock_reader and
        "stat -c '%u %h %s %a' \"$aliddns_lock_path\"" in lock_reader and
        '[ "$3" -gt 3 ]' in lock_reader and
        '0|[1-9]|1[0-9])' in lock_reader and
        'aliddns_restart_lock_value="$aliddns_lock_value"' in lock_reader,
        "existing retry-lock reads must reject symlinks, unsafe metadata and invalid countdowns before logging")
require("AliDDNS existing retry-lock reads reject symlinks and invalid countdowns: PASS" in lifecycle_test,
        "existing retry-lock read regression must cover symlink secrecy and bounded numeric content")

require("existing and newly-created retry-lock paths preserve spaces: PASS" in lifecycle_test and
        "for cat_arg do" in lifecycle_test and
        'ALIDDNS_RELOCK_PATH="$TEST_DIR/retry lock created"' in lifecycle_test,
        "retry-lock path regression must cover existing and newly-created lock branches")
lock_writer = function_body(source, "aliddns_restart_lock_write() {")
lock_remover = function_body(source, "aliddns_restart_lock_remove() {")
require('[ -L "$aliddns_lock_dir" ]' in lock_writer and
        "stat -c '%u %a' \"$aliddns_lock_dir\"" in lock_writer and
        "stat -c '%u %h' \"$aliddns_lock_path\"" in lock_writer and
        'aliddns_lock_dir_mode & 0022' in lock_writer and
        'aliddns_lock_dir_mode & 01000' in lock_writer and
        '[ ! -f "$aliddns_lock_path" ]' in lock_writer and
        'if [ -L "$aliddns_lock_path" ]; then' in lock_writer and
        'while [ "$aliddns_lock_stage_attempt" -lt 16 ]; do' in lock_writer and
        'stage.$$.$aliddns_lock_stage_attempt' in lock_writer and
        '(umask 077; mkdir "$aliddns_lock_stage_candidate")' in lock_writer and
        'printf \'%s\\n\' "$aliddns_lock_value" > "$aliddns_lock_stage_file"' in lock_writer and
        'mv -fT -- "$aliddns_lock_stage_file" "$aliddns_lock_path"' in lock_writer and
        'rmdir "$aliddns_lock_stage_dir"' in lock_writer and
        ' > "$aliddns_lock_path"' not in lock_writer and
        'return "$aliddns_lock_status"' in lock_writer and
        'rm -f "$1"' in lock_remover and
        'return "$aliddns_lock_status"' in lock_remover and
        'aliddns_restart_lock_write "$relock" "$I" || return $?' in restart_loop and
        'aliddns_restart_lock_remove "$relock" || return $?' in restart_loop and
        "echo $I > $relock" not in restart_loop and
        "rm -f $relock" not in restart_loop,
        "retry-lock writes must use a private stage and exact atomic rename, not a check-then-follow redirection")
require('chmod 0777 "$LOCK_PARENT"' in lifecycle_test and
        'chmod 1777 "$LOCK_PARENT"' in lifecycle_test and
        'sticky.lock' in lifecycle_test and
        'RACE_INJECTED=0' in lifecycle_test and
        'AliDDNS retry-lock writer replaces a raced symlink without following its target: PASS' in lifecycle_test and
        'mkfifo "$FIFO_LOCK"' in lifecycle_test and
        'ln "$HARDLINK_TARGET" "$HARDLINK_LOCK"' in lifecycle_test and
        'AliDDNS FIFO and hard-link retry-lock paths fail closed: PASS' in lifecycle_test,
        "retry-lock regression must cover a symlink planted at the publication boundary, FIFO no-block and hard-link victim preservation")
require("aliddns_config_fingerprint.sh" in workflow and
        "AliDDNS unambiguous configuration fingerprint regression: PASS" in
        (ROOT / "scripts/test_aliddns_config_fingerprint.sh").read_text(),
        "workflow must run the new configuration fingerprint regression")
require('getopt32(argv, "finvT")' in busybox_mv_source and
        "#define OPT_NO_TARGET_DIR (1 << 4)" in busybox_mv_source and
        "if ((flags & OPT_NO_TARGET_DIR) || !(dest_exists & 2))" in busybox_mv_source and
        "return rename(source, dest);" in busybox_mv_source and
        "CONFIG_MV=y" in busybox_config and
        'mv -fT -- "$aliddns_lock_stage_file" "$aliddns_lock_path"' in
        function_body(source, "aliddns_restart_lock_write() {") and
        "trunk/user/busybox/busybox-1.24.x/coreutils/mv.c" in workflow,
        "atomic retry-lock publication requires target BusyBox mv -T exact-path rename semantics and workflow path coverage")
print("AliDDNS HTTPS transport, firmware trust-store, API status, BusyBox atomic rename and RC integration contracts: PASS")
