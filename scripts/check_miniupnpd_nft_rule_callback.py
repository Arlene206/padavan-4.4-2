#!/usr/bin/env python3
"""Verify nftables rule callback ownership and allocation failure cleanup."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
NFT_RDR_SOURCE = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
NFT_MAKEFILE = (BASE / "Makefile.linux_nft").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_rule_policy.h").read_text()
EXPR_POLICY = (BASE / "netfilter_nft/nftnlrdr_expr_policy.h").read_text()
BUILDER_POLICY = (BASE / "netfilter_nft/nftnlrdr_builder_policy.h").read_text()
assert "struct nft_rule *\nstruct nft_rule *\nrule_set_dnat(" not in SOURCE
assert "struct nft_rule *\nstruct nft_rule *\nrule_set_filter(" not in SOURCE
assert "struct nft_rule *\nstruct nft_rule *\nrule_set_snat(" not in SOURCE


def function_body(source, signature):
    position = source.index(signature)
    brace = source.index("{", position)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[position:index + 1]
    raise AssertionError("unterminated function: " + signature)


body = " ".join(function_body(
    SOURCE, "table_cb(const struct nlmsghdr *nlh, void *data)"
).split())

# MAP/UPnP/NAT-PMP deletion owns only the inbound DNAT/filter mapping.
# Outbound PCP PEER SNAT, FlowP and metadata are an independent full tuple.
map_delete = " ".join(function_body(
    NFT_RDR_SOURCE,
    "delete_redirect_and_filter_rules_ex(unsigned short eport, int proto,",
).split())
assert "miniupnpd_nft_peer_chain" not in map_delete
assert "miniupnpd_nft_peer_snat_rule_matches" not in map_delete
assert "delete_peer_dscp_rules2(" not in map_delete
assert "miniupnpd_peer_metadata_remove(" not in map_delete
assert "miniupnpd_nft_timestamp_remove(&redirect_timestamps, eport, proto)" in map_delete

policy = " ".join(POLICY.split())

assert "miniupnpd_nft_userdata_dup" in policy
assert "copy[length] = '\\0';" in policy
assert "if (length == (size_t)-1)" in policy

assert "r = calloc(1, sizeof(*r));" in body
assert "if (r == NULL)" in body
assert "r->table = strdup(table);" in body
assert "r->chain = strdup(chain);" in body
assert "miniupnpd_nft_userdata_dup(attr_data, (size_t)len, &r->desc)" in body
assert "r->desc = (char *)nft_rule_attr_get_data" not in body
assert "nft_rule_expr_iter_destroy(itr);" in body
assert "if (itr != NULL)" in body
assert "if (r != NULL)" in body
assert "free(r->desc);" in body
assert "free(r->table);" in body
assert "free(r->chain);" in body
assert "nft_rule_free(t);" in body
assert body.index("miniupnpd_nft_userdata_dup") < body.index("nft_rule_free(t)")
assert body.index("free(r->desc)") < body.index("free(r);")
assert "MNL_CB_ERROR" in body

expr_policy = " ".join(EXPR_POLICY.split())
assert 'strcmp(name, "cmp") == 0' in expr_policy
expr_cb = " ".join(function_body(
    SOURCE, "rule_expr_cb(struct nft_rule_expr *e, void *data)"
).split())
assert "miniupnpd_nft_expr_name_is_valid(attr_name)" in expr_cb
assert expr_cb.index("miniupnpd_nft_expr_name_is_valid") < expr_cb.index("strcmp(")
assert "return MNL_CB_ERROR;" in expr_cb
assert "if (rule_expr_cb(expr, r) != MNL_CB_OK)" in body
expression_failure = body.index("if (rule_expr_cb(expr, r) != MNL_CB_OK)")
cleanup_label = body.index("cleanup:", expression_failure)
expression_branch = body[expression_failure:cleanup_label]
assert expression_branch.index("callback_status = MNL_CB_ERROR;") < expression_branch.index(
    "goto cleanup;"
)
cleanup = body[cleanup_label:]
assert "if (itr != NULL) nft_rule_expr_iter_destroy(itr);" in cleanup
counter = " ".join(function_body(
    SOURCE, "parse_rule_counter(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "r->type = RULE_COUNTER" not in counter
assert "get_expr_u64_attr(e, NFT_EXPR_CTR_BYTES, &r->bytes)" in counter
assert "get_expr_u64_attr(e, NFT_EXPR_CTR_PACKETS, &r->packets)" in counter
assert "r->type = RULE_NAT;" in body
assert "r->type = RULE_FILTER;" in body
assert body.index("r->type = RULE_NAT;") < body.index("nft_rule_expr_iter_next(itr)")

# Expression parsing must fail closed on malformed attributes and unsupported
# expression kinds, rather than publishing a partially interpreted rule.
expr_cb = " ".join(function_body(
    SOURCE, "rule_expr_cb(struct nft_rule_expr *e, void *data)"
).split())
assert "result = parse_rule_cmp(e, r)" in expr_cb
assert "result = parse_rule_nat(e, r)" in expr_cb
assert "result = parse_rule_meta(e, r)" in expr_cb
assert "result = parse_rule_counter(e, r)" in expr_cb
assert "result = parse_rule_payload(e, r)" in expr_cb
assert "result = parse_rule_immediate(e, r)" in expr_cb
assert "if (result != 0)" in expr_cb
assert "return MNL_CB_ERROR;" in expr_cb
assert 'strcmp("cmp", attr_name)' in expr_cb

expr_policy = " ".join(EXPR_POLICY.split())
for supported_name in ("cmp", "nat", "meta", "counter", "payload", "immediate"):
    assert f'strcmp(name, "{supported_name}") == 0' in expr_policy
for unsupported_name in ("log", "notrack", "unknown"):
    assert f'"{unsupported_name}"' not in expr_policy

immediate = " ".join(function_body(
    SOURCE, "parse_rule_immediate(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "reg_len != sizeof(reg_val)" in immediate
assert "reg_len != sizeof(reg_val16)" in immediate
assert "memcpy(&reg_val, data, sizeof(reg_val))" in immediate
assert "memcpy(&reg_val16, data, sizeof(reg_val16))" in immediate

meta = " ".join(function_body(
    SOURCE, "parse_rule_meta(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "reg_type = RULE_REG_IIF" in meta
assert "reg_type = RULE_REG_OIF" in meta
cmp = " ".join(function_body(
    SOURCE, "parse_rule_cmp(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "r->egress_ifidx = ifindex" in cmp
assert "memcpy(&r->rhost, data_val, sizeof(r->rhost))" in cmp
assert "memcpy(address_pair, data_val, sizeof(address_pair))" in cmp

payload = " ".join(function_body(
    SOURCE, "parse_rule_payload(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "if (regptr == NULL)" in payload
assert "errno = EOPNOTSUPP" in payload

nat = " ".join(function_body(
    SOURCE, "parse_rule_nat(struct nft_rule_expr *e, rule_t *r)"
).split())
assert "addr_type == NULL" in nat and "proto_type == NULL" in nat
assert "*addr_type != RULE_REG_IMM_VAL" in nat
assert "*proto_type != RULE_REG_IMM_VAL" in nat
assert "addr_min_reg != addr_max_reg || proto_min_reg != proto_max_reg" in nat

nat_builder = " ".join(function_body(
    SOURCE, "expr_add_nat(struct nft_rule *r, uint32_t t, uint32_t family,"
).split())
assert "nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_PROTO_MIN, NFT_REG_2)" in nat_builder
assert "nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_PROTO_MAX, NFT_REG_2)" in nat_builder
assert "nft_rule_expr_set_u16(e, NFT_EXPR_NAT_REG_PROTO_MIN" not in nat_builder
assert "nft_rule_expr_set_u16(e, NFT_EXPR_NAT_REG_PROTO_MAX" not in nat_builder


unresolved_registers = "r->reg1_type != RULE_REG_NONE || r->reg2_type != RULE_REG_NONE"
assert unresolved_registers in body
unresolved_at = body.index(unresolved_registers)
assert unresolved_at < body.index("LIST_INSERT_HEAD(&head, r, entry)")
unresolved_failure = body[unresolved_at:body.index("cleanup:", unresolved_at)]
assert "errno = EINVAL;" in unresolved_failure
assert "callback_status = MNL_CB_ERROR;" in unresolved_failure
assert "goto cleanup;" in unresolved_failure


# Rule builders must not emit incomplete port matches or wildcard interface-zero
# filters when an explicitly requested interface cannot be resolved.
builder_policy = " ".join(BUILDER_POLICY.split())
assert "return family == AF_INET" in builder_policy
assert "protocol == IPPROTO_TCP || protocol == IPPROTO_UDP" in builder_policy
assert "return ifindex != 0" in builder_policy

ifindex_resolver = " ".join(function_body(
    SOURCE, "resolve_nft_ifindex(const char *ifname, uint32_t *if_idx)"
).split())
assert "if (ifname == NULL) return 0;" in ifindex_resolver
assert "*if_idx = (uint32_t)if_nametoindex(ifname);" in ifindex_resolver
assert "miniupnpd_nft_ifindex_is_valid(*if_idx)" in ifindex_resolver
assert "errno = ENODEV;" in ifindex_resolver

for signature in (
    "rule_set_snat(uint8_t family, uint8_t proto,",
    "rule_set_dnat(uint8_t family, const char *ifname, uint8_t proto,",
    "rule_set_filter(uint8_t family, const char *ifname, uint8_t proto,",
):
    builder = " ".join(function_body(SOURCE, signature).split())
    assert "miniupnpd_nft_family_is_supported(family)" in builder
    assert "miniupnpd_nft_protocol_is_supported(proto)" in builder
    assert builder.index("miniupnpd_nft_family_is_supported(family)") < builder.index("nft_rule_alloc()")
for signature in (
    "rule_set_dnat(uint8_t family, const char *ifname, uint8_t proto,",
    "rule_set_filter(uint8_t family, const char *ifname, uint8_t proto,",
):
    builder = " ".join(function_body(SOURCE, signature).split())
    assert "resolve_nft_ifindex(ifname, &if_idx)" in builder
    assert builder.index("resolve_nft_ifindex(ifname, &if_idx)") < builder.index("nft_rule_alloc()")


# Builders intentionally return NULL for unsupported families/protocols or
# unresolved interfaces. The common submission boundary must reject that NULL
# before dereferencing it and preserve the builder's errno for callers.
submission = " ".join(function_body(
    SOURCE, "nft_send_request_flags(struct nft_rule *rule, uint16_t cmd, uint16_t flags)"
).split())
null_guard_start = submission.index("if (rule == NULL)")
null_guard_end = submission.index("rule_list_validate", null_guard_start)
null_guard = submission[null_guard_start:null_guard_end]
assert "errno = miniupnpd_nft_null_rule_errno(errno);" in null_guard
assert "return -1;" in null_guard
assert null_guard_start < submission.index("nft_rule_attr_get_u32(rule")
assert "miniupnpd_nft_null_rule_errno" in " ".join(BUILDER_POLICY.split())

# Each libmnl boundary must clear stale errno before the call, then preserve
# the real error across cleanup/logging. A failed receive discards the socket
# so a delayed ACK cannot be consumed by the next unrelated mapping operation.
socket_setup = submission[submission.index("if (nl == NULL)"):
                          submission.index("nft_mnl_batch_put(")]
open_at = socket_setup.index("mnl_socket_open(")
bind_at = socket_setup.index("mnl_socket_bind(")
assert socket_setup.rfind("errno = 0;", 0, open_at) >= 0
assert socket_setup.rfind("errno = 0;", 0, bind_at) > open_at
batch_at = submission.index("mnl_nlmsg_batch_start(")
assert submission.rfind("errno = 0;", 0, batch_at) >= bind_at
send_at = submission.index("mnl_socket_sendto(")
recv_at = submission.index("mnl_socket_recvfrom(")
callback_at = submission.index("mnl_cb_run(")
assert submission.rfind("errno = 0;", 0, send_at) >= batch_at
assert submission.rfind("errno = 0;", 0, recv_at) > send_at
assert submission.rfind("errno = 0;", 0, callback_at) > recv_at

send_failure = submission[send_at:recv_at]
assert "mnl_nlmsg_batch_stop(batch)" in send_failure
assert "mnl_socket_close(nl)" in send_failure and "nl = NULL" in send_failure
assert send_failure.index("syslog(") < send_failure.index("errno = saved_errno;")
recv_failure = submission[recv_at:callback_at]
assert "if (ret <= 0)" in recv_failure
assert "mnl_socket_close(nl)" in recv_failure and "nl = NULL" in recv_failure
assert recv_failure.index("syslog(") < recv_failure.index("errno = saved_errno;")
callback_failure = submission[callback_at:]
assert "errno = 0;" in submission[callback_at - 30:callback_at]
assert callback_failure.index("syslog(") < callback_failure.index("errno = saved_errno;")


for signature in (
    "rule_set_snat(uint8_t family, uint8_t proto,",
    "rule_set_dnat(uint8_t family, const char *ifname, uint8_t proto,",
    "rule_set_filter(uint8_t family, const char *ifname, uint8_t proto,",
):
    builder = " ".join(function_body(SOURCE, signature).split())
    assert "errno = EAFNOSUPPORT; return NULL;" in builder
    assert "errno = EPROTONOSUPPORT; return NULL;" in builder

# PCP FLOWP callers explicitly treat negative DSCP-rule results as failure.
# Returning success here falsely advertises an unimplemented QoS mapping.
dscp_stub = " ".join(function_body(
    NFT_RDR_SOURCE,
    "add_peer_dscp_rule2(const char * ifname,",
).split())
assert "errno = EOPNOTSUPP;" in dscp_stub
assert 'syslog(LOG_ERR, "add_peer_dscp_rule2: not supported")' in dscp_stub
assert "return -1;" in dscp_stub
assert "return 0;" not in dscp_stub


# Header-only policy changes must rebuild the nft objects that include them.
make_lines = NFT_MAKEFILE.splitlines()
for target, dependencies in (
    ("netfilter_nft/nftnlrdr.o:", (
        "netfilter_nft/nftnlrdr_misc.h",
        "netfilter_nft/nftnlrdr_compat.h",
        "netfilter_nft/nftnlrdr_output_policy.h",
        "netfilter_nft/nftnlrdr_lookup_policy.h",
        "netfilter_nft/nftnlrdr_timestamp_policy.h",
        "netfilter/iptcrdr_capacity_policy.h",
    )),
    ("netfilter_nft/nftnlrdr_misc.o:", (
        "netfilter_nft/nftnlrdr_misc.h",
        "netfilter_nft/nftnlrdr_compat.h",
        "netfilter_nft/nftnlrdr_cache_policy.h",
        "netfilter_nft/nftnlrdr_rule_policy.h",
        "netfilter_nft/nftnlrdr_expr_policy.h",
        "netfilter_nft/nftnlrdr_builder_policy.h",
        "netfilter_nft/nftnlrdr_lookup_policy.h",
    )),
):
    target_lines = [line for line in make_lines if line.startswith(target)]
    for dependency in dependencies:
        assert any(dependency in line for line in target_lines), (
            f"{target} must depend on {dependency}"
        )

print("MiniUPnP nftables rule callback ownership and expression validation source contract: PASS")
