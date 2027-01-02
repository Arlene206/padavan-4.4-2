#!/usr/bin/env python3
"""Unit tests for fail-safe XY-C1 firmware-input detection."""
from __future__ import annotations

import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from check_xy_c1_firmware_inputs import (  # noqa: E402
    decide_firmware_build,
    has_firefly_package_changes,
    is_non_firmware_input,
)

BEFORE = "1" * 40
AFTER = "2" * 40


def result(args, code=0, stdout="", stderr=""):
    return subprocess.CompletedProcess(args, code, stdout, stderr)


class FirmwareInputPathTests(unittest.TestCase):
    def test_pid1_boot_init_checker_changes_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        checker_path = "scripts/check_dev_init_boot.py"
        self.assertIn(f'      - "{checker_path}"', workflow)
        self.assertFalse(is_non_firmware_input(checker_path))

    def test_pid1_boot_module_checker_changes_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        checker_path = "scripts/check_rc_boot_module_loads.py"
        self.assertIn(f'      - "{checker_path}"', workflow)
        self.assertFalse(is_non_firmware_input(checker_path))

    def test_each_commit_keeps_its_xy_c1_run_alive(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        self.assertIn("group: xy-c1-firmware-validation-${{ github.ref }}-${{ github.sha }}", workflow)
        self.assertIn("cancel-in-progress: false", workflow)

    def test_wing_runtime_script_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/wing/wing"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/wing/wing"))

    def test_dns_forwarder_source_triggers_firmware_validation(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/dns-forwarder/**"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/dns-forwarder/dns-forwarder.sh"))
        self.assertIn('      - "trunk/user/shared/scripts/process_lifecycle.sh"', workflow)

    def test_nfsd_runtime_script_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = "trunk/user/nfs-utils/nfsd.sh"
        self.assertEqual(workflow.count('      - "' + source_path + '"'), 1)
        self.assertFalse(is_non_firmware_input(source_path))

    def test_shared_file_lock_production_source_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/shared/src/bin_sem_asus.c"'
        # XY-C1 currently runs on push and workflow_dispatch, not pull_request.
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/shared/src/bin_sem_asus.c"))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/shared/tests/bin_sem_asus_file_lock.c"
        ))

    def test_gpio_scan_cache_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        detector = (ROOT / "scripts/check_xy_c1_firmware_inputs.py").read_text()
        for source_path in (
            "trunk/user/shared/src/gpioutils.c",
            "trunk/user/shared/src/gpioutils.h",
            "trunk/user/shared/src/gpio_scan_cache_policy.h",
            "scripts/check_gpio_scan_cache.py",
        ):
            with self.subTest(path=source_path):
                self.assertEqual(workflow.count(f'      - "{source_path}"'), 1)
                self.assertFalse(is_non_firmware_input(source_path))

        # The production source-contract checker itself is a build gate.
        self.assertIn('"scripts/check_gpio_scan_cache.py"', detector)

        # The dedicated GPIO workflow covers the host-only regression; only
        # production source/header edits should require a target cross-build.
        self.assertTrue(is_non_firmware_input(
            "trunk/user/shared/tests/gpio_scan_cache_policy.c"
        ))

    def test_networkmap_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/networkmap/**"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/networkmap/src/networkmap.c"))
        self.assertFalse(is_non_firmware_input("trunk/user/networkmap/src/networkmap_arp_policy.h"))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/networkmap/src/tests/networkmap_arp_policy.c"
        ))

    def test_xt_tcpudp_kernel_source_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = "trunk/linux-4.4.x/net/netfilter/xt_tcpudp.c"
        self.assertEqual(workflow.count(f'      - "{source_path}"'), 1)
        self.assertFalse(is_non_firmware_input(source_path))

    def test_mediatek_ethernet_production_sources_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/**"'
        self.assertEqual(workflow.count(source_path), 1)
        for path in (
            "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/mtk_eth_soc.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/mtk_mdio_clause45_policy.h",
            "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/mtk_ethsys_regmap_policy.h",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        for path in (
            "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/tests/mtk_mdio_clause45_policy.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/mediatek/tests/mtk_ethsys_regmap_policy.c",
        ):
            with self.subTest(path=path):
                self.assertTrue(is_non_firmware_input(path))

    def test_raeth_pdma_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for source_path in (
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_pdma.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_tso_map_policy.h",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_tx_wait_policy.h",
        ):
            with self.subTest(path=source_path):
                self.assertEqual(workflow.count(f'      - "{source_path}"'), 1)
                self.assertFalse(is_non_firmware_input(source_path))


    def test_raeth_mii_manager_headers_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for source_path in (
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/mii_mgr.h",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/mii_mgr_indirect_policy.h",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/mii_mgr_phy_address_policy.h",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_mdio_cl45_address_policy.h",
        ):
            with self.subTest(path=source_path):
                self.assertEqual(workflow.count(f'      - "{source_path}"'), 1)
                self.assertFalse(is_non_firmware_input(source_path))


    def test_libdisk_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/libdisk/Makefile",
            "trunk/user/libdisk/src/Makefile",
            "trunk/user/libdisk/src/*.c",
            "trunk/user/libdisk/src/*.h",
        ):
            with self.subTest(path=path):
                expected_count = 2 if path == "trunk/user/libdisk/src/Makefile" else 1
                self.assertEqual(workflow.count(f'      - "{path}"'), expected_count)
        for path in (
            "trunk/user/libdisk/src/disk_initial.c",
            "trunk/user/libdisk/src/dev_info.c",
            "trunk/user/libdisk/src/usb_info.c",
            "trunk/user/libdisk/src/disk_inventory_policy.h",
            "trunk/user/libdisk/src/usb_inventory_policy.h",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        test_path = "trunk/user/libdisk/src/tests/usb_inventory_policy.c"
        self.assertEqual(workflow.count(f'      - "{test_path}"'), 1)
        self.assertTrue(is_non_firmware_input(test_path))

    def test_manual_lan_resolver_production_inputs_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/rc/src/net_lan.c",
            "trunk/user/rc/src/manual_lan_resolver_policy.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertFalse(is_non_firmware_input(path))
        for path in (
            "trunk/user/rc/src/tests/manual_lan_resolver_policy.c",
            "scripts/check_manual_lan_resolver_route.py",
            ".github/workflows/manual-lan-resolver-route.yml",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertTrue(is_non_firmware_input(path))

    def test_qmi_owner_header_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/rc/src/modem_qmi_owner_file.h"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/rc/src/modem_qmi_owner_file.h"))

    def test_smp_affinity_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for production_path in (
            "trunk/user/rc/src/smp.c",
            "trunk/user/rc/src/smp_affinity_policy.h",
        ):
            with self.subTest(path=production_path):
                self.assertEqual(workflow.count(f'      - "{production_path}"'), 1)
                self.assertFalse(is_non_firmware_input(production_path))
        for host_only_path in (
            "trunk/user/rc/src/tests/smp_affinity_policy.c",
            "scripts/check_smp_affinity_probe_status.py",
            ".github/workflows/smp-affinity-probe-status.yml",
        ):
            with self.subTest(path=host_only_path):
                self.assertEqual(workflow.count(f'      - "{host_only_path}"'), 1)
                self.assertTrue(is_non_firmware_input(host_only_path))

    def test_wireless_guest_schedule_policy_header_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/rc/src/wireless_guest_schedule_policy.h"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input(
            "trunk/user/rc/src/wireless_guest_schedule_policy.h"
        ))


    def test_wlan_interface_lookup_inputs_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/shared/src/rtutils.c",
            "trunk/user/shared/src/wlan_ifname_lookup_policy.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count(f'      - "{path}"'), 1)
                self.assertFalse(is_non_firmware_input(path))

        test_path = "trunk/user/shared/src/tests/wlan_ifname_lookup_policy.c"
        self.assertEqual(workflow.count(f'      - "{test_path}"'), 1)
        self.assertTrue(is_non_firmware_input(test_path))

    def test_demand_ppp_address_policy_header_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/rc/src/ppp_demand_address_policy.h"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input(
            "trunk/user/rc/src/ppp_demand_address_policy.h"
        ))

    def test_igmpproxy_packaging_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/igmpproxy/**"'
        self.assertEqual(workflow.count(source_path), 1)
        for path in (
            "trunk/user/igmpproxy/Makefile",
            "trunk/user/igmpproxy/src/igmpproxy_select_fd_policy.h",
            "trunk/user/igmpproxy/patches/100-select-fd-and-mroute-init.patch",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_infosvr_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/infosvr/**"'
        self.assertEqual(workflow.count(source_path), 1)
        for path in (
            "trunk/user/infosvr/src/infosvr.c",
            "trunk/user/infosvr/src/infosvr_select_fd_policy.h",
            "trunk/user/infosvr/src/Makefile",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_nvram_cli_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/nvram/**"'
        self.assertEqual(workflow.count(source_path), 1)
        self.assertFalse(is_non_firmware_input("trunk/user/nvram/src/nvram.c"))

    def test_ralink_iapp_c_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/ralinkiappd/src/**"'
        self.assertEqual(workflow.count(source_path), 2)
        for path in (
            "trunk/user/ralinkiappd/src/rtmpiapp.c",
            "trunk/user/ralinkiappd/src/mt_iapp_util.c",
            "trunk/user/ralinkiappd/src/Makefile",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_regression_test_file_triggers_its_own_workflow(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        test_path = '      - "scripts/tests/test_xy_c1_firmware_inputs.py"'
        self.assertEqual(workflow.count(test_path), 1)
        self.assertFalse(is_non_firmware_input("scripts/tests/test_xy_c1_firmware_inputs.py"))

    def test_firefly_configure_contract_forces_package_build(self):
        path = "scripts/tests/test_firefly_configure_failure.py"
        self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(has_firefly_package_changes([path]))

    def test_rwfs_integration_checker_changes_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = "scripts/check_rwfs_mount_integration.py"
        self.assertEqual(workflow.count(f'      - "{source_path}"'), 1)
        self.assertFalse(is_non_firmware_input(source_path))

    def test_flash_mtd_proc_checker_changes_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        checker_path = "scripts/check_flash_mtd_errno_cleanup.py"
        proc_policy_path = "trunk/user/shared/src/flash_mtd_proc_policy.h"
        proc_test_path = "trunk/user/shared/src/tests/flash_mtd_ioctl_retry_policy.c"

        for path in (checker_path, proc_policy_path, proc_test_path):
            self.assertEqual(workflow.count(f'      - "{path}"'), 1)
        self.assertFalse(is_non_firmware_input(checker_path))
        self.assertFalse(is_non_firmware_input(proc_policy_path))
        self.assertTrue(is_non_firmware_input(proc_test_path))

    def test_host_only_checker_and_test_paths_skip_build(self):
        paths = [
            "scripts/check_forwarding_control_status.py",
            "scripts/tests/test_optional_app_start_status.py",
            "docs/dev-log/INDEX.md",
            "SESSION_HANDOFF.md",
            "REFACTOR_ROADMAP.md",
            "dev_log.md",
            "trunk/user/rc/src/tests/example.c",
        ]
        for path in paths:
            with self.subTest(path=path):
                self.assertTrue(is_non_firmware_input(path))

    def test_xy_c1_workflow_and_busybox_init_sources_trigger_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        workflow_path = ".github/workflows/xy-c1-firmware-validation.yml"
        self.assertEqual(workflow.count('      - "' + workflow_path + '"'), 1)
        self.assertIn('      - "trunk/user/busybox/busybox-1.24.x/init/**"', workflow)
        self.assertFalse(is_non_firmware_input(workflow_path))
        self.assertFalse(is_non_firmware_input(
            "trunk/user/busybox/busybox-1.24.x/init/init.c"
        ))
        self.assertFalse(is_non_firmware_input(
            "trunk/user/busybox/busybox-1.24.x/init/init_reap_queue.h"
        ))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/busybox/busybox-1.24.x/init/tests/init_reap_queue.c"
        ))

    def test_busybox_libarchive_tar_and_extraction_sources_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/busybox/busybox-1.24.x/archival/libarchive/get_header_tar.c",
            "trunk/user/busybox/busybox-1.24.x/archival/libarchive/tar_size_policy.h",
            "trunk/user/busybox/busybox-1.24.x/archival/libarchive/data_extract_all.c",
            "trunk/user/busybox/busybox-1.24.x/archival/libarchive/safe_extract_path.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertFalse(is_non_firmware_input(path))

    def test_dhcp_domain_codec_production_source_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/busybox/busybox-1.24.x/networking/udhcp/domain_codec.c"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_udhcpc_option_scanner_sources_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        base = "trunk/user/busybox/busybox-1.24.x/networking/udhcp/"
        for filename in ("common.c", "common.h", "option_parser_policy.h"):
            with self.subTest(filename=filename):
                path = base + filename
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertFalse(is_non_firmware_input(path))

    def test_production_sources_and_configuration_require_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        self.assertEqual(
            workflow.count('      - "trunk/user/openvpn/openvpn-cert.sh"'),
            1,
        )
        paths = [
            "trunk/user/rc/src/init.c",
            "trunk/user/openvpn/openvpn-cert.sh",
            "trunk/user/rc/src/detect_wan_arp_result_policy.h",
            "trunk/user/httpd/src/httpd.c",
            "trunk/user/shared/scripts/process_lifecycle.sh",
            "trunk/linux-4.4.x/net/ipv4/tcp.c",
            "trunk/configs/boards/XY-C1/kernel-4.4.x.config",
            "trunk/user/busybox/busybox-1.24.x/util-linux/Config.src",
            "trunk/user/busybox/busybox-1.24.x/init/init.c",
            "trunk/user/busybox/busybox-1.24.x/init/init_reap_queue.h",
            "trunk/user/rc/Makefile",
            "trunk/user/802.1x/src/config.c",
        ]
        for path in paths:
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_frp_runtime_scripts_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in ("trunk/user/frp/frp.sh", "trunk/user/frp/frp_script.sh"):
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_mtd_writer_source_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/mtd_write/src/mtd.c",
            "trunk/user/mtd_write/src/mtd_image_read.h",
            "trunk/user/mtd_write/src/mtd_seek_policy.h",
            "trunk/user/mtd_write/src/mtd_rollover_policy.h",
            "trunk/user/mtd_write/src/mtd_write_all.h",
            "trunk/user/mtd_write/src/mtd_unlock_policy.h",
            "trunk/user/mtd_write/src/mtd_dump_policy.h",
            "trunk/user/mtd_write/src/mtd_verify_policy.h",
            "trunk/user/mtd_write/src/mtd_fixup_policy.h",
            "trunk/user/mtd_write/src/mtd_strdup_policy.h",
            "trunk/user/mtd_write/src/mtd_geometry_policy.h",
            "trunk/user/mtd_write/src/mtd_type_policy.h",
            "trunk/user/mtd_write/src/mtd_write_cleanup_policy.h",
            "trunk/user/mtd_write/src/mtd_close_result_policy.h",
            "trunk/user/mtd_write/src/jffs2.c",
            "trunk/user/mtd_write/src/mtd_jffs2_io.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count(f'      - "{path}"'), 1)
                self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/mtd_write/tests/mtd_jffs2_io.c"
        ))

    def test_spindown_script_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/scripts/files/sbin/spindown.sh"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_httpd_source_tree_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/httpd/src/**"'
        self.assertEqual(workflow.count(source_path), 1)
        for path in (
            "trunk/user/httpd/src/httpd.c",
            "trunk/user/httpd/src/httpd_select_fd_policy.h",
            "trunk/user/httpd/src/ralink.c",
            "trunk/user/httpd/src/web_ex.c",
            "trunk/user/httpd/src/Makefile",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/httpd/src/tests/httpd_select_fd_policy.c"
        ))

    def test_miniupnpd_pidfile_sources_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        paths = (
            "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c",
            "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap.c",
            "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap_input_policy.h",
            "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptpinhole.c",
            "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_pinhole_policy.h",
            "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap_xml_policy.h",
            "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c",
            "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_lease_file_policy.h",
            "trunk/user/miniupnpd/miniupnpd-2.x/daemonize.c",
            "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_pidfile_policy.h",
            "trunk/user/miniupnpd/miniupnpd-2.x/Makefile.linux",
        )
        for path in paths:
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_skipdbv2_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        self.assertEqual(workflow.count('      - "trunk/user/skipdbv2/**"'), 1)
        for path in (
            "trunk/user/skipdbv2/Makefile",
            "trunk/user/skipdbv2/skipdbv2/mgr/skipd.c",
            "trunk/user/skipdbv2/skipdbv2/mgr/skipd_scheduler.c",
            "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDBSearch.c",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/skipdbv2/skipdbv2/tests/skipdb_lazy_record_oom.c"
        ))

    def test_lldt_startup_wrapper_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/lldt/src/S75lld2"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_firewall_nvram_match_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/firewall_nvram_match_policy.h"
        self.assertIn('      - "' + path + '"', workflow)
        self.assertFalse(is_non_firmware_input(path))

    def test_firewall_adbyby_restore_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/firewall_adbyby_restore_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_dnsmasq_option_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/dnsmasq_nvram_option_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 2)
        self.assertFalse(is_non_firmware_input(path))

    def test_dnsmasq_static_host_nvram_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/dnsmasq_static_host_nvram_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 2)
        self.assertFalse(is_non_firmware_input(path))

    def test_watchdog_checked_nvram_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/rc/src/services.c",
            "trunk/user/rc/src/watchdog_cpu_restart_policy.h",
            "trunk/user/rc/src/wan_nvram_status_policy.h",
        ):
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_all_rc_source_changes_reach_xy_c1_input_detector(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        self.assertEqual(workflow.count('      - "trunk/user/rc/src/**"'), 1)
        for path in (
            "trunk/user/rc/src/samba_passdb_policy.h",
            "trunk/user/rc/src/storage_home_link_policy.h",
            "trunk/user/rc/src/notify_rc.h",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/rc/src/tests/example.c"
        ))

    def test_samba_config_mode_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        paths = (
            "trunk/user/rc/src/services_stor.c",
            "trunk/user/rc/src/samba_config_mode_policy.h",
            "trunk/user/rc/src/wan_nvram_status_policy.h",
        )
        for path in paths:
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_libdisk_io_tools_reader_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/libdisk/src/disk_io_tools.c",
            "trunk/user/libdisk/src/disk_io_tools.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertFalse(is_non_firmware_input(path))

    def test_qmi_private_credentials_sources_require_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        self.assertIn('      - "trunk/user/uqmi/**"', workflow)
        self.assertIn('      - "trunk/user/rc/src/modem_qmi_credentials_file.h"', workflow)
        paths = (
            "trunk/user/uqmi/main.c",
            "trunk/user/uqmi/commands.c",
            "trunk/user/uqmi/uqmi-private-credentials.c",
            "trunk/user/uqmi/uqmi-private-credentials.h",
            "trunk/user/rc/src/usb_modem.c",
            "trunk/user/rc/src/modem_qmi_credentials_file.h",
        )
        for path in paths:
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_scutclient_credentials_overlay_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/scutclient/Makefile",
            "trunk/user/scutclient/patches/scutclient_credentials.c",
            "trunk/user/scutclient/patches/scutclient_credentials.h",
            "trunk/user/scutclient/patches/0001-private-credentials-file.patch",
        ):
            with self.subTest(path=path):
                self.assertIn('      - "' + ("trunk/user/scutclient/patches/**" if "/patches/" in path else path) + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))
    def test_scut_watchdog_flock_dependency_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/scutclient/scripts/scutclient_watchcat.sh",
            "trunk/user/busybox/busybox-1.24.x/util-linux/Config.src",
        ):
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_watchdog_policy_headers_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/rc/src/watchdog_ntp_policy.h",
            "trunk/user/rc/src/watchdog_signal_policy.h",
            "trunk/user/rc/src/detached_daemon_start_policy.h",
        ):
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)
                self.assertFalse(is_non_firmware_input(path))

        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/rc/src/watchdog_ntp_policy.h",
            "trunk/user/rc/src/watchdog_signal_policy.h",
        ):
            with self.subTest(path=path):
                self.assertIn('      - "' + path + '"', workflow)

    def test_firmware_validation_checker_changes_require_a_build(self):
        for path in (
            "scripts/check_xy_c1_firmware_inputs.py",
            "scripts/check_firmware_update_notification.py",
            "scripts/check_modem_wan_start_status.py",
            "scripts/check_dhcp6c_duid_header_staging.py",
            "scripts/check_pppoe_mwan_status.py",
            "scripts/tests/test_xy_c1_firmware_inputs.py",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))

    def test_detector_checker_change_forces_build_from_full_git_diff(self):
        def fake_git(args):
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[0] == "fetch":
                return result(args)
            if args[0] == "diff":
                return result(args, stdout=(
                    "scripts/check_xy_c1_firmware_inputs.py\0"
                    "scripts/tests/test_xy_c1_firmware_inputs.py\0"
                ))
            self.fail("unexpected git args: " + repr(args))

        changed, paths, reason = decide_firmware_build(
            "push", BEFORE, AFTER, fake_git
        )
        self.assertTrue(changed)
        self.assertEqual(paths, [
            "scripts/check_xy_c1_firmware_inputs.py",
            "scripts/tests/test_xy_c1_firmware_inputs.py",
        ])
        self.assertIn("firmware production inputs changed", reason)

    def test_non_push_events_fail_safe_to_build(self):
        for event in ("workflow_dispatch", "pull_request", ""):
            changed, paths, reason = decide_firmware_build(
                event, BEFORE, AFTER, lambda args: self.fail("git must not run")
            )
            self.assertTrue(changed)
            self.assertEqual(paths, [])
            self.assertIn("full build", reason)

    def test_invalid_or_initial_before_sha_fails_safe(self):
        for before in ("", "not-a-sha", "0" * 40):
            with self.subTest(before=before):
                calls = []
                changed, paths, reason = decide_firmware_build(
                    "push", before, AFTER,
                    lambda args: calls.append(args) or self.fail("git must not run"),
                )
                self.assertTrue(changed)
                self.assertEqual(paths, [])
                self.assertIn("fail-safe", reason)
                self.assertEqual(calls, [])

    def test_full_git_diff_detects_product_change_without_event_commit_array(self):
        calls = []
        def fake_git(args):
            calls.append(args)
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[:3] == ["fetch", "--no-tags", "--depth=1"]:
                return result(args)
            if args[:2] == ["diff", "--name-only"]:
                return result(args, stdout=(
                    ".github/workflows/xy-c1-firmware-validation.yml\0"
                    "trunk/user/rc/src/init.c\0"
                ))
            self.fail("unexpected git args: " + repr(args))

        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertTrue(changed)
        self.assertEqual(paths, [
            ".github/workflows/xy-c1-firmware-validation.yml",
            "trunk/user/rc/src/init.c",
        ])
        self.assertIn("production inputs changed", reason)
        self.assertEqual(calls[0], ["rev-parse", "HEAD"])
        self.assertEqual(calls[1], ["fetch", "--no-tags", "--depth=1", "origin", BEFORE])
        self.assertEqual(calls[2], ["diff", "--name-only", "--no-renames", "-z", BEFORE, AFTER])

    def test_xy_c1_workflow_only_push_triggers_build(self):
        def fake_git(args):
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[0] == "fetch":
                return result(args)
            if args[0] == "diff":
                return result(args, stdout=(
                    ".github/workflows/xy-c1-firmware-validation.yml\0"
                ))
            self.fail("unexpected git args: " + repr(args))

        changed, paths, reason = decide_firmware_build(
            "push", BEFORE, AFTER, fake_git
        )
        self.assertTrue(changed)
        self.assertEqual(paths, [".github/workflows/xy-c1-firmware-validation.yml"])
        self.assertIn("production inputs changed", reason)

    def test_web_ui_asset_push_triggers_firmware_build(self):
        def fake_git(args):
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[0] == "fetch":
                return result(args)
            if args[0] == "diff":
                return result(args, stdout=(
                    "trunk/user/www/n56u_ribbon_fixed/Advanced_WAN_Content.asp\0"
                    "trunk/user/www/n56u_ribbon_fixed/disk_folder_tree.js\0"
                ))
            self.fail("unexpected git args: " + repr(args))

        changed, paths, reason = decide_firmware_build(
            "push", BEFORE, AFTER, fake_git
        )
        self.assertTrue(changed)
        self.assertEqual(paths, [
            "trunk/user/www/n56u_ribbon_fixed/Advanced_WAN_Content.asp",
            "trunk/user/www/n56u_ribbon_fixed/disk_folder_tree.js",
        ])
        self.assertIn("production inputs changed", reason)

    def test_documentation_only_push_skips_build(self):
        def fake_git(args):
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[0] == "fetch":
                return result(args)
            if args[0] == "diff":
                return result(args, stdout=(
                    "SESSION_HANDOFF.md\0"
                    "scripts/check_optional_app_start_status.py\0"
                ))
            self.fail("unexpected git args: " + repr(args))

        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertFalse(changed)
        self.assertEqual(len(paths), 2)
        self.assertIn("no firmware production input changed", reason)

    def test_empty_successful_diff_skips_build(self):
        def fake_git(args):
            if args[:2] == ["rev-parse", "HEAD"]:
                return result(args, stdout=AFTER + "\n")
            if args[0] in ("fetch", "diff"):
                return result(args)
            self.fail("unexpected git args: " + repr(args))
        changed, paths, _ = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertFalse(changed)
        self.assertEqual(paths, [])

    def test_fetch_failure_fails_safe(self):
        def fake_git(args):
            if args[0] == "rev-parse":
                return result(args, stdout=AFTER + "\n")
            return result(args, code=1, stderr="fetch failed")
        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertTrue(changed)
        self.assertEqual(paths, [])
        self.assertIn("fail-safe", reason)

    def test_diff_failure_fails_safe(self):
        def fake_git(args):
            if args[0] == "rev-parse":
                return result(args, stdout=AFTER + "\n")
            if args[0] == "fetch":
                return result(args)
            return result(args, code=1, stderr="diff failed")
        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertTrue(changed)
        self.assertEqual(paths, [])
        self.assertIn("fail-safe", reason)

    def test_checkout_sha_mismatch_fails_safe(self):
        def fake_git(args):
            return result(args, stdout=BEFORE + "\n")
        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertTrue(changed)
        self.assertEqual(paths, [])
        self.assertIn("fail-safe", reason)

    def test_git_timeout_exception_fails_safe(self):
        def fake_git(args):
            if args[0] == "rev-parse":
                return result(args, stdout=AFTER + "\n")
            raise subprocess.TimeoutExpired(["git", *args], 60)
        changed, paths, reason = decide_firmware_build("push", BEFORE, AFTER, fake_git)
        self.assertTrue(changed)
        self.assertEqual(paths, [])
        self.assertIn("fail-safe", reason)

    def test_raeth_receive_backends_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_hwlro.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_rss.c",
            "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_target_policy.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count('      - "' + path + '"'), 1)
                self.assertFalse(is_non_firmware_input(path))

    def test_raeth_receive_length_policy_header_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_length_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_pppoe_mwan_runtime_inputs_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        package_make = (ROOT / "trunk/user/pppoe/Makefile").read_text()
        for path in (
            "trunk/user/pppoe/detect.sh",
            "trunk/user/pppoe/mwan.sh",
            "trunk/user/pppoe/Makefile",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count(f'      - "{path}"'), 1)
                self.assertFalse(is_non_firmware_input(path))

        # The detector is installed into the firmware image by the package
        # romfs target, so its runtime changes must not be host-only checks.
        self.assertIn(
            "$(INSTALL_BIN) ./detect.sh $(ROMFSDIR)/usr/bin/detect.sh",
            package_make,
        )

    def test_openvpn_start_rollback_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/openvpn_start_rollback_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_vpn_client_control_fifo_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/vpn_client_control_fifo.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

    def test_ppp_callback_link_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/ppp_callback_link_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 2)
        self.assertFalse(is_non_firmware_input(path))

    def test_ppp_option_value_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        header_path = "trunk/user/rc/src/ppp_option_value_policy.h"
        test_path = "trunk/user/rc/src/tests/ppp_option_value_policy.c"
        self.assertEqual(workflow.count(f'      - "{header_path}"'), 2)
        self.assertFalse(is_non_firmware_input(header_path))
        self.assertEqual(workflow.count(f'      - "{test_path}"'), 2)
        self.assertTrue(is_non_firmware_input(test_path))

    def test_wan6_teardown_policy_header_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/rc/src/wan6_teardown_policy.h"
        self.assertEqual(workflow.count('      - "' + path + '"'), 2)
        self.assertFalse(is_non_firmware_input(path))


    def test_udhcp_arp_probe_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        header_path = (
            "trunk/user/busybox/busybox-1.24.x/networking/udhcp/"
            "udhcp_arp_probe_policy.h"
        )
        test_path = (
            "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/"
            "udhcp_arp_probe_policy.c"
        )
        self.assertEqual(workflow.count('      - "' + header_path + '"'), 1)
        self.assertFalse(is_non_firmware_input(header_path))
        self.assertEqual(workflow.count('      - "' + test_path + '"'), 1)
        self.assertTrue(is_non_firmware_input(test_path))

    def test_busybox_start_stop_daemon_pid_policy_triggers_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c",
            "trunk/user/busybox/busybox-1.24.x/libbb/procps.c",
            "trunk/user/busybox/busybox-1.24.x/libbb/procps_io_policy.h",
            "trunk/user/busybox/busybox-1.24.x/include/libbb.h",
            "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_pid_policy.h",
        ):
            with self.subTest(path=path):
                self.assertEqual(workflow.count(f'      - "{path}"'), 1)
                self.assertFalse(is_non_firmware_input(path))

    def test_busybox_killall_inventory_paths_trigger_xy_c1_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        for path in (
            "trunk/user/busybox/busybox-1.24.x/procps/kill.c",
            "trunk/user/busybox/busybox-1.24.x/include/procps_pidlist_policy.h",
        ):
            with self.subTest(path=path):
                self.assertIn(f'      - "{path}"', workflow)
                self.assertFalse(is_non_firmware_input(path))

    def test_xl2tpd_production_package_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        trigger = '      - "trunk/user/xl2tpd/**"'
        self.assertEqual(workflow.count(trigger), 1)

        # xl2tpd is unconditionally included in firmware userland and its
        # package installs the daemon into /usr/sbin, so production edits
        # must reach the target cross-build rather than host-only CI.
        user_make = (ROOT / "trunk/user/Makefile").read_text()
        package_make = (ROOT / "trunk/user/xl2tpd/Makefile").read_text()
        self.assertIn("+= xl2tpd", user_make)
        self.assertIn("BuildPackage,xl2tpd", package_make)
        self.assertFalse(is_non_firmware_input("trunk/user/xl2tpd/src/xl2tpd.c"))
        self.assertFalse(is_non_firmware_input(
            "trunk/user/xl2tpd/src/xl2tpd_pidfile_policy.h"
        ))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/xl2tpd/src/tests/xl2tpd_pidfile_policy.c"
        ))

    def test_libav_shared_links_use_the_cross_compiler_driver(self):
        makefile = (ROOT / "trunk/libs/libav/Makefile").read_text()
        rules = (ROOT / "trunk/rules.mk").read_text()
        package_rules = (ROOT / "trunk/include/package.mk").read_text()
        self.assertIn('--cc="$(CC)"', makefile)
        self.assertIn('--ld="$(CC)"', makefile)
        linker_override = makefile.index("TARGET_LD:=$(TARGET_CC)")
        self.assertLess(
            makefile.index("include $(ROOTDIR)/rules.mk"),
            linker_override,
        )
        self.assertLess(
            linker_override,
            makefile.index("include $(INCLUDE_DIR)/package.mk"),
        )
        self.assertIn('LD="$(TARGET_LD)"', rules)
        self.assertIn("$(TARGET_CONFIGURE_OPTS)", package_rules)
        self.assertIn(
            "$(if $(LIBS_BUILD_SHARED),--enable-shared,--disable-shared)",
            makefile,
        )

    def test_firefly_optional_package_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        trigger = '      - "trunk/user/firefly/**"'
        self.assertEqual(workflow.count(trigger), 1)

        user_make = (ROOT / "trunk/user/Makefile").read_text()
        package_make = (ROOT / "trunk/user/firefly/Makefile").read_text()
        template = (ROOT / "trunk/configs/templates/XY-C1.config").read_text()
        self.assertIn("dir_$(CONFIG_FIRMWARE_INCLUDE_FIREFLY)", user_make)
        self.assertIn("SRC_NAME=mt-daapd-svn", package_make)
        self.assertIn("CONFIG_FIRMWARE_INCLUDE_FIREFLY=n", template)

        source_path = "trunk/user/firefly/mt-daapd-svn/src/os-unix.c"
        test_path = "trunk/user/firefly/mt-daapd-svn/src/tests/firefly_pidfile_policy.c"
        self.assertFalse(is_non_firmware_input(source_path))
        self.assertTrue(is_non_firmware_input(test_path))
        self.assertTrue(has_firefly_package_changes([source_path]))
        self.assertFalse(has_firefly_package_changes([test_path]))

        libav_source = "trunk/libs/libav/Makefile"
        self.assertTrue(has_firefly_package_changes([libav_source]))
        self.assertTrue(has_firefly_package_changes([
            "trunk/libs/libav/ffmpeg-0.11.x/configure"
        ]))
        self.assertFalse(has_firefly_package_changes([
            "trunk/libs/libav/ffmpeg-0.11.x/tests/regression.c"
        ]))
        self.assertIn('      - "trunk/libs/libav/**"', workflow)
        self.assertFalse(is_non_firmware_input(libav_source))

        sqlite_source = "trunk/libs/libsqlite/Makefile"
        self.assertFalse(is_non_firmware_input(sqlite_source))
        self.assertTrue(has_firefly_package_changes([sqlite_source]))
        self.assertIn('      - "trunk/libs/libsqlite/Makefile"', workflow)

        # Firefly configure enables iconv, SQLite3, FLAC and FFmpeg;
        # libid3tag is staged explicitly and its configure probe links -lz.
        dependency_paths = (
            ("trunk/libs/libflac/Makefile", '      - "trunk/libs/libflac/**"'),
            ("trunk/libs/libiconv/Makefile", '      - "trunk/libs/libiconv/**"'),
            ("trunk/libs/libid3tag/Makefile", '      - "trunk/libs/libid3tag/**"'),
            ("trunk/libs/libz/Makefile", '      - "trunk/libs/libz/**"'),
        )
        for dependency_path, workflow_path in dependency_paths:
            with self.subTest(dependency=dependency_path):
                self.assertFalse(is_non_firmware_input(dependency_path))
                self.assertTrue(
                    has_firefly_package_changes([dependency_path]),
                    dependency_path,
                )
                self.assertIn(workflow_path, workflow)

        self.assertIn(
            "FIREFLY_CHANGED: ${{ steps.firmware_inputs.outputs.firefly_changed }}",
            workflow,
        )
        self.assertIn("CONFIG_FIRMWARE_INCLUDE_FIREFLY=y", workflow)
        self.assertIn("trap restore_template EXIT", workflow)
        self.assertIn("grep -q '^CONFIG_FIRMWARE_INCLUDE_FIREFLY=y$' \"$template\"", workflow)
        self.assertEqual(workflow.count("      - name: Verify TRX output"), 1)
        self.assertEqual(workflow.count("      - name: Report host-only validation"), 1)
        self.assertIn("Firefly was enabled only in this temporary CI configuration.", workflow)

    def test_vsftpd_production_sources_trigger_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        source_path = '      - "trunk/user/vsftpd/src/**"'
        self.assertEqual(workflow.count(source_path), 1)
        for path in (
            "trunk/user/vsftpd/src/vsf_privsock_fd_policy.h",
            "trunk/user/vsftpd/src/sysdeputil.c",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_non_firmware_input(path))
        self.assertTrue(is_non_firmware_input(
            "trunk/user/vsftpd/src/tests/privsock_fd_header_standalone.c"
        ))


    def test_ntpd_receive_source_triggers_xy_c1_firmware_build(self):
        workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
        path = "trunk/user/busybox/busybox-1.24.x/networking/ntpd.c"
        self.assertEqual(workflow.count('      - "' + path + '"'), 1)
        self.assertFalse(is_non_firmware_input(path))

if __name__ == "__main__":
    unittest.main(verbosity=2)
