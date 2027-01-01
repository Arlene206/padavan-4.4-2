#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "eapol_start_config_snapshot_policy.h"
struct fake_config {const char *route,*proto,*ifname,*mode,*user,*pass,*modem_dev;};
struct fake_nvram {
 int active,begin_calls,end_calls,read_calls,fail_read_at,begin_errno,read_errno,end_errno,replace_after_end;
 struct fake_config current,transaction,pending;
 char names[7][64];
};
static void set_config(struct fake_config *c,const char *r,const char *p,const char *i,const char *m,const char *u,const char *s,const char *d)
{c->route=r;c->proto=p;c->ifname=i;c->mode=m;c->user=u;c->pass=s;c->modem_dev=d;}
static int fake_begin(void *o)
{
 struct fake_nvram *f=o;++f->begin_calls;
 if(f->begin_errno){errno=f->begin_errno;return -1;}
 if(f->active){errno=EBUSY;return -1;}
 f->read_calls=0;
 memset(f->names,0,sizeof(f->names));
 f->transaction=f->current;f->active=1;return 0;
}
static int fake_get(void *o,const char *name,char **value)
{
 struct fake_nvram *f=o;const char *v=NULL;int n=f->read_calls++;
 assert(f->active&&n<7);snprintf(f->names[n],sizeof(f->names[n]),"%s",name);
 if(n==f->fail_read_at){errno=f->read_errno?f->read_errno:EIO;return -1;}
 if(!strcmp(name,"wan_route_x"))v=f->transaction.route;
 else if(!strcmp(name,"wan0_proto"))v=f->transaction.proto;
 else if(!strcmp(name,"wan0_ifname"))v=f->transaction.ifname;
 else if(!strcmp(name,"wan0_auth_mode"))v=f->transaction.mode;
 else if(!strcmp(name,"wan0_auth_user"))v=f->transaction.user;
 else if(!strcmp(name,"wan0_auth_pass"))v=f->transaction.pass;
 else if(!strcmp(name,"wan0_modem_dev"))v=f->transaction.modem_dev;
 else return 2;
 if(!v){*value=NULL;return 0;}*value=(char *)v;return 1;
}
static int fake_end(void *o)
{
 struct fake_nvram *f=o;++f->end_calls;assert(f->active);f->active=0;
 if(f->replace_after_end)f->current=f->pending;
 if(f->end_errno){errno=f->end_errno;return -1;}return 0;
}
static void init_fake(struct fake_nvram *f)
{
 memset(f,0,sizeof(*f));f->fail_read_at=-1;
 set_config(&f->current,"IP_Routed","dhcp","eth2","4","old-user","old-password","0");
 set_config(&f->pending,"IP_Bridged","pppoe","ppp0","6","new-user","new-password","17");
}
static int read_snapshot(struct fake_nvram *f,struct eapol_start_config_snapshot *s)
{return eapol_start_config_snapshot_read_with(0,fake_begin,fake_get,fake_end,f,s);}
static void test_rollback_uses_interface_from_credential_snapshot(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;char *selected=NULL;
 init_fake(&f);f.current.ifname="eth3";
 assert(read_snapshot(&f,&s)==0);
 assert(eapol_start_config_snapshot_select_ifname(&s,NULL,1,&selected)==0);
 assert(selected==s.ifname&&!strcmp(selected,"eth3"));
 eapol_start_config_snapshot_clear(&s);
}
static void test_normal_start_rejects_stale_caller_interface(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;
 char stale_ifname[]="eth3";char *selected=NULL;
 init_fake(&f);assert(read_snapshot(&f,&s)==0);
 assert(eapol_start_config_snapshot_select_ifname(&s,stale_ifname,0,&selected)==EAGAIN);
 assert(selected==NULL);eapol_start_config_snapshot_clear(&s);
}
static void test_all_inputs_are_one_generation(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.replace_after_end=1;
 assert(read_snapshot(&f,&s)==0);assert(f.begin_calls==1&&f.end_calls==1&&!f.active);
 assert(!strcmp(f.names[0],"wan_route_x")&&!strcmp(f.names[1],"wan0_proto"));
 assert(!strcmp(f.names[2],"wan0_ifname")&&!strcmp(f.names[3],"wan0_auth_mode"));
 assert(!strcmp(f.names[4],"wan0_auth_user")&&!strcmp(f.names[5],"wan0_auth_pass"));
#if defined(USE_USB_SUPPORT)
 assert(f.read_calls==7&&!strcmp(f.names[6],"wan0_modem_dev")&&s.modem_devnum==0);
#else
 assert(f.read_calls==6);
#endif
 assert(!strcmp(f.current.route,"IP_Bridged")&&!strcmp(f.current.proto,"pppoe")&&!strcmp(f.current.ifname,"ppp0"));
 assert(!strcmp(s.route_mode,"IP_Routed")&&s.is_ap_mode==0);
 assert(!strcmp(s.proto,"dhcp")&&!strcmp(s.ifname,"eth2")&&!strcmp(s.auth_user,"old-user"));
 assert(!strcmp(s.auth_pass,"old-password")&&s.auth_mode==4);
 assert(eapol_start_config_snapshot_validate(&s,"eth2")==0);
 assert(eapol_start_config_snapshot_validate(&s,"ppp0")==EAGAIN);
}
#if defined(USE_USB_SUPPORT)
static void test_modem_identity_interleaving_is_rejected(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;char *selected=NULL;
 int prior_modem_dev=0;
 init_fake(&f);
 /* This is the old standalone get_usb_modem_wan_status() sample. */
 assert(usb_modem_wan_parse_devnum_status(1,0,f.current.modem_dev,&prior_modem_dev)==0);
 assert(prior_modem_dev==0);
 /* A USB modem becomes the selected WAN before the later EAPOL snapshot. */
 f.current.ifname="wwan0";
 f.current.modem_dev="17";
 assert(read_snapshot(&f,&s)==0);
 assert(s.modem_devnum==17);
 assert(!strcmp(f.names[6],"wan0_modem_dev"));
 assert(eapol_start_config_snapshot_select_ifname(&s,NULL,1,&selected)==EAGAIN);
 assert(selected==NULL);
 eapol_start_config_snapshot_clear(&s);
}

static void test_modem_identity_overflow_fails_closed(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;
 init_fake(&f);f.current.modem_dev="999999999999999999999999999999";
 memset(&s,0x5a,sizeof(s));
 assert(read_snapshot(&f,&s)==ERANGE);
 assert(!s.proto[0]&&!s.ifname[0]&&!s.auth_user[0]&&!s.auth_pass[0]);
}
#endif

static void test_stale_protocol_interface_and_disabled_mode(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);
 assert(read_snapshot(&f,&s)==0);assert(eapol_start_config_snapshot_validate(&s,"eth3")==EAGAIN);
 f.current.proto="pppoe";assert(read_snapshot(&f,&s)==0);
 assert(eapol_start_config_snapshot_validate(&s,"eth2")==EAGAIN);
 f.current.proto="dhcp";f.current.mode="1";assert(read_snapshot(&f,&s)==0);
 assert(eapol_start_config_snapshot_validate(&s,"eth2")==EAGAIN);
}
static void test_ap_mode_is_rejected(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.current.route="IP_Bridged";
 assert(read_snapshot(&f,&s)==0&&s.is_ap_mode==1);
 assert(eapol_start_config_snapshot_validate(&s,"eth2")==EAGAIN);
}
static void test_invalid_protocol_or_mode_fails_closed(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.current.proto="unknown";
 assert(read_snapshot(&f,&s)==0);assert(eapol_start_config_snapshot_validate(&s,"eth2")==EINVAL);
 f.current.proto="dhcp";f.current.mode="8";memset(&s,0x5a,sizeof(s));
 assert(read_snapshot(&f,&s)==EINVAL);assert(!s.proto[0]&&!s.auth_user[0]&&!s.auth_pass[0]);
}
static void test_invalid_interface_fails_closed(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.current.ifname="eth/2";
 assert(read_snapshot(&f,&s)==0);
 assert(eapol_start_config_snapshot_validate(&s,"eth2")==EINVAL);
 assert(eapol_start_config_snapshot_validate(&s,"eth/2")==EINVAL);
}
static void test_read_failure_closes_and_clears(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.fail_read_at=4;f.read_errno=EACCES;
 memset(&s,0x5a,sizeof(s));assert(read_snapshot(&f,&s)==EACCES);
 assert(f.end_calls==1&&!f.active&&!s.proto[0]&&!s.ifname[0]&&!s.auth_user[0]&&!s.auth_pass[0]);
}
static void test_close_failure_clears_snapshot(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.end_errno=EIO;memset(&s,0x5a,sizeof(s));
 assert(read_snapshot(&f,&s)==EIO);assert(f.end_calls==1&&!s.proto[0]&&!s.auth_user[0]&&!s.auth_pass[0]);
}
static void test_begin_failure_does_not_read(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);f.begin_errno=EBUSY;
 assert(read_snapshot(&f,&s)==EBUSY);assert(f.read_calls==0&&f.end_calls==0&&!s.proto[0]);
}
static void test_snapshot_clear_wipes_full_buffer(void)
{
 struct eapol_start_config_snapshot snapshot;
 const unsigned char *bytes=(const unsigned char *)&snapshot;
 size_t i;

 memset(&snapshot,0x5a,sizeof(snapshot));
 eapol_start_config_snapshot_clear(&snapshot);
 for(i=0;i<sizeof(snapshot);++i)
  assert(bytes[i]==0);
}

static void test_bad_arguments_are_rejected(void)
{
 struct fake_nvram f;struct eapol_start_config_snapshot s;init_fake(&f);
 assert(eapol_start_config_snapshot_read_with(-1,fake_begin,fake_get,fake_end,&f,&s)==EINVAL);
 assert(f.begin_calls==0);
 assert(eapol_start_config_snapshot_read_with(0,NULL,fake_get,fake_end,&f,&s)==EINVAL);
 assert(eapol_start_config_snapshot_read_with(0,fake_begin,fake_get,fake_end,&f,NULL)==EINVAL);
}
int main(void)
{
 test_rollback_uses_interface_from_credential_snapshot();
 test_normal_start_rejects_stale_caller_interface();
 test_all_inputs_are_one_generation();
#if defined(USE_USB_SUPPORT)
 test_modem_identity_interleaving_is_rejected();
 test_modem_identity_overflow_fails_closed();
#endif
 test_stale_protocol_interface_and_disabled_mode();
 test_ap_mode_is_rejected();test_invalid_protocol_or_mode_fails_closed();
 test_invalid_interface_fails_closed();test_read_failure_closes_and_clears();
 test_close_failure_clears_snapshot();test_begin_failure_does_not_read();
 test_snapshot_clear_wipes_full_buffer();test_bad_arguments_are_rejected();
 puts("EAPOL start config generation snapshot regression: PASS");return 0;
}
