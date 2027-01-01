from pathlib import Path

source = Path("trunk/user/shared/src/shutils.c").read_text()
netutils = Path("trunk/user/shared/src/netutils.c").read_text()
policy = Path("trunk/user/shared/src/ether_addr_parse_policy.h").read_text()
test = Path("trunk/user/shared/src/tests/ether_addr_parse_policy.c").read_text()

def function_body(text, signature):
    start = text.find(signature)
    assert start >= 0, "missing function: " + signature
    brace = text.find("{", start + len(signature))
    assert brace >= 0, "missing function body: " + signature
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)

parser = function_body(source, "ether_atoe(const char *a, unsigned char *e)")
setter = function_body(netutils, "set_interface_hwaddr(const char *ifname, const char *mac_str)")
assert "return ether_addr_parse_policy(a, e);" in parser
assert "ether_addr_parse_hex_digit" in policy
assert "strlen(text) != 17" in policy
assert policy.index("strlen(text) != 17") < policy.index("text[i * 3]")
assert "strlen(text) != 17" in function_body(
    policy, "ether_addr_parse_policy(const char *text, unsigned char address[6])"
)
assert "text[i * 3 + 2] != ':'" in policy
assert "memcpy(address, parsed, sizeof(parsed))" in policy
assert "if (!ether_atoe(mac_str" in setter
assert setter.index("if (!ether_atoe(mac_str") < setter.index("ioctl(sockfd, SIOCSIFHWADDR, &ifr)")
for case in ("expect_valid", "expect_invalid_without_mutation", "00-11-22-33-44-55", "00:11:22:33:44:5g"):
    assert case in test, "missing Ethernet address parser case: " + case
print("Ethernet address parser integration contract: PASS")
