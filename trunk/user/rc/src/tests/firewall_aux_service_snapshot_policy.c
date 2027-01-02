#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "firewall_aux_service_snapshot_policy.h"
#define MAX_SETTINGS 16
#define MAX_READS 16
struct setting{const char *name,*value;};
struct fake_nvram{
 struct setting generation[2][MAX_SETTINGS];int setting_count[2];
 int current_generation,active_generation,active,begin_calls,end_calls,read_calls,fail_read_at;
 int begin_errno,end_errno,read_errno;char names[MAX_READS][32];
};
static void fake_set(struct fake_nvram *f,int g,const char *n,const char *v){
 int i=f->setting_count[g]++;assert(i<MAX_SETTINGS);f->generation[g][i].name=n;f->generation[g][i].value=v;
}
static int fake_begin(void *p){
 struct fake_nvram *f=p;++f->begin_calls;if(f->begin_errno){errno=f->begin_errno;return -1;}
 assert(!f->active);f->active=1;f->active_generation=f->current_generation;return 0;
}
static int fake_get(void *p,const char *name,char **value){
 struct fake_nvram *f=p;int i,n=f->read_calls++;assert(f->active&&n<MAX_READS);
 snprintf(f->names[n],sizeof(f->names[n]),"%s",name);
 if(n==f->fail_read_at){*value=NULL;errno=f->read_errno?f->read_errno:EIO;return -1;}
 for(i=0;i<f->setting_count[f->active_generation];++i)
  if(!strcmp(f->generation[f->active_generation][i].name,name)){
   *value=(char *)f->generation[f->active_generation][i].value;
   if(n==0)
    f->current_generation=1;
   return *value?1:0;
  }
 if(n==0)
  f->current_generation=1;
 *value=NULL;
 return 0;
}
static int fake_end(void *p){
 struct fake_nvram *f=p;++f->end_calls;assert(f->active);f->active=0;
 if(f->end_errno){errno=f->end_errno;return -1;}return 0;
}
static void fake_init(struct fake_nvram *f){
 memset(f,0,sizeof(*f));f->fail_read_at=-1;
 fake_set(f,0,"sp_battle_ips","1");fake_set(f,0,"vts_enable_x","1");fake_set(f,0,"vts_num_x","4");
 fake_set(f,0,"trmd_enable","1");fake_set(f,0,"trmd_pport","0");fake_set(f,0,"trmd_ropen","1");fake_set(f,0,"trmd_rport","70000");
 fake_set(f,0,"aria_enable","1");fake_set(f,0,"aria_pport","0");fake_set(f,0,"aria_ropen","1");fake_set(f,0,"aria_rport","70000");
 fake_set(f,1,"sp_battle_ips","0");fake_set(f,1,"vts_enable_x","0");fake_set(f,1,"vts_num_x","0");
 fake_set(f,1,"trmd_enable","0");fake_set(f,1,"trmd_pport","10000");fake_set(f,1,"trmd_ropen","0");fake_set(f,1,"trmd_rport","10001");
 fake_set(f,1,"aria_enable","0");fake_set(f,1,"aria_pport","10002");fake_set(f,1,"aria_ropen","0");fake_set(f,1,"aria_rport","10003");
}
static int read_snapshot(struct fake_nvram *f,int nat,int fw,int ts,int as,struct firewall_aux_service_snapshot *s){
 return firewall_aux_service_snapshot_read(fake_begin,fake_get,fake_end,f,nat,fw,ts,as,51413,9091,16888,6800,s);
}
static void test_generation_and_fallbacks(void){
 static const char *keys[]={"sp_battle_ips","vts_enable_x","vts_num_x","trmd_enable","trmd_pport","trmd_ropen","trmd_rport","aria_enable","aria_pport","aria_ropen","aria_rport"};
 struct fake_nvram f;struct firewall_aux_service_snapshot s;int i;fake_init(&f);
 assert(read_snapshot(&f,1,1,1,1,&s)==0);assert(f.begin_calls==1&&f.end_calls==1&&f.read_calls==11&&!f.active&&f.current_generation==1);
 for(i=0;i<11;++i)assert(!strcmp(f.names[i],keys[i]));
 assert(s.battlenet_enabled&&s.vts_enabled&&s.vts_entry_count==4);
 assert(s.trmd_supported&&s.trmd_enabled&&s.trmd_port==51413&&s.trmd_remote_open&&s.trmd_remote_port==9091);
 assert(s.aria_supported&&s.aria_enabled&&s.aria_port==16888&&s.aria_remote_open&&s.aria_remote_port==6800);
}
static void test_disabled_gates_skip_dependent_reads(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);
 f.generation[0][0].value="0";f.generation[0][1].value="0";f.generation[0][3].value="0";f.generation[0][7].value="0";
 assert(read_snapshot(&f,1,1,1,1,&s)==0);assert(f.read_calls==4&&f.end_calls==1);
 assert(!strcmp(f.names[2],"trmd_enable")&&!strcmp(f.names[3],"aria_enable"));
 assert(!s.battlenet_enabled&&!s.vts_enabled&&!s.vts_entry_count&&s.trmd_supported&&!s.trmd_enabled&&s.aria_supported&&!s.aria_enabled);
}
static void test_firewall_and_nat_off_skip_getters(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);
 assert(read_snapshot(&f,0,0,1,1,&s)==0);assert(f.begin_calls==1&&f.end_calls==1&&f.read_calls==0);
 assert(!s.battlenet_enabled&&!s.vts_enabled&&!s.trmd_supported&&!s.aria_supported);
}
static void test_missing_keys_use_legacy_defaults(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;memset(&f,0,sizeof(f));f.fail_read_at=-1;
 assert(read_snapshot(&f,1,1,1,1,&s)==0);assert(f.read_calls==4&&f.end_calls==1);
 assert(!s.battlenet_enabled&&!s.vts_enabled&&s.trmd_supported&&!s.trmd_enabled&&s.aria_supported&&!s.aria_enabled);
}
static void test_vts_missing_count_and_bounds(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;memset(&f,0,sizeof(f));f.fail_read_at=-1;
 fake_set(&f,0,"vts_enable_x","1");assert(read_snapshot(&f,1,0,0,0,&s)==0);
 assert(f.read_calls==3&&f.end_calls==1&&s.vts_enabled&&!s.vts_entry_count);
 fake_init(&f);f.generation[0][2].value="65";memset(&s,0x5a,sizeof(s));
 assert(read_snapshot(&f,1,1,1,1,&s)==ERANGE);assert(f.read_calls==3&&f.end_calls==1&&!f.active);
 assert(!s.battlenet_enabled&&!s.vts_enabled&&!s.trmd_supported&&!s.aria_supported);
}
static void test_each_read_failure_closes_and_clears(void){
 int i;for(i=0;i<11;++i){struct fake_nvram f;struct firewall_aux_service_snapshot s;
  fake_init(&f);f.fail_read_at=i;f.read_errno=EACCES;memset(&s,0x5a,sizeof(s));
  assert(read_snapshot(&f,1,1,1,1,&s)==EACCES);assert(f.end_calls==1&&!f.active);
  assert(!s.battlenet_enabled&&!s.vts_enabled&&!s.trmd_supported&&!s.aria_supported);
  assert(!s.trmd_port&&!s.aria_port);
 }
}
static void test_begin_and_close_errors(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);f.begin_errno=EBUSY;memset(&s,0x5a,sizeof(s));
 assert(read_snapshot(&f,1,1,1,1,&s)==EBUSY);assert(!f.read_calls&&!f.end_calls&&!s.battlenet_enabled);
 fake_init(&f);f.end_errno=EIO;memset(&s,0x5a,sizeof(s));assert(read_snapshot(&f,1,1,1,1,&s)==EIO);
 assert(f.read_calls==11&&f.end_calls==1&&!s.battlenet_enabled&&!s.aria_enabled);
}
static void test_first_error_wins_over_close_error(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);
 f.fail_read_at=0;f.read_errno=EACCES;f.end_errno=EIO;
 assert(read_snapshot(&f,1,1,1,1,&s)==EACCES);assert(f.end_calls==1&&!f.active&&!s.battlenet_enabled&&!s.vts_enabled);
}
static void test_invalid_args_do_not_begin(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);
 assert(firewall_aux_service_snapshot_read(NULL,fake_get,fake_end,&f,1,1,1,1,51413,9091,16888,6800,&s)==EINVAL);
 assert(firewall_aux_service_snapshot_read(fake_begin,fake_get,fake_end,&f,2,1,1,1,9091,51413,6800,6801,&s)==EINVAL);
 assert(firewall_aux_service_snapshot_read(fake_begin,fake_get,fake_end,&f,1,1,1,1,80,9091,16888,6800,&s)==EINVAL);
 assert(firewall_aux_service_snapshot_read(fake_begin,fake_get,fake_end,&f,1,1,1,1,9091,51413,6800,6801,NULL)==EINVAL);
 assert(f.begin_calls==0);
}
static void test_firewall_off_nat_snapshot_skips_daemon_keys(void){
 struct fake_nvram f;struct firewall_aux_service_snapshot s;fake_init(&f);
 assert(read_snapshot(&f,1,0,1,1,&s)==0);
 assert(f.read_calls==3&&f.end_calls==1&&!f.active);
 assert(!strcmp(f.names[0],"sp_battle_ips"));
 assert(!strcmp(f.names[1],"vts_enable_x"));
 assert(!strcmp(f.names[2],"vts_num_x"));
 assert(s.battlenet_enabled&&s.vts_enabled&&s.vts_entry_count==4);
 assert(!s.trmd_supported&&!s.trmd_enabled&&!s.aria_supported&&!s.aria_enabled);

 /* Package support checks can suppress listener reads even when app policy is enabled. */
 fake_init(&f);
 assert(read_snapshot(&f,1,1,0,0,&s)==0);
 assert(f.read_calls==3&&f.end_calls==1&&!f.active);
 assert(!s.trmd_supported&&!s.trmd_enabled&&!s.aria_supported&&!s.aria_enabled);
}

int main(void){
 test_generation_and_fallbacks();test_disabled_gates_skip_dependent_reads();test_firewall_and_nat_off_skip_getters();
 test_missing_keys_use_legacy_defaults();test_vts_missing_count_and_bounds();test_each_read_failure_closes_and_clears();
 test_begin_and_close_errors();test_first_error_wins_over_close_error();test_invalid_args_do_not_begin();
 test_firewall_off_nat_snapshot_skips_daemon_keys();
 puts("Firewall auxiliary-service NVRAM snapshot: PASS");return 0;
}
