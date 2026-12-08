#!/usr/bin/env python3
from pathlib import Path


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(message)


def read(path: str) -> str:
    return Path(path).read_text(encoding="utf-8")


updater = read("trunk/user/optware/opt-opkg-upd.sh")
policy = read("trunk/user/optware/optware_bootstrap_policy.sh")
regression = read("trunk/user/optware/tests/optware_bootstrap_policy.sh")
makefile = read("trunk/user/optware/Makefile")
process_workflow = read(".github/workflows/process-lifecycle-regression.yml")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")
storage_workflow = read(".github/workflows/storage-hotplug-stability.yml")
opt_mount = read("trunk/user/optware/opt-mount.sh")
optware_lifecycle = read("trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh")
optware_startup_test = read("trunk/user/scripts/tests/optware_lifecycle_startup.sh")
busybox_config = read("trunk/configs/boards/busybox.config")
xy_config = read("trunk/configs/templates/XY-C1.config")

require("command -v" not in updater and "bootstrap_command" not in updater,
        "Entware bootstrap must not depend on optional ash command-v support")
for token in (
    "mountpoint -q /opt",
    "/etc/ssl/certs/ca-certificates.crt",
    "SSL_CERT_FILE=$ca_bundle",
    "umask 077",
    "optware_bootstrap_create_stage_dir /tmp/entware-bootstrap",
    "https://bin.entware.net/mipselsf-k3.4/installer/generic.sh",
    "wget -q -T 60",
    "optware_bootstrap_patch_installer",
    'sh "$bootstrap_installer"',
    "/opt/bin/opkg",
    "/opt/etc/opkg.conf",
    "Entware bootstrap completed using verified HTTPS feeds",
):
    require(token in updater, "missing secure Entware bootstrap control: " + token)
require("mktemp" not in updater and
        'while [ "$ob_stage_attempt" -lt 16 ]; do' in policy and
        'ob_stage_candidate="${ob_stage_prefix}.stage.$$.$ob_stage_attempt"' in policy and
        '    "$stage_prefix.stage.$$".*) ;;' in regression and
        '[ "$ob_stage_parent" != "/tmp" ]' in policy and
        '[ "$ob_cleanup_parent" != "/tmp" ]' in policy and
        '(umask 077; mkdir "$ob_stage_candidate")' in policy and
        'optware_bootstrap_cleanup_stage_dir "$bootstrap_tmp_dir"' in updater and
        'rm -rf "$ob_cleanup_dir"' in policy and
        'mktemp()' in regression and
        'unexpected mktemp use in Entware bootstrap regression' in regression and
        "Entware private staging uses bounded BusyBox mkdir with mktemp unavailable: PASS" in regression,
        "Entware bootstrap staging must work without disabled BusyBox CONFIG_MKTEMP")
require(updater.count("optware_bootstrap_config_is_secure /opt/etc/opkg.conf") == 2 and
        "Existing Entware opkg binary is not executable" in updater and
        "Existing Entware feed configuration is missing, unsafe or uses an insecure source" in updater and
        "Entware package configuration is missing, unsafe or contains an insecure source" in updater,
        "both installed and newly bootstrapped Entware must validate all package feed transports")
policy_branch = updater.index('. "$bootstrap_helper"')
existing_branch = updater.index("if [ -f /opt/bin/opkg ]; then")
existing_guard = updater.index("optware_bootstrap_config_is_secure /opt/etc/opkg.conf", existing_branch)
existing_exit = updater.index("exit 0", existing_branch)
require(policy_branch < existing_branch < existing_guard < existing_exit,
        "existing opkg must load and enforce feed policy before the success short-circuit")
require("optware_bootstrap_config_is_secure" in policy and
        "source_count == 0" in policy and 'substr(url, 1, 8) == "https://"' in policy and
        'https_host_start ~ /[A-Za-z0-9]/' in policy and 'https_host_start == "["' in policy and
        'substr(url, 1, 6) == "file:/"' in policy and
        'substr(url, 1, 7) != "file://"' in policy and
        'substr(url, 1, 8) == "file:///"' in policy,
        "missing fail-closed HTTPS/local-file feed validator")
require("chmod +x $INSTALLER" not in updater and "sh $INSTALLER" not in updater,
        "do not execute the unvalidated fixed-path installer")

require("gsub(" in policy and "http://bin.entware.net/" in policy and
        "https://bin.entware.net/" in policy,
        "installer must rewrite the approved Entware origin to HTTPS")
for token in (
    'print "set -e"',
    'sub(/wget[[:space:]]+/, "wget -T 60 ", line)',
    "config_download_count != 1",
    "download_count != 2",
    "insecure_url",
    "sh -n",
):
    require(token in policy, "missing fail-closed installer rewrite contract: " + token)

require("optware_bootstrap_policy.sh" in makefile and
        "$(ROMFSINST) -p +x /usr/lib/optware_bootstrap_policy.sh" in makefile,
        "ROMFS must install the checked Entware installer policy helper")
for token in (
    "missing and duplicate upstream download anchors fail closed: PASS",
    "unknown installer HTTP origins fail closed: PASS",
    "installer patching rejects symlink inputs and preserves existing targets: PASS",
    "Entware package feeds are upgraded to HTTPS before opkg update: PASS",
    "Entware rejects file feeds with remote URI authorities: PASS",
    "wget -T 60",
):
    require(token in regression, "missing Entware bootstrap regression: " + token)

require("CONFIG_WGET=y" in busybox_config and
        "CONFIG_FEATURE_WGET_LONG_OPTIONS=y" in busybox_config and
        "CONFIG_FEATURE_WGET_TIMEOUT=y" in busybox_config and
        "CONFIG_FEATURE_WGET_OPENSSL=y" in busybox_config,
        "BusyBox wget must provide bounded OpenSSL-backed HTTPS")
require("# CONFIG_FEATURE_WGET_SSL_HELPER is not set" in busybox_config,
        "do not enable ssl_helper: its BusyBox implementation does not validate certificates")
require("CONFIG_FIRMWARE_INCLUDE_OPENSSL_EXE=y" in xy_config,
        "XY-C1 must install the OpenSSL executable used by BusyBox wget TLS verification")

for path in (
    "trunk/user/optware/opt-opkg-upd.sh",
    "trunk/user/optware/optware_bootstrap_policy.sh",
    "trunk/user/optware/tests/optware_bootstrap_policy.sh",
    "scripts/check_optware_installer_security.py",
    "trunk/configs/boards/busybox.config",
):
    require(process_workflow.count('      - "' + path + '"') == 2,
            "both Process workflow path filters must include " + path)
for path in ("trunk/user/optware/**", "trunk/configs/boards/busybox.config"):
    require(xy_workflow.count('      - "' + path + '"') == 1,
            "XY-C1 firmware workflow must watch " + path)
require("sh trunk/user/optware/tests/optware_bootstrap_policy.sh" in process_workflow and
        "python3 scripts/check_optware_installer_security.py" in process_workflow,
        "Process workflow must execute the Entware bootstrap regression and contract")
ipkg_source = read("trunk/user/optware/ipkg.sh")
ipkg_updater = read("trunk/user/optware/opt-ipkg-upd.sh")
ipkg_start = read("trunk/user/optware/opt-start.sh")
ipkg_transport = read("trunk/user/optware/ipkg_transport_policy.sh")
ipkg_transport_test = read("trunk/user/optware/tests/ipkg_transport_policy.sh")

require('. "$ipkg_transport_policy" || exit 1' in ipkg_source,
        "the privileged ipkg client must load its transport policy")
require("https://*)" in ipkg_source and "wget -T 60" in ipkg_source,
        "ipkg must bound HTTPS downloads")
require("*://*" in ipkg_source and
        "ipkg_transport_require_url" in ipkg_source,
        "ipkg must reject plaintext and unknown direct-install URLs")
require("ipkg_transport_require_url" in ipkg_transport and
        "ipkg_transport_config_is_secure" in ipkg_transport,
        "missing centralized ipkg transport policy")
require('mountpoint -q /opt' in ipkg_updater and
        'ipkg_transport_config_is_secure "$IPKG_CONF_DIR/ipkg.conf"' in ipkg_updater,
        "legacy package updater must require the exact mount and secure feed config")
require("http://ipkg.nslu2-linux.org/" not in ipkg_updater and
        "/usr/bin/ipkg.sh update" in ipkg_updater and
        "ipkg update" not in ipkg_updater,
        "legacy updater must not invoke the unaudited old ipkg binary")
require("legacy Optware package bootstrap/update failed" in ipkg_start and
        "optware_lifecycle_lock_release" in ipkg_start,
        "Optware startup must propagate updater failure and release its lifecycle lock")
require("$(ROMFSINST) -p +x /usr/lib/ipkg_transport_policy.sh" in makefile,
        "ROMFS must install the ipkg transport policy")
for token in (
    "permits HTTPS/local files and rejects HTTP/FTP/unknown schemes: PASS",
    "accepts HTTPS and local-file source configuration: PASS",
    "rejects HTTP/FTP/malformed/empty source configuration: PASS",
    "refuses symlink package configuration: PASS",
):
    require(token in ipkg_transport_test, "missing ipkg transport regression: " + token)
require("src optware http://ipkg.nslu2-linux.org/" in read("trunk/user/optware/ipkg.conf"),
        "do not silently rewrite the known HTTP-only legacy feed to an unverified HTTPS URL")

for path in (
    "trunk/user/optware/ipkg.sh",
    "trunk/user/optware/opt-ipkg-upd.sh",
    "trunk/user/optware/opt-start.sh",
    "trunk/user/optware/Makefile",
    "trunk/user/optware/ipkg_transport_policy.sh",
    "trunk/user/optware/tests/ipkg_transport_policy.sh",
):
    require(process_workflow.count('      - "' + path + '"') == 2,
            "both Process workflow path filters must include " + path)
require("sh trunk/user/optware/tests/ipkg_transport_policy.sh" in process_workflow,
        "Process workflow must execute ipkg transport regression")

require("Entware bootstrap reaches HTTPS download without optional ash command -v builtin: PASS" in regression and
        "'command() { return 127; }'" in regression and
        'OPTWARE_TEST_WGET_LOG="$bootstrap_fixture/wget.log"' in regression,
        "missing ash-without-command Entware bootstrap integration regression")
require('s|mountpoint -q /opt|' in regression and
        's|/opt/|' in regression and
        's|/opt|' not in regression,
        "Entware bootstrap fixture must rewrite /opt path components without corrupting /optware helper paths")
require('if [ -n "${OPTWARE_TEST_TMPDIR:-}" ]; then' in regression,
        "Entware bootstrap regression must accept a host-provided directory when target ash has no mktemp")
require('OPTWARE_TEST_TMPDIR="$runtime_dir/optware-bootstrap-tests" "$busybox_bin" ash trunk/user/optware/tests/optware_bootstrap_policy.sh' in storage_workflow,
        "storage workflow must execute the Entware bootstrap regression under firmware BusyBox ash")
for path in (
    "trunk/user/optware/optware_bootstrap_policy.sh",
    "trunk/user/optware/tests/optware_bootstrap_policy.sh",
):
    path_marker = "      - " + chr(34) + path + chr(34)
    require(storage_workflow.count(path_marker) == 2,
            "storage workflow must run on both push and pull-request changes to " + path)

require("600|644|755" in optware_lifecycle,
        "Optware default publisher must allow owner-only credential modes")
require("optware_lifecycle_create_default_file /opt /opt/etc/profile 644 <<EOF" in opt_mount
        and "cat > /opt/etc/profile" not in opt_mount,
        "Optware profile defaults must use the atomic no-overwrite publisher")
require("optware_lifecycle_create_default_file /opt /opt/home/admin/.ssh/authorized_keys 600 < /etc/storage/authorized_keys" in opt_mount
        and "cp -f /etc/storage/authorized_keys /opt/home/admin/.ssh/authorized_keys" not in opt_mount
        and "chmod 600 /opt/home/admin/.ssh/authorized_keys" not in opt_mount,
        "authorized_keys must be published atomically with owner-only permissions")
require('optware_lifecycle_create_default_file "$default_root" "$secure_default" 600' in optware_startup_test
        and '[ "$(stat -c %a "$secure_default")" = 600 ]' in optware_startup_test,
        "Optware startup regression must exercise mode-600 default publication")

print("Entware root-bootstrap and legacy ipkg verified-transport source contracts: PASS")
