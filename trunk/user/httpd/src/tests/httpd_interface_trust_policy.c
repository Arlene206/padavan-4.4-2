#include <assert.h>
#include <stdio.h>

#include "httpd_interface_trust_policy.h"

int
main(void)
{
	assert(httpd_interface_ifname_is_trusted("br0", "br0", "tun0"));
	assert(httpd_interface_ifname_is_trusted("tun0", "br0", "tun0"));
	assert(httpd_interface_ifname_is_trusted("ppp10", "br0", "tun0"));
	assert(httpd_interface_ifname_is_trusted("ppp11", "br0", "tun0"));
	assert(httpd_interface_ifname_is_trusted("ppp4294967295", "br0", "tun0"));

	assert(!httpd_interface_ifname_is_trusted(NULL, "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("br0", NULL, "tun0"));
	assert(!httpd_interface_ifname_is_trusted("br0-extra", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("tun0-extra", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp0", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp9", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp010", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp+10", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp10foo", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp10.1", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("ppp42949672960", "br0", "tun0"));
	assert(!httpd_interface_ifname_is_trusted("eth0", "br0", "tun0"));

	puts("HTTPD trusted bridge/VPN interface-name policy: PASS");
	return 0;
}
