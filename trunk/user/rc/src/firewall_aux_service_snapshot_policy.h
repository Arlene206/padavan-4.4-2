#ifndef PADAVAN_FIREWALL_AUX_SERVICE_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_AUX_SERVICE_SNAPSHOT_POLICY_H
#include <errno.h>
#include <string.h>
#include "firewall_filter_entry_policy.h"
#include "firewall_remote_listener_snapshot_policy.h"
struct firewall_aux_service_snapshot {
 int battlenet_enabled,vts_enabled,vts_entry_count;
 int trmd_supported,trmd_enabled,trmd_remote_open,trmd_port,trmd_remote_port;
 int aria_supported,aria_enabled,aria_remote_open,aria_port,aria_remote_port;
};
static inline int
firewall_aux_service_snapshot_read(
 firewall_remote_listener_transaction_fn begin_transaction,
 firewall_remote_listener_get_fn get_value,
 firewall_remote_listener_transaction_fn end_transaction,
 void *context,int nat_enabled,int app_services_enabled,
 int trmd_supported,int aria_supported,
 int trmd_default_port,int trmd_remote_default_port,
 int aria_default_port,int aria_remote_default_port,
 struct firewall_aux_service_snapshot *snapshot)
{
 struct firewall_aux_service_snapshot candidate;
 int api_result,saved_errno,status,end_status;
 if(!snapshot) return EINVAL;
 memset(snapshot,0,sizeof(*snapshot));
 if(!begin_transaction||!get_value||!end_transaction||
    (nat_enabled!=0&&nat_enabled!=1)||(app_services_enabled!=0&&app_services_enabled!=1)||
    (trmd_supported!=0&&trmd_supported!=1)||(aria_supported!=0&&aria_supported!=1))
  return EINVAL;
 if(app_services_enabled&&trmd_supported&&
    (!firewall_unprivileged_port_is_safe(trmd_default_port)||
     !firewall_unprivileged_port_is_safe(trmd_remote_default_port))) return EINVAL;
 if(app_services_enabled&&aria_supported&&
    (!firewall_unprivileged_port_is_safe(aria_default_port)||
     !firewall_unprivileged_port_is_safe(aria_remote_default_port))) return EINVAL;
 memset(&candidate,0,sizeof(candidate));
 candidate.trmd_supported=app_services_enabled&&trmd_supported;
 candidate.aria_supported=app_services_enabled&&aria_supported;
 errno=0;api_result=begin_transaction(context);saved_errno=errno;
 status=firewall_remote_listener_write_status(api_result,saved_errno);
 if(status!=0){errno=status;return status;}
 if(nat_enabled){
  status=firewall_remote_listener_read_enabled(get_value,context,"sp_battle_ips",&candidate.battlenet_enabled);
  if(status==0) status=firewall_remote_listener_read_enabled(get_value,context,"vts_enable_x",&candidate.vts_enabled);
  if(status==0&&candidate.vts_enabled){
   status=firewall_remote_listener_read_integer(get_value,context,"vts_num_x",0,&candidate.vts_entry_count);
   if(status==0&&!firewall_vts_entry_count_is_safe(candidate.vts_entry_count)) status=ERANGE;
  }
 }
 if(status==0&&candidate.trmd_supported){
  status=firewall_remote_listener_read_enabled(get_value,context,"trmd_enable",&candidate.trmd_enabled);
  if(status==0&&candidate.trmd_enabled){
   status=firewall_remote_listener_read_integer(get_value,context,"trmd_pport",0,&candidate.trmd_port);
   if(status==0&&!firewall_unprivileged_port_is_safe(candidate.trmd_port)) candidate.trmd_port=trmd_default_port;
   if(status==0) status=firewall_remote_listener_read_enabled(get_value,context,"trmd_ropen",&candidate.trmd_remote_open);
   if(status==0&&candidate.trmd_remote_open){
    status=firewall_remote_listener_read_integer(get_value,context,"trmd_rport",0,&candidate.trmd_remote_port);
    if(status==0&&!firewall_unprivileged_port_is_safe(candidate.trmd_remote_port)) candidate.trmd_remote_port=trmd_remote_default_port;
   }
  }
 }
 if(status==0&&candidate.aria_supported){
  status=firewall_remote_listener_read_enabled(get_value,context,"aria_enable",&candidate.aria_enabled);
  if(status==0&&candidate.aria_enabled){
   status=firewall_remote_listener_read_integer(get_value,context,"aria_pport",0,&candidate.aria_port);
   if(status==0&&!firewall_unprivileged_port_is_safe(candidate.aria_port)) candidate.aria_port=aria_default_port;
   if(status==0) status=firewall_remote_listener_read_enabled(get_value,context,"aria_ropen",&candidate.aria_remote_open);
   if(status==0&&candidate.aria_remote_open){
    status=firewall_remote_listener_read_integer(get_value,context,"aria_rport",0,&candidate.aria_remote_port);
    if(status==0&&!firewall_unprivileged_port_is_safe(candidate.aria_remote_port)) candidate.aria_remote_port=aria_remote_default_port;
   }
  }
 }
 errno=0;api_result=end_transaction(context);saved_errno=errno;
 end_status=firewall_remote_listener_write_status(api_result,saved_errno);
 if(status==0) status=end_status;
 if(status!=0){memset(snapshot,0,sizeof(*snapshot));errno=status;return status;}
 *snapshot=candidate;return 0;
}
#endif
