#ifndef FIRMWARE_UPDATE_VPN_SERVICE_H
#define FIRMWARE_UPDATE_VPN_SERVICE_H

#include <process_inventory.h>

/* Firmware rollback snapshots use checked, configuration-aware identities. */
enum process_presence firmware_update_vpn_client_presence(int *scan_error);
enum process_presence firmware_update_vpn_server_presence(int *scan_error);

#if defined(APP_OPENVPN)
enum process_presence firmware_update_openvpn_client_presence(int *scan_error);
enum process_presence firmware_update_openvpn_server_presence(int *scan_error);
#endif

#endif /* FIRMWARE_UPDATE_VPN_SERVICE_H */
