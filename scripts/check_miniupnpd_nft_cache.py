#!/usr/bin/env python3
"""Verify nftables rule caches reserve and preserve their NULL sentinels."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
MISC = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_cache_policy.h").read_text()
CONSUMERS = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
REDIRECT_WRAPPERS = (BASE / "upnpredirect.c").read_text()
REDIRECT_HEADER = (BASE / "upnpredirect.h").read_text()
SOAP = (BASE / "upnpsoap.c").read_text()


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


assert '#include "nftnlrdr_cache_policy.h"' in MISC
policy = " ".join(POLICY.split())
assert "maximum_slots = ((size_t)-1) / element_size;" in policy
assert "entries >= maximum_slots" in policy
assert "*slots_out = entries + 1;" in policy

redirect = " ".join(function_body(
    MISC, "reflesh_nft_redirect_cache(void)"
).split())
peer = " ".join(function_body(
    MISC, "reflesh_nft_peer_cache(void)"
).split())

for label, body, cache_name, count_expr in (
    ("redirect", redirect, "redirect_cache", "(size_t)len"),
    ("peer", peer, "peer_cache", "(size_t)rule_list_peer_length"),
):
    assert "miniupnpd_nft_cache_slots(" in body, label + " cache omits sentinel slot policy"
    assert "sizeof(*" + cache_name + "), &slots)" in body
    assert "calloc(slots, sizeof(*" + cache_name + "))" in body
    assert "if (" + cache_name + " == NULL)" in body
    assert "errno = saved_errno;" in body
    assert "free(" + cache_name + ");" in body
    assert cache_name + " = NULL;" in body
    assert "if (i >= " + count_expr + ")" in body
    assert cache_name + "[i++] = p;" in body
    assert "bzero(" not in body

assert "for (i = 0; peer_cache[i] != NULL; i++)" in CONSUMERS
assert "for (i = 0; redirect_cache[i] != NULL; i++)" in CONSUMERS

refresh = " ".join(function_body(
    MISC, "reflesh_nft_cache(uint32_t family)"
).split())
assert "peer_cache_status = reflesh_nft_peer_cache();" in refresh
assert "redirect_cache_status = reflesh_nft_redirect_cache();" in refresh
assert "miniupnpd_nft_cache_refresh_ready(peer_cache_status, redirect_cache_status)" in refresh
assert refresh.index("miniupnpd_nft_cache_refresh_ready") < refresh.index(
    "rule_list_validate = RULE_CACHE_VALID"
)
assert "rule_list_validate = RULE_CACHE_INVALID;" in refresh
assert "#define NFT_RULE_DUMP_MAX_RETRIES 3" in MISC
assert "miniupnpd_nft_dump_should_retry" in POLICY
views = " ".join(function_body(MISC, "clear_nft_cache_views(void)").split())
for cache_name in ("peer_cache", "redirect_cache"):
    assert f"free({cache_name});" in views
    assert f"{cache_name} = NULL;" in views
rule_list_clear = " ".join(function_body(MISC, "clear_nft_rule_list(void)").split())
assert "LIST_INIT(&head)" in rule_list_clear
assert "rule_list_peer_length = 0" in rule_list_clear
assert "rule_list_length = 0" in rule_list_clear
assert "clear_nft_cache_views();" in refresh
assert "clear_nft_rule_list();" in refresh
assert "mnl_socket_close(nl)" in refresh
assert "nl = NULL" in refresh
assert "if (ret == MNL_CB_STOP)" in refresh
assert "dump_complete = 1" in refresh
assert "if (!dump_complete)" in refresh
assert '"missing NLMSG_DONE"' in refresh
assert "errno = 0;" in refresh
assert refresh.index("clear_nft_cache_views();") < refresh.index("clear_nft_rule_list();")
assert refresh.index("dump_complete = 0;") < refresh.index("mnl_socket_recvfrom(nl, buf, sizeof(buf))")
assert "miniupnpd_nft_dump_should_retry( saved_errno, dump_retries, NFT_RULE_DUMP_MAX_RETRIES)" in refresh
retry = refresh.index("miniupnpd_nft_dump_should_retry")
retry_continue = refresh.index("continue;", retry)
retry_block = refresh[retry:retry_continue]
assert "mnl_socket_close(nl)" in retry_block
assert "nl = NULL" in retry_block
assert "clear_nft_rule_list()" in retry_block
assert "dump_retries++" in retry_block
incomplete = refresh.index("if (!miniupnpd_nft_cache_refresh_ready")
incomplete_return = refresh.index("return;", incomplete)
incomplete_block = refresh[incomplete:incomplete_return]
assert 'nft_cache_refresh_failed(saved_errno, "cache view construction")' in incomplete_block, (
    "incomplete cache refresh must invalidate the whole snapshot and preserve errno"
)

failure_cleanup = " ".join(function_body(
    MISC, "nft_cache_refresh_failed(int error_code, const char *operation)"
).split())
assert "mnl_socket_close(nl)" in failure_cleanup
assert "nl = NULL" in failure_cleanup
assert "clear_nft_cache_views()" in failure_cleanup
assert "clear_nft_rule_list()" in failure_cleanup
assert "rule_list_validate = RULE_CACHE_INVALID" in failure_cleanup
assert "errno = saved_errno" in failure_cleanup
assert "miniupnpd_nft_refresh_error_code(error_code, EIO)" in failure_cleanup
assert "exit(EXIT_FAILURE)" not in refresh

for operation in ("rule allocation", "socket open", "socket bind",
                  "request send", "netlink dump", "missing NLMSG_DONE"):
    assert f'"{operation}"' in refresh
assert refresh.index("peer_cache_errno = miniupnpd_nft_refresh_error_code") < refresh.index(
    "redirect_cache_status = reflesh_nft_redirect_cache()"
)

callback = function_body(MISC, "table_cb(const struct nlmsghdr *nlh, void *data)")
assert "int callback_errno = 0;" in callback
assert "miniupnpd_nft_refresh_error_code(errno, ENOMEM)" in callback
assert "miniupnpd_nft_refresh_error_code(errno, EINVAL)" in callback
assert "errno = miniupnpd_nft_refresh_error_code(callback_errno, EIO);" in callback
assert "return -1;" in redirect
assert "return -1;" in peer
assert "return 0;" in redirect
assert "return 0;" in peer
for marker in (
    "test_cache_refresh_requires_both_views_to_succeed",
    "miniupnpd_nft_cache_refresh_ready(-1, 0) == 0",
    "miniupnpd_nft_cache_refresh_ready(0, -1) == 0",
    "test_interrupted_dump_retries_with_a_bounded_budget",
    "miniupnpd_nft_dump_should_retry(EINTR, 3, 3) == 0",
):
    assert marker in (BASE / "tests/nftnlrdr_cache_policy_test.c").read_text(), marker


# A failed entry-count guard must discard the partially built snapshot before
# returning. Checking cleanup in the function somewhere is insufficient: it
# must happen inside the overflow branch, before the error return.
for cache_name, cache_body in (
    ("redirect_cache", redirect),
    ("peer_cache", peer),
):
    overflow = cache_body.find("if (i >= ")
    assert overflow >= 0, f"{cache_name} overflow guard missing"
    failure = cache_body.find("return -1;", overflow)
    assert failure > overflow, f"{cache_name} overflow failure return missing"
    overflow_block = cache_body[overflow:failure]
    assert f"free({cache_name});" in overflow_block, (
        f"{cache_name} partial cache must be freed on overflow"
    )
    assert f"{cache_name} = NULL;" in overflow_block, (
        f"{cache_name} partial cache must be unpublished on overflow"
    )



# Public getters must not expose an incomplete snapshot as an empty mapping list.
for signature, failure, first_use in (
    ("get_peer_rule_by_index(int index,", "return -1;", "peer_cache == NULL"),
    ("get_redirect_rule_by_index(int index,", "return -1;", "redirect_cache == NULL"),
    ("get_nat_redirect_rule(const char * nat_chain_name, const char * ifname,", "return -1;", "LIST_FOREACH(p, &head, entry)"),
    ("get_portmappings_in_range(unsigned short startport, unsigned short endport,", "return NULL;", "capacity = 128"),
    ("list_redirect_rule(const char * ifname)", "return -1;", "LIST_FOREACH(p, &head, entry)"),
):
    body = " ".join(function_body(CONSUMERS, signature).split())
    refresh_at = body.index("reflesh_nft_cache(NFPROTO_IPV4)")
    valid_at = body.index("if (!nft_cache_is_valid())")
    use_at = body.index(first_use)
    assert refresh_at < valid_at < use_at, signature
    assert "if (errno == 0) errno = EIO;" in body, signature
    assert failure in body[valid_at:use_at], signature

range_body = " ".join(function_body(
    CONSUMERS, "get_portmappings_in_range(unsigned short startport, unsigned short endport,"
).split())
assert "*number = 0;" in range_body
assert "return NULL;" in range_body



# Mutation paths retain the cache-refresh failure across local cleanup/rollback.
timestamp_update = " ".join(function_body(
    CONSUMERS, "update_portmapping_desc_timestamp("
).split())
timestamp_failure = timestamp_update[timestamp_update.index("if (!nft_cache_is_valid())"):
                                     timestamp_update.index("LIST_FOREACH(p, &head, entry)")]
assert "saved_errno = errno ? errno : EIO;" in timestamp_failure
assert "free(timestamp_entry);" in timestamp_failure
assert "errno = saved_errno;" in timestamp_failure

port_update = " ".join(function_body(
    CONSUMERS, "update_portmapping(const char *ifname,"
).split())
port_failure = port_update[port_update.index("if (!nft_cache_is_valid())"):
                           port_update.index("LIST_FOREACH(p, &head, entry)")]
assert "saved_errno = errno ? errno : EIO;" in port_failure
assert "free(timestamp_entry);" in port_failure
assert "errno = saved_errno;" in port_failure

delete_mutations = " ".join(function_body(
    CONSUMERS, "delete_redirect_and_filter_rules_ex("
).split())
assert delete_mutations.count("if (!nft_cache_is_valid())") == 3
assert "if (errno == 0) errno = EIO;" in delete_mutations
assert "saved_errno = errno ? errno : EIO;" in delete_mutations

# Propagate an invalid firewall snapshot through the shared mapping wrappers.
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR (-4)" in REDIRECT_HEADER
single_info = " ".join(function_body(
    REDIRECT_WRAPPERS, "upnp_get_redirection_infos(unsigned short eport, const char * protocol,"
).split())
assert single_info.index("errno = 0;") < single_info.index("get_redirect_rule(")
assert "miniupnpd_redirect_query_is_backend_error(r, errno)" in single_info
assert "if (errno == 0) errno = EIO;" in single_info
assert "errno = ENOENT;" in single_info
assert "return UPNP_REDIRECTION_INFO_BACKEND_ERROR;" in single_info

indexed_info = " ".join(function_body(
    REDIRECT_WRAPPERS, "upnp_get_redirection_infos_by_index(int index,"
).split())
assert indexed_info.index("errno = 0;") < indexed_info.index("get_redirect_rule_by_index(")
assert "miniupnpd_redirect_query_is_backend_error(r, errno)" in indexed_info
assert "if (errno == 0) errno = EIO;" in indexed_info
assert "errno = ENOENT;" in indexed_info
assert "return UPNP_REDIRECTION_INFO_BACKEND_ERROR;" in indexed_info

# An interrupted NAT/peer scan must discard the partial expiry snapshot.
expiry = " ".join(function_body(
    REDIRECT_WRAPPERS, "get_upnp_rules_state_list(int max_rules_number_target)"
).split())
assert "snapshot_failed || allocation_failed" in expiry
assert expiry.index("snapshot_failed || allocation_failed") < expiry.index(
    "for(p = &list, tmp = list; tmp; tmp = *p)"
)
for lookup_name in ("get_redirect_rule_by_index", "get_peer_rule_by_index"):
    lookup_at = expiry.index(f"lookup_result = {lookup_name}(")
    failure_match = re.search(
        r"miniupnpd_redirect_query_is_backend_error\(\s*lookup_result,\s*errno\s*\)",
        expiry[lookup_at:],
    )
    assert failure_match is not None, (
        f"{lookup_name} must distinguish a backend error from an absent rule"
    )
    failure_at = lookup_at + failure_match.start()
    break_at = expiry.index("break;", failure_at)
    failure_block = expiry[failure_at:break_at]
    assert "snapshot_failed = 1;" in failure_block
    assert "saved_errno = errno ? errno : EIO;" in failure_block

count = " ".join(function_body(
    REDIRECT_WRAPPERS, "upnp_get_portmapping_number_of_entries()"
).split())
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in count

# SOAP distinguishes backend failure from absent mappings and rejects NULL
# range snapshots instead of claiming an empty range/list.
specific = " ".join(function_body(SOAP, "GetSpecificPortMappingEntry(").split())
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in specific
delete = " ".join(function_body(SOAP, "DeletePortMapping(").split())
delete_lookup = delete.index("r = upnp_get_redirection_infos(eport, protocol")
delete_call = delete.index("r = upnp_delete_redirection(eport, protocol)")
assert delete_lookup < delete_call
assert "r == -1 && errno == ENOENT" in delete
assert "if (errno == ENOENT)" in delete[delete_call:]
assert "errno != 0 && errno != ENOENT" not in delete[delete_call:]
range_delete = " ".join(function_body(SOAP, "DeletePortMappingRange(").split())
assert range_delete.index("port_list == NULL") < range_delete.index("if(number == 0)")
assert "SoapError(h, 501, \"ActionFailed\")" in range_delete
generic = " ".join(function_body(SOAP, "GetGenericPortMappingEntry(").split())
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in generic
listing = " ".join(function_body(SOAP, "GetListOfPortMappings(").split())
assert listing.index("port_list == NULL") < listing.index("for(i = 0;")
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in listing

print("MiniUPnP nftables cache allocation, sentinel and refresh status contract: PASS")
