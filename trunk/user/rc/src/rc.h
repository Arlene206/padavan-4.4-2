/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#ifndef _rc_h_
#define _rc_h_

#include <stddef.h>
#include <process_inventory.h>

#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <linux/oom.h>

#include <ralink_boards.h>

#include <nvram_linux.h>

#include <rtutils.h>
#include <netutils.h>
#include <shutils.h>
#include <notify_rc.h>
#include <bin_sem_asus.h>
#include <time.h>

/* do not set current year, it used for ntp done check! */
#define SYS_START_YEAR			2015

#define DNS_RESOLV_CONF			"/etc/resolv.conf"
#define DNS_SERVERS_FILE		"/tmp/dnsmasq.servers"
#define DNSMASQ_RELOAD_PENDING		"dnsmasq_reload_pending"
#define DNS_RELAY_QUERIES_MAX		512

#define SCRIPT_UDHCPC_LAN		"/tmp/udhcpc_lan.script"
#define SCRIPT_UDHCPC_WAN		"/tmp/udhcpc.script"
#define SCRIPT_UDHCPC_VIPTV		"/tmp/udhcpc_viptv.script"
#define SCRIPT_ZCIP_WAN			"/tmp/zcip.script"
#define SCRIPT_ZCIP_VIPTV		"/tmp/zcip_viptv.script"
#define SCRIPT_WPACLI_WAN		"/tmp/wpacli.script"
#define SCRIPT_DHCP6C_WAN		"/tmp/dhcp6c.script"

#define SCRIPT_POST_WAN			"/etc/storage/post_wan_script.sh"
#define SCRIPT_POST_FIREWALL		"/etc/storage/post_iptables_script.sh"
#define SCRIPT_INTERNET_STATE		"/etc/storage/inet_state_script.sh"
#define SCRIPT_SHUTDOWN			"/etc/storage/shutdown_script.sh"

#define SCRIPT_OVPN_SERVER		"ovpns.script"
#define SCRIPT_OVPN_CLIENT		"ovpnc.script"

#define VPN_SERVER_LEASE_FILE		"/tmp/vpns.leases"
#define VPN_SERVER_OPENVPN_PID_FILE	"/var/run/openvpn_svr.pid"
#define VPN_SERVER_SUBNET_MASK		"255.255.255.0"
#define VPN_SERVER_PPP_UNIT		10
#define VPN_SERVER_PPPD_OPTIONS		"/tmp/ppp/options.vpns"
#define VPN_SERVER_UPDOWN_SCRIPT	"/etc/storage/vpns_client_script.sh"

#define VPN_CLIENT_PPPD_OPTIONS		"/tmp/ppp/options.vpnc"
#define VPN_CLIENT_UPDOWN_SCRIPT	"/etc/storage/vpnc_server_script.sh"

#define IPT_CHAIN_NAME_VPN_LIST		"vpnlist"
#define IPT_CHAIN_NAME_MAC_LIST		"maclist"
#define IPT_CHAIN_NAME_URL_LIST		"urllist"
#define IPT_CHAIN_NAME_LWF_LIST		"lwflist"
#define IPT_CHAIN_NAME_BFP_LIMIT	"bfplimit"
#define IPT_CHAIN_NAME_DOS_LIMIT	"doslimit"
#define IPT_CHAIN_NAME_LOG_ACCEPT	"logaccept"
#define IPT_CHAIN_NAME_LOG_DROP		"logdrop"
#define IPT_CHAIN_NAME_VSERVER		"vserver"

#define MODEM_NODE_DIR			"/tmp/modem"
#define PPP_PEERS_DIR			"/tmp/ppp/peers"

#define QMI_CLIENT_ID			"/tmp/qmi-client-id"
#define QMI_HANDLE_PDH			"/tmp/qmi-handle"

#define DDNS_CONF_FILE			"/etc/inadyn.conf"
#define DDNS_DONE_SCRIPT		"/sbin/ddns_updated"
#define DDNS_CACHE_DIR			"/tmp/inadyn"

#define NTPC_DONE_SCRIPT		"/sbin/ntpc_updated"

#define SAMBA_CONF			"/etc/smb.conf"

#define MP_MTD_RWFS			"/media/mtd_rwfs"

#define SR_PREFIX_LAN			"LAN"
#define SR_PREFIX_MAN			"MAN"
#define SR_PREFIX_WAN			"WAN"

#define MAX_CLIENTS_NUM			(50)

#define MINIUPNPD_CHAIN_IP4_NAT		"upnp"
#define MINIUPNPD_CHAIN_IP4_NAT_POST	"upnp-post"
#define MINIUPNPD_CHAIN_IP4_FORWARD	"upnp"
#define MINIUPNPD_CHAIN_IP6_FORWARD	"upnp"

// for log message title
#define LOGNAME				BOARD_NAME

#if BOARD_RAM_SIZE > 128
 #define KERNEL_NET_CORE_RMEM		1310720
 #define KERNEL_NET_CORE_WMEM		1310720
 #define KERNEL_MIN_FREE_KBYTES		12288
 #define DNS_RELAY_CACHE_MAX		1536
 #define LOG_ROTATE_SIZE_MAX		1024
#elif BOARD_RAM_SIZE > 64
 #define KERNEL_NET_CORE_RMEM		983040
 #define KERNEL_NET_CORE_WMEM		983040
 #define KERNEL_MIN_FREE_KBYTES		8192
 #define DNS_RELAY_CACHE_MAX		1024
 #define LOG_ROTATE_SIZE_MAX		512
#elif BOARD_RAM_SIZE > 32
 #define KERNEL_NET_CORE_RMEM		655360
 #define KERNEL_NET_CORE_WMEM		655360
 #define KERNEL_MIN_FREE_KBYTES		4096
 #define DNS_RELAY_CACHE_MAX		512
 #define LOG_ROTATE_SIZE_MAX		256
#elif BOARD_RAM_SIZE > 16
 #define KERNEL_NET_CORE_RMEM		327680
 #define KERNEL_NET_CORE_WMEM		327680
 #define KERNEL_MIN_FREE_KBYTES		2048
 #define DNS_RELAY_CACHE_MAX		256
 #define LOG_ROTATE_SIZE_MAX		128
#else
 #define KERNEL_NET_CORE_RMEM		163840
 #define KERNEL_NET_CORE_WMEM		163840
 #define KERNEL_MIN_FREE_KBYTES		1024
 #define DNS_RELAY_CACHE_MAX		160
 #define LOG_ROTATE_SIZE_MAX		80
#endif

//////////////////////////////////////////////////////////

struct disk_info_t;

/* rc.c */
int setenv_tz(void);
int setkernel_tz(void);
int init_router(void);
void shutdown_router(int level);
void handle_notifications(void);
void rc_notify_retry_deferred_hotplug_events(void);
void rc_notify_retry_deferred_read_error(void);
void LED_CONTROL(int gpio_led, int flag);
int storage_save_time(time_t delta);
int write_storage_to_mtd(void);
int erase_storage(void);
int erase_nvram(void);

/* init.c */
void init_main_loop(void);
void init_schedule_alarm_earliest(unsigned int seconds);
int  sys_exit(void);
int  sys_stop(void);

/* auth.c */
int  wpacli_main(int argc, char **argv);
int  start_auth_eapol(char *ifname, int unit, int eap_algo);
int  start_auth_eapol_restore(int unit);
int stop_auth_eapol(void);
int start_auth_eapol_if_configured(void);
int  start_auth_kabinet(void);
int  start_auth_kabinet_if_configured(void);
int stop_auth_kabinet(void);

/* common_ex.c */
long uptime(void);
int rand_seed_by_time(void);
int set_pagecache_reclaim(void);
int restart_all_sysctl(void);
int update_router_mode(void);
char *mac_conv(const char *mac_nvkey, int idx, char *buf);
char *mac_conv2(const char *mac_nvkey, int idx, char *buf);
int get_eeprom_params(void);
int char_to_ascii(char *output, size_t output_size, const char *input);
unsigned int get_param_int_hex(const char *param);
int load_user_config(FILE *fp, const char *dir_name, const char *file_name, const char **forbid_list);
int is_module_loaded(const char *module_name);
int is_module_loaded_status(const char *module_name);
int get_module_refcount(const char *module_name);
int module_smart_load(const char *module_name, const char *module_param);
int module_smart_load_verified(const char *module_name, const char *module_param);
int module_smart_unload(const char *module_name, int recurse_unload);
int module_smart_unload_verified(const char *module_name, int recurse_unload);
int module_param_get(const char *module_name, const char *module_param, char *param_value, size_t param_value_size);
int module_param_set_int(const char *module_name, const char *module_param, int param_value);
void oom_score_adjust(pid_t pid, int oom_score_adj);
int mount_rwfs_partition(void);
int umount_rwfs_partition(void);
int start_rwfs_optware(void);
int retry_rwfs_optware(void);
int stop_rwfs_optware(void);
#if defined(USE_NAND_FLASH)
int rwfs_optware_firewall_revoke_status(void);
#endif
int request_rwfs_optware_firewall_revoke(void);
#if defined(USE_STORAGE)
int storage_optware_firewall_revoke_status(void);
int request_storage_optware_firewall_revoke(void);
#endif
int kill_services(char* svc_name[], int wtimeout, int forcekill);
int signal_services_by_identity(char *svc_name[], int signal_number);
int signal_services_with_pidfiles(const char *pidfile_paths[], const char *pidfile_process_name, int signal_number);
int kill_services_with_pidfiles(char *svc_name[], const char *pidfile_paths[], const char *pidfile_process_name, int pidfile_force_only, int wtimeout, int forcekill);
int signal_services_with_pidfiles_argv2(const char *pidfile_paths[], const char *pidfile_process_name, const char *expected_argv2, int signal_number);
int kill_services_with_pidfiles_argv2(char *svc_name[], const char *pidfile_paths[], const char *pidfile_process_name, const char *expected_argv2, int pidfile_force_only, int wtimeout, int forcekill);
int create_file(const char *fn);
int mkdir_if_none(const char *dirpath, const char *mode);
int check_if_file_exist(const char *filepath);
int check_if_file_exist_status(const char *filepath, int *exists);
int check_if_dir_exist_status(const char *dirpath, int *exists);
int check_if_dev_exist_status(const char *devpath, int *exists);
int check_if_dir_exist(const char *dirpath);
int check_if_dev_exist(const char *devpath);
int get_hotplug_action(const char *action);

/* net.c */
int  route_add(char *ifname, int metric, char *dst, char *gateway, char *genmask);
int  route_del(char *ifname, int metric, char *dst, char *gateway, char *genmask);
int  control_static_routes(char *ift, char *ifname, int is_add);
char* sanity_hostname(char *hname);
char* get_our_hostname(void);
int  is_same_subnet(const char *ip1, const char *ip2, const char *msk);
int  is_same_subnet2(const char *ip1, const char *ip2, const char *msk1, const char *msk2);
int create_vlan_iface(const char *dev_ifname, int vid, int prio, int mtu, const char *hwaddr, int do_up);
int create_vlan_iface_tracked(const char *dev_ifname, int vid, int prio, int mtu, const char *hwaddr, int do_up, int *created_out);
int remove_vlan_iface(const char *vlan_ifname);
#if defined (APP_XUPNPD)
int stop_xupnpd(void);
int start_xupnpd(char *wan_ifname);
#endif
int stop_udpxy(void);
int start_udpxy(char *wan_ifname);
int start_iptv_proxies(char *wan_ifname);
int stop_igmpproxy(char *wan_ifname);
int stop_iptv_proxies_locked_for_wan_teardown(void);
int iptv_proxy_daemon_group_snapshot_status(enum process_presence *members_out, size_t member_count);
int start_igmpproxy(char *wan_ifname);
int restart_iptv(int is_ap_mode);
int flush_conntrack_table(char *ip);
int flush_route_caches(void);
int clear_if_route4(char *ifname);
int  is_ftp_conntrack_loaded(int ftp_port0, int ftp_port1);
void hw_vlan_tx_map(int idx, int vid);
int reload_nat_modules(void);
int restart_firewall(void);
int restart_firewall_with_upnp_lifecycle_lock(void);
int restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out);
/* Rebuild router-mode firewall rules without performing a nested UPnP update. */
int restart_firewall_rules(int *router_mode);
int set_ipv4_forward(int is_on);
int set_tcp_tweaks(void);
int set_passthrough_pppoe(int is_on);
int set_libc_gai(int ipv4_first);

/* net_lan.c */
in_addr_t get_lan_ip4(void);
int  has_lan_ip4(void);
int  has_lan_gw4(void);
int  add_static_lan_routes(char *lan_ifname);
int  del_static_lan_routes(char *lan_ifname);
void reset_lan_temp(void);
int reset_lan_temp_status(void);
void reset_lan_vars(void);
int reset_lan_vars_status(void);
int update_hosts_ap(void);
int start_lan(int is_ap_mode, int do_wait);
/* 0 only after br0 IP/interface setup succeeds; otherwise a positive status. */
int lan_interface_readiness_status(void);
int samba_require_lan_interface_ready(const char *operation);
int stop_lan(int is_ap_mode);
int lan_up_manual(char *lan_ifname, char *lan_dname);
int update_lan_status(int is_auto);
int full_restart_lan(void);
int init_loopback(void);
int init_bridge(int is_ap_mode, int *switch_wan_status);
int config_bridge(int is_ap_mode);
int switch_config_base(void);
int switch_config_storm(void);
int switch_config_link(void);
int switch_config_vlan(int first_call);
int switch_config_vlan_with_result(int first_call, int *bridge_mode_out);
int restart_switch_config_vlan(void);
int update_ether_leds(void);
int  is_vlan_vid_valid(int vlan_vid);
int  start_udhcpc_lan(char *lan_ifname);
int  stop_udhcpc_lan(void);
int  udhcpc_lan_main(int argc, char **argv);

/* net_wan.c */
char* get_wan_unit_value(int unit, const char* param_name);
int  get_wan_unit_value_int(int unit, const char* param_name);
int get_wan_unit_value_int_status(int unit, const char *param_name,
				  int *value);
/* Checked exact-string NVRAM match shared by WAN and PPP callers. */
int get_nvram_match_checked_status(const char *param_name,
				   const char *expected, int *matches);
int get_wan_unit_proto_checked_status(int unit, int *wan_proto);
int get_wan_unit_value_copy_status(int unit, const char *param_name,
				   char *destination, size_t destination_size);
int set_wan_unit_value_status(int unit, const char *param_name, const char *value);
int set_wan_unit_value_int_status(int unit, const char *param_name, int value);
int set_wan_unit_error_status(int unit, int error);
void set_wan_unit_value(int unit, const char* param_name, const char* value);
void set_wan_unit_value_int(int unit, const char* param_name, int value);
void set_wan_unit_param(int unit, const char* param_name);
void reset_wan_temp(void);
void reset_man_vars(void);
void reset_wan_vars(void);
int get_wan_vars_reset_status(void);
int  get_vlan_vid_wan(void);
int  get_wan_bridge_mode(void);
int  get_wan_bridge_iso_mode(int bridge_mode);
int start_wan(void);
int start_wan_with_remote_service_status(int *remote_service_status_out);
int start_detect_wan_if_absent(void);
int stop_wan(void);
void man_up(char *man_ifname, int unit, int is_static);
void man_down(char *man_ifname, int unit);
int wan_up(char *wan_ifname, int unit, int is_static);
int wan_down(char *wan_ifname, int unit, int is_static);
int select_usb_modem_to_wan(void);
int full_restart_wan(void);
int full_restart_wan_with_start_status(int *remote_service_status_out);
int try_wan_reconnect(int try_use_modem, long pause_in_seconds);
int auto_wan_reconnect(void);
int auto_wan_reconnect_pause(void);
int manual_wan_reconnect(void);
int manual_wan_disconnect(void);
int manual_wisp_reassoc(void);
int deferred_wan_connect(void);
int notify_on_wan_ether_link_restored(void);
int notify_on_internet_state_changed(int has_internet, long elapsed);
int retry_internet_lost_action(void);
int  add_dhcp_routes(char *rt, char *rt_rfc, char *rt_ms, char *ifname, int metric);
int  add_dhcp_routes_from_snapshot(char *owner, char *rt, char *rt_rfc, char *rt_ms, char *ifname, int metric);
int  add_dhcp_routes_by_prefix(char *prefix, char *ifname, int metric);
struct dhcp_route_ownership_entry;
int  del_dhcp_routes_by_prefix(char *prefix, char *ifname, int metric);
int del_dhcp_routes_by_prefix_snapshot(
	char *prefix, char *ifname, int metric,
	struct dhcp_route_ownership_entry **snapshot_entries,
	size_t *snapshot_count);
int restore_dhcp_routes_from_ownership_snapshot(
	const struct dhcp_route_ownership_entry *snapshot_entries,
	size_t snapshot_count);
int  add_static_wan_routes(char *wan_ifname);
int  del_static_wan_routes(char *wan_ifname);
int  add_static_man_routes(char *man_ifname);
int  del_static_man_routes(char *man_ifname);
int  update_resolvconf(int is_first_run, int do_not_notify);
/*
 * Refresh resolver state without rolling back WAN connectivity. Return the
 * update status so teardown paths can report an incomplete resolver cleanup.
 */
int  refresh_resolvconf_nonfatal(const char *reason, int is_first_run);
int  refresh_resolvconf_nonfatal_no_notify(const char *reason, int is_first_run);
int  update_hosts_router(const char *lan_ipaddr);
int  get_wan_ether_link_direct(int is_ap_mode);
int  get_wan_dns_static(void);
int get_wan_wisp_active_status(int *p_is_active, int *p_has_link);
int  get_wan_wisp_active(int *p_has_link);
int get_wan_ifname(char wan_ifname[16]);
void update_wan_status(int unit);
in_addr_t get_wan_ip4(int only_broadband_wan);
int get_wan_ip4_available_status(int only_broadband_wan, int *available);
int get_wan_gateway_available_status(int *available);
int  has_wan_ip4(int only_broadband_wan);
int  has_wan_gw4(void);
int  has_wan_phy_link(void);
int udhcpc_main(int argc, char **argv);
int udhcpc_viptv_main(int argc, char **argv);
int zcip_main(int argc, char **argv);
int zcip_viptv_main(int argc, char **argv);
int start_udhcpc_wan(char *wan_ifname, int unit, int wait_lease);
int renew_udhcpc_wan(int unit);
int release_udhcpc_wan(int unit);
int stop_udhcpc_wan(int unit);
int start_udhcpc_viptv(char *man_ifname);
int stop_udhcpc_viptv(void);
int start_zcip_wan(char *wan_ifname);
int start_zcip_viptv(char *man_ifname);

/* net_ppp.c */
int  safe_start_xl2tpd(void);
/* Caller must hold vpn_server_lifecycle_lock before using this helper. */
int  safe_start_xl2tpd_locked(void);
/* Restore the shared transport for WAN/VPNC clients without restoring the VPN listener. */
int  safe_start_xl2tpd_clients_locked(void);
char *safe_pppd_line(const char *line, char *buf, size_t buf_size);
int  launch_wan_pppd(int unit, int wan_proto, const char *expected_ifname);
int  invalidate_wan_ppp_callback_session(void);
int preset_wan_ppp_routes(char *ppp_ifname, int unit);
int  ppp_ifindex(char *ifname);
int  ipup_main(int argc, char **argv);
int  ipdown_main(int argc, char **argv);

#if defined (USE_IPV6)
/* net6.c */
int init_ipv6(void);
int init_ipv6_with_type(int ipv6_type);
int init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled);
int control_if_ipv6_all_with_forwarding(int enable, int forwarding_enabled);
int control_if_ipv6_all(int enable);
int control_if_ipv6(const char *ifname, int enable);
int control_if_ipv6_autoconf(const char *ifname, int enable);
int control_if_ipv6_radv(const char *ifname, int enable);
int control_if_ipv6_dad(const char *ifname, int enable);
int control_if_ipv6_privacy(const char *ifname, int enable);
int full_restart_ipv6(int ipv6_type_old);
int full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled);
int clear_if_addr6(char *ifname);
int clear_if_route6(char *ifname);
int clear_if_neigh6(char *ifname);
int clear_all_addr6(void);
int clear_all_route6(void);
int ipv6_from_string(const char *str, struct in6_addr *addr6);
int ipv6_to_net(struct in6_addr *addr6, int prefix);
int ipv6_to_host(struct in6_addr *addr6, int prefix);
int ipv6_to_ipv4_map(struct in6_addr *addr6, int size6, struct in_addr *addr4, int size4);
int ipv6_compact(const char *str6, char *p_comp6, int allow_prefix);

/* net_lan6.c */
int is_lan_radv_on(void);
int get_lan_radv_enabled_status(int *enabled);
int is_lan_addr6_static(void);
int get_lan_dhcp6s_mode(void);
int get_lan_dhcp6s_irt(void);
int get_lan_dhcp6s_mode_status(int *mode);
int get_lan_dhcp6s_irt_status(int *irt);
int get_lan_dhcp6s_prefix_size(void);
int store_lan_addr6(char *lan_addr6_new);
int reload_lan_addr6(void);
int clear_lan_addr6(void);
int reset_lan6_vars(void);
int get_lan_addr6_host_status(char *p_addr6s, size_t p_addr6s_size);
int get_lan_addr6_host_snapshot_status(int *ipv6_type, char *p_addr6s,
				       size_t p_addr6s_size);
char *get_lan_addr6_host(char *p_addr6s);
char *get_lan_addr6_prefix(char *p_addr6s);

/* net_wan6.c */
int is_wan_dns6_static(void);
int is_wan_addr6_static(void);
int is_wan_ipv6_type_sit(void);
int is_wan_dns6_static_status(int *is_static);
int is_wan_addr6_static_status(int *is_static);
int is_wan_ipv6_type_sit_status(int *is_sit);
int is_wan_ipv6_if_ppp_status(int *is_ppp);
int is_wan_ipv6_if_ppp(void);
int  store_wan_dns6(char *dns6_new);
int reset_wan6_vars(void);
int reset_wan6_vars_status(void);
int store_ip6rd_from_dhcp_status(const char *env_value, const char *prefix);
int wan6_sixrd_dhcp_option_changed_status(const char *env_value, const char *prefix, int *changed);
void store_ip6rd_from_dhcp(const char *env_value, const char *prefix);
int get_wan_addr6_host_status(char *p_addr6s, const char **p_host);
char *get_wan_addr6_host(char *p_addr6s);
int start_sit_tunnel(int ipv6_type, char *wan_ifname, char *wan_addr4, char *wan_gate4, char *wan_addr6, int unit);
int stop_sit_tunnel(void);
int wan6_up(char *wan_ifname, int unit);
int wan6_down(char *wan_ifname, int unit);
int wan6_down_for_ppp_callback(char *ppp_ifname, int unit);
int dhcp6c_main(int argc, char **argv);
int start_dhcp6c(char *wan_ifname, int *client_started);
int stop_dhcp6c(void);

/* net_ppp.c */
int ipv6up_main(int argc, char **argv);
int ipv6down_main(int argc, char **argv);

/* firewall_ex.c */
int ip6t_filter_default(void);
int ip6t_filter_default_with_snapshot(int is_fw_enabled);
#endif

/* vpn_server.c */
int start_vpn_server(void);
int stop_vpn_server(void);
/* Caller must hold vpn_server_lifecycle_lock; avoids nested F_SETLK unlock. */
int stop_vpn_server_under_lifecycle_lock(void);
int restart_vpn_server(void);
int reapply_vpn_server(void);
int get_vpns_pool(unsigned int *ip_v, unsigned int *ip_m, unsigned int *vp_b, unsigned int *vp_e);
int vpns_route_to_remote_lan(const char *cname, char *ifname, char *gw, int add);
int ipup_vpns_main(int argc, char **argv);
int ipdown_vpns_main(int argc, char **argv);

/* vpn_client.c */
int start_vpn_client(void);
int stop_vpn_client(void);
/* Caller must hold vpn_server_lifecycle_lock; avoids nested F_SETLK unlock. */
int stop_vpn_client_under_lifecycle_lock(void);
int restart_vpn_client(void);
int restore_dns_from_vpnc(void);
int vpn_client_nvram_set_temp_status(void *context, const char *name,
                                     const char *value);
int vpn_client_clear_runtime_state_status(void);
int ipup_vpnc_main(int argc, char **argv);
int ipdown_vpnc_main(int argc, char **argv);

#if defined (APP_OPENVPN)
/* openvpn.c */
int openvpn_server_start_preflight(void);
int start_openvpn_server(void);
int start_openvpn_client(void);
int stop_openvpn_server(void);
int stop_openvpn_client(void);
int restart_openvpn_server(void);
int ovpn_server_script_main(int argc, char **argv);
int ovpn_client_script_main(int argc, char **argv);
int ovpn_server_expcli_main(int argc, char **argv);
#endif

/* net_wifi.c */
int mlme_state_wl(int is_on);
int mlme_state_rt(int is_on);
void mlme_radio_wl(int is_on);
void mlme_radio_rt(int is_on);
int  get_mlme_radio_wl(void);
int  get_mlme_radio_rt(void);
int  get_enabled_radio_wl(void);
int  get_enabled_radio_rt(void);
int  get_enabled_guest_wl(void);
int  get_enabled_guest_rt(void);
int  get_mode_radio_wl(void);
int  get_mode_radio_rt(void);
int wireless_nvram_get_int_status(const char *name, int *value);
int  is_apcli_wisp_wl(void);
int  is_apcli_wisp_rt(void);
int  get_apcli_sta_auto(int is_aband);
char* get_apcli_wisp_ifname(void);
int get_apcli_wisp_ifname_status(const char **p_wisp_ifname);
int get_apcli_wan_snapshot_status(int include_man_without_wisp,
				  char *man_ifname, size_t man_ifname_size,
				  const char **p_wisp_ifname);
int get_apcli_wan_snapshot_with_mode_status(
	int include_man_without_wisp, char *man_ifname,
	size_t man_ifname_size, const char **p_wisp_ifname, int *is_ap_mode);
#if defined (USE_RT3352_MII)
int check_inic_mii_rebooted(void);
#endif
void update_vga_clamp_wl(int first_call);
void update_vga_clamp_rt(int first_call);
int wireless_guest_rt_guest_is_up(int *is_up);
int wireless_guest_wl_guest_is_up(int *is_up);
int wireless_guest_init_bridge_fail_closed(int rt_guest_was_up,
					   int wl_guest_was_up,
					   int rt_guest_start_attempted,
					   int wl_guest_start_attempted,
					   int startup_failed,
					   int guest_isolation_failed);
int start_wifi_ap_wl(int radio_on);
int start_wifi_ap_rt(int radio_on);
int start_wifi_ap_wl_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_ap_rt_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out);
int start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int is_ap_mode,
	int *cleanup_failure_status_out);
int start_wifi_wds_wl(int radio_on);
int start_wifi_wds_rt(int radio_on);
int start_wifi_wds_wl_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_wds_rt_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out);
int start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out);
int start_wifi_apcli_wl(int radio_on);
int start_wifi_apcli_rt(int radio_on);
int start_wifi_apcli_wl_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_apcli_rt_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out);
int start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out);
int start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out);
int reconnect_apcli(const char *ifname_apcli, int force);
int  is_need_8021x(char *auth_mode);
int start_8021x_wl(void);
int start_8021x_rt(void);
int stop_8021x_wl(void);
int stop_8021x_rt(void);
int stop_8021x_all(void);
int  is_radio_on_wl(void);
int  is_radio_on_rt(void);
int  wireless_radio_power_status(int is_5g, int *is_on);
int
wireless_radio_restart_target_status(int is_5g, int *radio_on);
int wireless_radio_schedule_state_status(int is_5g, int *enabled_state,
					     int *radio_on);
int wireless_watchdog_schedule_snapshot_status(int is_5g, int *enabled_state,
						       int *radio_on, int *guest_on,
						       int *radio_status,
						       int *guest_status);
int wireless_guest_allowed_status(int is_5g, int *allowed);
int wireless_guest_main_ap_state_status(int is_5g, int *is_up);
int  is_radio_allowed_wl(void);
int  is_radio_allowed_rt(void);
int  is_guest_allowed_wl(void);
int  is_guest_allowed_rt(void);
int  control_radio_wl(int radio_on, int manual);
int  control_radio_rt(int radio_on, int manual);
int  control_guest_wl(int guest_on, int manual);
int  control_guest_rt(int guest_on, int manual);
int restart_wifi_wl(int radio_on, int need_reload_conf);
int restart_wifi_rt(int radio_on, int need_reload_conf);
int stop_wifi_all_wl(void);
int stop_wifi_all_rt(void);
int wireless_restart_stop_band_with_retry(int is_5g);
int restart_guest_lan_isolation(void);
int  manual_toggle_radio_status(int is_5g, int requested_on);
int  manual_toggle_radio_rt(int radio_on);
int  manual_toggle_radio_wl(int radio_on);
int  manual_change_radio_rt(int radio_on);
int  manual_change_radio_status(int is_5g, int radio_on, int *was_enabled);
int  manual_change_radio_wl(int radio_on);
int  manual_change_guest_rt(int radio_on);
int  manual_change_guest_wl(int radio_on);
int  timecheck_wifi(int is_aband, const char *nv_date, const char *nv_time1, const char *nv_time2);

/* services.c */
int stop_syslogd(void);
int stop_klogd(void);
int start_syslogd();
int start_klogd();
int start_infosvr(void);
int stop_infosvr(void);
int restart_infosvr(void);
int start_networkmap(int first_call);
int stop_networkmap(void);
int restart_networkmap(void);
int stop_telnetd(void);
int run_telnetd(void);
int start_telnetd(void);
#if defined (APP_SSHD)
int is_sshd_run(void);
int stop_sshd(void);
int start_sshd(void);
int restart_sshd(void);
#endif
int start_httpd(int restart_fw);
int stop_httpd(void);
int restart_httpd(void);
int start_lltd(void);
int stop_lltd(void);
int restart_lltd(void);
int start_crond(void);
int stop_crond(void);
int restart_crond(void);
int stop_rstats(void);
int start_rstats(void);
int restart_rstats(void);
int start_logger(int showinfo);
int stop_logger(void);
int start_watchdog_cpu(void);
int restart_watchdog_cpu(void);
#if defined(APP_SKIPDBV2)
int start_skipdbv2(void);
#endif
/*
 * Returns the first boot-service start status. Both rollback outputs are
 * mandatory: when failed 802.1X startup cannot be fully rolled back,
 * fatal_rollback_status reports the primary cleanup failure and
 * fatal_rollback_errno reports its normalized positive errno (EIO fallback).
 * PID 1 must restore that errno before returning a fatal boot result.
 */
int start_services_once(int is_ap_mode, int *fatal_rollback_status,
                    int *fatal_rollback_errno);
int services_prepare_boot_listener_policy(int allow_protected_listeners, int allow_remote_listeners, int allow_upnp);
void services_set_upnp_boot_start_allowed(int allow_upnp_start);
void services_set_upnp_runtime_start_allowed(int allow_upnp_start);
int services_upnp_start_authorization_status(void);
int services_set_vpn_server_boot_start_allowed(int allow_vpn_server_start);
int services_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start);
void services_set_protected_listeners_boot_policy(int mode_read_status, int is_ap_mode, int firewall_startup_status);
int services_refresh_protected_listeners_runtime_policy(int mode_read_status, int is_ap_mode, int firewall_status);
int services_revoke_ap_boot_listener_exception_on_router_mode(int mode_read_status, int is_ap_mode);
int services_reconcile_protected_listener_boot_mode(void);
int services_protected_listener_start_status(const char *service_name);
int services_remote_listener_start_status(const char *service_name);
int stop_services(int stopall);
int stop_services_without_usb_printer(int stopall);
int stop_services_lan_wan(void);
int stop_misc(void);
#if defined(APP_SCUT)
int is_scutclient_run(void);
int stop_scutclient(void);
int start_scutclient(void);
int restart_scutclient(void);
#endif
#if defined(APP_MENTOHUST)
int is_mentohust_run(void);
int stop_mentohust(void);
int start_mentohust(void);
int restart_mentohust(void);
#endif
#if defined(APP_TTYD)
int stop_ttyd(void);
int start_ttyd(void);
int restart_ttyd(void);
#endif
#if defined(APP_SHADOWSOCKS)
int stop_ss(void);
int start_ss(void);
int start_ss_for_firmware_restore(void);
int restart_ss(void);
int stop_ss_tunnel(void);
int start_ss_tunnel(void);
int restart_ss_tunnel(void);
int update_chnroute(void);
int update_gfwlist(void);
int update_dlink(void);
int reset_dlink(void);
#endif
#if defined(APP_VLMCSD)
int is_vlmcsd_run(void);
int stop_vlmcsd(void);
int start_vlmcsd(void);
int restart_vlmcsd(void);
#endif
#if defined(APP_IPERF3)
int is_iperf3_run(void);
int stop_iperf3(void);
int start_iperf3(void);
int restart_iperf3(void);
#endif
#if defined(APP_DNSFORWARDER)
int stop_dnsforwarder(void);
int start_dnsforwarder(void);
int restart_dnsforwarder(void);
#endif
#if defined(APP_ADBYBY)
int stop_adbyby(void);
int start_adbyby(void);
int restart_adbyby(void);
int update_adb(void);
#endif
#if defined(APP_ADGUARDHOME)
int stop_adguardhome(void);
int start_adguardhome(void);
int restart_adguardhome(void);
#endif
#if defined(APP_ALIDDNS)
int stop_aliddns(void);
int start_aliddns(void);
int restart_aliddns(void);
#endif
#if defined(APP_ZEROTIER)
int stop_zerotier(void);
int start_zerotier(void);
int restart_zerotier(void);
#endif
#if defined(APP_DDNSTO)
int stop_ddnsto(void);
int start_ddnsto(void);
int restart_ddnsto(void);
#endif
#if defined(APP_ALDRIVER)
int stop_aldriver(void);
int start_aldriver(void);
int restart_aldriver(void);
#endif
#if defined(APP_SQM)
int stop_sqm(void);
int start_sqm(void);
int restart_sqm(void);
#endif
#if defined(APP_WIREGUARD)
int stop_wireguard(void);
int start_wireguard(void);
int restart_wireguard(void);
#endif
#if defined(APP_SMARTDNS)
int stop_smartdns(void);
int start_smartdns(void);
int restart_smartdns(void);
#endif
#if defined(APP_FRP)
int stop_frp(void);
int start_frp(void);
int restart_frp(void);
#endif
/* services_ex.c */
int fill_dnsmasq_servers(void);
int fill_dnsmasq_servers_status(int *changed);
int is_dns_dhcpd_run(void);
/* 1=RUNNING, 0=ABSENT, -1=UNKNOWN; UNKNOWN sets errno and scan_error. */
int dnsmasq_process_status(int *scan_error);
int is_dhcpd_enabled(int is_ap_mode);
int is_dhcpd_enabled_status(int is_ap_mode, int *enabled);
int start_dns_dhcpd(int is_ap_mode);
/* Caller must already hold dnsmasq_lifecycle_lock_acquire(). */
int start_dns_dhcpd_locked(int is_ap_mode);
int stop_dns_dhcpd(void);
/* Caller must already hold dnsmasq_lifecycle_lock_acquire(). */
int stop_dns_dhcpd_locked(void);
#if defined (APP_SMBD) || defined (APP_NMBD)
int write_smb_conf_header(FILE *fp);
int stop_nmbd(void);
int start_wins(void);
int reload_nmbd(void);
int restart_nmbd(void);
#endif
int is_upnp_run(void);
int start_upnp(void);
int stop_upnp(void);
int check_upnp_wanif_changed(char *wan_ifname);
int update_upnp(void);
/* Refresh a running daemon without starting one when it is absent. */
int update_upnp_no_start(void);
int restart_upnp(void);
int ddns_updated_main(int argc, char *argv[]);
int notify_ddns_update(void);
int notify_ddns_manual_update(void);
int start_ddns(int clear_cache);
int stop_ddns(void);
int restart_ddns(void);
int stop_ftpsamba(void);
int get_ddns_fqdn_status(char *destination, size_t destination_size);
char *get_ddns_fqdn(void);
int manual_ddns_hostname_check(void);
int restart_dhcpd(void);
int restart_dns(void);

#if defined (USE_STORAGE)
/* services_stor.c */
void spindown_hdd(char *sd_dev);
#if defined (APP_FTPD)
int is_ftp_run(void);
int stop_ftp(void);
int stop_ftp_for_firewall_revoke(void);
int run_ftp(void);
int control_ftp_fw(void);
int restart_ftpd(void);
#endif
#if defined (APP_SMBD)
int write_smb_conf(void);
int config_smb_fastpath_status(int check_pid);
void config_smb_fastpath(int check_pid);
int stop_samba(int force_stop);
int run_samba(void);
int restart_smbd(void);
#endif
#if defined (APP_NFSD)
void unload_nfsd(void);
int stop_nfsd(void);
int run_nfsd(void);
int reload_nfsd(void);
int restart_nfsd(void);
#endif
#if defined (APP_MINIDLNA)
int is_dms_run(void);
int update_minidlna_conf(const char *link_path, const char *conf_path);
int stop_dms(void);
int run_dms(int force_rescan);
int restart_dms(int force_rescan);
#endif
#if defined (APP_FIREFLY)
int is_itunes_run(void);
int stop_itunes(void);
int stop_itunes_for_firewall_revoke(void);
int run_itunes(void);
int restart_itunes(void);
#endif
#if defined (APP_TRMD)
int is_torrent_run(void);
int is_torrent_support(void);
int stop_torrent(void);
int run_torrent(void);
int restart_torrent(void);
#endif
#if defined (APP_ARIA)
int is_aria_run(void);
int is_aria_support(void);
int stop_aria(void);
int run_aria(void);
int restart_aria(void);
#endif
/* Returns mounted-device count, or -1 if /proc/mounts is incomplete. */
int count_stor_mountpoint(void);
int umount_stor_path(struct disk_info_t *disks_info, int port, const char *dev_name, int do_spindown);
int umount_ejected(void);
int start_stor_apps(void);
int stop_stor_apps(void);
void on_deferred_hotplug_dev(void);
int safe_remove_stor_device(int port_b, int port_e, const char *dev_name, int do_spindown);
int safe_remove_all_stor_devices(int do_spindown);
int safe_remove_all_stor_devices_with_status(int do_spindown, int *eject_complete);
struct disk_info_t;
/*
 * snapshot_out receives the checked pre-eject inventory after storage
 * applications stop and eject begins, including on partial eject failure.
 * The caller owns the snapshot. eject_complete reports whether all mounts
 * were verified absent before ancillary home-link housekeeping.
 */
int safe_remove_all_stor_devices_with_snapshot(int do_spindown, int *eject_complete,
						 struct disk_info_t **snapshot_out);
int restore_storage_devices_after_firmware_update_abort(
	const struct disk_info_t *snapshot_disks);
#endif

#if defined (USE_USB_SUPPORT)
/* services_usb.c */
#if defined (SRV_U2EC)
int start_u2ec(void);
int stop_u2ec(void);
#endif
#if defined (SRV_LPRD)
int start_lpd(void);
int stop_lpd(void);
#endif
int usb_printer_daemon_presence_status(const char *process_name, int *is_running);
int usb_printer_daemon_group_presence_status(int *presence_out);
int start_p910nd(char *devlp);
int stop_p910nd(void);
int safe_remove_usb_device(int port, const char *dev_name);
int restart_usb_printer_spoolers(void);
int stop_usb_printer_spoolers(void);
int stop_usb_printer_spoolers_with_rollback(void);
int try_start_usb_printer_spoolers(void);
int try_start_usb_modem_to_wan(void);
/* Invalidate an old marker-ack latch when PID 1 accepts a fresh USB event. */
void storage_note_deferred_usb_event(const char *event_name);
#endif

/* firewall_ex.c */
int ipt_nat_default(void);
int ipt_filter_default(void);
/* Boot variants consume the already checked enable-state snapshot. */
int ipt_nat_default_with_snapshot(int is_nat_enabled);
int ipt_filter_default_with_snapshot(int is_fw_enabled);
int fill_static_routes(char *buf, int len, const char *ift);
void ip2class(const char *addr, const char *mask, char *out_buf, size_t out_len);
int start_firewall_ex(void);

/* ralink.c */
int get_wired_mac_is_single(void);
int get_wired_mac_e2p_offset(int is_wan);
int get_wired_mac(int is_wan);
int set_wired_mac(int is_wan, const char *mac);
int get_wireless_mac_e2p_offset(int is_5ghz);
int get_wireless_mac(int is_5ghz);
int set_wireless_mac(int is_5ghz, const char *mac);
int get_wireless_cc(void);
int set_wireless_cc(const char *cc);
int gen_ralink_config_2g(int disable_autoscan);
int gen_ralink_config_5g(int disable_autoscan);
int getPIN(void);
int setPIN(const char *pin);
int getBootVer(void);
int get_apcli_connected_status(const char *ifname, int *connected);
int get_apcli_connected(const char *ifname);
int check_regspec_code(const char *spec);

/* watchdog.c */
void ez_event_short(int btn_id);
void ez_event_long(int btn_id);
int  is_ntpc_updated(void);
int  ntpc_updated_main(int argc, char *argv[]);
int  ntpc_syncnow_main(int argc, char *argv[]);
int  watchdog_main(int argc, char *argv[]);
int  start_watchdog(void);
int  notify_watchdog_time(void);
int  notify_watchdog_wifi(int is_5ghz);

int  btn_main(int argc, char *argv[]);
int  start_gpio_btn(void);
int  get_state_led_pwr(void);
int btn_reset_action(void);
void btn_event_long(int btn_id);
void btn_event_short(int btn_id);

#if defined (USE_RT3352_MII)
/* inicd */
int inicd_main(int argc, char *argv[]);
int start_inicd(void);
int stop_inicd(void);
#endif

#if defined (USE_SMP)
/* smp.c */
int set_cpu_affinity(void);
void set_vpn_balancing(const char *vpn_ifname, int is_server);
int set_pppoe_balancing(void);
#else
#define set_cpu_affinity() 0
#define set_vpn_balancing(ptr,val)
#define set_pppoe_balancing() 0
#endif

/* rstats.c */
int  rstats_main(int argc, char *argv[]);
int notify_rstats_time(void);

/* detect_link.c */
int detect_link_main(int argc, char *argv[]);
int start_detect_link(void);
int stop_detect_link(void);
int notify_reset_detect_link(void);
int notify_leds_detect_link(void);
int show_hide_front_leds(int is_show);
int show_hide_ether_leds(int is_show);

/* detect_internet.c */
int detect_internet_main(int argc, char *argv[]);
int start_detect_internet(int autorun_time);
int stop_detect_internet(void);
int  notify_run_detect_internet(int delay_time);
int  notify_pause_detect_internet(void);

/* detect_wan.c */
int detect_wan_main(int argc, char *argv[]);

#if defined (USE_USB_SUPPORT)
/* usb_modem.c */
int  get_modem_devnum(void);
int  get_modem_wan_start_config_status(int *modem_priority_out, int *modem_devnum_out);
int  get_modem_hotplug_notification_status(int is_ndis, int *should_notify);
int  get_modem_ndis_ifname(char ndis_ifname[16], int *devnum_out);
int  notify_modem_on_wan_ether_link_changed(int has_link);
int  safe_remove_usb_modem(void);
int unload_modem_modules(void);
int  reload_modem_modules(int modem_type, int reload);
int  launch_wan_modem_ras(int unit);
int  launch_wan_usbnet(int unit);
int  stop_wan_usbnet(void);
int  stop_wan_usbnet_for_identity(const char *expected_ifname, int expected_devnum);
int  zerocd_main(int argc, char **argv);

/* hotplug_usb.c */
/* 1=module bound to a known port, 0=unused/absent, -1=inventory UNKNOWN (errno). */
int  usb_port_module_used(const char *mod_usb);
int  mdev_sg_main(int argc, char **argv);
int  mdev_sr_main(int argc, char **argv);
int  mdev_lp_main(int argc, char **argv);
int  mdev_net_main(int argc, char **argv);
int  mdev_tty_main(int argc, char **argv);
int  mdev_wdm_main(int argc, char **argv);
#endif

#if defined (USE_STORAGE)
/* hotplug_stor.c */
int rc_notify_schedule_deferred_hotplug_retry(const char *event_name);
#if defined (USE_BLK_DEV_SD)
int  mdev_sd_main(int argc, char **argv);
#endif
#if defined (USE_MMC_SUPPORT)
int  mdev_mmc_main(int argc, char **argv);
#endif
#endif

#endif /* _rc_h_ */
