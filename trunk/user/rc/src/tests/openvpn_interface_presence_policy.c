#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "openvpn_interface_presence_policy.h"
static void expect(int i,int e,int s,int p)
{
	int present=9;
	assert(openvpn_interface_presence_status(i,e,&present)==s);
	assert(present==p);
}
static void test_existing_interface_stays_present(void)
{
	expect(27,EACCES,0,1); expect(1,ENODEV,0,1);
}
static void test_enodev_and_enxio_are_confirmed_absence(void)
{
	expect(-1,ENODEV,0,0); expect(-1,ENXIO,0,0);
}
static void test_permission_and_io_errors_fail_closed(void)
{
	expect(-1,EACCES,EACCES,0); expect(-1,EPERM,EPERM,0);
	expect(-1,EIO,EIO,0); expect(-1,EINTR,EINTR,0);
}
static void test_zero_index_and_errno_less_failure_are_unknown(void)
{
	expect(0,0,EIO,0); expect(0,ENODEV,EIO,0); expect(-1,0,EIO,0);
}
static void test_missing_output_is_rejected(void)
{
	assert(openvpn_interface_presence_status(4,0,NULL)==EINVAL);
}
int main(void)
{
	test_existing_interface_stays_present();
	test_enodev_and_enxio_are_confirmed_absence();
	test_permission_and_io_errors_fail_closed();
	test_zero_index_and_errno_less_failure_are_unknown();
	test_missing_output_is_rejected();
	puts("OpenVPN TUN/TAP tri-state interface-presence policy: PASS");
	return 0;
}
