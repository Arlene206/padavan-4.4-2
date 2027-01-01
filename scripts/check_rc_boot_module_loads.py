#!/usr/bin/env python3
"""Verify boot module and service launch results reach init_router() health reporting."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


source = (RC / "rc.c").read_text()
policy = (RC / "wireless_module_load_policy.h").read_text()
common = (RC / "common_ex.c").read_text()
rc_header = (RC / "rc.h").read_text()

normalizer = body(
    policy,
    "rc_module_name_sysfs_normalize(const char *module_name, char *normalized,"
)
assert "module_name[i] == '-'" in normalizer
assert "? '_' : module_name[i]" in normalizer
assert "ENAMETOOLONG" in normalizer and "EINVAL" in normalizer

for signature in (
    "module_parameter_path(char *path",
    "is_module_loaded_status(const char *module_name)",
    "get_module_refcount(const char *module_name)",
):
    assert "rc_module_name_sysfs_normalize" in body(common, signature), signature

shared_loader = body(
    common,
    "module_smart_load_verified(const char *module_name, const char *module_param)"
)
assert "rc_module_load_verified(module_name, module_param, &ops)" in shared_loader
assert "module_smart_load," in shared_loader
assert "is_module_loaded_status" in shared_loader
assert "if (status != 0)\n\t\terrno = status;" in shared_loader
assert "module_smart_load_verified(const char *module_name, const char *module_param);" in rc_header

assert "loaded = ops->is_loaded(module_name);" in policy
assert "if (loaded < 0)" in policy
load_policy = body(policy, "rc_module_load_verified(const char *module_name, const char *module_param,")
unload_policy = body(policy, "rc_module_unload_verified(const char *module_name, int recurse_unload,")
assert load_policy.count("return rc_module_probe_error_errno(loaded);") == 2
assert unload_policy.count("return rc_module_probe_error_errno(loaded);") == 2
probe_error = body(policy, "rc_module_probe_error_errno(int probe_status)")
assert "probe_status == INT_MIN ? EIO : -probe_status;" in probe_error
assert "return loaded == 1 ? 0 : EIO;" in policy
assert '"/sys/module/%s"' in common and "opendir(mod_path)" in common
assert "if (errno == ENOENT)" in common
assert "return is_module_loaded_status(module_name) > 0;" in common

for signature, expected_call in (
    ("load_boot_module(const char *module_name, const char *module_param)",
     "module_smart_load_verified(module_name, module_param)"),
    ("load_wireless_module(const char *module_name)",
     "module_smart_load_verified(module_name, NULL)"),
):
    loader = " ".join(body(source, signature).split())
    assert expected_call in loader, signature
    assert "module_smart_load, is_module_loaded_status" not in loader, signature

for signature, calls in (
    ("load_usb_modules(void)", (
        'load_boot_module("usblp", NULL)',
        'load_boot_module("usb_storage", NULL)',
        'load_boot_module("xhci_hcd", xhci_param)',
        'load_boot_module("xhci_mtk", NULL)',
        'load_boot_module("ehci_hcd", NULL)',
        'load_boot_module("ohci_hcd", NULL)',
    )),
    ("load_ata_modules(void)", ('load_boot_module("ahci", NULL)',)),
    ("load_mmc_modules(void)", (
        'load_boot_module("mmc_block", NULL)',
        'load_boot_module("sdhci", NULL)',
        'load_boot_module("sdhci-pltfm", NULL)',
        'load_boot_module("mt7621-sd", NULL)',
    )),
    ("load_crypto_modules(void)", ('load_boot_module("mtk_aes", NULL)',)),
    ("load_ipset_modules(void)", (
        'load_boot_module("xt_set", NULL)',
        'load_boot_module("ip_set_hash_ip", NULL)',
        'load_boot_module("ip_set_hash_mac", NULL)',
        'load_boot_module("ip_set_hash_net", NULL)',
    )),
):
    function = body(source, signature)
    for call in calls:
        assert call in function, f"{signature}: missing checked call {call}"
    if "return start_status;" in function:
        assert "rc_first_service_start_status(start_status," in function, signature
    else:
        assert "return load_boot_module(" in function, signature

init = body(source, "init_router(void)")
assert "boot_modules_status = load_wireless_modules();" in init
for group in ("load_mmc_modules()", "load_usb_modules()", "load_ata_modules()",
              "load_crypto_modules()", "load_ipset_modules()"):
    assert f"boot_modules_status, {group});" in init, f"init_router must aggregate {group}"
assert "rwfs_mount_status = mount_rwfs_partition();" in init
assert "int nvram_restore_optional_status = 0;" in init
assert "nvram_restore_defaults(&nvram_restore_optional_status)" in init
assert "boot_services_status = nvram_restore_optional_status;" in init
assert "boot_services_status = rc_first_service_start_status(" in init
assert "one or more unavailable hardware modules" in init

normalized_init = " ".join(init.split())
assert "boot_services_status, rwfs_mount_status);" in normalized_init
assert "boot_services_status, boot_modules_status);" in normalized_init
assert normalized_init.index("boot_services_status = nvram_restore_optional_status;") < normalized_init.index("boot_services_status, rwfs_mount_status);") < normalized_init.index("boot_services_status, boot_modules_status);")
for name, call, errno_name in (
    ("detect_link_start_status", "start_detect_link()", "detect_link_start_errno"),
    ("detect_internet_start_status", "start_detect_internet(0)", "detect_internet_start_errno"),
    ("dnsmasq_start_status", "start_dns_dhcpd(is_ap_mode)", None),
):
    assert f"{name} = {call};" in normalized_init, (
        f"init_router must capture {call}"
    )
    if errno_name:
        assert f"int {errno_name} = errno;" in normalized_init, (
            f"init_router must capture {name} errno before diagnostics"
        )
        assert (
            f"rc_service_start_status_with_errno( boot_services_status, {name}, {errno_name});"
            in normalized_init
        ), f"init_router must aggregate {name} with its captured errno"
        assert f"boot_services_status, {name});" not in normalized_init, (
            f"init_router must not discard {name} errno"
        )
    else:
        assert f"boot_services_status, {name});" in normalized_init, (
            f"init_router must aggregate {name}"
        )

# start_wins() has a -1/errno ABI, so preserve errno before logging or other work.
assert "int wins_start_status, wins_start_errno;" in normalized_init
assert (
    "errno = 0; wins_start_status = start_wins(); "
    "wins_start_errno = errno;"
) in normalized_init
wins_start_call = normalized_init.index("wins_start_status = start_wins();")
wins_errno_capture = normalized_init.index(
    "wins_start_errno = errno;", wins_start_call
)
wins_diagnostic = normalized_init.index(
    '"WINS boot startup failed (status=%d, errno=%d)"',
    wins_errno_capture,
)
wins_aggregate = normalized_init.index(
    "rc_service_start_status_with_errno( "
    "boot_services_status, wins_start_status, wins_start_errno);",
    wins_diagnostic,
)
assert wins_start_call < wins_errno_capture < wins_diagnostic < wins_aggregate, (
    "init_router must capture WINS errno before diagnostics and aggregate it"
)
assert "boot_services_status, wins_start_status);" not in normalized_init, (
    "init_router must not discard WINS errno"
)

assert normalized_init.count("logger_start_status = start_logger(1);") == 2
assert normalized_init.count(
    "rc_service_start_status_with_errno( boot_services_status, "
    "logger_start_status, logger_start_errno);"
) == 2, "both mutually exclusive logger paths must preserve startup errno"
assert "boot_services_status, logger_start_status);" not in normalized_init

assert "int wan_start_errno;" in normalized_init
assert (
    "errno = 0; wan_start_status = start_wan_with_remote_service_status( "
    "&wan_remote_service_status); wan_start_errno = errno;"
) in normalized_init, "init_router must snapshot WAN startup errno immediately"
assert (
    "rc_service_start_status_with_errno( boot_services_status, "
    "wan_start_status, wan_start_errno);"
) in normalized_init, "init_router must normalize WAN startup's -1/errno result"
assert "boot_services_status, wan_start_status);" not in normalized_init

assert "one or more boot service startup operations failed" in init
assert "int wireless_auth_rollback_status = 0;" in init
assert "int wireless_auth_rollback_errno = 0;" in normalized_init
service_call = (
    "int service_start_status = start_services_once( is_ap_mode, "
    "&wireless_auth_rollback_status, &wireless_auth_rollback_errno);"
)
assert service_call in normalized_init
assert (
    "boot_services_status = rc_first_service_start_status("
    "boot_services_status, service_start_status);"
) in normalized_init
fatal_gate = normalized_init.index("if (wireless_auth_rollback_status != 0)")
fatal_return = normalized_init.index("return INIT_ROUTER_RESULT_FATAL;", fatal_gate)
for later in ("notify_leds_detect_link()", "start_rwfs_optware()",
              'system("/usr/bin/copyscripts.sh")'):
    assert fatal_return < normalized_init.index(later), (
        "incomplete authenticator rollback must stop boot before " + later
    )

print("RC boot module and service result aggregation contracts: PASS")
