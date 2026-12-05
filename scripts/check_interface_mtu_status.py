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


body = function_body("get_interface_mtu_status(const char *ifname, int *mtu)")
assert "status = interface_mtu_query_prepare(ifname, mtu);" in body
assert body.index("interface_mtu_query_prepare") < body.index("socket(AF_INET")
assert policy.index("*mtu = 0") < policy.index("if (ifname == NULL")
for marker in (
    "interface_mtu_query_prepare(NULL, &mtu)",
    'interface_mtu_query_prepare("", &mtu)',
    'interface_mtu_query_prepare("eth0", &mtu)',
    'interface_mtu_query_prepare("eth0", NULL)',
):
    assert marker in test, "missing MTU output regression: " + marker
print("interface MTU checked-read output contract: PASS")
