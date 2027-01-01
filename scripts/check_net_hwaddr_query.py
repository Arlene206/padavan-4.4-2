from pathlib import Path

source = Path("trunk/user/shared/src/netutils.c").read_text()
policy = Path("trunk/user/shared/src/net_hwaddr_query_policy.h").read_text()
test = Path("trunk/user/shared/src/tests/net_hwaddr_query_policy.c").read_text()

def function_body(signature):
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
    raise AssertionError("unterminated function: " + signature)

checked = function_body("get_interface_hwaddr_status(const char *ifname, unsigned char mac[6])")
legacy = function_body("get_interface_hwaddr(const char *ifname, unsigned char mac[6])")
assert "status = net_hwaddr_query_prepare(ifname, mac);" in checked
assert checked.index("net_hwaddr_query_prepare") < checked.index("socket(AF_INET")
hw_ioctl = checked.index("if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) < 0)")
hw_clear = checked.rindex("errno = 0;", 0, hw_ioctl)
assert checked.index("interface_probe_ioctl_errno_status(-1, errno)", hw_ioctl) > hw_ioctl
assert hw_clear < hw_ioctl
ioctl_failure = checked[hw_ioctl:checked.index("if (close(sockfd)", hw_ioctl)]
assert "status = errno ? errno : EIO;" not in ioctl_failure
assert policy.index("memset(mac, 0, 6)") < policy.index("if (ifname == NULL")
assert "status = get_interface_hwaddr_status(ifname, mac);" in legacy
assert "errno = status;" in legacy
for marker in ("net_hwaddr_query_prepare(NULL, mac)",
               'net_hwaddr_query_prepare("", mac)',
               'net_hwaddr_query_prepare("eth0", NULL)'):
    assert marker in test, "missing output initialization case: " + marker
print("hardware-address query fail-closed integration contract: PASS")
