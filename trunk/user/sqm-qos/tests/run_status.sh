name: Process inventory and lifecycle fail-closed regression

on:
  push:
    paths:
      - ".github/workflows/process-lifecycle-regression.yml"
      - ".github/workflows/xy-c1-firmware-validation.yml"
      - "scripts/audit_process_lifecycle.py"
      - "scripts/check_dev_init_boot.py"
      - "scripts/check_optware_lifecycle_lock.py"
      - "trunk/user/optware/opt-opkg-upd.sh"
      - "trunk/user/optware/optware_bootstrap_policy.sh"
      - "trunk/user/optware/tests/optware_bootstrap_policy.sh"
      - "scripts/check_optware_installer_security.py"
      - "trunk/user/optware/opt-ipkg-upd.sh"
      - "trunk/user/optware/ipkg.sh"
      - "trunk/user/optware/opt-start.sh"
      - "trunk/user/optware/Makefile"
      - "trunk/user/optware/ipkg_transport_policy.sh"
      - "trunk/user/optware/tests/ipkg_transport_policy.sh"
      - "trunk/configs/boards/busybox.config"
      - "trunk/user/optware/opt-umount.sh"
      - "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_lock.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_startup.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_teardown.sh"
      - "trunk/user/scripts/files/usr/bin/copyscripts.sh"
      - "trunk/user/scripts/tests/copyscripts_ca_status.sh"
      - "scripts/check_crontab_startup_status.py"
      - "scripts/check_firmware_update_notification.py"
      - "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh"
      - "trunk/user/sqm-qos/tests/run_status.sh"
      - "trunk/user/shared/src/notify_rc.c"
      - "trunk/user/shared/src/tests/notify_rc_status.c"
      - "trunk/user/shared/src/rc_notify_queue.h"
      - "trunk/user/shared/src/tests/rc_notify_queue.c"
      - "scripts/check_guest_lan_isolation_status.py"
      - "scripts/check_miniupnpd_lifecycle_lock.py"
      - "scripts/check_modem_wan_start_status.py"
      - "scripts/check_optional_app_start_status.py"
      - "scripts/check_process_lifecycle_integration.py"
      - "scripts/check_rwfs_mount_integration.py"
      - "scripts/check_smartdns_lifecycle.py"
      - "trunk/user/smartdns/**"
      - "scripts/check_sshd_firewall_status.py"
      - "trunk/user/LPRng/src/src/common/lpd.c"
      - "trunk/user/LPRng/src/src/include/lpd_pidfile_policy.h"
      - "trunk/user/LPRng/src/src/include/lpd_select_error_policy.h"
      - "trunk/user/LPRng/src/src/tests/lpd_pidfile_policy.c"
      - "trunk/user/adbyby/adbyby.sh"
      - "trunk/user/adbyby/tests/adbyby_start_postcondition.sh"
      - "trunk/user/adbyby/tests/adbyby_stop_postcondition.sh"
      - "trunk/user/busybox/Makefile"
      - "trunk/user/busybox/busybox-1.24.x/networking/telnetd.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/procps.c"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/crond.c"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/crond_child_wait_policy.h"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/tests/crond_child_wait_policy.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/find_pid_by_name.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/procps_io_policy.h"
      - "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_io_policy.c"
      - "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c"
      - "trunk/user/busybox/busybox-1.24.x/sysklogd/klogd.c"
      - "trunk/user/busybox/busybox-1.24.x/sysklogd/syslogd.c"
      - "trunk/user/dropbear/Makefile"
      - "trunk/user/dropbear/sshd.sh"
      - "trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh"
      - "trunk/user/httpd/src/web_ex.c"
      - "trunk/user/iperf3/Makefile"
      - "trunk/user/iperf3/iperf3.sh"
      - "trunk/user/iperf3/tests/iperf3_process_lifecycle.sh"
      - "trunk/user/lldt/src/main.c"
      - "trunk/user/lldt/src/osl-linux.c"
      - "trunk/user/lldt/src/lldt_pidfile_policy.h"
      - "trunk/user/lldt/src/tests/lldt_pidfile_policy.c"
      - "trunk/user/lldt/src/lldt_config_path_policy.h"
      - "trunk/user/lldt/src/lldt_config_parse_policy.h"
      - "trunk/user/lldt/src/tests/lldt_config_path_policy.c"
      - "trunk/user/mentohust/scripts/mentohust.sh"
      - "trunk/user/openssh/sshd.sh"
      - "trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh"
      - "trunk/user/openssh/Makefile"
      - "trunk/user/pppd/ppp-2.4.7/pppd/main.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_pidfile_policy.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_wait_retry_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_wait_retry_policy.c"
      - "scripts/check_pppd_reap_wait.py"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/passprompt.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/winbind.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/pptp/pptp.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_passprompt_exit_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_passprompt_io_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_io_policy.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_exit_policy.c"
      - "scripts/check_pppd_passprompt.py"
      - "trunk/user/ralinkiappd/iappd.sh"
      - "trunk/user/ralinkiappd/tests/iappd_lifecycle.sh"
      - "trunk/user/rc/src/auth.c"
      - "trunk/user/lanauth/src/**"
      - "trunk/user/rc/src/auth_kabinet_restart_policy.h"
      - "trunk/user/rc/src/tests/auth_kabinet_restart_policy.c"
      - "trunk/user/rc/src/common_ex.c"
      - "trunk/user/rc/src/rc_user_config_copy_policy.h"
      - "trunk/user/rc/src/dnsmasq_safe_read.h"
      - "trunk/user/rc/src/dnsmasq_file.h"
      - "trunk/user/rc/src/tests/dnsmasq_file.c"
      - "trunk/user/rc/src/ralink.c"
      - "trunk/user/rc/src/tests/rc_user_config_copy_policy.c"
      - "trunk/user/rc/src/pagecache_reclaim_policy.h"
      - "trunk/user/rc/src/tests/pagecache_reclaim_policy.c"
      - "trunk/user/rc/src/char_to_ascii_policy.h"
      - "trunk/user/rc/src/tests/char_to_ascii_policy.c"
      - "trunk/user/rc/src/ddns_restart_policy.h"
      - "trunk/user/rc/src/detect_internet.c"
      - "trunk/user/rc/src/detect_link.c"
      - "trunk/user/rc/src/detect_wan.c"
      - "trunk/user/rc/src/detect_wan_udhcpc_policy.h"
      - "trunk/user/rc/src/firefly_config_file.h"
      - "trunk/user/rc/src/hwnat_config_policy.h"
      - "trunk/user/rc/src/igmpproxy_config_file.h"
      - "trunk/user/rc/src/iptv_proxy_altnet_policy.h"
      - "trunk/user/rc/src/iptv_proxy_nvram_policy.h"
      - "trunk/user/rc/src/iptv_proxy_enable_port_policy.h"
      - "trunk/user/rc/src/tests/iptv_proxy_enable_port_policy.c"
      - "trunk/user/rc/src/init.c"
      - "trunk/user/rc/src/init_mdev_config_file.h"
      - "trunk/user/rc/src/tests/init_mdev_config_file.c"
      - "trunk/user/rc/src/pid1_clock_policy.h"
      - "trunk/user/rc/src/tests/pid1_clock_policy.c"
      - "trunk/user/rc/src/pid1_console_policy.h"
      - "trunk/user/rc/src/tests/pid1_console_policy.c"
      - "trunk/user/rc/src/tests/pid1_signal_policy.c"
      - "trunk/user/rc/src/pid1_signal_policy.h"
      - "trunk/user/rc/src/boot_device_node_policy.h"
      - "trunk/user/rc/src/tests/boot_device_node_policy.c"
      - "trunk/user/rc/src/init_mdev_retry_policy.h"
      - "trunk/user/rc/src/init_router_result_policy.h"
      - "trunk/user/rc/src/tests/init_router_result_policy.c"
      - "trunk/user/rc/src/tcp_tweaks_policy.h"
      - "trunk/user/rc/src/tests/tcp_tweaks_policy.c"
      - "trunk/user/rc/src/libc_gai_policy.h"
      - "trunk/user/rc/src/tests/libc_gai_policy.c"
      - "trunk/user/rc/src/tests/init_mdev_retry_policy.c"
      - "trunk/user/rc/src/ipv6_global_conf_policy.h"
      - "trunk/user/rc/src/lan_addr6_reload_policy.h"
      - "trunk/user/rc/src/logger_start_policy.h"
      - "trunk/user/rc/src/minidlna_config_file.h"
      - "trunk/user/rc/src/config_file_sync.h"
      - "trunk/user/rc/src/miniupnpd_lifecycle_lock.h"
      - "trunk/user/rc/src/miniupnpd_config_file.h"
      - "trunk/user/rc/src/miniupnpd_presentation_url.h"
      - "trunk/user/rc/src/modem_wan_start_policy.h"
      - "trunk/user/rc/src/msd_lite_config_file.h"
      - "trunk/user/rc/src/net.c"
      - "trunk/user/rc/src/net6.c"
      - "trunk/user/rc/src/net_lan.c"
      - "trunk/user/rc/src/bridge_init_policy.h"
      - "trunk/user/rc/src/tests/bridge_init_policy.c"
      - "trunk/user/rc/src/net_lan6.c"
      - "trunk/user/rc/src/net_wan.c"
      - "trunk/user/rc/src/lan_kernel_name_policy.h"
      - "trunk/user/rc/src/tests/lan_kernel_name_policy.c"
      - "trunk/user/rc/src/net_wifi.c"
      - "trunk/user/802.1x/src/rtdot1x.c"
      - "trunk/user/802.1x/src/config.c"
      - "trunk/user/rc/src/optional_daemon_policy.h"
      - "trunk/user/rc/src/tests/optional_daemon_policy.c"
      - "trunk/user/rc/src/pppoe_relay_policy.h"
      - "trunk/user/rc/src/process_presence_start_policy.h"
      - "trunk/user/802.1x/src/auth_startup_handshake.h"
      - "trunk/user/rc/src/router_mode_nvram_policy.h"
      - "trunk/user/rc/src/tests/router_mode_nvram_policy.c"
      - "trunk/user/rc/src/rc_nvram_legacy_migration_policy.h"
      - "trunk/user/rc/src/tests/rc_nvram_legacy_migration_policy.c"
      - "trunk/user/rc/src/rc.c"
      - "trunk/user/rc/src/detached_exec_start.h"
      - "trunk/user/rc/src/tests/detached_exec_start.c"
      - "trunk/user/rc/src/firmware_update_stop_policy.h"
      - "trunk/user/rc/src/tests/firmware_update_stop_policy.c"
      - "trunk/user/rc/src/firmware_update_service_snapshot_policy.h"
      - "trunk/user/rc/src/tests/firmware_update_service_snapshot_policy.c"
      - "trunk/user/rc/src/wan_nvram_status_policy.h"
      - "trunk/user/rc/src/tests/wan_nvram_status_policy.c"
      - "trunk/user/rc/src/rc.h"
      - "trunk/user/rc/src/rc_nvram_policy.h"
      - "trunk/user/rc/src/tests/nvram_restore_policy.c"
      - "trunk/user/shared/src/nvram_linux.c"
      - "trunk/user/shared/src/nvram_linux.h"
      - "trunk/user/shared/src/rtutils.c"
      - "trunk/user/shared/src/rtutils.h"
      - "trunk/user/shared/src/wlan_nvram_write_policy.h"
      - "trunk/user/shared/src/wlan_nvram_read_policy.h"
      - "trunk/user/shared/tests/wlan_nvram_write_policy.c"
      - "trunk/user/rc/src/rc_notify_batch_policy.h"
      - "trunk/user/rc/src/rstats.c"
      - "trunk/user/rc/src/service_lifecycle_policy.h"
      - "trunk/user/rc/src/service_start_status.h"
      - "trunk/user/rc/src/crontab_update_status.h"
      - "trunk/user/rc/src/service_wait_policy.h"
      - "trunk/user/rc/src/services.c"
      - "trunk/user/rc/src/services_ex.c"
      - "trunk/user/rc/src/inadyn_lifecycle_lock.h"
      - "trunk/user/rc/src/tests/inadyn_lifecycle_lock.c"
      - "trunk/user/rc/src/services_stor.c"
      - "trunk/user/rc/src/service_daemon_wait_policy.h"
      - "trunk/user/rc/src/services_usb.c"
      - "trunk/user/rc/src/usb_printer_executable_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_executable_policy.c"
      - "trunk/user/rc/src/usb_printer_child_reap_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_child_reap_policy.c"
      - "trunk/user/rc/src/usb_printer_p910nd_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_p910nd_policy.c"
      - "trunk/user/rc/src/usb_printer_nvram_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_nvram_policy.c"
      - "trunk/user/p910nd/p910nd.c"
      - "trunk/user/rc/src/sshd_daemon_policy.h"
      - "trunk/user/rc/src/firewall_nvram_match_policy.h"
      - "trunk/user/rc/src/storage_rwfs_mount_policy.h"
      - "trunk/user/rc/src/tests/ddns_restart_policy.c"
      - "trunk/user/rc/src/tests/detect_wan_udhcpc_policy.c"
      - "trunk/user/rc/src/tests/file_write_status.c"
      - "trunk/user/rc/src/tests/firefly_config_file.c"
      - "trunk/user/rc/src/tests/hwnat_config_policy.c"
      - "trunk/user/rc/src/tests/igmpproxy_config_file.c"
      - "trunk/user/rc/src/tests/ipv6_global_conf_policy.c"
      - "trunk/user/rc/src/tests/lan_addr6_reload_policy.c"
      - "trunk/user/rc/src/tests/logger_start_policy.c"
      - "trunk/user/rc/src/tests/minidlna_config_file.c"
      - "trunk/user/rc/src/tests/miniupnpd_lifecycle_lock.c"
      - "trunk/user/rc/src/tests/miniupnpd_config_file.c"
      - "trunk/user/rc/src/tests/miniupnpd_presentation_url.c"
      - "trunk/user/rc/src/tests/modem_wan_start_policy.c"
      - "trunk/user/rc/src/tests/msd_lite_config_file.c"
      - "trunk/user/rc/src/tests/pppoe_relay_policy.c"
      - "trunk/user/rc/src/tests/process_presence_start_policy.c"
      - "trunk/user/rc/src/detached_daemon_start_policy.h"
      - "trunk/user/rc/src/tests/detached_daemon_start_policy.c"
      - "trunk/user/802.1x/src/tests/auth_startup_handshake.c"
      - "trunk/user/rc/src/tests/rc_notify_batch_policy.c"
      - "trunk/user/rc/src/tests/service_lifecycle_policy.c"
      - "trunk/user/rc/src/tests/service_start_status.c"
      - "trunk/user/rc/src/tests/crontab_update_status.c"
      - "trunk/user/rc/src/tests/service_wait_policy.c"
      - "trunk/user/rc/src/tests/sshd_daemon_policy.c"
      - "trunk/user/rc/src/tests/storage_rwfs_mount_policy.c"
      - "trunk/user/rc/src/tests/udhcpc_script_link_policy.c"
      - "trunk/user/rc/src/tests/upnp_restart_policy.c"
      - "trunk/user/rc/src/tests/vpn_server_restart_policy.c"
      - "trunk/user/rc/src/tests/wan_route_flush_policy.c"
      - "trunk/user/rc/src/tests/watchdog_cpu_restart_policy.c"
      - "trunk/user/rc/src/tests/watchdog_process_executable_policy.c"
      - "trunk/user/rc/src/tests/wireless_guest_isolation_policy.c"
      - "trunk/user/rc/src/tests/wireless_module_load_policy.c"
      - "trunk/user/rc/src/module_refcount_policy.h"
      - "trunk/user/rc/src/tests/module_refcount_policy.c"
      - "trunk/user/rc/src/tests/xupnpd_config_file.c"
      - "trunk/user/rc/src/udhcpc_script_link_policy.h"
      - "trunk/user/rc/src/upnp_restart_policy.h"
      - "trunk/user/rc/src/usb_modem.c"
      - "trunk/user/rc/src/vpn_client.c"
      - "trunk/user/rc/src/vpn_server.c"
      - "trunk/user/rc/src/ppp_options_file.h"
      - "trunk/user/rc/src/tests/ppp_options_file.c"
      - "trunk/user/rc/src/net_ppp.c"
      - "trunk/user/rc/src/tests/switch_device_node_policy.c"
      - "trunk/user/rc/src/switch_device_node_policy.h"
      - "trunk/user/rc/src/switch_mtk_esw.c"
      - "trunk/user/rc/src/switch_rtl8367.c"
      - "trunk/user/rc/src/smp.c"
      - "trunk/user/rc/src/smp_affinity_policy.h"
      - "trunk/user/rc/src/tests/smp_affinity_policy.c"
      - "trunk/user/rc/src/ppp_callback_state_file.h"
      - "trunk/user/rc/src/ppp_callback_generation_policy.h"
      - "trunk/user/rc/src/tests/ppp_callback_state_file.c"
      - "trunk/user/rc/src/ppp_option_value_policy.h"
      - "trunk/user/rc/src/tests/ppp_option_value_policy.c"
      - "scripts/check_vpn_credential_files.py"
      - "trunk/user/rc/src/vpn_server_restart_policy.h"
      - "trunk/user/rc/src/wan_mtu_setup_policy.h"
      - "trunk/user/rc/src/wan_route_flush_policy.h"
      - "trunk/user/rc/src/watchdog.c"
      - "trunk/user/rc/src/timezone_env_policy.h"
      - "trunk/user/rc/src/storage_time_file_policy.h"
      - "trunk/user/rc/src/tests/storage_time_file_policy.c"
      - "trunk/user/rc/src/tests/timezone_env_policy.c"
      - "trunk/user/rc/src/watchdog_cpu_restart_policy.h"
      - "trunk/user/rc/src/watchdog_process_executable_policy.h"
      - "trunk/user/rc/src/wireless_guest_isolation_policy.h"
      - "trunk/user/rc/src/wireless_module_load_policy.h"
      - "trunk/user/rc/src/xupnpd_config_file.h"
      - "trunk/user/scripts/files/sbin/dev_init.sh"
      - "trunk/user/scripts/files/usr/bin/autostart.sh"
      - "trunk/user/scripts/tests/autostart_optional_start_status.sh"
      - "trunk/user/scripts/tests/dev_init_boot_policy.sh"
      - "trunk/user/scripts/files/sbin/check_crontab.sh"
      - "trunk/user/scripts/tests/check_crontab_status.sh"
      - "trunk/user/scutclient/scripts/scutclient.sh"
      - "trunk/user/scutclient/scripts/scutclient_status_file.sh"
      - "trunk/user/scutclient/Makefile"
      - "trunk/user/scutclient/patches/**"
      - "trunk/user/scutclient/tests/scutclient_credentials_test.c"
      - "trunk/user/scripts/tests/auth_client_nvram_read_failure.sh"
      - "trunk/user/shared/Makefile"
      - "trunk/user/shared/scripts/process_lifecycle.sh"
      - "trunk/user/shared/src/Makefile"
      - "trunk/user/shared/src/file_write_status.h"
      - "trunk/user/shared/src/pids.c"
      - "trunk/user/shared/src/pids_presence_policy.h"
      - "trunk/user/shared/src/process_inventory.c"
      - "trunk/user/shared/src/process_inventory.h"
      - "trunk/user/shared/src/process_io_retry_policy.h"
      - "trunk/user/shared/src/process_readdir_policy.h"
      - "trunk/user/shared/src/tests/process_readdir_policy.c"
      - "trunk/user/shared/src/process_pidfile.c"
      - "trunk/user/shared/src/flash_mtd.c"
      - "trunk/user/shared/src/process_pidfile.h"
      - "trunk/user/shared/src/process_pidfile_record.h"
      - "trunk/user/shared/src/net_ifstats_policy.h"
      - "trunk/user/shared/src/netutils.c"
      - "trunk/user/shared/src/netutils.h"
      - "trunk/user/shared/src/usb_modem_wan_policy.h"
      - "trunk/user/shared/src/ap_mode_read_policy.h"
      - "trunk/user/shared/src/tests/ap_mode_read_policy.c"
      - "trunk/user/shared/src/tests/net_ifstats_policy.c"
      - "trunk/user/shared/src/shutils.h"
      - "trunk/user/shared/src/shutils.c"
      - "trunk/user/shared/src/shutils_sync_wait_policy.h"
      - "trunk/user/shared/src/shutils_waitfor_fd_policy.h"
      - "trunk/user/shared/src/tests/shutils_sync_wait_policy.c"
      - "trunk/user/shared/src/tests/shutils_waitfor_fd_policy.c"
      - "trunk/user/shared/src/shutils_pidfile_policy.h"
      - "trunk/user/shared/src/tests/shutils_pidfile_policy.c"
      - "trunk/user/shared/src/passwd_temp_file_policy.h"
      - "trunk/user/shared/src/router_account_nvram_policy.h"
      - "trunk/user/shared/src/tests/passwd_temp_file_policy.c"
      - "trunk/user/shared/src/tests/pids_presence_policy.c"
      - "trunk/user/shared/src/tests/process_inventory.c"
      - "trunk/user/shared/src/tests/process_pidfile.c"
      - "trunk/user/shared/src/tests/process_pidfile_record.c"
      - "trunk/user/shared/tests/process_lifecycle.sh"
      - "trunk/user/ttyd/tests/ttyd_lifecycle.sh"
      - "trunk/user/aria2/aria.sh"
      - "trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh"
      - "trunk/user/ttyd/ttyd.sh"
      - "trunk/user/vlmcsd/vlmcsd.sh"
      - "trunk/user/transmission/transmission.sh"
      - "trunk/user/transmission/tests/stop_pid_snapshot.sh"
      - "trunk/user/transmission/tests/reload_status.sh"
      - "trunk/user/transmission/tests/tls_verification.sh"
      - "trunk/user/transmission/tests/storage_path_symlink.sh"
      - "trunk/user/transmission/tests/nvram_read_fail_closed.sh"
      - "trunk/user/wireguard/wireguard.sh"
      - "trunk/user/wireguard/tests/wireguard_lifecycle.sh"
      - "trunk/user/aliddns/aliddns.sh"
      - "trunk/user/aliddns/tests/aliddns_lifecycle.sh"
      - "trunk/user/scripts/files/usr/bin/ap_script.sh"
      - "trunk/user/scripts/tests/ap_script_lock_cleanup.sh"

  pull_request:
    paths:
      - "trunk/user/rc/src/timezone_env_policy.h"
      - "trunk/user/rc/src/storage_time_file_policy.h"
      - "trunk/user/rc/src/tests/storage_time_file_policy.c"
      - "trunk/user/rc/src/tests/timezone_env_policy.c"
      - ".github/workflows/process-lifecycle-regression.yml"
      - "trunk/user/scripts/tests/auth_client_nvram_read_failure.sh"
      - ".github/workflows/xy-c1-firmware-validation.yml"
      - "scripts/audit_process_lifecycle.py"
      - "scripts/check_dev_init_boot.py"
      - "scripts/check_optware_lifecycle_lock.py"
      - "trunk/user/optware/opt-opkg-upd.sh"
      - "trunk/user/optware/optware_bootstrap_policy.sh"
      - "trunk/user/optware/tests/optware_bootstrap_policy.sh"
      - "scripts/check_optware_installer_security.py"
      - "trunk/user/optware/opt-ipkg-upd.sh"
      - "trunk/user/optware/ipkg.sh"
      - "trunk/user/optware/opt-start.sh"
      - "trunk/user/optware/Makefile"
      - "trunk/user/optware/ipkg_transport_policy.sh"
      - "trunk/user/optware/tests/ipkg_transport_policy.sh"
      - "trunk/configs/boards/busybox.config"
      - "trunk/user/optware/opt-umount.sh"
      - "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_lock.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_startup.sh"
      - "trunk/user/scripts/tests/optware_lifecycle_teardown.sh"
      - "trunk/user/scripts/files/usr/bin/copyscripts.sh"
      - "trunk/user/scripts/tests/copyscripts_ca_status.sh"
      - "scripts/check_crontab_startup_status.py"
      - "scripts/check_firmware_update_notification.py"
      - "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh"
      - "trunk/user/sqm-qos/tests/run_status.sh"
      - "trunk/user/shared/src/notify_rc.c"
      - "trunk/user/shared/src/tests/notify_rc_status.c"
      - "trunk/user/shared/src/rc_notify_queue.h"
      - "trunk/user/shared/src/tests/rc_notify_queue.c"
      - "scripts/check_guest_lan_isolation_status.py"
      - "scripts/check_miniupnpd_lifecycle_lock.py"
      - "scripts/check_modem_wan_start_status.py"
      - "scripts/check_optional_app_start_status.py"
      - "scripts/check_process_lifecycle_integration.py"
      - "scripts/check_rwfs_mount_integration.py"
      - "scripts/check_smartdns_lifecycle.py"
      - "trunk/user/smartdns/**"
      - "scripts/check_sshd_firewall_status.py"
      - "trunk/user/LPRng/src/src/common/lpd.c"
      - "trunk/user/LPRng/src/src/include/lpd_pidfile_policy.h"
      - "trunk/user/LPRng/src/src/include/lpd_select_error_policy.h"
      - "trunk/user/LPRng/src/src/tests/lpd_pidfile_policy.c"
      - "trunk/user/adbyby/adbyby.sh"
      - "trunk/user/adbyby/tests/adbyby_start_postcondition.sh"
      - "trunk/user/adbyby/tests/adbyby_stop_postcondition.sh"
      - "trunk/user/busybox/Makefile"
      - "trunk/user/busybox/busybox-1.24.x/networking/telnetd.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/procps.c"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/crond.c"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/crond_child_wait_policy.h"
      - "trunk/user/busybox/busybox-1.24.x/miscutils/tests/crond_child_wait_policy.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/find_pid_by_name.c"
      - "trunk/user/busybox/busybox-1.24.x/libbb/procps_io_policy.h"
      - "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_io_policy.c"
      - "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c"
      - "trunk/user/busybox/busybox-1.24.x/sysklogd/klogd.c"
      - "trunk/user/busybox/busybox-1.24.x/sysklogd/syslogd.c"
      - "trunk/user/dropbear/Makefile"
      - "trunk/user/dropbear/sshd.sh"
      - "trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh"
      - "trunk/user/httpd/src/web_ex.c"
      - "trunk/user/iperf3/Makefile"
      - "trunk/user/iperf3/iperf3.sh"
      - "trunk/user/iperf3/tests/iperf3_process_lifecycle.sh"
      - "trunk/user/lldt/src/main.c"
      - "trunk/user/lldt/src/osl-linux.c"
      - "trunk/user/lldt/src/lldt_pidfile_policy.h"
      - "trunk/user/lldt/src/tests/lldt_pidfile_policy.c"
      - "trunk/user/lldt/src/lldt_config_path_policy.h"
      - "trunk/user/lldt/src/lldt_config_parse_policy.h"
      - "trunk/user/lldt/src/tests/lldt_config_path_policy.c"
      - "trunk/user/mentohust/scripts/mentohust.sh"
      - "trunk/user/openssh/sshd.sh"
      - "trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh"
      - "trunk/user/openssh/Makefile"
      - "trunk/user/pppd/ppp-2.4.7/pppd/main.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_pidfile_policy.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_wait_retry_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_wait_retry_policy.c"
      - "scripts/check_pppd_reap_wait.py"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/passprompt.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/winbind.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/plugins/pptp/pptp.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_passprompt_exit_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/pppd_passprompt_io_policy.h"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_io_policy.c"
      - "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_exit_policy.c"
      - "scripts/check_pppd_passprompt.py"
      - "trunk/user/ralinkiappd/iappd.sh"
      - "trunk/user/ralinkiappd/tests/iappd_lifecycle.sh"
      - "trunk/user/rc/src/auth.c"
      - "trunk/user/lanauth/src/**"
      - "trunk/user/rc/src/auth_kabinet_restart_policy.h"
      - "trunk/user/rc/src/tests/auth_kabinet_restart_policy.c"
      - "trunk/user/rc/src/common_ex.c"
      - "trunk/user/rc/src/rc_user_config_copy_policy.h"
      - "trunk/user/rc/src/dnsmasq_safe_read.h"
      - "trunk/user/rc/src/dnsmasq_file.h"
      - "trunk/user/rc/src/tests/dnsmasq_file.c"
      - "trunk/user/rc/src/ralink.c"
      - "trunk/user/rc/src/tests/rc_user_config_copy_policy.c"
      - "trunk/user/rc/src/pagecache_reclaim_policy.h"
      - "trunk/user/rc/src/tests/pagecache_reclaim_policy.c"
      - "trunk/user/rc/src/char_to_ascii_policy.h"
      - "trunk/user/rc/src/tests/char_to_ascii_policy.c"
      - "trunk/user/rc/src/ddns_restart_policy.h"
      - "trunk/user/rc/src/detect_internet.c"
      - "trunk/user/rc/src/detect_link.c"
      - "trunk/user/rc/src/detect_wan.c"
      - "trunk/user/rc/src/detect_wan_udhcpc_policy.h"
      - "trunk/user/rc/src/firefly_config_file.h"
      - "trunk/user/rc/src/hwnat_config_policy.h"
      - "trunk/user/rc/src/igmpproxy_config_file.h"
      - "trunk/user/rc/src/iptv_proxy_altnet_policy.h"
      - "trunk/user/rc/src/iptv_proxy_nvram_policy.h"
      - "trunk/user/rc/src/iptv_proxy_enable_port_policy.h"
      - "trunk/user/rc/src/tests/iptv_proxy_enable_port_policy.c"
      - "trunk/user/rc/src/init.c"
      - "trunk/user/rc/src/init_mdev_config_file.h"
      - "trunk/user/rc/src/tests/init_mdev_config_file.c"
      - "trunk/user/rc/src/pid1_clock_policy.h"
      - "trunk/user/rc/src/tests/pid1_clock_policy.c"
      - "trunk/user/rc/src/pid1_console_policy.h"
      - "trunk/user/rc/src/tests/pid1_console_policy.c"
      - "trunk/user/rc/src/tests/pid1_signal_policy.c"
      - "trunk/user/rc/src/pid1_signal_policy.h"
      - "trunk/user/rc/src/boot_device_node_policy.h"
      - "trunk/user/rc/src/tests/boot_device_node_policy.c"
      - "trunk/user/rc/src/init_mdev_retry_policy.h"
      - "trunk/user/rc/src/init_router_result_policy.h"
      - "trunk/user/rc/src/tests/init_router_result_policy.c"
      - "trunk/user/rc/src/tcp_tweaks_policy.h"
      - "trunk/user/rc/src/tests/tcp_tweaks_policy.c"
      - "trunk/user/rc/src/libc_gai_policy.h"
      - "trunk/user/rc/src/tests/libc_gai_policy.c"
      - "trunk/user/rc/src/tests/init_mdev_retry_policy.c"
      - "trunk/user/rc/src/ipv6_global_conf_policy.h"
      - "trunk/user/rc/src/lan_addr6_reload_policy.h"
      - "trunk/user/rc/src/logger_start_policy.h"
      - "trunk/user/rc/src/minidlna_config_file.h"
      - "trunk/user/rc/src/config_file_sync.h"
      - "trunk/user/rc/src/miniupnpd_lifecycle_lock.h"
      - "trunk/user/rc/src/miniupnpd_config_file.h"
      - "trunk/user/rc/src/miniupnpd_presentation_url.h"
      - "trunk/user/rc/src/modem_wan_start_policy.h"
      - "trunk/user/rc/src/msd_lite_config_file.h"
      - "trunk/user/rc/src/net.c"
      - "trunk/user/rc/src/net6.c"
      - "trunk/user/rc/src/net_lan.c"
      - "trunk/user/rc/src/bridge_init_policy.h"
      - "trunk/user/rc/src/tests/bridge_init_policy.c"
      - "trunk/user/rc/src/net_lan6.c"
      - "trunk/user/rc/src/net_wan.c"
      - "trunk/user/rc/src/lan_kernel_name_policy.h"
      - "trunk/user/rc/src/tests/lan_kernel_name_policy.c"
      - "trunk/user/rc/src/net_wifi.c"
      - "trunk/user/802.1x/src/rtdot1x.c"
      - "trunk/user/802.1x/src/config.c"
      - "trunk/user/rc/src/optional_daemon_policy.h"
      - "trunk/user/rc/src/tests/optional_daemon_policy.c"
      - "trunk/user/rc/src/pppoe_relay_policy.h"
      - "trunk/user/rc/src/process_presence_start_policy.h"
      - "trunk/user/802.1x/src/auth_startup_handshake.h"
      - "trunk/user/rc/src/router_mode_nvram_policy.h"
      - "trunk/user/rc/src/tests/router_mode_nvram_policy.c"
      - "trunk/user/rc/src/rc_nvram_legacy_migration_policy.h"
      - "trunk/user/rc/src/tests/rc_nvram_legacy_migration_policy.c"
      - "trunk/user/rc/src/rc.c"
      - "trunk/user/rc/src/detached_exec_start.h"
      - "trunk/user/rc/src/tests/detached_exec_start.c"
      - "trunk/user/rc/src/firmware_update_stop_policy.h"
      - "trunk/user/rc/src/tests/firmware_update_stop_policy.c"
      - "trunk/user/rc/src/firmware_update_service_snapshot_policy.h"
      - "trunk/user/rc/src/tests/firmware_update_service_snapshot_policy.c"
      - "trunk/user/rc/src/wan_nvram_status_policy.h"
      - "trunk/user/rc/src/tests/wan_nvram_status_policy.c"
      - "trunk/user/rc/src/rc.h"
      - "trunk/user/rc/src/rc_nvram_policy.h"
      - "trunk/user/rc/src/tests/nvram_restore_policy.c"
      - "trunk/user/shared/src/nvram_linux.c"
      - "trunk/user/shared/src/nvram_linux.h"
      - "trunk/user/shared/src/rtutils.c"
      - "trunk/user/shared/src/rtutils.h"
      - "trunk/user/shared/src/wlan_nvram_write_policy.h"
      - "trunk/user/shared/src/wlan_nvram_read_policy.h"
      - "trunk/user/shared/tests/wlan_nvram_write_policy.c"
      - "trunk/user/rc/src/rc_notify_batch_policy.h"
      - "trunk/user/rc/src/rstats.c"
      - "trunk/user/rc/src/service_lifecycle_policy.h"
      - "trunk/user/rc/src/service_start_status.h"
      - "trunk/user/rc/src/crontab_update_status.h"
      - "trunk/user/rc/src/service_wait_policy.h"
      - "trunk/user/rc/src/services.c"
      - "trunk/user/rc/src/services_ex.c"
      - "trunk/user/rc/src/inadyn_lifecycle_lock.h"
      - "trunk/user/rc/src/tests/inadyn_lifecycle_lock.c"
      - "trunk/user/rc/src/services_stor.c"
      - "trunk/user/rc/src/service_daemon_wait_policy.h"
      - "trunk/user/rc/src/services_usb.c"
      - "trunk/user/rc/src/usb_printer_executable_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_executable_policy.c"
      - "trunk/user/rc/src/usb_printer_child_reap_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_child_reap_policy.c"
      - "trunk/user/rc/src/usb_printer_p910nd_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_p910nd_policy.c"
      - "trunk/user/rc/src/usb_printer_nvram_policy.h"
      - "trunk/user/rc/src/tests/usb_printer_nvram_policy.c"
      - "trunk/user/p910nd/p910nd.c"
      - "trunk/user/rc/src/sshd_daemon_policy.h"
      - "trunk/user/rc/src/firewall_nvram_match_policy.h"
      - "trunk/user/rc/src/storage_rwfs_mount_policy.h"
      - "trunk/user/rc/src/tests/ddns_restart_policy.c"
      - "trunk/user/rc/src/tests/detect_wan_udhcpc_policy.c"
      - "trunk/user/rc/src/tests/file_write_status.c"
      - "trunk/user/rc/src/tests/firefly_config_file.c"
      - "trunk/user/rc/src/tests/hwnat_config_policy.c"
      - "trunk/user/rc/src/tests/igmpproxy_config_file.c"
      - "trunk/user/rc/src/tests/ipv6_global_conf_policy.c"
      - "trunk/user/rc/src/tests/lan_addr6_reload_policy.c"
      - "trunk/user/rc/src/tests/logger_start_policy.c"
      - "trunk/user/rc/src/tests/minidlna_config_file.c"
      - "trunk/user/rc/src/tests/miniupnpd_lifecycle_lock.c"
      - "trunk/user/rc/src/tests/miniupnpd_config_file.c"
      - "trunk/user/rc/src/tests/miniupnpd_presentation_url.c"
      - "trunk/user/rc/src/tests/modem_wan_start_policy.c"
      - "trunk/user/rc/src/tests/msd_lite_config_file.c"
      - "trunk/user/rc/src/tests/pppoe_relay_policy.c"
      - "trunk/user/rc/src/tests/process_presence_start_policy.c"
      - "trunk/user/rc/src/detached_daemon_start_policy.h"
      - "trunk/user/rc/src/tests/detached_daemon_start_policy.c"
      - "trunk/user/802.1x/src/tests/auth_startup_handshake.c"
      - "trunk/user/rc/src/tests/rc_notify_batch_policy.c"
      - "trunk/user/rc/src/tests/service_lifecycle_policy.c"
      - "trunk/user/rc/src/tests/service_start_status.c"
      - "trunk/user/rc/src/tests/crontab_update_status.c"
      - "trunk/user/rc/src/tests/service_wait_policy.c"
      - "trunk/user/rc/src/tests/sshd_daemon_policy.c"
      - "trunk/user/rc/src/tests/storage_rwfs_mount_policy.c"
      - "trunk/user/rc/src/tests/udhcpc_script_link_policy.c"
      - "trunk/user/rc/src/tests/upnp_restart_policy.c"
      - "trunk/user/rc/src/tests/vpn_server_restart_policy.c"
      - "trunk/user/rc/src/tests/wan_route_flush_policy.c"
      - "trunk/user/rc/src/tests/watchdog_cpu_restart_policy.c"
      - "trunk/user/rc/src/tests/watchdog_process_executable_policy.c"
      - "trunk/user/rc/src/tests/wireless_guest_isolation_policy.c"
      - "trunk/user/rc/src/tests/wireless_module_load_policy.c"
      - "trunk/user/rc/src/module_refcount_policy.h"
      - "trunk/user/rc/src/tests/module_refcount_policy.c"
      - "trunk/user/rc/src/tests/xupnpd_config_file.c"
      - "trunk/user/rc/src/udhcpc_script_link_policy.h"
      - "trunk/user/rc/src/upnp_restart_policy.h"
      - "trunk/user/rc/src/usb_modem.c"
      - "trunk/user/rc/src/vpn_client.c"
      - "trunk/user/rc/src/vpn_server.c"
      - "trunk/user/rc/src/ppp_options_file.h"
      - "trunk/user/rc/src/tests/ppp_options_file.c"
      - "trunk/user/rc/src/net_ppp.c"
      - "trunk/user/rc/src/tests/switch_device_node_policy.c"
      - "trunk/user/rc/src/switch_device_node_policy.h"
      - "trunk/user/rc/src/switch_mtk_esw.c"
      - "trunk/user/rc/src/switch_rtl8367.c"
      - "trunk/user/rc/src/smp.c"
      - "trunk/user/rc/src/smp_affinity_policy.h"
      - "trunk/user/rc/src/tests/smp_affinity_policy.c"
      - "trunk/user/rc/src/ppp_callback_state_file.h"
      - "trunk/user/rc/src/ppp_callback_generation_policy.h"
      - "trunk/user/rc/src/tests/ppp_callback_state_file.c"
      - "trunk/user/rc/src/ppp_option_value_policy.h"
      - "trunk/user/rc/src/tests/ppp_option_value_policy.c"
      - "scripts/check_vpn_credential_files.py"
      - "trunk/user/rc/src/vpn_server_restart_policy.h"
      - "trunk/user/rc/src/wan_mtu_setup_policy.h"
      - "trunk/user/rc/src/wan_route_flush_policy.h"
      - "trunk/user/rc/src/watchdog.c"
      - "trunk/user/rc/src/watchdog_cpu_restart_policy.h"
      - "trunk/user/rc/src/watchdog_process_executable_policy.h"
      - "trunk/user/rc/src/wireless_guest_isolation_policy.h"
      - "trunk/user/rc/src/wireless_module_load_policy.h"
      - "trunk/user/rc/src/xupnpd_config_file.h"
      - "trunk/user/scripts/files/sbin/dev_init.sh"
      - "trunk/user/scripts/files/usr/bin/autostart.sh"
      - "trunk/user/scripts/tests/autostart_optional_start_status.sh"
      - "trunk/user/scripts/tests/dev_init_boot_policy.sh"
      - "trunk/user/scripts/files/sbin/check_crontab.sh"
      - "trunk/user/scripts/tests/check_crontab_status.sh"
      - "trunk/user/scutclient/scripts/scutclient.sh"
      - "trunk/user/scutclient/scripts/scutclient_status_file.sh"
      - "trunk/user/scutclient/Makefile"
      - "trunk/user/scutclient/patches/**"
      - "trunk/user/scutclient/tests/scutclient_credentials_test.c"
      - "trunk/user/shared/Makefile"
      - "trunk/user/shared/scripts/process_lifecycle.sh"
      - "trunk/user/shared/src/Makefile"
      - "trunk/user/shared/src/file_write_status.h"
      - "trunk/user/shared/src/pids.c"
      - "trunk/user/shared/src/pids_presence_policy.h"
      - "trunk/user/shared/src/process_inventory.c"
      - "trunk/user/shared/src/process_inventory.h"
      - "trunk/user/shared/src/process_io_retry_policy.h"
      - "trunk/user/shared/src/process_readdir_policy.h"
      - "trunk/user/shared/src/tests/process_readdir_policy.c"
      - "trunk/user/shared/src/process_pidfile.c"
      - "trunk/user/shared/src/flash_mtd.c"
      - "trunk/user/shared/src/process_pidfile.h"
      - "trunk/user/shared/src/process_pidfile_record.h"
      - "trunk/user/shared/src/net_ifstats_policy.h"
      - "trunk/user/shared/src/netutils.c"
      - "trunk/user/shared/src/netutils.h"
      - "trunk/user/shared/src/usb_modem_wan_policy.h"
      - "trunk/user/shared/src/ap_mode_read_policy.h"
      - "trunk/user/shared/src/tests/ap_mode_read_policy.c"
      - "trunk/user/shared/src/tests/net_ifstats_policy.c"
      - "trunk/user/shared/src/shutils.h"
      - "trunk/user/shared/src/shutils.c"
      - "trunk/user/shared/src/shutils_sync_wait_policy.h"
      - "trunk/user/shared/src/shutils_waitfor_fd_policy.h"
      - "trunk/user/shared/src/tests/shutils_sync_wait_policy.c"
      - "trunk/user/shared/src/tests/shutils_waitfor_fd_policy.c"
      - "trunk/user/shared/src/shutils_pidfile_policy.h"
      - "trunk/user/shared/src/tests/shutils_pidfile_policy.c"
      - "trunk/user/shared/src/passwd_temp_file_policy.h"
      - "trunk/user/shared/src/router_account_nvram_policy.h"
      - "trunk/user/shared/src/tests/passwd_temp_file_policy.c"
      - "trunk/user/shared/src/tests/pids_presence_policy.c"
      - "trunk/user/shared/src/tests/process_inventory.c"
      - "trunk/user/shared/src/tests/process_pidfile.c"
      - "trunk/user/shared/src/tests/process_pidfile_record.c"
      - "trunk/user/shared/tests/process_lifecycle.sh"
      - "trunk/user/ttyd/tests/ttyd_lifecycle.sh"
      - "trunk/user/aria2/aria.sh"
      - "trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh"
      - "trunk/user/ttyd/ttyd.sh"
      - "trunk/user/vlmcsd/vlmcsd.sh"
      - "trunk/user/transmission/transmission.sh"
      - "trunk/user/transmission/tests/stop_pid_snapshot.sh"
      - "trunk/user/transmission/tests/reload_status.sh"
      - "trunk/user/transmission/tests/tls_verification.sh"
      - "trunk/user/transmission/tests/storage_path_symlink.sh"
      - "trunk/user/transmission/tests/nvram_read_fail_closed.sh"
      - "trunk/user/wireguard/wireguard.sh"
      - "trunk/user/wireguard/tests/wireguard_lifecycle.sh"
      - "trunk/user/aliddns/aliddns.sh"
      - "trunk/user/aliddns/tests/aliddns_lifecycle.sh"
      - "trunk/user/scripts/files/usr/bin/ap_script.sh"
      - "trunk/user/scripts/tests/ap_script_lock_cleanup.sh"

permissions:
  contents: read

concurrency:
  group: process-lifecycle-regression-${{ github.ref }}
  cancel-in-progress: true

jobs:
  process-lifecycle-regression:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Inventory all tracked process lifecycle consumers
        run: |
          python3 scripts/audit_process_lifecycle.py --self-test
          python3 scripts/audit_process_lifecycle.py --repo-root . --revision HEAD --output-dir "$RUNNER_TEMP/process-lifecycle-inventory"
          python3 - "$RUNNER_TEMP/process-lifecycle-inventory/process-lifecycle-inventory.json" <<'PY'
          import json
          import sys

          report = json.load(open(sys.argv[1], encoding="utf-8"))
          print("PROCESS LIFECYCLE INVENTORY:", report["revision"])
          print("Coverage:", json.dumps(report["coverage"], sort_keys=True))
          for symbol in ("pids", "is_dns_dhcpd_run", "dnsmasq_process_status",
                          "kill_pidfile", "kill_pidfile_s"):
              hits = report["api_symbols"][symbol]["hits"]
              calls = [hit for hit in hits if hit["role"] == "call_or_macro"]
              print(f"\n{symbol}: {len(hits)} lexical occurrences; {len(calls)} call candidates")
              for hit in calls:
                  print(f"  {hit['path']}:{hit['line']}: {hit['context']}")
          commands = report["lifecycle_categories"]["process_commands"]["hits"]
          killall = [hit for hit in commands if hit["token"] == "killall"]
          print(f"\nkillall command candidates: {len(killall)}")
          for hit in killall[:120]:
              print(f"  {hit['path']}:{hit['line']}: {hit['context']}")
          if len(killall) > 120:
              print(f"  ... {len(killall) - 120} additional candidates in the full report")
          PY
      - name: Validate SmartDNS process-state and stop postconditions
        run: |
          set -eu
          sh -n trunk/user/smartdns/smartdns.sh
          sh -n trunk/user/smartdns/smartdns_process_lifecycle.sh
          sh -n trunk/user/smartdns/tests/smartdns_process_lifecycle.sh
          sh trunk/user/smartdns/tests/smartdns_process_lifecycle.sh
          python3 scripts/check_smartdns_lifecycle.py
      - name: Validate Adbyby stop postcondition and cleanup gate
        run: |
          set -eu
          sh -n trunk/user/adbyby/adbyby.sh
          sh -n trunk/user/adbyby/tests/adbyby_stop_postcondition.sh
          sh trunk/user/adbyby/tests/adbyby_stop_postcondition.sh
      - name: Validate Adbyby detached startup readiness and restart status
        run: |
          set -eu
          sh -n trunk/user/adbyby/adbyby.sh
          sh -n trunk/user/adbyby/tests/adbyby_start_postcondition.sh
          sh trunk/user/adbyby/tests/adbyby_start_postcondition.sh
      - name: Validate iperf3 fail-closed server lifecycle and signal errors
        run: |
          set -eu
          sh -n trunk/user/iperf3/iperf3.sh
          sh -n trunk/user/iperf3/tests/iperf3_process_lifecycle.sh
          sh trunk/user/iperf3/tests/iperf3_process_lifecycle.sh
      - name: Run fail-closed shared shell process lifecycle regression
        run: |
          set -eu
          sh -n trunk/user/shared/scripts/process_lifecycle.sh
          sh -n trunk/user/shared/tests/process_lifecycle.sh
          sh trunk/user/shared/tests/process_lifecycle.sh
      - name: Compile and run BusyBox procps interrupted-open/read policy regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer \
            -I trunk/user/busybox/busybox-1.24.x/libbb \
            trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_io_policy.c \
            -o "$RUNNER_TEMP/busybox-procps-io-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/busybox-procps-io-policy"
      - name: Compile and run legacy procps readdir error regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer \
            -I trunk/user/shared/src \
            trunk/user/shared/src/tests/process_readdir_policy.c \
            -o "$RUNNER_TEMP/process-readdir-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/process-readdir-policy"
      - name: Verify BusyBox procfs readers use bounded interrupted-open retries
        run: |
          python3 - <<'PY'
          from pathlib import Path

          source = Path(
              "trunk/user/busybox/busybox-1.24.x/libbb/procps.c"
          ).read_text()
          start = source.index("static int read_to_buf(")
          opening = source.index("{", start)
          depth = 0
          for position in range(opening, len(source)):
              if source[position] == "{":
                  depth += 1
              elif source[position] == "}":
                  depth -= 1
                  if depth == 0:
                      body = source[opening + 1:position]
                      break
          else:
              raise AssertionError("read_to_buf body is incomplete")
          assert "procps_open_with_retry(filename, O_RDONLY)" in body
          policy = Path(
              "trunk/user/busybox/busybox-1.24.x/libbb/procps_io_policy.h"
          ).read_text()
          assert "PROCPS_READ_MAX_INTERRUPTS 8U" in policy
          assert "procps_open_with_retry_cb" in policy
          test = Path(
              "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_io_policy.c"
          ).read_text()
          for case in (
              "test_retries_after_interrupted_opens",
              "test_open_interrupt_retries_are_bounded",
              "test_non_interrupted_open_errors_are_not_retried",
              "test_invalid_open_callback_fails_closed",
          ):
              assert case in test and case + "();" in test
          def function_body(source, signature):
              start = source.index(signature)
              opening = source.index("{", start)
              depth = 0
              for position in range(opening, len(source)):
                  if source[position] == "{":
                      depth += 1
                  elif source[position] == "}":
                      depth -= 1
                      if depth == 0:
                          return source[opening + 1:position]
              raise AssertionError("incomplete function: " + signature)

          scanner_start = source.index("procps_status_t* FAST_FUNC procps_scan")
          scanner_body = function_body(source, "procps_status_t* FAST_FUNC procps_scan")
          assert scanner_body.count("procps_readdir_with_retry(sp->task_dir)") == 1
          assert scanner_body.count("procps_readdir_with_retry(sp->dir)") == 1
          assert "if (errno != 0)" in scanner_body
          finder = Path(
              "trunk/user/busybox/busybox-1.24.x/libbb/find_pid_by_name.c"
          ).read_text()
          finder_body = function_body(finder, "pid_t* FAST_FUNC find_pid_by_name")
          assert "if (errno != 0)" in finder_body
          assert "free(pidList);" in finder_body
          for case in (
              "test_retries_after_interrupted_directory_reads",
              "test_directory_read_interrupt_retries_are_bounded",
              "test_directory_read_preserves_non_eintr_errors",
              "test_directory_eof_clears_stale_errno",
              "test_invalid_readdir_callback_fails_closed",
          ):
              assert case in test and case + "();" in test
          print("BusyBox procfs open EINTR retry integration: PASS")
          PY
      - name: Compile production scanner and injected regression (GNU89, ASan, UBSan)
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -I trunk/user/shared/src \
            trunk/user/shared/src/process_inventory.c \
            trunk/user/shared/src/tests/process_inventory.c \
            -o "$RUNNER_TEMP/process-inventory-regression"
      - name: Exercise process scanner allocation and procfs fault injection
        env:
          ASAN_OPTIONS: detect_leaks=1
        run: "$RUNNER_TEMP/process-inventory-regression"
      - name: Verify bounded procfs read interruption handling
        run: |
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/shared/src/process_inventory.c").read_text()
          assert "comm_length > sizeof(identity->comm) - 1" in source
          start = source.index("proc_default_read_file(")
          opening = source.index("{", start)
          depth = 0
          for position in range(opening, len(source)):
              if source[position] == "{":
                  depth += 1
              elif source[position] == "}":
                  depth -= 1
                  if depth == 0:
                      body = source[opening + 1:position]
                      break
          else:
              raise AssertionError("proc_default_read_file body is incomplete")
          assert body.count("process_io_retry_interrupted(&interruptions)") == 1
          assert body.count("process_io_retry_interrupted(&extra_interruptions)") == 1
          assert "process_io_finish_close(result, operation_error" in body
          assert body.index("operation_error = errno > 0 ? errno : EIO;") < body.index("close_status = close(fd);")
          assert body.index("close_status = close(fd);") < body.index("process_io_finish_close(result, operation_error")
          test = Path("trunk/user/shared/src/tests/process_inventory.c").read_text()
          assert "test_process_io_close_preserves_operation_error" in test
          assert "PROCESS_IO_MAX_INTERRUPTS 8U" in Path(
              "trunk/user/shared/src/process_io_retry_policy.h"
          ).read_text()
          assert "test_procfs_read_eintr_retries_are_bounded" in test
          assert "process_io_open_with_retry(path, O_RDONLY" in body
          assert "test_procfs_open_eintr_retries_are_bounded" in test
          assert "test_exact_max_length_comm_is_not_truncated" in test
          inventory_header = Path(
              "trunk/user/shared/src/process_inventory.h"
          ).read_text()
          assert "int (*dir_close)" in inventory_header
          assert "return closedir((DIR *)directory);" in source
          assert "ops->dir_close(context, directory) != 0" in source
          assert "test_proc_directory_close_failure_is_unknown" in test

          flash = Path("trunk/user/shared/src/flash_mtd.c").read_text()
          def function_body(source, signature):
              start = source.index(signature)
              opening = source.index("{", start)
              depth = 0
              for position in range(opening, len(source)):
                  if source[position] == "{":
                      depth += 1
                  elif source[position] == "}":
                      depth -= 1
                      if depth == 0:
                          return source[opening + 1:position]
              raise AssertionError("incomplete function: " + signature)
          read_body = function_body(flash, "read_safe(int fd")
          write_body = function_body(flash, "write_safe(int fd")
          assert "process_io_read(fd, buf + r_len, buf_len - r_len)" in read_body
          assert "process_io_write(fd, buf + w_len, buf_len - w_len)" in write_body
          # The wrapper owns the bounded EINTR counter; do not restart it.
          assert "if (errno == EINTR)" not in read_body
          assert "if (errno == EINTR)" not in write_body

          netutils = Path("trunk/user/shared/src/netutils.c").read_text()
          brport_body = function_body(netutils, "brport_get_param_int(")
          brport_compact = " ".join(brport_body.split())
          assert '#include "process_io_retry_policy.h"' in netutils
          assert "process_io_open_with_retry(path, O_RDONLY, process_io_system_open, NULL)" in brport_compact
          assert "process_io_read(fd, buffer, sizeof(buffer) - 1)" in brport_compact
          assert "test_process_io_read_eintr_retries_are_bounded();" in test
          assert "continue;" not in read_body
          assert "continue;" not in write_body
          assert "ssize_t ret = read(fd, buf + r_len" not in read_body
          assert "ssize_t ret = write(fd, buf + w_len" not in write_body
          assert "r_len += ret;" in read_body and "if (ret == 0)" in read_body
          assert "w_len += (size_t)ret;" in write_body and "errno = EIO;" in write_body
          print("Procfs and MTD flash I/O EINTR retry bound contract: PASS")
          PY
      - name: Compile and run legacy pids() UNKNOWN mapping regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -I trunk/user/shared/src \
            trunk/user/shared/src/tests/pids_presence_policy.c \
            -o "$RUNNER_TEMP/pids-presence-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/pids-presence-policy"
      - name: Compile service lifecycle all-target preflight regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/shared/src/process_inventory.c \
            trunk/user/rc/src/tests/service_lifecycle_policy.c \
            -o "$RUNNER_TEMP/service-lifecycle-regression"
      - name: Exercise UNKNOWN, identity revalidation and zero-signal gates
        env:
          ASAN_OPTIONS: detect_leaks=1
        run: "$RUNNER_TEMP/service-lifecycle-regression"
      - name: Compile and run process PID-file identity record regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/shared/src \
            trunk/user/shared/src/process_inventory.c \
            trunk/user/shared/src/process_pidfile.c \
            trunk/user/shared/src/tests/process_pidfile.c \
            -o "$RUNNER_TEMP/process-pidfile-regression"
          "$RUNNER_TEMP/process-pidfile-regression"
      - name: Compile and run sysfs WAN counter path and decimal parser regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/net_ifstats_policy.c \
            -o "$RUNNER_TEMP/net-ifstats-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/net-ifstats-policy"

      - name: Compile and run shared PID-file record policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/shared/src \
            trunk/user/shared/src/tests/process_pidfile_record.c \
            -o "$RUNNER_TEMP/process-pidfile-record-policy"
          "$RUNNER_TEMP/process-pidfile-record-policy"
      - name: Compile and run strict LPD PID-file parser regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/LPRng/src/src/include -I trunk/user/shared/src \
            trunk/user/LPRng/src/src/tests/lpd_pidfile_policy.c \
            -o "$RUNNER_TEMP/lpd-pidfile-regression"
          "$RUNNER_TEMP/lpd-pidfile-regression"
      - name: Compile and run LLTD PID-file parser regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lldt/src \
            trunk/user/lldt/src/tests/lldt_pidfile_policy.c \
            -o "$RUNNER_TEMP/lldt-pidfile-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lldt-pidfile-policy"
      - name: Compile and run LLTD bounded config path regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lldt/src \
            trunk/user/lldt/src/tests/lldt_config_path_policy.c \
            -o "$RUNNER_TEMP/lldt-config-path-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lldt-config-path-policy"
      - name: Compile and run bounded WLAN SSID percent-encoding regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/char_to_ascii_policy.c \
            -o "$RUNNER_TEMP/char-to-ascii-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/char-to-ascii-policy"
      - name: Compile and run legacy shared PID-file parser regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/shutils_pidfile_policy.c \
            -o "$RUNNER_TEMP/shutils-pidfile-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/shutils-pidfile-policy"
      - name: Compile and run PPPD PID-file identity policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/pppd/ppp-2.4.7/pppd \
            trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_pidfile_policy.c \
            -o "$RUNNER_TEMP/pppd-pidfile-policy"
          "$RUNNER_TEMP/pppd-pidfile-policy"
      - name: Compile and run bounded crond child-completion regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/busybox/busybox-1.24.x/miscutils \
            trunk/user/busybox/busybox-1.24.x/miscutils/tests/crond_child_wait_policy.c \
            -o "$RUNNER_TEMP/crond-child-wait-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/crond-child-wait-policy"
          python3 - <<'PY'
          from pathlib import Path
          source = Path("trunk/user/busybox/busybox-1.24.x/miscutils/crond.c").read_text()
          policy = Path("trunk/user/busybox/busybox-1.24.x/miscutils/crond_child_wait_policy.h").read_text()
          start = source.index("static int check_completions(void)")
          end = source.index("static void reopen_logfile_to_stderr", start)
          check = source[start:end]
          assert '#include "crond_child_wait_policy.h"' in source
          check_compact = " ".join(check.split())
          assert "crond_poll_child(line->cl_pid, crond_waitpid_nonblocking, NULL)" in check_compact
          assert "waitpid(line->cl_pid, NULL, WNOHANG)" not in check
          assert "CROND_WAIT_MAX_EINTR_RETRIES 8U" in policy
          assert "CROND_CHILD_WAIT_UNKNOWN" in check
          print("BusyBox crond child completion integration: PASS")
          PY
      - name: Compile and run bounded PPPD SIGCHLD reaper wait regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/pppd/ppp-2.4.7/pppd \
            trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_wait_retry_policy.c \
            -o "$RUNNER_TEMP/pppd-wait-retry"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pppd-wait-retry"
          python3 scripts/check_pppd_reap_wait.py
      - name: Compile and run PPPD passprompt child exit policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/pppd/ppp-2.4.7/pppd \
            trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_exit_policy.c \
            -o "$RUNNER_TEMP/pppd-passprompt-exit"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pppd-passprompt-exit"
      - name: Compile and run bounded PPPD passprompt pipe-read regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/pppd/ppp-2.4.7/pppd \
            trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_passprompt_io_policy.c \
            -o "$RUNNER_TEMP/pppd-passprompt-io"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pppd-passprompt-io"
          python3 scripts/check_pppd_passprompt.py
      - name: Compile and run WAN DHCP renewal presence policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/detect_wan_udhcpc_policy.c \
            -o "$RUNNER_TEMP/detect-wan-udhcpc-policy"
          "$RUNNER_TEMP/detect-wan-udhcpc-policy"
      - name: Compile and run PPPoE relay tri-state startup policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/pppoe_relay_policy.c \
            -o "$RUNNER_TEMP/pppoe-relay-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pppoe-relay-policy"
          python3 - <<'PY'
          from pathlib import Path

          def function_body(text, signature):
              start = text.index(signature)
              opening = text.index("{", start)
              depth = 0
              for position in range(opening, len(text)):
                  if text[position] == "{":
                      depth += 1
                  elif text[position] == "}":
                      depth -= 1
                      if depth == 0:
                          return text[opening + 1:position]
              raise AssertionError("incomplete function: " + signature)

          source = Path("trunk/user/rc/src/net.c").read_text()
          policy = Path("trunk/user/rc/src/pppoe_relay_policy.h").read_text()
          test = Path("trunk/user/rc/src/tests/pppoe_relay_policy.c").read_text()
          confirm = function_body(source, "pppoe_relay_confirm_started")
          rollback = function_body(source, "pppoe_relay_rollback_failed_start")
          stop = function_body(source, "pppoe_relay_rollback_stop")
          passthrough = function_body(source, "set_passthrough_pppoe(int is_on)")
          setting_read = passthrough.index('enabled_api_result = nvram_get_checked("fw_pt_pppoe", &enabled_value);')
          setting_policy = passthrough.index("pppoe_relay_enabled_setting_status(", setting_read)
          setting_error = passthrough.index("if (enabled_status != 0)", setting_policy)
          relay_gate = passthrough.index("if (is_on && enabled)", setting_error)
          relay_scan = passthrough.index("pppoe_relay_process_presence(&scan_error)", relay_gate)
          assert setting_read < setting_policy < setting_error < relay_gate < relay_scan
          assert 'nvram_match("fw_pt_pppoe", "1")' not in passthrough
          assert "return enabled_status;" in passthrough[setting_error:relay_gate]
          assert "cannot read PPPoE passthrough enable setting" in passthrough
          assert "pppoe_relay_enabled_setting_status" in policy
          assert "test_enable_setting_preserves_match_default_and_reports_backend_errors" in test
          assert "test_enable_setting_preserves_match_default_and_reports_backend_errors();" in test
          assert "goto rollback" in confirm
          assert "pppoe_relay_rollback_failed_start" in confirm
          assert "pppoe_relay_failed_start_rollback_with_ops" in rollback
          assert "kill_services(service_names, 3, 1)" in stop
          assert "presence == PROCESS_PRESENCE_RUNNING" in policy
          for case in (
              "test_failed_launch_with_no_surviving_relay_skips_stop",
              "test_failed_launch_stops_only_after_running_scan_and_verifies_absence",
              "test_unknown_pre_stop_scan_never_kills",
              "test_running_relay_after_stop_is_reported_incomplete",
              "test_unknown_post_stop_scan_is_not_success",
              "test_invalid_rollback_inputs_fail_closed",
          ):
              assert case in test and case + "();" in test
          print("PPPoE relay failed-start rollback integration: PASS")
          PY
      - name: Compile and run process presence start/notify tri-state regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/process_presence_start_policy.c \
            -o "$RUNNER_TEMP/process-presence-start-policy"
          "$RUNNER_TEMP/process-presence-start-policy"

      - name: Compile and run detached-daemon startup rollback regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/detached_daemon_start_policy.c \
            -o "$RUNNER_TEMP/detached-daemon-start-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/detached-daemon-start-policy"
      - name: Compile and run Ralink 802.1X child readiness handshake regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/802.1x/src \
            trunk/user/802.1x/src/tests/auth_startup_handshake.c \
            -o "$RUNNER_TEMP/auth-startup-handshake"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/auth-startup-handshake"
      - name: Compile and run SSH firewall fail-closed policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer \
            -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/sshd_daemon_policy.c \
            -o "$RUNNER_TEMP/sshd-daemon-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/sshd-daemon-policy"
          python3 scripts/check_sshd_firewall_status.py
      - name: Compile and run AP/router mode checked-read regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/ap_mode_read_policy.c \
            -o "$RUNNER_TEMP/ap-mode-read-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ap-mode-read-policy"

      - name: Compile and run WAN0 NVRAM initialization failure regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/wan_nvram_status_policy.c \
            -o "$RUNNER_TEMP/wan0-nvram-status-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/wan0-nvram-status-policy"
      - name: Compile and run RC boot service status aggregation regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src -I trunk/user/rc/src \
            trunk/user/rc/src/tests/service_start_status.c \
            -o "$RUNNER_TEMP/service-start-status"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/service-start-status"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/ipv6_global_conf_policy.c \
            -o "$RUNNER_TEMP/ipv6-global-conf-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ipv6-global-conf-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/lan_addr6_reload_policy.c \
            -o "$RUNNER_TEMP/lan-addr6-reload-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lan-addr6-reload-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/wan_route_flush_policy.c \
            -o "$RUNNER_TEMP/wan-route-flush-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/wan-route-flush-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/modem_wan_start_policy.c \
            -o "$RUNNER_TEMP/modem-wan-start-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/modem-wan-start-policy"
          python3 scripts/check_modem_wan_start_status.py
      - name: Compile and run SMP affinity status regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/smp_affinity_policy.c \
            -o "$RUNNER_TEMP/smp-affinity-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/smp-affinity-policy"
      - name: Compile and run secure switch device-node policy regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/switch_device_node_policy.c \
            -o "$RUNNER_TEMP/switch-device-node-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/switch-device-node-policy"
      - name: Verify PID 1 required boot environment failure gates
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/router_mode_nvram_policy.c \
            -o "$RUNNER_TEMP/router-mode-nvram-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/router-mode-nvram-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/rc_nvram_legacy_migration_policy.c \
            -o "$RUNNER_TEMP/rc-nvram-legacy-migration-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/rc-nvram-legacy-migration-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/init_router_result_policy.c \
            -o "$RUNNER_TEMP/init-router-result-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/init-router-result-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/boot_device_node_policy.c \
            -o "$RUNNER_TEMP/boot-device-node-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/boot-device-node-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/pid1_signal_policy.c \
            -o "$RUNNER_TEMP/pid1-signal-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/pid1-signal-policy"
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/shutils_sync_wait_policy.c \
            -o "$RUNNER_TEMP/shutils-sync-wait-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/shutils-sync-wait-policy"
      - name: Verify synchronous _eval wait retries are bounded
        run: |
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/shared/src/shutils.c").read_text()
          policy = Path("trunk/user/shared/src/shutils_sync_wait_policy.h").read_text()
          test = Path("trunk/user/shared/src/tests/shutils_sync_wait_policy.c").read_text()

          def body(text, signature):
              start = text.index(signature)
              opening = text.index("{", start)
              depth = 0
              for position in range(opening, len(text)):
                  if text[position] == "{":
                      depth += 1
                  elif text[position] == "}":
                      depth -= 1
                      if depth == 0:
                          return text[opening + 1:position]
              raise AssertionError("incomplete function: " + signature)

          eval_body = body(source, "_eval(char *const argv[]")
          eval_compact = " ".join(eval_body.split())
          wait_adapter = body(source, "static pid_t\nshutils_waitpid_call(")
          wait_policy = body(policy, "shutils_sync_waitpid_with_retry(")
          assert "shutils_sync_waitpid_with_retry( pid, &status, shutils_waitpid_call, NULL)" in eval_compact
          assert "waitpid(pid, &status, 0)" not in eval_body
          assert "return waitpid(child_pid, status, options);" in wait_adapter
          assert "process_io_retry_interrupted(&interruptions)" in wait_policy
          assert "test_waitpid_retries_after_eintr_and_bounds_failures" in test
          print("synchronous _eval bounded exact-child wait integration: PASS")
          PY
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/pid1_console_policy.c \
            -o "$RUNNER_TEMP/pid1-console-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/pid1-console-policy"
      - name: Compile and run shared waitfor descriptor bounds regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/shutils_waitfor_fd_policy.c \
            -o "$RUNNER_TEMP/shutils-waitfor-fd-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/shutils-waitfor-fd-policy"
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/shared/src/shutils.c").read_text()
          policy = Path("trunk/user/shared/src/shutils_waitfor_fd_policy.h").read_text()
          test = Path("trunk/user/shared/src/tests/shutils_waitfor_fd_policy.c").read_text()

          start = source.index("waitfor (int fd, int timeout)")
          opening = source.index("{", start)
          depth = 0
          for position in range(opening, len(source)):
              if source[position] == "{":
                  depth += 1
              elif source[position] == "}":
                  depth -= 1
                  if depth == 0:
                      waitfor = source[opening + 1:position]
                      break
          else:
              raise AssertionError("incomplete waitfor() body")

          guard = "shutils_waitfor_fd_is_valid(fd)"
          set_access = "FD_SET(fd, &rfds)"
          select_call = "select(fd + 1"
          assert guard in waitfor
          assert waitfor.index(guard) < waitfor.index(set_access) < waitfor.index(select_call)
          assert "fd < 0 || fd >= FD_SETSIZE" in policy
          assert "errno = EINVAL;" in policy
          for marker in (
              "test_valid_descriptor_boundaries",
              "test_rejects_out_of_range_descriptors",
              "FD_SETSIZE - 1",
              "FD_SETSIZE",
              "INT_MAX",
          ):
              assert marker in test
          print("shared waitfor descriptor bounds and pre-FD_SET guard: PASS")
          PY
      - name: Compile and run PID 1 clock initialization policy regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/pid1_clock_policy.c \
            -o "$RUNNER_TEMP/pid1-clock-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pid1-clock-policy"
          sh trunk/user/scripts/tests/dev_init_boot_policy.sh
          sh trunk/user/scripts/tests/copyscripts_ca_status.sh
          python3 scripts/check_dev_init_boot.py
      - name: Verify Optware lifecycle lock and startup/teardown regressions
        run: |
          set -eu
          sh -n trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh
          sh -n trunk/user/scripts/tests/optware_lifecycle_lock.sh
          sh -n trunk/user/scripts/tests/optware_lifecycle_startup.sh
          sh -n trunk/user/scripts/tests/optware_lifecycle_teardown.sh
          sh trunk/user/scripts/tests/optware_lifecycle_lock.sh
          sh trunk/user/scripts/tests/optware_lifecycle_startup.sh
          sh trunk/user/scripts/tests/optware_lifecycle_teardown.sh
          python3 scripts/check_optware_lifecycle_lock.py
          sh -n trunk/user/optware/opt-opkg-upd.sh
          sh -n trunk/user/optware/optware_bootstrap_policy.sh
          sh -n trunk/user/optware/tests/optware_bootstrap_policy.sh
          sh trunk/user/optware/tests/optware_bootstrap_policy.sh
          python3 scripts/check_optware_installer_security.py
          sh -n trunk/user/optware/ipkg.sh
          sh -n trunk/user/optware/opt-ipkg-upd.sh
          sh -n trunk/user/optware/opt-start.sh
          sh -n trunk/user/optware/ipkg_transport_policy.sh
          sh -n trunk/user/optware/tests/ipkg_transport_policy.sh
          sh trunk/user/optware/tests/ipkg_transport_policy.sh
      - name: Verify PID 1 TCP sysctl failure propagation
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/tcp_tweaks_policy.c \
            -o "$RUNNER_TEMP/tcp-tweaks-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/tcp-tweaks-policy"
      - name: Verify libc address-selection file error policy
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/libc_gai_policy.c \
            -o "$RUNNER_TEMP/libc-gai-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/libc-gai-policy"
      - name: Verify SCUT crontab update status and persistence
        run: |
          set -eu
          sh -n trunk/user/scripts/files/sbin/check_crontab.sh
          sh -n trunk/user/scripts/tests/check_crontab_status.sh
          sh trunk/user/scripts/tests/check_crontab_status.sh
          python3 scripts/check_crontab_startup_status.py
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/crontab_update_status.c \
            -o "$RUNNER_TEMP/crontab-update-status"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/crontab-update-status"
      - name: Compile and run LAN DHCP event-handler link regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/udhcpc_script_link_policy.c \
            -o "$RUNNER_TEMP/udhcpc-script-link-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/udhcpc-script-link-policy"
      - name: Compile and run bridge initialization status regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/bridge_init_policy.c \
            -o "$RUNNER_TEMP/bridge-init-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/bridge-init-policy"
          cc -D_GNU_SOURCE -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/src/tests/passwd_temp_file_policy.c \
            -o "$RUNNER_TEMP/passwd-temp-file-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/passwd-temp-file-policy"
          cc -std=gnu89 -Wall -Wextra -Werror \
            -I trunk/user/shared/src \
            trunk/user/shared/src/tests/bridge_membership_policy.c \
            -o "$RUNNER_TEMP/bridge-membership-policy"
          "$RUNNER_TEMP/bridge-membership-policy"
      - name: Compile and run LAN kernel hostname/domain update regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/lan_kernel_name_policy.c \
            -o "$RUNNER_TEMP/lan-kernel-name-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lan-kernel-name-policy"
      - name: Verify Unix account bootstrap status and private password staging
        run: |
          python3 - <<'PY'
          from pathlib import Path

          shared = Path("trunk/user/shared/src/shutils.c").read_text()
          storage = Path("trunk/user/rc/src/services_stor.c").read_text()
          header = Path("trunk/user/shared/src/passwd_temp_file_policy.h").read_text()
          account_policy = Path("trunk/user/shared/src/router_account_nvram_policy.h").read_text()
          rc = Path("trunk/user/rc/src/rc.c").read_text()
          test = Path("trunk/user/shared/src/tests/passwd_temp_file_policy.c").read_text()

          def function_body(source, signature):
              start = source.index(signature)
              opening = source.index("{", start)
              depth = 0
              quote = None
              escaped = False
              line_comment = False
              block_comment = False
              position = opening
              while position < len(source):
                  char = source[position]
                  following = source[position + 1] if position + 1 < len(source) else ""
                  if line_comment:
                      if char == "\n":
                          line_comment = False
                      position += 1
                      continue
                  if block_comment:
                      if char == "*" and following == "/":
                          block_comment = False
                          position += 2
                      else:
                          position += 1
                      continue
                  if quote:
                      if escaped:
                          escaped = False
                      elif char == "\\":
                          escaped = True
                      elif char == quote:
                          quote = None
                      position += 1
                      continue
                  if char == "/" and following == "/":
                      line_comment = True
                      position += 2
                      continue
                  if char == "/" and following == "*":
                      block_comment = True
                      position += 2
                      continue
                  if char in ('"', "'"):
                      quote = char
                  elif char == "{":
                      depth += 1
                  elif char == "}":
                      depth -= 1
                      if depth == 0:
                          return source[opening + 1:position]
                  position += 1
              raise AssertionError("incomplete function: " + signature)

          change = function_body(shared, "change_passwd_unix(")
          recreate = function_body(shared, "recreate_passwd_unix(")
          recreate_snapshot = function_body(shared, "recreate_passwd_unix_snapshot(")
          recreate_compact = " ".join(recreate_snapshot.split())
          run_samba = function_body(storage, "run_samba(void)")
          init = function_body(rc, "init_router(void)")
          assert "mkstemp(path_template)" in header and "fchmod(fd, mode)" in header
          assert 'char tmpfile[] = "/tmp/.tmpchpw.XXXXXX";' in change
          assert "passwd_temp_file_open(tmpfile, 0600)" in change
          assert "/tmp/tmpchpw" not in shared
          assert "router_account_name_is_valid(user)" in change
          assert "strchr(pass, '\\n')" in change
          assert "strchr(pass, '\\r')" in change
          assert "strchr(pass, ':')" in change
          assert "passwd_temp_stream_finish(fp)" in change
          assert "system(cmdbuf)" in change
          assert "passwd_temp_file_open(passwd_temp, 0644)" in recreate_snapshot
          assert "passwd_temp_file_backup_create(\"/etc/passwd\"" in recreate_snapshot
          assert "passwd_temp_file_backup_create(\"/etc/group\"" in recreate_snapshot
          assert "passwd_file_publish_transaction_retain(file_updates, update_count, rename, unlink, &rollback_failed)" in recreate_compact
          assert "if (rollback_failed)" in recreate_snapshot
          assert "passwd_backup[0]" in recreate_snapshot and "group_backup[0]" in recreate_snapshot
          assert "passwd_file_publish_transaction(" in header
          assert "link(source_path, backup_template)" in header
          assert "rollback_failed" in header
          assert 'fprintf(fp1, "%s:!:' in recreate_snapshot
          assert "password_status = change_passwd_unix(" in recreate_snapshot
          assert recreate_snapshot.index("passwd_file_publish_transaction_retain(") < recreate_snapshot.index("password_status = change_passwd_unix(")
          assert "passwd_file_rollback_transaction(" in recreate_snapshot
          assert recreate_snapshot.index("if (password_status != 0)") < recreate_snapshot.index("passwd_file_rollback_transaction(")
          assert "passwd_file_finalize_transaction(" in recreate_snapshot
          assert "test_post_publish_rollback_restores_previous_files();" in test
          assert "test_post_publish_success_finalizes_recovery_links();" in test
          assert "test_post_publish_rollback_failure_preserves_recovery_link();" in test
          assert '#include "router_account_nvram_policy.h"' in shared
          assert "router_account_nvram_get_checked" not in shared
          assert "router_account_nvram_get_transactional" in shared
          assert "nvram_transaction_get(transaction, name, value)" in shared
          assert "nvram_transaction_begin(&account_transaction)" in recreate
          assert "nvram_transaction_end(&account_transaction)" in recreate
          assert "router_account_nvram_read_copy(" in recreate
          assert "router_account_nvram_read_count(" in recreate
          assert "http_username" in recreate and "http_passwd" in recreate
          assert "acc_username%d" in recreate and "account_names[i]" in recreate
          assert "root_password" in recreate
          assert "nvram_safe_get(" not in recreate
          assert "nvram_safe_get_int(" not in recreate
          assert recreate.index("nvram_transaction_begin(&account_transaction)") < recreate.index("router_account_nvram_read_copy(")
          assert recreate.index("router_account_nvram_read_copy(") < recreate.index("nvram_transaction_end(&account_transaction)")
          assert "if (force_create)" in recreate_snapshot
          assert "root_password" in recreate_snapshot
          assert "recreate_passwd_unix_snapshot(" in run_samba
          assert "router_username" in run_samba and "account_list_snapshot" in run_samba
          assert "sh_num" in run_samba
          assert "ROUTER_ACCOUNT_NV_MAX_ACCOUNTS 100" in account_policy
          assert "memcpy(destination, source, length + 1)" in account_policy
          assert "saved_errno ? saved_errno : EIO" in account_policy
          assert "test_account_nvram_values_are_copied_before_cache_reuse();" in test
          assert "test_account_nvram_missing_defaults_and_backend_errors();" in test
          assert "test_account_nvram_count_is_strict_and_bounded();" in test
          assert "int passwd_status = recreate_passwd_unix(1);" in init
          assert "boot_services_status, passwd_status);" in init
          assert "test_temp_file_is_exclusive_and_private();" in test
          assert "test_second_rename_failure_restores_first_file();" in test
          assert "test_failed_rollback_preserves_recovery_link();" in test
          assert "test_missing_original_is_removed_on_rollback();" in test
          assert "fixture.updates[0].had_original = had_original;" in test
          assert "test_third_rename_failure_restores_passwd_and_group();" in test
          print("Unix account bootstrap status and private temporary file contract: PASS")
          PY
      - name: Compile and run bridge multicast setup status regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/bridge_config_policy.c \
            -o "$RUNNER_TEMP/bridge-config-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/bridge-config-policy"
      - name: Compile and run guest Wi-Fi isolation status regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/wireless_guest_isolation_policy.c \
            -o "$RUNNER_TEMP/wireless-guest-isolation-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/wireless-guest-isolation-policy"
          python3 scripts/check_guest_lan_isolation_status.py
      - name: Compile and run RC wireless module post-load verification regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/wireless_module_load_policy.c \
            -o "$RUNNER_TEMP/wireless-module-load-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/wireless-module-load-policy"
      - name: Compile and run strict module refcount read regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/module_refcount_policy.c \
            -o "$RUNNER_TEMP/module-refcount-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/module-refcount-policy"
      - name: Compile and run checked timezone environment policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/timezone_env_policy.c \
            -o "$RUNNER_TEMP/timezone-env-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/timezone-env-policy"
      - name: Compile and run RC persisted system-time parser regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/storage_time_file_policy.c \
            -o "$RUNNER_TEMP/storage-time-file-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/storage-time-file-policy"
      - name: Compile and run RC watchdog module restart postcondition regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/watchdog_cpu_restart_policy.c \
            -o "$RUNNER_TEMP/watchdog-cpu-restart-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/watchdog-cpu-restart-policy"
      - name: Compile and run watchdog executable identity regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/watchdog_process_executable_policy.c \
            -o "$RUNNER_TEMP/watchdog-process-executable-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/watchdog-process-executable-policy"
      - name: Compile and run RC DDNS restart result policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/ddns_restart_policy.c \
            -o "$RUNNER_TEMP/ddns-restart-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ddns-restart-policy"
      - name: Compile and run VPN server restart status propagation regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/vpn_server_restart_policy.c \
            -o "$RUNNER_TEMP/vpn-server-restart-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/vpn-server-restart-policy"
      - name: Compile and run MiniUPnP presentation URL bounds regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/miniupnpd_presentation_url.c \
            -o "$RUNNER_TEMP/miniupnpd-presentation-url"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/miniupnpd-presentation-url"
      - name: Compile and run MiniUPnP lifecycle lock regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/miniupnpd_lifecycle_lock.c \
            -o "$RUNNER_TEMP/miniupnpd-lifecycle-lock"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/miniupnpd-lifecycle-lock"
          python3 scripts/check_miniupnpd_lifecycle_lock.py

      - name: Compile and run RC UPnP restart stop-result regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/upnp_restart_policy.c \
            -o "$RUNNER_TEMP/upnp-restart-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/upnp-restart-policy"
      - name: Compile and run RC logger startup result policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/logger_start_policy.c \
            -o "$RUNNER_TEMP/logger-start-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/logger-start-policy"
      - name: Compile and run RC page-cache reclaim status regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/pagecache_reclaim_policy.c \
            -o "$RUNNER_TEMP/pagecache-reclaim-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/pagecache-reclaim-policy"
      - name: Compile and run RC file write/close status regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/rc/src/tests/file_write_status.c \
            -o "$RUNNER_TEMP/rc-file-write-status"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/rc-file-write-status"
      - name: Compile and run PPP options file security regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/ppp_options_file.c \
            -o "$RUNNER_TEMP/ppp-options-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ppp-options-file-regression"
          python3 scripts/check_vpn_credential_files.py

      - name: Compile and run PPP stable callback lock and atomic state regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/ppp_callback_state_file.c \
            -o "$RUNNER_TEMP/ppp-callback-state-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ppp-callback-state-file-regression"
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/rc/src/net_ppp.c").read_text()
          policy = Path("trunk/user/rc/src/ppp_callback_state_file.h").read_text()
          start = source.index("ppp_wan_session_generation_change(unsigned long *generation_out)")
          end = source.index("\nint\ninvalidate_wan_ppp_callback_session", start)
          generation_change = source[start:end]
          assert '#include "ppp_callback_state_file.h"' in source
          assert 'PPP_WAN_SESSION_LOCK_FILE "/tmp/ppp/wan-session.lock"' in source
          assert 'PPP_WAN_SESSION_STATE_FILE "/tmp/ppp/wan-session.state"' in source
          assert "ppp_callback_state_file_lock(PPP_WAN_SESSION_LOCK_FILE" in source
          assert "ppp_callback_state_file_publish(PPP_WAN_SESSION_STATE_FILE, next)" in generation_change
          assert "ftruncate(" not in generation_change
          assert "rename(staged_path, path)" in policy
          assert "open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK)" in policy
          print("PPP stable sidecar lock and atomic generation publication contract: PASS")
          PY

      - name: Compile and run PPP quoted credential value regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/ppp_option_value_policy.c \
            -o "$RUNNER_TEMP/ppp-option-value-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/ppp-option-value-regression"

      - name: Compile and run Firefly atomic configuration publication regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/firefly_config_file.c \
            -o "$RUNNER_TEMP/firefly-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/firefly-config-file-regression"
      - name: Compile and run MiniDLNA atomic configuration publication regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/minidlna_config_file.c \
            -o "$RUNNER_TEMP/minidlna-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/minidlna-config-file-regression"
      - name: Verify MiniDLNA and Firefly config directory durability barriers
        run: |
          python3 - <<'PY'
          from pathlib import Path

          root = Path("trunk/user/rc/src")
          helper = (root / "config_file_sync.h").read_text()
          assert "config_file_open_parent_dir(" in helper
          assert "openat(directory_fd, component," in helper
          assert "O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC" in helper
          assert "config_file_sync_fd(directory_fd)" in helper
          sync_parent = helper[helper.index("config_file_sync_parent("):]
          assert "config_file_open_parent_dir(" in sync_parent
          assert "errno != EINTR" in helper
          assert "interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in helper
          assert "++interruptions;" in helper
          for name, signature in (
              ("minidlna_config_file.h", "minidlna_config_publish("),
              ("firefly_config_file.h", "firefly_config_publish("),
          ):
              source = (root / name).read_text()
              start = source.index(signature)
              body = source[start:]
              parent = body.index("config_file_open_parent_dir(")
              staged = body.index("config_file_create_staged_at(", parent)
              rename = body.index("renameat(directory_fd, stage_name,", staged)
              sync = body.index("config_file_sync_fd(directory_fd)", rename)
              assert "config_file_sync_fd(fileno(output))" in body, name
              assert "config_file_unlink_staged_at(directory_fd, stage_name)" in body, name
              assert "sync_status = fsync(fileno(output))" not in body, name
              assert "rename(temporary_path, path)" not in body, name
              assert parent < staged < rename < sync, name
          print("Media-server config rename + parent-directory fsync contract: PASS")
          PY
      - name: Compile and run optional daemon uncertain-start rollback policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            -I trunk/user/shared/src \
            trunk/user/rc/src/tests/optional_daemon_policy.c \
            -o "$RUNNER_TEMP/optional-daemon-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/optional-daemon-policy"
      - name: Verify optional add-on boot startup status propagation
        run: |
          sh -n trunk/user/scripts/files/usr/bin/autostart.sh
          sh -n trunk/user/scripts/tests/autostart_optional_start_status.sh
          sh trunk/user/scripts/tests/autostart_optional_start_status.sh
      - name: Check SCUT and MentoHUST checked NVRAM startup failures
        run: |
          sh -n trunk/user/scutclient/scripts/scutclient.sh
          sh -n trunk/user/mentohust/scripts/mentohust.sh
          sh -n trunk/user/scripts/tests/auth_client_nvram_read_failure.sh
          sh trunk/user/scripts/tests/auth_client_nvram_read_failure.sh
      - name: Compile and run SCUTClient credential-file parser security regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer \
            trunk/user/scutclient/tests/scutclient_credentials_test.c \
            -o "$RUNNER_TEMP/scutclient-credentials-test"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/scutclient-credentials-test"
      - name: Run ttyd checked-NVRAM lifecycle regression
        run: |
          sh -n trunk/user/ttyd/ttyd.sh
          sh -n trunk/user/ttyd/tests/ttyd_lifecycle.sh
          sh trunk/user/ttyd/tests/ttyd_lifecycle.sh
      - name: Check SCUT, vlmcsd, iperf3, mentohust, ttyd, OpenSSH and Dropbear lifecycle status propagation
        run: python3 scripts/check_optional_app_start_status.py
      - name: Exercise Dropbear executable-identity lifecycle regression
        run: |
          sh -n trunk/user/dropbear/sshd.sh
          sh -n trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh
          sh trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh
      - name: Exercise Ralink IAPP daemon lifecycle postconditions
        run: |
          sh -n trunk/user/ralinkiappd/iappd.sh
          sh -n trunk/user/ralinkiappd/tests/iappd_lifecycle.sh
          sh trunk/user/ralinkiappd/tests/iappd_lifecycle.sh
      - name: Exercise AliDDNS keeper status and lifecycle regression
        run: |
          sh -n trunk/user/aliddns/aliddns.sh
          sh -n trunk/user/aliddns/tests/aliddns_lifecycle.sh
          sh trunk/user/aliddns/tests/aliddns_lifecycle.sh
      - name: Exercise SQM qdisc state status and idempotent stop regression
        run: |
          sh -n trunk/user/sqm-qos/files/usr/lib/sqm/run.sh
          sh -n trunk/user/sqm-qos/tests/run_status.sh
          sh trunk/user/sqm-qos/tests/run_status.sh
      - name: Compile and run MiniUPnP atomic config publication regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/miniupnpd_config_file.c \
            -o "$RUNNER_TEMP/miniupnpd-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/miniupnpd-config-file-regression"
      - name: Compile and run IGMP proxy atomic configuration publication regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/igmpproxy_config_file.c \
            -o "$RUNNER_TEMP/igmpproxy-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/igmpproxy-config-file-regression"
      - name: Verify proxy config publication directory durability barriers
        run: |
          python3 - <<'PY'
          from pathlib import Path

          root = Path("trunk/user/rc/src")
          helper = (root / "config_file_sync.h").read_text()
          assert "O_DIRECTORY | O_NOFOLLOW" in helper
          assert "config_file_sync_fd(directory_fd)" in helper
          assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U" in helper
          assert "status = CONFIG_FILE_SYNC_FSYNC(fd);" in helper
          assert "status == 0 || errno != EINTR" in helper
          assert "interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in helper
          assert "++interruptions;" in helper
          for name, signature in (
              ("miniupnpd_config_file.h", "miniupnpd_config_publish("),
              ("igmpproxy_config_file.h", "igmpproxy_config_publish("),
          ):
              source = (root / name).read_text()
              start = source.index(signature)
              body = source[start:]
              rename = body.index("rename(temporary_path, path)")
              sync = body.index("config_file_sync_parent(path)", rename)
              assert "config_file_sync_fd(fileno(" in body, name
              assert "sync_status = fsync(fileno(" not in body, name
              assert sync > rename, name
          for name in ("miniupnpd_config_file.c", "igmpproxy_config_file.c"):
              test = (root / "tests" / name).read_text()
              assert "config_file_sync_parent(" in test
              assert "linked-parent" in test
              assert "config_test_fsync_always_eintr" in test
              assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U" in test
              assert "config_test_fsync_eintr_remaining = 2U" in test
          print("Proxy config rename + no-follow parent-directory fsync contract: PASS")
          PY
      - name: Verify IPTV proxy altnet validation and empty-only fallback
        run: |
          python3 - <<'PY'
          from pathlib import Path

          net = Path("trunk/user/rc/src/net.c").read_text()
          policy = Path("trunk/user/rc/src/igmpproxy_config_file.h").read_text()
          nvram_policy = Path("trunk/user/rc/src/iptv_proxy_nvram_policy.h").read_text()
          altnet = Path("trunk/user/rc/src/iptv_proxy_altnet_policy.h").read_text()
          assert "igmpproxy_config_altnet_or_default(settings->altnet)" in net
          assert "if (strlen(settings->altnet) > 6)" not in net
          assert "igmpproxy_config_altnet_token(values->altnet)" in policy
          assert '#include "iptv_proxy_altnet_policy.h"' in policy
          assert "iptv_proxy_altnet_is_valid(value)" in policy
          assert "iptv_proxy_altnet_normalize(settings->altnet" in nvram_policy
          assert "prefix > 3 || (prefix == 3 && digit > 2)" in altnet
          assert "if (*cursor == '0' && cursor[1] >= '0' && cursor[1] <= '9')" in altnet
          assert "&& !all_ones;" in altnet
          print("IPTV proxy IPv4/CIDR validation and empty-only default contract: PASS")
          PY
      - name: Compile and run IPTV proxy enable-port range regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/iptv_proxy_enable_port_policy.c \
            -o "$RUNNER_TEMP/iptv-proxy-enable-port-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/iptv-proxy-enable-port-regression"
      - name: Compile and run XUPnPD unique temporary-file regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/xupnpd_config_file.c \
            -o "$RUNNER_TEMP/xupnpd-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/xupnpd-config-file-regression"
      - name: Compile and run MSD Lite atomic configuration publication regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/msd_lite_config_file.c \
            -o "$RUNNER_TEMP/msd-lite-config-file-regression"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/msd-lite-config-file-regression"
      - name: Verify AP relay monitor lock cleanup waits for both processes
        run: |
          set -eu
          sh -n trunk/user/scripts/tests/ap_script_lock_cleanup.sh
          sh trunk/user/scripts/tests/ap_script_lock_cleanup.sh
      - name: Verify OpenSSH PID-file reload identity
        run: |
          sh -n trunk/user/openssh/sshd.sh
          sh -n trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh
          sh trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh
      - name: Verify Transmission reload status propagation
        run: |
          sh -n trunk/user/transmission/transmission.sh
          sh -n trunk/user/transmission/tests/reload_status.sh
          sh trunk/user/transmission/tests/reload_status.sh
      - name: Verify Transmission stop signals target only validated PID snapshots
        run: |
          sh -n trunk/user/transmission/transmission.sh
          sh -n trunk/user/transmission/tests/stop_pid_snapshot.sh
          sh trunk/user/transmission/tests/stop_pid_snapshot.sh
      - name: Verify Transmission tracker TLS certificate validation remains enabled
        run: |
          sh -n trunk/user/transmission/transmission.sh
          sh -n trunk/user/transmission/tests/tls_verification.sh
          sh trunk/user/transmission/tests/tls_verification.sh
      - name: Verify Transmission storage directory symlinks fail closed
        run: |
          sh -n trunk/user/transmission/transmission.sh
          sh -n trunk/user/transmission/tests/storage_path_symlink.sh
          sh trunk/user/transmission/tests/storage_path_symlink.sh
      - name: Verify Transmission startup fails closed on NVRAM read errors
        run: |
          sh -n trunk/user/transmission/transmission.sh
          sh -n trunk/user/transmission/tests/nvram_read_fail_closed.sh
          sh trunk/user/transmission/tests/nvram_read_fail_closed.sh
      - name: Verify WireGuard startup, private-key confinement and teardown lifecycle
        run: sh trunk/user/wireguard/tests/wireguard_lifecycle.sh
      - name: Verify ZeroTier tri-state process lifecycle
        run: |
          sh -n trunk/user/zerotier/zerotier.sh
          sh -n trunk/user/zerotier/tests/zerotier_lifecycle.sh
          sh trunk/user/zerotier/tests/zerotier_lifecycle.sh
      - name: Compile and run RWFS UBI attach and mount fail-closed policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/storage_rwfs_mount_policy.c \
            -o "$RUNNER_TEMP/storage-rwfs-mount-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/storage-rwfs-mount-policy"
      - name: Compile and run RC service wait interruption regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/service_wait_policy.c \
            -o "$RUNNER_TEMP/service-wait-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/service-wait-policy"

      - name: Compile and run RC notification result policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/rc_notify_batch_policy.c \
            -o "$RUNNER_TEMP/rc-notify-batch-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/rc-notify-batch-policy"
          python3 - <<'PY'
          from pathlib import Path

          rc = Path("trunk/user/rc/src/rc.c").read_text()
          init = Path("trunk/user/rc/src/init.c").read_text()
          header = Path("trunk/user/rc/src/rc.h").read_text()
          notify = Path("trunk/user/shared/src/notify_rc.c").read_text()
          notify_test = Path("trunk/user/shared/src/tests/notify_rc_status.c").read_text()
          compact = " ".join(rc.split())
          assert "errno = 0; entry = readdir(directory);" in compact
          assert "errno = 0; pending_entry = readdir(directory);" in compact
          assert "queue_read_error = errno;" in compact
          assert 'rc_notify_schedule_read_retry("read or inspect notification queue",' in compact
          assert "rc_notify_read_retry_state_take(&rc_notify_read_retry_state);" in compact
          retry_callback = rc.split("rc_notify_retry_deferred_read_error(void)", 1)[1]
          assert "rc_notify_read_retry_state_is_pending" in retry_callback
          assert "handle_notifications();" in retry_callback
          alarm_block = init.split("if (signal_state.alarm_pending)", 1)[1]
          assert "rc_notify_retry_deferred_read_error();" in alarm_block
          assert "void rc_notify_retry_deferred_read_error(void);" in header
          assert "rc_notify_queue_marker_is_safe_at_ex(" in notify
          assert "marker_error == ENOENT || marker_unsafe" in notify
          assert "cannot inspect completion marker" in notify
          assert "test_wait_retries_after_transient_probe_error" in notify_test
          assert "test_wait_retries_after_interrupted_sleep" in notify_test
          assert "test_wait_stops_after_repeated_sleep_interruptions" in notify_test
          assert "RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES + 1" in notify_test
          assert "test_sleep_eintr_remaining = 1" in notify_test
          assert "RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES" in notify
          assert "test_sleep_calls == 2" in notify_test
          print("RC notification queue and waiter retain markers across transient probe errors: PASS")
          PY
      - name: Compile and run firmware-update first-stop errno policy regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/firmware_update_stop_policy.c \
            -o "$RUNNER_TEMP/firmware-update-stop-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/firmware-update-stop-policy"
      - name: Compile and run firmware-update service snapshot and selective rollback regression
        run: |
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src -I trunk/user/shared/src \
            trunk/user/rc/src/tests/firmware_update_service_snapshot_policy.c \
            -o "$RUNNER_TEMP/firmware-update-service-snapshot-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/firmware-update-service-snapshot-policy"
          python3 - <<'PY'
          from pathlib import Path

          rc = Path("trunk/user/rc/src/rc.c").read_text()
          snapshot = rc.split("firmware_update_snapshot_background_services(", 1)[1].split(
              "static void\nfirmware_update_restore_background_services", 1
          )[0]
          restore = rc.split("firmware_update_restore_background_services(", 1)[1].split(
              "static int\nflash_firmware", 1
          )[0]
          flash = rc.split("flash_firmware(void)", 1)[1].split(
              "static int\nstorage_load_time", 1
          )[0]
          assert all(name in snapshot for name in (
              '"networkmap"', '"lld2d"', '"detect_internet"', '"rstats"',
              '"infosvr"', '"crond"', '"pppoe-relay"',
              '"rtinicapd"', '"rt2860apd"', '"lanauth"',
              '"wpa_supplicant"', '"wpa_cli"',
              '"bin_scutclient"', '"bin_mentohust"', '"vlmcsd"', '"iperf3"',
              '"dns-forwarder"', '"AdGuardHome"', '"smartdns"', '"adbyby"', '"ttyd"', '"zerotier-one"', '"miniupnpd"'
          ))
          snapshot_policy = Path(
              "trunk/user/rc/src/firmware_update_service_snapshot_policy.h"
          ).read_text()
          snapshot_test = Path(
              "trunk/user/rc/src/tests/firmware_update_service_snapshot_policy.c"
          ).read_text()
          assert "presence != PROCESS_PRESENCE_ABSENT" in snapshot_policy
          assert "presence != PROCESS_PRESENCE_RUNNING" in snapshot_policy
          assert "snapshot->observed_mask = 0;" in snapshot_policy
          assert "firmware_update_service_restore_action(" in snapshot_policy
          assert "FIRMWARE_UPDATE_RESTORE_UNKNOWN" in snapshot_policy
          assert "PROCESS_PRESENCE_UNKNOWN" in snapshot_test
          for macro in (
              "APP_SCUT", "APP_MENTOHUST", "APP_VLMCSD", "APP_IPERF3",
              "APP_DNSFORWARDER", "APP_ADGUARDHOME", "APP_SMARTDNS", "APP_ADBYBY", "APP_TTYD", "APP_ZEROTIER"
          ):
              assert macro in snapshot
          eapol_snapshot = rc.split("firmware_update_snapshot_eapol_service(", 1)[1].split(
              "static int\\nfirmware_update_snapshot_background_services", 1
          )[0]
          assert '"wpa_supplicant"' in eapol_snapshot
          assert '"wpa_cli"' in eapol_snapshot
          assert "firmware_update_eapol_snapshot_presence" in eapol_snapshot
          assert "firmware_update_snapshot_eapol_service(snapshot)" in snapshot
          assert "firmware_update_snapshot_iptv_service(snapshot)" in snapshot
          assert "firmware_update_snapshot_iappd_service(snapshot)" in snapshot
          assert 'system("/usr/bin/iappd.sh test")' in rc
          assert 'system("/usr/bin/iappd.sh start")' in rc
          assert "FIRMWARE_UPDATE_SERVICE_IAPPD" in snapshot_policy
          assert "test_iappd_restore_requires_original_activity_and_confirmed_absence" in snapshot_test
          iptv_snapshot = rc.split("firmware_update_snapshot_iptv_service(", 1)[1].split(
              "static int\\nfirmware_update_snapshot_eapol_service", 1
          )[0]
          assert all('"' + name + '"' in iptv_snapshot for name in (
              "igmpproxy", "udpxy", "msd_lite", "xupnpd"
          ))
          assert "firmware_update_service_group_snapshot_presence" in iptv_snapshot
          assert "firmware_update_snapshot_usb_printer_service(snapshot)" in snapshot
          printer_snapshot = rc.split("firmware_update_snapshot_usb_printer_service(", 1)[1].split(
              "static int\\nfirmware_update_snapshot_eapol_service", 1
          )[0]
          assert all(name in printer_snapshot for name in (
              '"u2ec"', '"lpd"', '"p910nd"', '"p9100d"', '"p9109d"'
          ))
          assert "firmware_update_service_group_snapshot_presence" in printer_snapshot
          assert "firmware_update_service_snapshot_complete(snapshot)" in snapshot
          assert all(name in restore for name in (
              "start_crond", "start_infosvr", "start_rstats",
              "start_8021x_rt", "start_8021x_wl", "start_auth_kabinet_if_configured",
              "firmware_update_start_pppoe_relay",
              "firmware_update_start_detect_internet",
              "firmware_update_start_networkmap",
              "start_scutclient", "start_mentohust", "start_vlmcsd", "start_iperf3",
              "start_dnsforwarder", "firmware_update_start_adguardhome", "start_smartdns",
              "firmware_update_start_adbyby", "start_ttyd", "start_zerotier",
              "start_upnp", "firmware_update_restore_eapol_service",
              "firmware_update_restore_iptv_service",
              "firmware_update_restore_usb_printer_service",
              "firmware_update_restore_iappd_service",
              "firmware_update_restore_wireguard_service"
          ))
          adguard_starter = rc.split("firmware_update_start_adguardhome(void)", 1)[1].split(
              "static int\\nfirmware_update_start_detect_internet", 1
          )[0]
          assert '"/usr/bin/adguardhome.sh", "start"' in adguard_starter
          assert '"zerotier-one"' in snapshot
          assert "FIRMWARE_UPDATE_SERVICE_ZEROTIER" in snapshot_policy
          assert "start_zerotier" in restore
          assert "firmware_update_snapshot_wireguard_service(snapshot)" in snapshot
          assert 'system("/usr/bin/wireguard.sh status")' in rc
          assert "FIRMWARE_UPDATE_SERVICE_WIREGUARD" in snapshot_policy
          assert "test_wireguard_restore_requires_original_activity_and_confirmed_absence" in snapshot_test
          assert "FIRMWARE_UPDATE_SERVICE_TTYD" in snapshot_policy
          assert "test_optional_apps_restore_in_reverse_teardown_order" in snapshot_test
          assert "firmware_update_service_restore_order(" in restore
          iptv_restore = rc.split("firmware_update_restore_iptv_service(", 1)[1].split(
              "static void\\nfirmware_update_restore_usb_printer_service", 1
          )[0]
          assert all('"' + name + '"' in iptv_restore for name in (
              "igmpproxy", "udpxy", "msd_lite", "xupnpd"
          ))
          assert "firmware_update_iptv_restore_action" in iptv_restore
          assert "get_ap_mode_status(&is_ap_mode)" in iptv_restore
          assert "restart_iptv(is_ap_mode)" in iptv_restore
          assert "test_iptv_restore_rebuilds_only_an_originally_active_proxy_group" in snapshot_test
          printer_restore = rc.split("firmware_update_restore_usb_printer_service(", 1)[1].split(
              "static void\\nfirmware_update_restore_eapol_service", 1
          )[0]
          assert "try_start_usb_printer_spoolers()" in printer_restore
          assert "test_service_group_snapshot_reports_any_running_member" in snapshot_test
          eapol_restore = rc.split("firmware_update_restore_eapol_service(", 1)[1].split(
              "static void\\nfirmware_update_restore_background_services", 1
          )[0]
          assert '"wpa_supplicant"' in eapol_restore
          assert '"wpa_cli"' in eapol_restore
          assert "firmware_update_eapol_restore_action" in eapol_restore
          assert "start_auth_eapol_if_configured()" in eapol_restore
          assert "test_eapol_snapshot_requires_both_daemons_to_agree" in snapshot_test
          assert "test_eapol_restore_rebuilds_only_an_originally_active_pair" in snapshot_test
          restore_one = rc.split("firmware_update_restore_one_service(", 1)[1].split(
              "static void\\nfirmware_update_restore_background_services", 1
          )[0]
          assert "process_inventory_scan(process_name, &current)" in restore_one
          assert "PROCESS_PRESENCE_UNKNOWN" in restore_one
          assert "PROCESS_PRESENCE_RUNNING" in restore_one
          assert "firmware_update_service_restore_action(snapshot, slot, presence)" in restore_one
          assert "test_restore_action_requires_original_running_and_current_absence" in snapshot_test
          relay_helper = rc.split("firmware_update_start_pppoe_relay(void)", 1)[1].split(
              "static void\\nfirmware_update_restore_one_service", 1
          )[0]
          assert "set_passthrough_pppoe(1)" in relay_helper
          wan = Path("trunk/user/rc/src/net_wan.c").read_text()
          eapol_helper = wan.split("start_auth_eapol_if_configured(void)", 1)[1].split(
              "int\\nstart_auth_kabinet_if_configured", 1
          )[0]
          assert '"ifname"' in eapol_helper
          assert "wan_ifname_copy" in eapol_helper
          assert "get_usb_modem_wan_status(0, &is_usb_modem)" in eapol_helper
          assert "get_wan_unit_proto_checked_status(0, &wan_proto)" in eapol_helper
          assert 'get_wan_unit_value_int_status(0, "auth_mode", &auth_mode)' in eapol_helper
          assert "auth_mode <= 1" in eapol_helper
          assert "start_auth_eapol(wan_ifname, 0, auth_mode - 2)" in eapol_helper
          kabinet_helper = wan.split("start_auth_kabinet_if_configured(void)", 1)[1].split(
              "static int\\nadd_man_gateway_routes", 1
          )[0]
          assert '"ifname_t"' in kabinet_helper
          assert "is_ifunit_modem_status" in kabinet_helper
          assert "get_wan_unit_proto_checked_status(0, &wan_proto)" in kabinet_helper
          assert 'get_wan_unit_value_int_status(0, "auth_mode", &auth_mode)' in kabinet_helper
          assert "auth_mode != 1" in kabinet_helper
          assert flash.count("firmware_update_restore_background_services(&background_services)") >= 9
          assert flash.index("firmware_update_snapshot_background_services(&background_services)") < flash.index("stop_vpn_client_under_lifecycle_lock()")
          print("Firmware-update pre-teardown snapshot and abort rollback wiring: PASS")
          PY
      - name: Verify firmware update notification status propagation
        run: python3 scripts/check_firmware_update_notification.py

      - name: Verify RWFS mount and Optware readiness integration
        run: python3 scripts/check_rwfs_mount_integration.py
      - name: Compile and run detached worker exec-handshake and rollback regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/detached_exec_start.c \
            -o "$RUNNER_TEMP/detached-exec-start"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/detached-exec-start"
      - name: Verify shared-library and RC integration boundaries
        run: python3 scripts/check_process_lifecycle_integration.py

      - name: Verify LAN startup error propagation through PID 1 and LAN restart
        run: |
          python3 - <<'PY'
          from pathlib import Path

          rc = Path("trunk/user/rc/src")
          lan = (rc / "net_lan.c").read_text()
          wifi = (rc / "net_wifi.c").read_text()
          auth_daemon = Path("trunk/user/802.1x/src/rtdot1x.c").read_text()
          auth_handshake = Path("trunk/user/802.1x/src/auth_startup_handshake.h").read_text()
          auth_regression = Path("trunk/user/802.1x/src/tests/auth_startup_handshake.c").read_text()
          auth_config = Path("trunk/user/802.1x/src/config.c").read_text()
          init = (rc / "rc.c").read_text()
          header = (rc / "rc.h").read_text()
          regression = (rc / "tests/service_start_status.c").read_text()
          net = (rc / "net.c").read_text()
          net_wan = (rc / "net_wan.c").read_text()
          route_status_regression = (rc / "tests/route_status_policy.c").read_text()
          netutils = Path("trunk/user/shared/src/netutils.c").read_text()
          bridge_policy = (rc / "bridge_config_policy.h").read_text()
          bridge_regression = (rc / "tests/bridge_config_policy.c").read_text()
          bridge_init_policy = (rc / "bridge_init_policy.h").read_text()
          bridge_init_regression = (rc / "tests/bridge_init_policy.c").read_text()
          wan_nvram_regression = (rc / "tests/wan_nvram_status_policy.c").read_text()
          script_link_policy = (rc / "udhcpc_script_link_policy.h").read_text()
          script_link_regression = (rc / "tests/udhcpc_script_link_policy.c").read_text()

          def body(source, signature):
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
              raise AssertionError("unterminated function: " + signature)

          assert "\nint\nstart_lan(int is_ap_mode, int do_wait)" in lan
          assert "\nint\nlan_up_manual(char *lan_ifname, char *lan_dname)" in lan
          assert "\nvoid\nint\nstart_lan(" not in lan
          assert "\nvoid\nlan_up_manual(" not in lan
          start_lan = body(lan, "start_lan(int is_ap_mode, int do_wait)")
          hostname = body(net, "get_our_hostname(void)")
          hostname_compact = " ".join(hostname.split())
          assert "static char host_name[256];" in hostname
          assert 'rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, "computer_name"' in hostname_compact
          assert 'rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, "productid"' in hostname_compact
          assert "nvram_safe_get(" not in hostname
          assert "return NULL;" in hostname

          xupnpd = body(net, "start_xupnpd(char *wan_ifname)")
          xupnpd_compact = " ".join(xupnpd.split())
          assert "char tmp1[128], tmp2[128], line[256], lan_addr[16], xport_text[16];" in xupnpd
          assert 'rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, "lan_ipaddr_t", lan_addr, sizeof(lan_addr))' in xupnpd_compact
          assert "nvram_safe_get(" not in xupnpd
          assert "xupnpd_config_valid_ipv4(lan_addr)" in xupnpd
          checked_xupnpd_port = xupnpd_compact.index('"xupnpd_enable_x"')
          xupnpd_range_policy = xupnpd_compact.index("iptv_proxy_enable_port_status(xport, &xport_enabled)")
          xupnpd_disabled_gate = xupnpd_compact.index("if (!xport_enabled)")
          xupnpd_lan_snapshot = xupnpd_compact.index('"lan_ipaddr_t"')
          xupnpd_proc_preflight = xupnpd_compact.index("xupnpd_process_presence(NULL, &scan_error)")
          assert checked_xupnpd_port < xupnpd_range_policy < xupnpd_disabled_gate < xupnpd_lan_snapshot < xupnpd_proc_preflight
          assert "configured port is out of range" in xupnpd
          assert "rc_wan_nvram_parse_int_value(xport_text, &xport)" in xupnpd_compact
          assert 'nvram_get_int("xupnpd_enable_x")' not in xupnpd
          assert "cannot read xupnpd enable-port selector" in xupnpd
          lua_udpxy = xupnpd_compact.split('else if (strstr(line, "cfg.udpxy_url="))', 1)[1].split('else if (strstr(line, "cfg.daemon")', 1)[0]
          assert '"udpxy_enable_x"' in lua_udpxy
          assert "rc_wan_nvram_parse_int_value(udpxy_port_text, &udpxy_port)" in lua_udpxy
          assert '"xupnpd_udpxy"' in lua_udpxy
          assert "xupnpd_config_boolean_status( udpxy_enable_text, &udpxy_enabled)" in lua_udpxy
          assert 'strcmp(udpxy_enable_text, "1") == 0' not in lua_udpxy
          assert 'nvram_get_int("udpxy_enable_x")' not in lua_udpxy
          assert 'nvram_match("xupnpd_udpxy", "1")' not in lua_udpxy
          assert "cannot read IPTV proxy port while preparing xupnpd configuration" in lua_udpxy
          assert "invalid xupnpd IPTV proxy integration selector" in lua_udpxy
          assert lua_udpxy.index('"xupnpd_udpxy"') < lua_udpxy.index("xupnpd_config_boolean_status")
          xupnpd_config_header = Path("trunk/user/rc/src/xupnpd_config_file.h").read_text()
          xupnpd_config_test = Path("trunk/user/rc/src/tests/xupnpd_config_file.c").read_text()
          assert "xupnpd_config_boolean_status" in xupnpd_config_header
          assert "test_boolean_selector_accepts_only_ui_values" in xupnpd_config_test
          assert 'snprintf(line, sizeof(line), "%scfg.udpxy_url=' in xupnpd
          assert "test_hostname_fallback_is_owned_across_cache_reuse" in bridge_init_regression
          assert "test_xupnpd_lan_address_is_owned_across_port_reads" in bridge_init_regression
          udpxy = body(net, "start_udpxy(char *wan_ifname)")
          udpxy_compact = " ".join(udpxy.split())
          udpxy_port_policy = udpxy_compact.index("iptv_proxy_enable_port_status(port, &port_enabled)")
          udpxy_disabled_gate = udpxy_compact.index("if (!port_enabled)")
          udpxy_proc_preflight = udpxy_compact.index("iptv_proxy_process_presence((void *)process_name, &scan_error)")
          assert udpxy_port_policy < udpxy_disabled_gate < udpxy_proc_preflight
          assert "configured port is out of range" in udpxy
          assert 'rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, "udpxy_clients"' in udpxy_compact
          assert 'rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, "udpxy_renew_period"' in udpxy_compact
          assert 'nvram_safe_get("udpxy_clients")' not in udpxy
          assert 'nvram_safe_get("udpxy_renew_period")' not in udpxy
          assert '"-p", udpxy_port' in udpxy_compact
          assert '"-c", udpxy_clients' in udpxy_compact
          assert '"-M", udpxy_renew_period' in udpxy_compact
          assert "test_udpxy_launch_options_are_owned_across_reads" in bridge_init_regression
          assert "operation_status = ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk);" in start_lan
          assert "operation_status = start_udhcpc_lan(lan_ifname);" in start_lan
          assert "operation_status = lan_up_manual(lan_ifname, lan_dname);" in start_lan
          assert "operation_status = add_static_lan_routes(lan_ifname);" in start_lan
          assert '#include "udhcpc_script_link_policy.h"' in lan
          assert "operation_status = rc_udhcpc_script_link_ensure(" in start_lan
          link_prepare_at = start_lan.index("operation_status = rc_udhcpc_script_link_ensure(")
          link_gate_at = start_lan.index("if (operation_status == 0)", link_prepare_at)
          dhcp_launch_at = start_lan.index("operation_status = start_udhcpc_lan(lan_ifname);")
          assert link_prepare_at < link_gate_at < dhcp_launch_at
          assert start_lan.count("rc_first_service_start_status(start_status, operation_status)") >= 5
          assert "saved_errno != EEXIST" in script_link_policy
          assert "memcmp(existing_target, target, target_length)" in script_link_policy
          assert "test_existing_exact_link_is_idempotent" in script_link_regression
          assert "test_existing_wrong_link_is_not_replaced" in script_link_regression
          assert "test_existing_non_symlink_is_rejected" in script_link_regression
          assert "test_creation_error_does_not_attempt_readback" in script_link_regression
          assert "return start_status;" in start_lan

          auth_ioctl = body(auth_daemon, "int RT_ioctl(")
          assert "auth_startup_format_interface_name(wrq.ifr_name" in auth_ioctl
          assert "sizeof(wrq.ifr_name)" in auth_ioctl
          assert "sprintf(wrq.ifr_name" not in auth_ioctl
          assert "test_interface_name_formatting_is_bounded" in auth_regression
          assert "ENAMETOOLONG" in auth_handshake
          auth_socket_setup = body(auth_daemon, "int Apd_init_sockets(rtapd *rtapd)")
          auth_config_query = body(auth_config, "Query_config_from_driver(int ioctl_sock")
          assert "auth_startup_format_interface_name(ifr.ifr_name" in auth_socket_setup
          assert "strcpy(ifr.ifr_name" not in auth_socket_setup
          assert "sprintf(ifr.ifr_name" not in auth_socket_setup
          assert "memcpy(ifr.ifr_name" in auth_socket_setup
          assert '#include "auth_startup_handshake.h"' in auth_config
          assert auth_config_query.count("auth_startup_copy_interface_name(") == 2
          assert "nas_id_len > sizeof(conf->nasId[i])" in auth_config_query
          assert "NAS-Identifier: %.*s" in auth_config_query
          assert r"\\n" not in auth_config_query
          assert r"\\n" not in auth_socket_setup
          assert "memcpy(conf->eap_if_name" not in auth_config_query
          assert "memcpy(conf->preauth_if_name" not in auth_config_query
          assert "test_driver_interface_name_copy_is_bounded" in auth_regression

          assert "auth_startup_validate_driver_count(" in auth_config_query
          assert "sizeof(pDot1xCmmConf->Dot1xBssInfo[i].radius_srv_info) /" in auth_config_query
          assert auth_config_query.count("auth_startup_copy_radius_secret(") == 2
          assert "strdup((const char *)pDot1xCmmConf" not in auth_config_query
          assert "conf->mbss_auth_server[i]->shared_secret =" in auth_config_query
          assert "conf->auth_server->shared_secret =" in auth_config_query
          assert "RADIUS key configured" in auth_config_query
          assert "test_driver_radius_fields_are_bounded" in auth_regression
          config_free_radius = body(auth_config, "static void Config_free_radius(")
          assert "auth_startup_clear_secret(servers[i].shared_secret" in config_free_radius
          assert "servers[i].shared_secret_len + 1" in config_free_radius
          assert config_free_radius.index("auth_startup_clear_secret(") < config_free_radius.index("free(servers[i].shared_secret)")
          assert "test_radius_secret_clear_is_not_optimized_away" in auth_regression
          auth_main = body(auth_daemon, "main(int argc, char *argv[])")
          auth_ready = body(auth_daemon, "wait_for_authenticator_ready(")
          assert "pipe(startup_pipe)" in auth_main
          assert "if (child_pid < 0)" in auth_main
          assert "if (RT_ioctl(" in auth_main
          assert auth_main.index("Apd_setup_interface(interfaces.rtapd[0])") < auth_main.index("RT_ioctl(")
          assert auth_main.index("RT_ioctl(") < auth_main.index("auth_startup_write_result(startup_pipe[1], 0)")
          assert "auth_startup_read_result(startup_fd, startup_result)" in auth_ready
          assert "poll(&startup_poll, 1, 1000)" in auth_ready
          assert "AUTH_STARTUP_READY_TIMEOUT_SECONDS" in auth_ready
          assert "kill(child_pid, SIGKILL)" in auth_main
          assert auth_main.count("auth_startup_waitpid_with_retry(") == 2
          assert "waitpid(" not in auth_main
          auth_wait_adapter = body(auth_daemon, "auth_startup_waitpid_system(")
          assert "return waitpid(child, status, options);" in auth_wait_adapter
          auth_wait_policy = body(auth_handshake, "auth_startup_waitpid_with_retry(")
          assert "interruptions >= AUTH_STARTUP_WAIT_MAX_INTERRUPTS" in auth_wait_policy
          assert "AUTH_STARTUP_WAIT_MAX_INTERRUPTS 8U" in auth_handshake
          assert "test_authenticator_wait_retries_through_budget" in auth_regression
          assert "test_authenticator_wait_exhaustion_is_bounded" in auth_regression
          assert "test_authenticator_wait_non_eintr_error_is_not_retried" in auth_regression
          assert "if (interfaces.rtapd)" in auth_main
          assert "if (eloop_initialized)" in auth_main
          assert "if (!startup_reported)" in auth_main
          assert "AUTH_STARTUP_IO_MAX_INTERRUPTS" in auth_handshake
          assert "test_real_pipe_round_trip" in auth_regression
          assert "test_eof_is_not_a_ready_notification" in auth_regression
          assert "test_interrupt_storm_is_bounded" in auth_regression

          manual = body(lan, "lan_up_manual(char *lan_ifname, char *lan_dname)")
          assert "return EINVAL;" in manual
          assert "return gateway_status;" in manual
          assert "int lock, saved_errno, notify_status, gateway_status;" in manual
          manual_compact = " ".join(manual.split())
          assert "char gateway_ip[16], dns1_ip[16], dns2_ip[16];" in manual
          assert "struct rc_wan_nvram_snapshot_field resolver_fields[3];" in manual
          for index, key, destination in (
              (0, "lan_gateway", "gateway_ip"),
              (1, "lan_dns1", "dns1_ip"),
              (2, "lan_dns2", "dns2_ip"),
          ):
              assert f'resolver_fields[{index}].param_name = "{key}";' in manual
              assert f"resolver_fields[{index}].destination = {destination};" in manual
          assert "rc_wan_nvram_copy_snapshot(" in manual
          assert "lan_dhcp_snapshot_begin" in manual
          assert "lan_dhcp_snapshot_get" in manual
          assert "lan_dhcp_snapshot_end" in manual
          assert 'nvram_safe_get("lan_gateway")' not in manual
          assert 'nvram_safe_get("lan_dns1")' not in manual
          assert 'nvram_safe_get("lan_dns2")' not in manual
          manual_snapshot = manual_compact.index("gateway_status = rc_wan_nvram_copy_snapshot(")
          manual_error = manual_compact.index("if (gateway_status != 0)", manual_snapshot)
          manual_return = manual_compact.index("return gateway_status;", manual_error)
          manual_lock = manual_compact.index('lock = file_lock("resolv")')
          manual_route = manual_compact.index("route_add(")
          assert manual_snapshot < manual_error < manual_return < manual_lock < manual_route
          router_hosts = body(net_wan, "update_hosts_router(const char *lan_ipaddr)")
          router_hosts_compact = " ".join(router_hosts.split())
          assert "char lan_dname[256];" in router_hosts
          assert 'rc_wan_nvram_copy_value( wan_nvram_checked_get_callback, NULL, "lan_domain"' in router_hosts_compact
          assert 'nvram_safe_get("lan_domain")' not in router_hosts
          assert router_hosts_compact.index('"lan_domain"') < router_hosts_compact.index("if (lan_domain_status != 0)") < router_hosts_compact.index("get_ipv6_type_status(")
          assert "test_manual_lan_gateway_snapshot_survives_dns_reads" in bridge_init_regression
          assert "test_router_hostname_domain_snapshot_survives_ipv6_reads" in bridge_init_regression
          assert "return rc_first_service_start_status(status, saved_errno);" in manual
          assert "return status;" in manual

          restart = body(lan, "full_restart_lan(void)")
          assert 'lan_restart_record_status(&restart_status, "disable LAN bridge STP",' in restart
          assert 'br_set_stp(IFNAME_BR, 0));' in restart
          assert 'lan_restart_record_status(&restart_status, "set LAN bridge forward delay for restart",' in restart
          assert 'br_set_fd(IFNAME_BR, 2));' in restart
          assert 'lan_restart_record_status(&restart_status, "power down LAN ports",' in restart
          assert 'phy_ports_lan_power(0));' in restart
          assert 'lan_restart_record_status(&restart_status, "power up LAN ports",' in restart
          assert 'phy_ports_lan_power(1));' in restart
          assert "lan_start_status = start_lan(is_ap_mode, 1);" in restart
          assert 'lan_restart_record_status(&restart_status, "start LAN services", lan_start_status);' in restart
          assert 'lan_restart_record_status(&restart_status, "restore LAN bridge STP",' in restart
          assert 'br_set_stp(IFNAME_BR, 1));' in restart
          assert 'lan_restart_record_status(&restart_status, "restore LAN bridge forward delay",' in restart
          assert 'br_set_fd(IFNAME_BR, 15));' in restart
          assert 'lan_restart_record_status(&restart_status, "restart WAN after LAN restart",' in restart
          assert 'full_restart_wan());' in restart
          assert 'lan_restart_record_status(&restart_status, "start VPN server after WAN restart",' in restart
          wan_restart_at = restart.index('full_restart_wan()')
          vpn_start_after_wan = restart.index('start_vpn_server()', wan_restart_at)
          restart_order = (
              restart.index('br_set_stp(IFNAME_BR, 0)'),
              restart.index('br_set_fd(IFNAME_BR, 2)'),
              restart.index('phy_ports_lan_power(0)'),
              restart.index('phy_ports_lan_power(1)'),
              restart.index('start_lan(is_ap_mode, 1)'),
              restart.index('br_set_stp(IFNAME_BR, 1)'),
              restart.index('br_set_fd(IFNAME_BR, 15)'),
              wan_restart_at,
              vpn_start_after_wan,
          )
          assert restart_order == tuple(sorted(restart_order))
          assert "return restart_status;" in restart

          loopback = body(lan, "init_loopback(void)")
          assert ("int" + chr(10) + "init_loopback(void)") in lan
          assert 'status = ifconfig("lo", IFUP, "127.0.0.1", "255.0.0.0");' in loopback
          assert 'status = route_add("lo", 0, "127.0.0.0", "0.0.0.0", "255.0.0.0");' in loopback
          assert loopback.index('if (status != 0)') < loopback.index('route_add("lo"')
          assert loopback.index('return status;') < loopback.index('route_add("lo"')
          assert "return status;" in loopback

          init_body = body(init, "init_router(void)")
          assert "int lan_start_status = start_lan(is_ap_mode, 0);" in init_body
          assert "boot_services_status = rc_first_service_start_status(" in init_body
          assert "int loopback_start_status = init_loopback();" in init_body
          assert "boot_services_status, loopback_start_status);" in init_body
          assert "int start_lan(int is_ap_mode, int do_wait);" in header
          assert "int lan_up_manual(char *lan_ifname, char *lan_dname);" in header
          assert "test_lan_start_preserves_first_required_failure();" in regression
          bridge = body(lan, "config_bridge(int is_ap_mode)")
          bridge_policy_body = body(bridge_policy, "rc_bridge_config_apply(")
          iptv = body(net, "restart_iptv(int is_ap_mode)")
          assert ("int" + chr(10) + "config_bridge(int is_ap_mode)") in lan
          assert "int config_bridge(int is_ap_mode);" in header
          assert "rc_bridge_config_apply(" in bridge and "return status;" in bridge
          assert "failure_count" in bridge and "first_failure" in bridge
          assert bridge_policy_body.count("rc_bridge_config_record_failure(status") == 7
          for operation in ("multicast_router", "multicast_querier",
                            "multicast_query_use_ifaddr", "multicast_snooping",
                            "multicast_to_unicast", "phy_igmp_static_port",
                            "phy_igmp_snooping"):
              assert operation in bridge_policy_body
          assert "operation_status = config_bridge(is_ap_mode);" in start_lan
          assert "rc_first_service_start_status(start_status, operation_status)" in start_lan
          assert "operation_status = config_bridge(is_ap_mode);" in iptv
          assert "return rc_first_service_start_status(start_status, operation_status);" in iptv
          assert "return rc_first_service_start_status(start_status, stop_status);" in iptv
          assert "test_first_failure_is_returned_after_all_operations" in bridge_regression

          init_bridge = body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
          switch_vlan = body(lan, "switch_config_vlan(int first_call)")
          switch_vlan_restart = body(lan, "restart_switch_config_vlan(void)")
          switch_base = body(lan, "switch_config_base(void)")
          switch_storm = body(lan, "switch_config_storm(void)")
          switch_link = body(lan, "switch_config_link(void)")
          full_wan_restart = body(net_wan, "full_restart_wan(void)")
          l2tp_start_merge = body(net_wan, "merge_l2tp_server_start_status(int wan_status)")
          try_wan_reconnect = body(net_wan, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)")
          deferred_wan_connect = body(net_wan, "deferred_wan_connect(void)")
          bridge_create = body(lan, "init_bridge_add_bridge(const char *bridge_ifname)")
          bridge_add = body(netutils, "br_add_del_bridge(const char *brname, int is_add)")
          bridge_member_add = body(netutils, "br_add_del_if_internal(const char *brname, const char *ifname, int is_add,")
          module_loader = body(lan, "init_bridge_load_module_verified(const char *module_name, const char *module_param)")
          assert ("int" + chr(10) + "init_bridge(int is_ap_mode, int *switch_wan_status)") in lan
          assert "int init_bridge(int is_ap_mode, int *switch_wan_status);" in header
          assert "operation_status = switch_config_vlan(1);" in init_bridge
          bridge_compact = " ".join(init_bridge.split())
          assert "if (rc_bridge_init_guest_ap_rollback_required(&bridge_status))" in bridge_compact
          assert "return !status || status->first_status != 0;" in bridge_init_policy
          assert "test_wan_bridge_port_selection_fails_closed_on_mode_read_error();" in bridge_init_regression
          assert "get_wan_bridge_mode()" not in init_bridge
          wan_mode_read_at = bridge_compact.index("lan_wan_bridge_mode_status(&wan_bridge_mode)")
          wan_mode_policy_at = bridge_compact.index("rc_bridge_init_wan_port_uses_vlan(", wan_mode_read_at)
          wan_mode_error_at = bridge_compact.index("if (operation_status != 0)", wan_mode_policy_at)
          wan_mode_return_at = bridge_compact.index("return operation_status;", wan_mode_error_at)
          wireless_preflight_at = bridge_compact.index("rc_bridge_wireless_state_read(")
          assert wan_mode_read_at < wan_mode_policy_at < wan_mode_error_at < wan_mode_return_at < wireless_preflight_at
          assert "if (wan_port_uses_vlan)" in bridge_compact
          wireless_state_read = body(bridge_init_policy, "rc_bridge_wireless_state_read(")
          for key in ('"rt_radio_x"', '"rt_mode_x"', '"wl_radio_x"', '"wl_mode_x"'):
              assert key in wireless_state_read
          assert wireless_state_read.index('"rt_radio_x"') < wireless_state_read.index('"rt_mode_x"')
          assert wireless_state_read.index('"rt_mode_x"') < wireless_state_read.index('"wl_radio_x"')
          assert wireless_state_read.index('"wl_radio_x"') < wireless_state_read.index('"wl_mode_x"')
          assert "goto fail;" in wireless_state_read
          for field in ("rt_radio_on", "rt_mode_x", "wl_radio_on", "wl_mode_x"):
              assert wireless_state_read.count("state->" + field + " = 0;") == 2
          assert "test_bridge_wireless_selectors_are_snapshotted_before_startup" in bridge_init_regression
          assert "test_bridge_wireless_selector_failure_aborts_and_clears_snapshot" in bridge_init_regression
          wireless_preflight_at = bridge_compact.index("rc_bridge_wireless_state_read(")
          wireless_preflight_error_at = bridge_compact.index("if (operation_status != 0)", wireless_preflight_at)
          wireless_preflight_return_at = bridge_compact.index("return operation_status;", wireless_preflight_error_at)
          assert wireless_preflight_at < wireless_preflight_error_at < wireless_preflight_return_at
          assert wireless_preflight_return_at < bridge_compact.index("rc_wan_nvram_copy_value(")
          assert wireless_preflight_return_at < bridge_compact.index("switch_config_vlan(1)")
          for legacy_getter in ("get_enabled_radio_rt()", "get_mode_radio_rt()",
                                "get_enabled_radio_wl()", "get_mode_radio_wl()"):
              assert legacy_getter not in init_bridge
          assert "bridge_wireless_nvram_read_int" in init_bridge
          assert "return wireless_nvram_get_int_status(name, value);" in lan
          checked_wireless_reader = body(wifi, "int\nwireless_nvram_get_int_status(")
          assert "nvram_get_checked(name, &stored_value)" in checked_wireless_reader
          assert "wireless_radio_nvram_int_status(" in checked_wireless_reader
          assert "int wireless_nvram_get_int_status(const char *name, int *value);" in header
          assert "if (switch_wan_status) *switch_wan_status = EIO;" in bridge_compact
          assert "int switch_config_status = 0;" in bridge_compact
          assert "char lan_hwaddr[24];" in init_bridge
          assert 'nvram_safe_get("lan_hwaddr")' not in init_bridge
          lan_mac_read = bridge_compact.index('operation_status = rc_wan_nvram_copy_value( lan_nvram_get_checked, NULL, "lan_hwaddr", lan_hwaddr, sizeof(lan_hwaddr));')
          lan_mac_error = bridge_compact.index("if (operation_status != 0)", lan_mac_read)
          lan_mac_return = bridge_compact.index("return operation_status;", lan_mac_error)
          assert lan_mac_read < lan_mac_error < lan_mac_return < bridge_compact.index("operation_status = switch_config_vlan(1);")
          assert "test_bridge_lan_hwaddr_cache_copy_is_stable" in bridge_init_regression
          assert "test_bridge_lan_hwaddr_read_error_aborts_preflight" in bridge_init_regression
          vlan_config = bridge_compact.index("operation_status = switch_config_vlan(1);")
          vlan_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "switch VLAN setup", operation_status);', vlan_config)
          phy_reconcile = bridge_compact.index("switch_power_status = rc_bridge_init_switch_phy_reconcile(")
          wan_publish = bridge_compact.index("*switch_wan_status = rc_bridge_init_wan_readiness_status(", phy_reconcile)
          assert vlan_config < vlan_record < phy_reconcile < wan_publish
          assert "*switch_wan_status = rc_bridge_init_wan_readiness_status( switch_config_status, switch_power_status);" in bridge_compact
          assert "switch_vlan_setup_status" not in bridge_compact
          assert 'rc_bridge_init_record(&bridge_status, "quiesce WAN PHY after switch topology failure", switch_power_status);' in bridge_compact
          assert "rc_bridge_init_wan_readiness_status" in bridge_init_policy
          assert "test_wan_readiness_requires_confirmed_switch_isolation_and_phy" in bridge_init_regression
          assert 'rc_bridge_init_record(&bridge_status, "switch VLAN setup", operation_status);' in init_bridge

          start_lan_compact = " ".join(start_lan.split())
          assert 'identity_fields[0].param_name = "lan_ipaddr";' in start_lan
          assert 'identity_fields[1].param_name = "lan_netmask";' in start_lan
          assert "rc_wan_nvram_copy_snapshot(" in start_lan
          assert "lan_dhcp_snapshot_begin" in start_lan
          assert "lan_dhcp_snapshot_get" in start_lan
          assert "lan_dhcp_snapshot_end" in start_lan
          assert 'identity_fields[2].param_name = "lan_domain";' in start_lan
          assert 'rc_wan_nvram_copy_value(lan_nvram_get_checked' not in start_lan_compact
          assert all('nvram_safe_get("' + key + '")' not in start_lan
                     for key in ("lan_ipaddr", "lan_netmask", "lan_domain"))
          start_lan_ip = start_lan_compact.index('"lan_ipaddr"')
          start_lan_mask = start_lan_compact.index('"lan_netmask"')
          start_lan_domain = start_lan_compact.index('"lan_domain"')
          start_lan_snapshot = start_lan_compact.index("operation_status = rc_wan_nvram_copy_snapshot(")
          start_lan_ifup = start_lan_compact.index("ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk)")
          start_lan_error = start_lan_compact.index("if (operation_status != 0)")
          start_lan_return = start_lan_compact.index("return operation_status;", start_lan_error)
          assert start_lan_ip < start_lan_mask < start_lan_domain < start_lan_snapshot < start_lan_error < start_lan_return < start_lan_ifup
          hosts_ap = body(lan, "update_hosts_ap(void)")
          hosts_ap_compact = " ".join(hosts_ap.split())
          assert 'fields[0].param_name = "lan_ipaddr_t";' in hosts_ap
          assert 'fields[1].param_name = "lan_domain_t";' in hosts_ap
          assert "rc_wan_nvram_copy_snapshot(" in hosts_ap
          assert "lan_dhcp_snapshot_begin" in hosts_ap
          assert "lan_dhcp_snapshot_get" in hosts_ap
          assert "lan_dhcp_snapshot_end" in hosts_ap
          host_lock_at = hosts_ap_compact.index("dnsmasq_lifecycle_lock_acquire_path(")
          host_snapshot_at = hosts_ap_compact.index("rc_wan_nvram_copy_snapshot(")
          host_publish_gate = hosts_ap_compact.index("if (status == 0)", host_snapshot_at)
          host_create_at = hosts_ap_compact.index(
              "create_hosts_lan_internal(lan_ipaddr, lan_dname, hosts_lock)"
          )
          host_unlock_at = hosts_ap_compact.index("dnsmasq_lifecycle_lock_release(hosts_lock)")
          assert host_lock_at < host_snapshot_at < host_publish_gate < host_create_at < host_unlock_at
          assert "rc_wan_nvram_copy_value(" not in hosts_ap
          assert "nvram_safe_get(" not in hosts_ap
          assert "test_transactional_ap_host_identity_snapshot" in wan_nvram_regression
          assert "rc_wan_nvram_copy_snapshot(" in start_lan
          for operation in ("set MAC interface address", "bring up MAC interface",
                            "power up switch PHYs", "create LAN bridge",
                            "set LAN bridge STP", "set LAN bridge forward delay",
                            "set LAN bridge address", "bring up LAN bridge"):
              assert operation in init_bridge
          assert "return rc_bridge_init_result(&bridge_status);" in init_bridge
          assert 'rc_bridge_init_record(&bridge_status, "attach router LAN port", operation_status);' in init_bridge
          assert 'rc_bridge_init_record(&bridge_status, "attach AP LAN port", operation_status);' in init_bridge
          lan_member_calls = [
              line.strip() for line in init_bridge.splitlines()
              if "br_add_del_if(IFNAME_BR, IFNAME_LAN, 1);" in line
          ]
          assert len(lan_member_calls) == 2
          assert all(call.startswith("operation_status = ") for call in lan_member_calls)
          assert "br_add_del_bridge(bridge_ifname, 1)" in bridge_create
          assert "saved_errno = errno;" in bridge_add
          assert bridge_add.index("saved_errno = errno;") < bridge_add.index("close(sockfd);")
          assert "if (ret < 0)\n\t\terrno = saved_errno;" in bridge_add
          assert "saved_errno = errno;" in bridge_member_add
          assert bridge_member_add.index("saved_errno = errno;") < bridge_member_add.rindex("close(sockfd);")
          assert "if (ret < 0)\n\t\terrno = saved_errno;" in bridge_member_add
          assert "saved_errno == EEXIST" in bridge_create
          assert "br_bridge_is_empty(bridge_ifname)" in bridge_create
          assert "rc_bridge_init_add_bridge_result" in bridge_create
          assert "rc_module_load_verified(module_name, module_param, &ops)" in module_loader
          assert "is_module_loaded" in module_loader
          assert 'init_bridge_load_module_verified("iNIC_mii", inic_param)' in init_bridge

          # Every requested radio mode/interface must feed its real start result
          # into the bridge initializer; otherwise init_router() reports success
          # even when an enabled AP/WDS/APCLI interface failed to come up.
          for signature in (
              "start_wifi_ap_rt(int radio_on)", "start_wifi_wds_rt(int radio_on)",
              "start_wifi_apcli_rt(int radio_on)", "start_wifi_ap_wl(int radio_on)",
              "start_wifi_wds_wl(int radio_on)", "start_wifi_apcli_wl(int radio_on)",
          ):
              assert signature in wifi, signature
          for call, operation in (
              ("start_wifi_ap_rt(rt_radio_on)", "2.4GHz AP radio startup"),
              ("start_wifi_wds_rt(rt_radio_on)", "2.4GHz WDS radio startup"),
              ("start_wifi_apcli_rt(rt_radio_on)", "2.4GHz APCLI radio startup"),
              ("start_wifi_ap_wl(wl_radio_on)", "5GHz AP radio startup"),
              ("start_wifi_wds_wl(wl_radio_on)", "5GHz WDS radio startup"),
              ("start_wifi_apcli_wl(wl_radio_on)", "5GHz APCLI radio startup"),
          ):
              status_variable = {
                  "start_wifi_ap_rt(rt_radio_on)": "rt_ap_start_status",
                  "start_wifi_ap_wl(wl_radio_on)": "wl_ap_start_status",
              }.get(call, "operation_status")
              expected = status_variable + " = " + call + ";"
              recorded = 'rc_bridge_init_record(&bridge_status, "' + operation + '", ' + status_variable + ');'
              assert expected in init_bridge, expected
              assert recorded in init_bridge, recorded
          rt_ap_record = 'rc_bridge_init_record(&bridge_status, "2.4GHz AP radio startup", rt_ap_start_status);'
          assert init_bridge.index("rt_ap_start_status = start_wifi_ap_rt(rt_radio_on);") < init_bridge.index(rt_ap_record)
          assert init_bridge.index(rt_ap_record) < init_bridge.index("operation_status = ifconfig(IFNAME_BR, IFUP, NULL, NULL);")
          # Wireless config publication is required boot preparation too. These
          # calls return -1 when the atomic file publish fails; none may be dropped.
          for call, operation in (
              ("gen_ralink_config_2g(1)", "prepare 2.4GHz wireless configuration"),
              ("gen_ralink_config_5g(1)", "prepare 5GHz wireless configuration"),
              ("gen_ralink_config_5g(0)", "restore 5GHz wireless configuration"),
              ("gen_ralink_config_2g(0)", "restore 2.4GHz wireless configuration"),
          ):
              call_count = init_bridge.count(call)
              assert call_count > 0, call
              capture = 'operation_status = ' + call + '; rc_bridge_init_record(&bridge_status, "' + operation + '", operation_status);'
              assert bridge_compact.count(capture) == call_count, (call, operation)
          assert "test_wireless_config_generation_failure_reaches_bridge_status();" in bridge_init_regression
          assert "return rc_bridge_init_result(&bridge_status);" in init_bridge

          assert 'rc_bridge_init_record(&bridge_status, "required iNIC MII module", operation_status);' in init_bridge
          assert "optional hw_nat bridge offload unavailable" in init_bridge
          assert 'init_bridge_load_module_verified("hw_nat", "ttl_regen=0")' in init_bridge
          assert ("int" + chr(10) + "switch_config_vlan(int first_call)") in lan
          assert "int switch_config_vlan(int first_call);" in header
          assert "rc_bridge_vlan_rule_t vlan_rules[SWAPI_VLAN_RULE_NUM];" in switch_vlan
          assert "static const rc_bridge_vlan_apply_ops_t apply_ops =" in switch_vlan
          assert "phy_ports_wan_power, phy_vlan_rule_set, phy_bridge_mode" in switch_vlan
          assert "operation_status = rc_bridge_vlan_topology_apply(" in switch_vlan
          assert "&apply_ops, vlan_rules, SWAPI_VLAN_RULE_NUM" in switch_vlan
          assert "return operation_status;" in switch_vlan
          vlan_transaction = body(bridge_init_policy, "rc_bridge_vlan_topology_apply(")
          assert "status = ops->power_wan(0);" in vlan_transaction
          assert "for (rule_id = 0; rule_id < rule_count; ++rule_id)" in vlan_transaction
          assert "if (status != 0)" in vlan_transaction
          assert "return ops->set_bridge_mode(bridge_mode, isolated_mode);" in vlan_transaction
          assert "test_vlan_topology_stops_at_first_failed_rule_without_bridge_transition();" in bridge_init_regression
          assert "test_switch_phy_power_stays_quiesced_after_incomplete_setup();" in bridge_init_regression
          assert "optional iNIC isolation reset failed" in switch_vlan
          assert "operation_status = switch_config_vlan(0);" in switch_vlan_restart
          runtime_wan_restore = switch_vlan_restart.index("rc_bridge_vlan_topology_restore_wan(")
          assert switch_vlan_restart.index("if (operation_status == 0)") < runtime_wan_restore
          assert runtime_wan_restore < switch_vlan_restart.index("if (operation_status != 0)", runtime_wan_restore)
          assert switch_vlan_restart.index("if (operation_status != 0)", runtime_wan_restore) < switch_vlan_restart.index("pvid_wan_after = phy_vlan_pvid_wan_get();")
          assert "test_runtime_vlan_restore_reenables_wan_only_after_success();" in bridge_init_regression
          assert "return power_wan(1);" in bridge_init_policy
          assert "operation_status = full_restart_wan();" in switch_vlan_restart
          assert "return start_status;" in switch_vlan_restart
          assert "int restart_switch_config_vlan(void);" in header
          assert "int switch_wan_status = EIO;" in init_body
          assert "int bridge_start_status = init_bridge(is_ap_mode, &switch_wan_status);" in init_body
          assert "boot_services_status, bridge_start_status);" in init_body
          assert "init_bridge(is_ap_mode, &switch_wan_status);" in init_body
          wan_gate = init_body.index("firewall_startup_policy_wan_failure_status(")
          wan_status_arg = init_body.index("switch_wan_status", wan_gate)
          wan_start = init_body.index("start_wan();", wan_status_arg)
          assert wan_gate < wan_status_arg < wan_start
          switch_notifications = body(init, "handle_notifications(void)")
          assert "get_ap_mode_status(&is_ap_mode)" in switch_notifications
          assert "bridge configuration skipped because AP/router mode cannot be verified" in switch_notifications
          assert "config_bridge(is_ap_mode)" in switch_notifications
          assert "config_bridge(get_ap_mode())" not in switch_notifications
          assert "rc_notify_merge_action_result(action_result, restart_switch_config_vlan())" in body(init, "handle_notifications(void)")
          assert "test_bridge_add_idempotency_requires_confirmed_bridge();" in bridge_init_regression
          assert "test_any_bridge_initialization_failure_requires_guest_ap_rollback();" in bridge_init_regression
          assert "rc_bridge_init_record" in bridge_init_policy
          for operation in ("jumbo frame setting", "green Ethernet setting", "EEE LPI setting"):
              assert operation in switch_base
          for operation in ("unknown-unicast storm control", "unknown-multicast storm control",
                            "multicast storm control", "broadcast storm control"):
              assert operation in switch_storm
          assert switch_storm.count("rc_bridge_init_record(&storm_status") == 4
          assert 'rc_bridge_init_record(&link_status, "WAN link control", operation_status);' in switch_link
          assert 'rc_bridge_init_record(&link_status, "LAN link control", operation_status);' in switch_link
          assert "phy_set_link_port(SWAPI_PORT_WAN" in switch_link
          assert "phy_set_link_port(SWAPI_PORT_LAN1+i" in switch_link
          assert "int switch_config_base(void);" in header
          assert "int switch_config_storm(void);" in header
          assert "int switch_config_link(void);" in header
          for operation in ("switch_config_base()", "switch_config_storm()", "switch_config_link()"):
              assert operation in init_bridge
          assert "rc_notify_merge_action_result(action_result, switch_config_base())" in body(init, "handle_notifications(void)")
          assert "rc_notify_merge_action_result(action_result, switch_config_storm())" in body(init, "handle_notifications(void)")
          assert "rc_notify_merge_action_result(action_result, switch_config_link())" in body(init, "handle_notifications(void)")
          assert "switch_vlan_status = switch_config_vlan(0);" in full_wan_restart
          assert "if (switch_vlan_status != 0)" in full_wan_restart
          assert "return switch_vlan_status;" in full_wan_restart
          assert full_wan_restart.index("return switch_vlan_status;") < full_wan_restart.index("status = start_wan();")
          assert "status = add_static_lan_routes(IFNAME_BR);" in full_wan_restart
          assert "static LAN routes could not be restored" in full_wan_restart
          assert full_wan_restart.index("return status;") < full_wan_restart.index("status = start_wan();")
          assert "status = phy_clear_mac_table();" in full_wan_restart
          assert "switch MAC table could not be cleared" in full_wan_restart
          assert full_wan_restart.index("switch MAC table could not be cleared") < full_wan_restart.index("status = start_wan();")
          assert "get_nvram_match_checked_status(" in l2tp_start_merge
          assert '"l2tp_srv_t", "1", &l2tp_enabled' in " ".join(l2tp_start_merge.split())
          assert "l2tp_config_status != 0" in l2tp_start_merge
          assert "route_status_l2tp_server_start_requested(" in l2tp_start_merge
          assert "xl2tp_status = safe_start_xl2tpd();" in l2tp_start_merge
          assert "wan_status == 0 && xl2tp_status < 0" in l2tp_start_merge
          assert "return route_status_l2tp_server_start_result(" in l2tp_start_merge
          assert "test_l2tp_server_start_selector_failure_is_fail_closed" in route_status_regression
          assert "route_status_l2tp_server_start_result(0, EIO, 0) == EIO" in route_status_regression
          for caller in (full_wan_restart, try_wan_reconnect, deferred_wan_connect):
              assert "return merge_l2tp_server_start_status(status);" in caller
          print("LAN bridge initialization status and caller aggregation: PASS")
          print("LAN startup error propagation and caller aggregation: PASS")
          PY


      - name: Verify USB printer daemons require confirmed post-exec readiness
        run: |
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/rc/src/services_usb.c").read_text()
          policy = Path("trunk/user/rc/src/detached_daemon_start_policy.h").read_text()
          presence_policy = Path("trunk/user/rc/src/process_presence_start_policy.h").read_text()
          regression = Path("trunk/user/rc/src/tests/detached_daemon_start_policy.c").read_text()
          executable_policy = Path("trunk/user/rc/src/usb_printer_executable_policy.h").read_text()
          executable_test = Path("trunk/user/rc/src/tests/usb_printer_executable_policy.c").read_text()

          assert '#include <process_inventory.h>' in source
          assert '#include "detached_daemon_start_policy.h"' in source
          assert '#include "service_wait_policy.h"' in source
          assert "process_inventory_scan(process_name, &snapshot)" in source
          assert "snapshot.error > 0 ? snapshot.error : EIO" in source
          assert "process_snapshot_release(&snapshot)" in source
          assert "return service_wait_seconds(seconds);" in source
          assert "detached_daemon_start_postcondition_with_ops(" in source
          assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in source
          assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in source
          assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in source

          launcher = source.split("start_usb_printer_daemon(char *const argv[], const char *process_name,\n                         const char *pid_file)", 1)[1]
          launcher = launcher.split("#if defined(SRV_U2EC)", 1)[0]
          assert "usb_printer_daemon_scan((void *)process_name, &scan_error)" in launcher
          assert "process_presence_start_action_for_state(presence)" in launcher
          assert "process_presence_start_status_for_action(" in launcher
          assert "PROCESS_PRESENCE_START_NOTIFY" in launcher
          assert "already running; skipping duplicate launch" in launcher
          assert "unlink(pid_file)" in launcher
          assert "cannot remove stale %s PID file" in launcher
          assert launcher.index("process_presence_start_action_for_state(") < launcher.index("unlink(pid_file)")
          assert launcher.index("unlink(pid_file)") < launcher.index("pipe(exec_pipe)")
          assert "received == 0" in launcher
          assert "usb_printer_daemon_postcondition(process_name)" in launcher
          assert "usb_printer_daemon_start_failure_recover(process_name," in launcher
          rollback_stop = source.split("usb_printer_daemon_rollback_stop(void *context)", 1)[1].split("usb_printer_daemon_start_failure_recover(", 1)[0]
          recovery = source.split("usb_printer_daemon_start_failure_recover(const char *process_name,", 1)[1].split("#if defined(SRV_U2EC)", 1)[0]
          assert "usb_printer_kill_services(service_names, 3, 1)" in rollback_stop
          assert not any(line.strip() == "return kill_services(service_names, 3, 1);"
                         for line in rollback_stop.splitlines())
          assert '#include "service_lifecycle_policy.h"' in source
          assert "usb_printer_filter_process_snapshot(" in source
          assert "service_lifecycle_stop(service_names, wait_timeout, forcekill," in source
          assert "usb_printer_service_validate" in source
          assert "usb_printer_service_send_signal" in source
          for stop_name in ("stop_u2ec(void)", "stop_lpd(void)", "stop_p910nd(void)"):
              stop_body = source.split(stop_name, 1)[1].split(chr(10) + "}", 1)[0]
              assert "usb_printer_kill_services" in stop_body
              assert not any(line.strip() == "return kill_services(svcs, 3, 1);"
                             for line in stop_body.splitlines())
          assert "usb_printer_filter_process_snapshot" in executable_policy
          assert "unknown_error" in executable_policy
          for case in ("test_stop_filter_signals_only_verified_executables",
                       "filter_fixture_matches"):
              assert case in executable_test
          assert "detached_daemon_start_rollback_with_ops(" in recovery
          assert "usb_printer_daemon_rollback_stop" in recovery
          assert "usb_printer_daemon_scan" in recovery
          assert "PROCESS_PRESENCE_ABSENT" in recovery
          assert "startup rollback incomplete" in recovery
          assert "received == sizeof(exec_error)" in launcher
          assert '#include <sys/wait.h>' in source
          assert '#include "usb_printer_child_reap_policy.h"' in source
          exec_failure = launcher.split("if (received == sizeof(exec_error))", 1)[1].split("\\n\\t}", 1)[0]
          assert "usb_printer_reap_failed_exec_child(child, &child_status, waitpid)" in exec_failure
          assert exec_failure.index("usb_printer_reap_failed_exec_child") < exec_failure.index("return saved_exec_error;")
          partial_failure = launcher.split("/* A partial status write", 1)[1].split("\\n\\t}", 1)[0]
          assert "usb_printer_reap_failed_exec_child(child, &child_status, waitpid)" in partial_failure
          reap_policy = Path("trunk/user/rc/src/usb_printer_child_reap_policy.h").read_text()
          reap_test = Path("trunk/user/rc/src/tests/usb_printer_child_reap_policy.c").read_text()
          retry_policy = Path("trunk/user/rc/src/rc_io_retry_policy.h").read_text()
          assert '#include "rc_io_retry_policy.h"' in reap_policy
          assert "rc_io_retry_on_eintr(errno, &interruptions)" in reap_policy
          assert "RC_IO_MAX_EINTR_RETRIES 8U" in retry_policy
          assert "while (result < 0 && errno == EINTR)" not in reap_policy
          for marker in ("test_waitpid_retries_eintr",
                         "test_waitpid_eintr_retries_are_bounded",
                         "test_invalid_arguments_fail",
                         "test_waitpid_error_is_preserved",
                         "test_real_exec_failure_child_is_reaped"):
              assert marker in reap_test
          assert "return exec_error;" not in launcher

          u2ec = source.split("#if defined(SRV_U2EC)", 1)[1].split("#endif", 1)[0]
          lpd = source.split("#if defined(SRV_LPRD)", 1)[1].split("#endif", 1)[0]
          assert 'start_usb_printer_daemon(argv, "u2ec", "/var/run/u2ec.pid")' in u2ec
          assert 'start_usb_printer_daemon(argv, "lpd", "/var/run/lpdparent.pid")' in lpd
          assert 'unlink("/var/run/u2ec.pid")' not in u2ec
          assert 'unlink("/var/run/lpdparent.pid")' not in lpd

          assert "detached_daemon_start_postcondition_with_ops" in policy
          assert "PROCESS_PRESENCE_START_ABORT" in presence_policy
          assert "inventory_error > 0 ? inventory_error : EIO" in presence_policy
          assert "process_state == PROCESS_PRESENCE_RUNNING ? 0 : -1" in presence_policy
          for case in ("test_running_process_is_required_after_launcher",
                       "test_delayed_daemon_appearance_is_accepted",
                       "test_absent_child_times_out",
                       "test_unknown_inventory_fails_closed",
                       "test_wait_interruption_and_invalid_arguments_fail"):
              assert case in regression, "missing detached-daemon readiness case: " + case

          p910nd_source = Path("trunk/user/p910nd/p910nd.c").read_text()
          p910nd_server = p910nd_source.split("void server(int lpnumber)", 1)[1].split("\nint is_standalone", 1)[0]
          p910nd_main = p910nd_source.split("int main(int argc, char *argv[])", 1)[1]
          p910nd_start = source.split("int\nstart_p910nd(char *devlp)", 1)[1].split("\nint\nstop_p910nd", 1)[0]
          p910nd_policy = Path("trunk/user/rc/src/usb_printer_p910nd_policy.h").read_text()
          p910nd_policy_test = Path("trunk/user/rc/src/tests/usb_printer_p910nd_policy.c").read_text()
          p910nd_stop = source.split("int\nstop_p910nd(void)", 1)[1].split("\nstatic int", 1)[0]

          # p910nd exits its parent successfully before the detached child has
          # completed lock acquisition and socket setup.
          assert "switch (fork())" in p910nd_server
          assert "default:" in p910nd_server and "exit(0);" in p910nd_server
          # The process inventory identifies this daemon by its rewritten argv[0].
          assert 'strstr(progname, "p910n")' in p910nd_main
          assert "p[4] = lpnumber;" in p910nd_main

          port_prepare = p910nd_start.index("usb_printer_p910nd_port_from_device(")
          process_name = p910nd_start.index("usb_printer_p910nd_process_name(")
          launch = p910nd_start.index('start_status = eval("/usr/sbin/p910nd"')
          launch_error_gate = p910nd_start.index("if (start_status != 0)", launch)
          readiness = p910nd_start.index("start_status = usb_printer_daemon_postcondition(process_name);")
          failure_gate = p910nd_start.index("if (start_status != 0)", readiness)
          rollback = p910nd_start.index("usb_printer_daemon_start_failure_recover(", failure_gate)
          assert port_prepare < process_name < launch < launch_error_gate < readiness < failure_gate < rollback
          assert 'eval("/usr/sbin/p910nd", "-b", "-f", devlp, port)' in p910nd_start
          assert 'eval("/usr/sbin/p910nd", "-f", devlp, port)' in p910nd_start
          p910nd_start_compact = "".join(p910nd_start.split())
          assert "usb_printer_daemon_start_failure_recover(process_name,start_status)" in p910nd_start_compact
          assert "return start_status;" in p910nd_start[rollback:]
          for index in range(10):
              assert f'"p910{index}d"' in p910nd_stop
          assert '"p910nd"' in p910nd_stop
          assert "USB_PRINTER_P910ND_DEVICE_PREFIX" in p910nd_policy
          for marker in ("test_each_supported_device_maps_to_its_port",
                         "test_invalid_device_paths_fail_without_mutation",
                         "test_process_name_tracks_port_number",
                         "test_invalid_process_names_fail_without_mutation"):
              assert marker in p910nd_policy_test
          assert "p910nd daemon readiness failed" in p910nd_start

          print("USB printer U2EC/LPRng/p910nd detached-daemon readiness contract: PASS")
          PY

      - name: Compile and run USB printer failed-exec child reaping regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -I trunk/user/rc/src trunk/user/rc/src/tests/usb_printer_child_reap_policy.c -o /tmp/usb-printer-child-reap-policy
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/usb-printer-child-reap-policy

      - name: Compile and run USB printer executable-bound stop filter regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -I trunk/user/rc/src -I trunk/user/shared/src trunk/user/rc/src/tests/usb_printer_executable_policy.c -o /tmp/usb-printer-executable-policy
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/usb-printer-executable-policy

      - name: Compile and run LAN authentication restart policy regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
            -I trunk/user/rc/src \
            trunk/user/rc/src/tests/auth_kabinet_restart_policy.c \
            -o /tmp/auth-kabinet-restart-policy
          ASAN_OPTIONS=detect_leaks=1 /tmp/auth-kabinet-restart-policy

      - name: Verify LAN authentication restart preserves the running daemon on NVRAM read failure
        run: |
          python3 - <<'PY'
          from pathlib import Path

          source = Path("trunk/user/rc/src/auth.c").read_text()
          policy = Path("trunk/user/rc/src/auth_kabinet_restart_policy.h").read_text()
          regression = Path("trunk/user/rc/src/tests/auth_kabinet_restart_policy.c").read_text()

          def function_body(text, signature):
              start = text.find(signature)
              assert start >= 0, "missing function: " + signature
              brace = text.find("{", start + len(signature))
              assert brace >= 0, "missing body: " + signature
              depth = 0
              for pos in range(brace, len(text)):
                  if text[pos] == "{":
                      depth += 1
                  elif text[pos] == "}":
                      depth -= 1
                      if depth == 0:
                          return text[brace + 1:pos]
              raise AssertionError("unterminated function: " + signature)

          restart = function_body(source, "int start_auth_kabinet(void)")
          nvram_get = function_body(source, "auth_kabinet_nvram_get(void *context")
          read_value = function_body(source, "auth_kabinet_read_value(void *context")
          launch = function_body(source, "auth_kabinet_start_service(void *context")
          policy_body = function_body(policy, "auth_kabinet_restart_with_ops(")

          assert "auth_kabinet_restart_with_ops(" in restart
          assert "nvram_safe_get(" not in restart
          assert "nvram_get_checked(name, value)" in nvram_get
          assert "rc_wan_nvram_copy_value(auth_kabinet_nvram_get" in read_value
          launch_compact = " ".join(launch.split())
          assert 'eval("/usr/sbin/lanauth", "-f", credential_path)' in launch_compact
          assert 'eval("/usr/sbin/lanauth", "-s", gateway, "-f", credential_path)' in launch_compact
          assert '"-p", password' not in launch
          credential_writer = function_body(source, "auth_kabinet_write_password_file(")
          assert "mkstemp(temporary_path)" in credential_writer
          assert "fchmod(fd, S_IRUSR | S_IWUSR)" in credential_writer
          assert "write(fd, password + written" in credential_writer
          assert "fsync(fd)" in credential_writer
          assert "memset(credential_path, 0, sizeof(credential_path))" in source

          lanauth_source = Path("trunk/user/lanauth/src/lanauth.c").read_text()
          credential_policy = Path("trunk/user/lanauth/src/lanauth_credential_file_policy.h").read_text()
          assert 'getopt(argc, argv, "iv:b:ns:p:f:l:u:g:")' in lanauth_source
          assert "case 'f':" in lanauth_source
          assert "lanauth_read_private_password_file(" in lanauth_source
          assert "O_NOFOLLOW" in credential_policy
          assert "(opened_stat.st_mode & 07777) != 0600" in credential_policy
          assert "opened_stat.st_nlink != 1" in credential_policy
          assert "opened_stat.st_uid != geteuid()" in credential_policy
          assert "lstat(path, &named_stat)" in credential_policy
          assert "unlink(path)" in credential_policy
          assert "LANAUTH_CREDENTIAL_FILE_MAX_EINTR_RETRIES 8U" in credential_policy
          assert "LANAUTH_CREDENTIAL_FILE_READ(fd, password + used" in credential_policy
          assert "interrupted < LANAUTH_CREDENTIAL_FILE_MAX_EINTR_RETRIES" in credential_policy
          credential_test = Path("trunk/user/lanauth/src/tests/lanauth_credential_file_policy.c").read_text()
          assert "test_transient_read_eintr_recovers" in credential_test
          assert "test_persistent_read_eintr_is_bounded_and_consumed" in credential_test
          lanauth_io_policy = Path("trunk/user/lanauth/src/lanauth_socket_io_policy.h").read_text()
          lanauth_main = function_body(lanauth_source, "int main(int argc, char **argv)")
          lanauth_tmread_start = lanauth_source.rindex("static int tmread(char *buf, int size, int timeout)")
          lanauth_tmread = function_body(lanauth_source[lanauth_tmread_start:], "static int tmread(char *buf, int size, int timeout)")
          assert "lanauth_read_exact_with_ops(" in lanauth_tmread
          assert "return size;" in lanauth_tmread
          assert "lanauth_write_all_with_ops(" in lanauth_main
          assert "read(sock," not in lanauth_main
          assert "write(sock, digest" not in lanauth_main
          assert "redirected_gateip[ch]" in lanauth_main
          assert "FD_ISSET(fd, &read_fds)" in lanauth_source
          assert "completed < size" in lanauth_io_policy
          assert "ECONNRESET" in lanauth_io_policy and "ETIMEDOUT" in lanauth_io_policy
          assert "test_read_exact_reassembles_fragments" in Path("trunk/user/lanauth/src/tests/lanauth_socket_io_policy.c").read_text()
          assert "test_partial_write_failure_requires_reconnect" in Path("trunk/user/lanauth/src/tests/lanauth_socket_io_policy.c").read_text()
          assert "signal(SIGPIPE, SIG_IGN)" in lanauth_source
          signal_level_policy = Path("trunk/user/lanauth/src/lanauth_signal_level_policy.h").read_text()
          signal_level_test = Path("trunk/user/lanauth/src/tests/lanauth_signal_level_policy.c").read_text()
          assert "static volatile sig_atomic_t level = 2;" in lanauth_source
          assert "lanauth_auth1_level_character(level)" in lanauth_source
          assert "lanauth_auth2_level_byte(level)" in lanauth_source
          assert "level += '0'" not in lanauth_source and "level -= '0'" not in lanauth_source
          assert "sig_atomic_t" in signal_level_policy
          assert "test_auth1_uses_ascii_level_snapshot" in signal_level_test
          assert "test_auth2_uses_binary_level_snapshot" in signal_level_test
          assert policy_body.index("AUTH_KABINET_GATEWAY_KEY") < policy_body.index("AUTH_KABINET_PASSWORD_KEY")
          assert policy_body.index("AUTH_KABINET_PASSWORD_KEY") < policy_body.index("stop_service(context)")
          assert policy_body.index("stop_service(context)") < policy_body.index("start_service(context, gateway, password)")
          assert "AUTH_KABINET_RESTART_STAGE_READ_GATEWAY" in policy_body
          assert "AUTH_KABINET_RESTART_STAGE_READ_PASSWORD" in policy_body
          assert "AUTH_KABINET_RESTART_STAGE_EMPTY_PASSWORD" in policy_body
          assert "memset(password, 0, password_size)" in policy_body
          assert "memset(gateway, 0, gateway_size)" in policy_body

          for case in ("test_gateway_read_error_preserves_daemon",
                       "test_password_read_error_preserves_daemon",
                       "test_empty_password_stops_without_start",
                       "test_stop_error_blocks_start",
                       "test_reads_then_stop_then_start",
                       "test_start_error_is_propagated"):
              assert case in regression, "missing LAN authentication case: " + case

          print("LAN authentication checked-read/restart source contract: PASS")
          PY

      - name: Compile and run private LAN authentication credential-file regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lanauth/src \
            trunk/user/lanauth/src/tests/lanauth_credential_file_policy.c \
            -o "$RUNNER_TEMP/lanauth-credential-file-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lanauth-credential-file-policy"

      - name: Compile and run LAN authentication privilege-drop ordering regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lanauth/src \
            trunk/user/lanauth/src/tests/lanauth_privilege_drop_policy.c \
            -o "$RUNNER_TEMP/lanauth-privilege-drop-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lanauth-privilege-drop-policy"

      - name: Compile and run LAN authentication exact socket I/O regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lanauth/src \
            trunk/user/lanauth/src/tests/lanauth_socket_io_policy.c \
            -o "$RUNNER_TEMP/lanauth-socket-io-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lanauth-socket-io-policy"

      - name: Compile and run LAN authentication signal-level regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/lanauth/src \
            trunk/user/lanauth/src/tests/lanauth_signal_level_policy.c \
            -o "$RUNNER_TEMP/lanauth-signal-level-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/lanauth-signal-level-policy"

      - name: Compile and run RC user-config whole-line truncation regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/rc/src \
            trunk/user/rc/src/tests/rc_user_config_copy_policy.c \
            -o "$RUNNER_TEMP/rc-user-config-copy-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/rc-user-config-copy-policy"

      - name: Compile and run DNSMasq safe-read file policy regression
        run: |
          set -eu
          cc -D_GNU_SOURCE -std=gnu89 -Wall -Wextra -Werror \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -I trunk/user/rc/src trunk/user/rc/src/tests/dnsmasq_file.c \
            -o "$RUNNER_TEMP/dnsmasq-file-policy"
          ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/dnsmasq-file-policy"

      - name: Compile and run checked WLAN NVRAM publication regression
        run: |
          set -eu
          cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
            -fno-omit-frame-pointer -I trunk/user/shared/src \
            trunk/user/shared/tests/wlan_nvram_write_policy.c \
            -o "$RUNNER_TEMP/wlan-nvram-write-policy"
          ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            "$RUNNER_TEMP/wlan-nvram-write-policy"

      - name: Verify boot-critical WLAN NVRAM write failures abort initialization
        run: |
          python3 - <<'PY'
          from pathlib import Path

          def function_body(source, signature):
              start = source.find(signature)
              assert start >= 0, "missing function: " + signature
              brace = source.find("{", start + len(signature))
              assert brace >= 0, "missing function body: " + signature
              depth = 0
              for pos in range(brace, len(source)):
                  if source[pos] == "{":
                      depth += 1
                  elif source[pos] == "}":
                      depth -= 1
                      if depth == 0:
                          return source[brace + 1:pos]
              raise AssertionError("unterminated function: " + signature)

          rc = Path("trunk/user/rc/src/rc.c").read_text()
          shared = Path("trunk/user/shared/src/rtutils.c").read_text()
          header = Path("trunk/user/shared/src/rtutils.h").read_text()
          policy = Path("trunk/user/shared/src/wlan_nvram_write_policy.h").read_text()
          regression = Path("trunk/user/shared/tests/wlan_nvram_write_policy.c").read_text()

          boot = function_body(rc, "nvram_convert_misc_values(void)")
          assert "rc_nvram_wlan_set_checked(" in boot
          assert "rc_nvram_wlan_set_int_checked(" in boot
          assert "nvram_wlan_set(" not in boot
          assert "nvram_wlan_set_int(" not in boot
          assert "nvram_wlan_get(" not in boot
          assert "nvram_wlan_get_int(" not in boot
          assert "rc_nvram_wlan_read_checked(" in boot
          assert "rc_nvram_wlan_read_int_checked(" in boot
          assert "rc_atoi_checked(text, value)" in rc
          assert "*value = (present && text) ? atoi(text) : 0;" not in rc
          for band, keys in (
              (1, ("ssid", "ssid2", "wpa_mode", "gmode", "HT_BW", "stream_tx", "stream_rx")),
              (0, ("ssid", "ssid2", "gmode", "HT_BW", "stream_tx", "stream_rx")),
          ):
              for key in keys:
                  assert ('rc_nvram_wlan_set_checked(%d, "%s"' % (band, key) in boot or
                          'rc_nvram_wlan_set_int_checked(%d, "%s"' % (band, key) in boot), (band, key)
          assert 'return status;' in boot
          assert "nvram_wlan_set_status" in header
          assert "nvram_wlan_set_int_status" in header
          assert "nvram_wlan_get_checked" in header
          assert "wlan_nvram_write_value_status(" in shared
          assert "wlan_nvram_read_value_status(" in shared
          assert "return nvram_get_checked(name, value);" in shared
          assert "wlan_nvram_write_int_status(" in shared
          assert "return nvram_set(name, value);" in shared
          assert "wlan_nvram_write_status(api_result, saved_errno)" in policy
          assert "ENAMETOOLONG" in policy and "saved_errno" in policy
          for case in ("test_radio_band_names_and_values",
                       "test_integer_values_use_checked_string_write",
                       "test_backend_errno_is_preserved",
                       "test_missing_errno_and_unexpected_positive_result_fail_closed",
                       "test_invalid_arguments_do_not_touch_backend",
                       "test_checked_read_preserves_band_and_tristate",
                       "test_checked_read_errors_fail_closed",
                       "test_checked_read_invalid_arguments_fail_closed"):
              assert case in regression, "missing regression case: " + case

          print("Boot-critical WLAN NVRAM checked-write source contract: PASS")
          PY

      - name: Verify RC user-config copy errors abort staged publication
        run: |
          python3 - <<'PY'
          from pathlib import Path

          def function_body(source, signature):
              start = source.find(signature)
              assert start >= 0, "missing function: " + signature
              brace = source.find("{", start + len(signature))
              depth = 0
              for pos in range(brace, len(source)):
                  if source[pos] == "{":
                      depth += 1
                  elif source[pos] == "}":
                      depth -= 1
                      if depth == 0:
                          return source[brace + 1:pos]
              raise AssertionError("unterminated function: " + signature)

          common = Path("trunk/user/rc/src/common_ex.c").read_text()
          policy = Path("trunk/user/rc/src/rc_user_config_copy_policy.h").read_text()
          lan = Path("trunk/user/rc/src/net_lan.c").read_text()
          wan = Path("trunk/user/rc/src/net_wan.c").read_text()
          ralink = Path("trunk/user/rc/src/ralink.c").read_text()

          loader = function_body(common, "load_user_config(FILE *fp,")
          assert "rc_user_config_copy_stream(" in loader
          assert "fclose(fp_user)" in loader
          assert "dnsmasq_file_open_safe_read(real_path)" in loader
          assert 'fopen(real_path, "r")' not in loader
          dnsmasq_file_policy = Path("trunk/user/rc/src/dnsmasq_file.h").read_text()
          equal_start = dnsmasq_file_policy.rindex("dnsmasq_file_contents_equal(")
          equal_body = function_body(dnsmasq_file_policy[equal_start:], "dnsmasq_file_contents_equal(")
          assert "dnsmasq_file_open_safe_read(path)" in equal_body
          assert "dnsmasq_file_open_safe_read(staged_path)" in equal_body
          assert 'fopen(path, "r")' not in equal_body
          assert 'fopen(staged_path, "r")' not in equal_body
          safe_read_policy = Path("trunk/user/rc/src/dnsmasq_safe_read.h").read_text()
          assert "open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK, 0)" in safe_read_policy
          assert "fstat(fd, &st)" in safe_read_policy
          assert "st.st_uid != geteuid()" in safe_read_policy
          assert "st.st_nlink != 1" in safe_read_policy
          assert "st.st_mode & (S_IWGRP | S_IWOTH)" in safe_read_policy
          assert "line[length - 1]" not in loader
          assert "fgetc(input)" in policy
          assert "overlong = 1" in policy
          assert "invalid = 1" in policy
          assert "saved_errno = load_user_config(hosts_fp" in lan
          assert "saved_errno = load_user_config(hosts_fp" in wan
          assert "if (saved_errno != 0)" in lan
          assert "if (saved_errno != 0)" in wan
          assert "user_config_status = load_user_config(" in ralink
          assert "ralink_config_discard_atomic(&fp, temp_path)" in ralink

          print("RC user-config whole-record and staged-publication contract: PASS")
          PY
