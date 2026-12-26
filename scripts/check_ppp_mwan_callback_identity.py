#!/usr/bin/env python3
"""Bind PPPoE-MWAN's generated LINKNAME values to RC callback routing."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, marker: str) -> str:
    start = source.index(marker)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:offset]
    raise AssertionError(f"unterminated function: {marker}")


def compact(source: str) -> str:
    return re.sub(r"\s+", "", source)


policy = (ROOT / "trunk/user/rc/src/ppp_callback_identity_policy.h").read_text()
test = (ROOT / "trunk/user/rc/src/tests/ppp_callback_identity_policy.c").read_text()
net_ppp = (ROOT / "trunk/user/rc/src/net_ppp.c").read_text()
mwan = (ROOT / "trunk/user/pppoe/mwan.sh").read_text()
mwan_test = (ROOT / "trunk/user/pppoe/tests/mwan_lifecycle.sh").read_text()

unit_parser = compact(function_body(net_ppp, "ppp_wan_unit(char *linkname)"))
assert "ppp_callback_parse_wan_link_unit(linkname,PPP_WAN_MWAN_MAX_LINKS,&unit)!=0" in unit_parser
assert "returnunit;" in unit_parser
assert "#define PPP_WAN_MWAN_MAX_LINKS 255U" in net_ppp

ppp_ifindex = compact(function_body(net_ppp, "ppp_ifindex(char *ifname)"))
assert 'ppp_callback_parse_index(ifname,"ppp",(unsignedint)INT_MAX+1U,&index)!=0' in ppp_ifindex
assert "VPNC_PPP_UNIT" not in ppp_ifindex
ppp_index_valid = compact(function_body(net_ppp, "is_valid_wan_ppp_idx(int ifindex)"))
assert "ifindex<0" in ppp_index_valid
assert "ifindex>=INT_MAX" not in ppp_index_valid
assert 'max_index_exclusive-1U>(unsignedint)INT_MAX' in compact(policy)
assert '"ppp2147483647","ppp",(unsignedint)INT_MAX+1U,INT_MAX' in compact(test)
assert '"ppp2147483648","ppp",(unsignedint)INT_MAX+1U' in compact(test)
assert '"ppp0","ppp",UINT_MAX' in compact(test)

mapping = compact(function_body(policy, "ppp_callback_parse_wan_link_unit("))
assert 'ppp_callback_parse_index(value,"wan",max_link_count,&link_index)!=0' in mapping
assert '*logical_unit_out=link_index>=0?0:-1;' in mapping

for callback in ("ipup_main(int argc, char **argv)",
                 "ipdown_main(int argc, char **argv)",
                 "ipv6up_main(int argc, char **argv)",
                 "ipv6down_main(int argc, char **argv)"):
    callback_body = compact(function_body(net_ppp, callback))
    assert "unit=ppp_wan_unit(ppp_linkname);" in callback_body
    assert callback_body.index("unit=ppp_wan_unit(ppp_linkname);") < callback_body.index(
        "ppp_wan_callback_session_enter(argc,argv,&callback_fd)"
    ), f"{callback} must validate its link identity before entering callback state"

assert 'if [ "$PPP_COUNT" -lt 1 ] || [ "$PPP_COUNT" -gt 255 ]; then' in mwan
assert 'count=$((i - 1))' in mwan
assert "linkname wan%s" in mwan and "ktune" in mwan
assert "linkname wan1" in mwan_test

for case in ('"wan1", 255U', '"wan254", 255U', '"wan255", 255U',
             '"wan00", 255U', '"wan0suffix", 255U'):
    assert case in test, f"missing callback identity boundary regression: {case}"

print("PPPoE-MWAN callback link identity integration contract: PASS")
