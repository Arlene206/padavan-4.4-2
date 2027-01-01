#ifndef PADAVAN_EAPOL_START_CONFIG_SNAPSHOT_POLICY_H
#define PADAVAN_EAPOL_START_CONFIG_SNAPSHOT_POLICY_H
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "wan_nvram_status_policy.h"
#include "wan_ifname_policy.h"
#include <ap_mode_read_policy.h>
#if defined(USE_USB_SUPPORT)
#include <usb_modem_wan_policy.h>
#endif
#define EAPOL_START_CONFIG_TEXT_SIZE 32
#define EAPOL_START_CONFIG_IFNAME_SIZE 16
#define EAPOL_START_CONFIG_CREDENTIAL_SIZE 2048
struct eapol_start_config_snapshot {
 char route_mode[EAPOL_START_CONFIG_TEXT_SIZE];
 char proto[EAPOL_START_CONFIG_TEXT_SIZE];
 char ifname[EAPOL_START_CONFIG_IFNAME_SIZE];
 char auth_mode_text[16];
 char auth_user[EAPOL_START_CONFIG_CREDENTIAL_SIZE];
 char auth_pass[EAPOL_START_CONFIG_CREDENTIAL_SIZE];
#if defined(USE_USB_SUPPORT)
 char modem_dev[EAPOL_START_CONFIG_TEXT_SIZE];
 int modem_devnum;
#endif
 int is_ap_mode;
 int auth_mode;
};

/*
 * Credential strings are copied into a temporary stack snapshot while the
 * NVRAM transaction is open. Use volatile stores so the compiler cannot
 * elide the wipe when this temporary is dead at function return.
 */
static inline void
eapol_start_config_snapshot_clear(struct eapol_start_config_snapshot *snapshot)
{
 volatile unsigned char *bytes;
 size_t i;

 if (!snapshot)
  return;
 bytes = (volatile unsigned char *)snapshot;
 for (i = 0; i < sizeof(*snapshot); ++i)
  bytes[i] = 0;
}

/* Router/AP, WAN protocol, interface, EAP mode and credentials are one decision. */
static inline int
eapol_start_config_snapshot_read_with(
 int unit, rc_wan_nvram_transaction_fn begin_transaction,
 rc_wan_nvram_get_fn get_value,
 rc_wan_nvram_transaction_fn end_transaction, void *context,
 struct eapol_start_config_snapshot *snapshot)
{
 struct eapol_start_config_snapshot candidate;
 struct rc_wan_nvram_snapshot_field fields[7];
 char proto_name[64], ifname_name[64], auth_mode_name[64];
 char auth_user_name[64], auth_pass_name[64];
#if defined(USE_USB_SUPPORT)
 char modem_dev_name[64];
#endif
 int length, status, configured_mode, field_count;
 if (!snapshot) return EINVAL;
 memset(snapshot, 0, sizeof(*snapshot));
 memset(&candidate, 0, sizeof(candidate));
 if (unit < 0 || !begin_transaction || !get_value || !end_transaction)
  return EINVAL;
 field_count = 6;
 length=snprintf(proto_name,sizeof(proto_name),"wan%d_proto",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(proto_name))return ENAMETOOLONG;
 length=snprintf(ifname_name,sizeof(ifname_name),"wan%d_ifname",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(ifname_name))return ENAMETOOLONG;
 length=snprintf(auth_mode_name,sizeof(auth_mode_name),"wan%d_auth_mode",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(auth_mode_name))return ENAMETOOLONG;
 length=snprintf(auth_user_name,sizeof(auth_user_name),"wan%d_auth_user",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(auth_user_name))return ENAMETOOLONG;
 length=snprintf(auth_pass_name,sizeof(auth_pass_name),"wan%d_auth_pass",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(auth_pass_name))return ENAMETOOLONG;
#if defined(USE_USB_SUPPORT)
 length=snprintf(modem_dev_name,sizeof(modem_dev_name),"wan%d_modem_dev",unit);
 if(length<0)return errno>0?errno:EIO;
 if((size_t)length>=sizeof(modem_dev_name))return ENAMETOOLONG;
 field_count = 7;
#endif
 fields[0].param_name="wan_route_x";
 fields[0].destination=candidate.route_mode;
 fields[0].destination_size=sizeof(candidate.route_mode);
 fields[1].param_name=proto_name;
 fields[1].destination=candidate.proto;
 fields[1].destination_size=sizeof(candidate.proto);
 fields[2].param_name=ifname_name;
 fields[2].destination=candidate.ifname;
 fields[2].destination_size=sizeof(candidate.ifname);
 fields[3].param_name=auth_mode_name;
 fields[3].destination=candidate.auth_mode_text;
 fields[3].destination_size=sizeof(candidate.auth_mode_text);
 fields[4].param_name=auth_user_name;
 fields[4].destination=candidate.auth_user;
 fields[4].destination_size=sizeof(candidate.auth_user);
 fields[5].param_name=auth_pass_name;
 fields[5].destination=candidate.auth_pass;
 fields[5].destination_size=sizeof(candidate.auth_pass);
#if defined(USE_USB_SUPPORT)
 fields[6].param_name=modem_dev_name;
 fields[6].destination=candidate.modem_dev;
 fields[6].destination_size=sizeof(candidate.modem_dev);
#endif
 status=rc_wan_nvram_copy_snapshot(fields,field_count,begin_transaction,get_value,end_transaction,context);
 if(status==0) {
#if defined(USE_USB_SUPPORT)
  status=usb_modem_wan_parse_devnum_status(1,0,candidate.modem_dev,&candidate.modem_devnum);
#endif
 }
 if(status!=0){
  eapol_start_config_snapshot_clear(&candidate);
  return status;
 }
 status=rc_ap_mode_read_status(candidate.route_mode[0]?1:0,0,
      candidate.route_mode[0]?candidate.route_mode:NULL,&candidate.is_ap_mode);
 if(status==0)status=rc_wan_nvram_parse_int_value(candidate.auth_mode_text,&configured_mode);
 if(status==0)status=rc_wan_nvram_auth_mode_status(0,configured_mode,&candidate.auth_mode);
 if(status==0)*snapshot=candidate;
 else eapol_start_config_snapshot_clear(snapshot);
 eapol_start_config_snapshot_clear(&candidate);
 return status;
}
/* EAGAIN means the caller-selected WAN identity changed before EAP launch. */
static inline int
eapol_start_config_snapshot_validate(
 const struct eapol_start_config_snapshot *snapshot,const char *requested_ifname)
{
 char configured_ifname[EAPOL_START_CONFIG_IFNAME_SIZE];
 char requested[EAPOL_START_CONFIG_IFNAME_SIZE];
 int status;
 if(!snapshot||!requested_ifname)return EINVAL;
#if defined(USE_USB_SUPPORT)
 if(snapshot->modem_devnum!=0)return EAGAIN;
#endif
 if(snapshot->is_ap_mode)return EAGAIN;
 if(strcmp(snapshot->proto,"dhcp")!=0&&strcmp(snapshot->proto,"static")!=0){
  if(strcmp(snapshot->proto,"pppoe")==0||strcmp(snapshot->proto,"pptp")==0||
     strcmp(snapshot->proto,"l2tp")==0)return EAGAIN;
  return EINVAL;
 }
 if(!snapshot->ifname[0])return EAGAIN;
 status=wan_ifname_copy(configured_ifname,sizeof(configured_ifname),snapshot->ifname);
 if(status!=0)return status;
 status=wan_ifname_copy(requested,sizeof(requested),requested_ifname);
 if(status!=0)return status;
 if(strcmp(configured_ifname,requested)!=0)return EAGAIN;
 if(snapshot->auth_mode<=1)return EAGAIN;
 if(snapshot->auth_mode>7)return EINVAL;
 return 0;
}

/*
 * Normal startup must match its caller-pinned interface. Firmware rollback
 * has no trustworthy prior interface sample, so use the interface captured
 * in the same NVRAM transaction as its protocol and credentials.
 */
static inline int
eapol_start_config_snapshot_select_ifname(
 struct eapol_start_config_snapshot *snapshot,
 char *requested_ifname, int use_snapshot_ifname, char **selected_ifname)
{
 char *candidate;
 int status;

 if (!selected_ifname)
  return EINVAL;
 *selected_ifname = NULL;
 if (!snapshot)
  return EINVAL;
 candidate = use_snapshot_ifname ? snapshot->ifname : requested_ifname;
 if (!candidate)
  return EINVAL;
 status = eapol_start_config_snapshot_validate(snapshot, candidate);
 if (status != 0)
  return status;
 *selected_ifname = candidate;
 return 0;
}
#endif
