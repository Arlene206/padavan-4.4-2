#!/usr/bin/env python3
"""Guard PCP PEER conntrack lookups against fail-open and resource errors."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
PCP = (BASE / "pcpserver.c").read_text()


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth, state, quote, index = 0, "code", "", opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "line-comment":
            if char == "\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state == "quoted":
            if char == "\\":
                index += 1
            elif char == quote:
                state = "code"
        else:
            if char == "/" and nxt == "/":
                state = "line-comment"
                index += 1
            elif char == "/" and nxt == "*":
                state = "block-comment"
                index += 1
            elif char in ('"', "'"):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        index += 1
    raise AssertionError("unterminated function: " + signature)


peer = function_body(PCP, "static int CreatePCPPeer_NAT(")
lookup = peer.index("conntrack_result = get_nat_ext_addr(")
error_guard = peer.index("if (conntrack_result < 0)", lookup)
reuse = peer.index("if (conntrack_result == 1)", error_guard)
mutation = peer.index("add_peer_redirect_rule2(", reuse)
assert lookup < error_guard < reuse < mutation
assert "return PCP_ERR_NETWORK_FAILURE;" in peer[error_guard:reuse]
assert "conntrack_result != 0 && conntrack_result != 1" in peer

for relative in ("netfilter/nfct_get.c", "netfilter_nft/nfct_get.c"):
    source = (BASE / relative).read_text()
    assert "#include <errno.h>" in source
    assert "struct mnl_socket *nl = NULL;" in source
    assert "struct nf_conntrack *ct = NULL;" in source
    assert "data.found = 0;" in source
    assert "if (nl != NULL)" in source
    assert "if (ct != NULL)" in source
    assert "return MNL_CB_ERROR;" in source
    assert "if (errno == ENOENT)" in source
    assert "mnl_socket_close(nl);" in source
    fallback = source.split("#else\n#define DST", 1)[1]
    assert "if (src == NULL || dst == NULL || ret_ext == NULL)" in fallback
    assert "if (af != AF_INET)" in fallback
    assert "if (ferror(f))" in fallback
    assert "if (fclose(f) != 0 && scan_errno == 0)" in fallback
    assert "return -1;" in fallback


# Optional nft userdata/description can be absent. The nft output-copy helper
# intentionally leaves destination untouched when source is NULL, so PCP
# delete scans must initialize description buffers before every indexed read.
peer_delete = function_body(PCP, "static void DeletePCPPeer(")
peer_lookup = peer_delete.index("get_peer_rule_by_index(")
peer_desc_init = peer_delete.rfind("desc[0] = '\\\\0';", 0, peer_lookup)
assert peer_desc_init >= 0 and peer_desc_init < peer_lookup

map_delete = function_body(PCP, "static void DeletePCPMap(")
map_lookup = map_delete.index("get_redirect_rule_by_index(")
map_desc_init = map_delete.rfind("desc[0] = '\\\\0';", 0, map_lookup)
assert map_desc_init >= 0 and map_desc_init < map_lookup
pinhole_lookup = map_delete.index("upnp_get_pinhole_info(")
pinhole_desc_init = map_delete.rfind("desc[0] = '\\\\0';", 0, pinhole_lookup)
assert pinhole_desc_init >= 0 and pinhole_desc_init < pinhole_lookup

print("MiniUPnP PCP PEER conntrack lookup fail-closed contract: PASS")
