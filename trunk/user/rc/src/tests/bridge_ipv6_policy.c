#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "bridge_ipv6_policy.h"

static const char *expected_ifnames[3];
static int expected_status[3], expected_count, calls, mismatch;

static void reset(void)
{
    int i;
    for (i=0;i<3;i++) { expected_ifnames[i]=NULL; expected_status[i]=0; }
    expected_count=0; calls=0; mismatch=0;
}
static void expect_call(int i,const char *name,int status)
{
    assert(i>=0 && i<3);
    expected_ifnames[i]=name; expected_status[i]=status;
    if (expected_count<=i) expected_count=i+1;
}
static int fake_control(const char *name,int enable)
{
    int i=calls++;
    if (i>=expected_count || !name || strcmp(name,expected_ifnames[i]) || enable!=0) {
        mismatch=1; return EINVAL;
    }
    return expected_status[i];
}
static void test_success_order(void)
{
    const char *names[]={"eth2","eth2.20"};
    reset(); expect_call(0,"eth2",0); expect_call(1,"eth2.20",0);
    assert(bridge_ipv6_disable_interfaces(names,2,fake_control)==0);
    assert(calls==2 && !mismatch);
}
static void test_first_failure_stops(void)
{
    const char *names[]={"eth2","eth2.20"};
    reset(); expect_call(0,"eth2",EACCES); expect_call(1,"eth2.20",0);
    assert(bridge_ipv6_disable_interfaces(names,2,fake_control)==EACCES);
    assert(calls==1 && !mismatch);
}
static void test_later_failure_stops(void)
{
    const char *names[]={"eth2","eth2.20","brwan2"};
    reset(); expect_call(0,"eth2",0); expect_call(1,"eth2.20",EPERM); expect_call(2,"brwan2",0);
    assert(bridge_ipv6_disable_interfaces(names,3,fake_control)==EPERM);
    assert(calls==2 && !mismatch);
}
static void test_invalid_inputs_before_writes(void)
{
    const char *names[]={"eth2",""};
    reset(); expect_call(0,"eth2",0);
    assert(bridge_ipv6_disable_interfaces(names,2,fake_control)==EINVAL);
    assert(bridge_ipv6_disable_interfaces(NULL,1,fake_control)==EINVAL);
    assert(bridge_ipv6_disable_interfaces(names,1,NULL)==EINVAL);
    assert(calls==0 && !mismatch);
}
static void test_empty_list_is_noop(void)
{
    reset(); assert(bridge_ipv6_disable_interfaces(NULL,0,NULL)==0); assert(calls==0);
}
int main(void)
{
    test_success_order();
    test_first_failure_stops();
    test_later_failure_stops();
    test_invalid_inputs_before_writes();
    test_empty_list_is_noop();
    puts("bridge IPv6 disable gate policy: PASS");
    return 0;
}
