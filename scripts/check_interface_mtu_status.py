from pathlib import Path

source = Path("trunk/user/shared/src/netutils.c").read_text()
policy = Path("trunk/user/shared/src/interface_mtu_policy.h").read_text()
test = Path("trunk/user/shared/src/tests/interface_mtu_policy.c").read_text()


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


legacy_body = function_body("get_interface_mtu(const char *ifname)")
assert "errno = 0;" in legacy_body
assert "ioctl_result = ioctl(sockfd, SIOCGIFMTU, &ifr);" in legacy_body
assert "interface_mtu_legacy_ioctl_status(ioctl_result, errno)" in legacy_body
assert legacy_body.index("errno = 0;") < legacy_body.index("ioctl_result = ioctl(")
assert "if (ioctl_status != 0)" in legacy_body
assert "errno = ioctl_status;" in legacy_body

body = function_body("get_interface_mtu_status(const char *ifname, int *mtu)")
assert "status = interface_mtu_query_prepare(ifname, mtu);" in body
assert body.index("interface_mtu_query_prepare") < body.index("socket(AF_INET")
mtu_ioctl = body.index("if (ioctl(sockfd, SIOCGIFMTU, &ifr) < 0)")
mtu_clear = body.rindex("errno = 0;", 0, mtu_ioctl)
assert body.index("interface_probe_ioctl_errno_status(-1, errno)", mtu_ioctl) > mtu_ioctl
assert mtu_clear < mtu_ioctl
ioctl_failure = body[mtu_ioctl:body.index("if (close(sockfd)", mtu_ioctl)]
assert "status = errno ? errno : EIO;" not in ioctl_failure
assert policy.index("*mtu = 0") < policy.index("if (ifname == NULL")
for marker in (
    "interface_mtu_legacy_ioctl_status(0, EACCES)",
    "interface_mtu_legacy_ioctl_status(1, ENODEV)",
    "interface_mtu_legacy_ioctl_status(-1, EACCES)",
    "interface_mtu_legacy_ioctl_status(-1, 0)",
    "interface_mtu_query_prepare(NULL, &mtu)",
    'interface_mtu_query_prepare("", &mtu)',
    'interface_mtu_query_prepare("eth0", &mtu)',
    'interface_mtu_query_prepare("eth0", NULL)',
):
    assert marker in test, "missing MTU output regression: " + marker
print("interface MTU checked-read output contract: PASS")
