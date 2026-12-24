#!/usr/bin/env python3
"""Guard legacy libiptc redirect errno and PCP PEER lifecycle semantics."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptcrdr.c").read_text()
PCP = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/miniupnpd-config-stability.yml").read_text()


def body(signature, last=False):
    position = SOURCE.rindex(signature) if last else SOURCE.index(signature)
    start = SOURCE.index("{", position)
    depth = 0
    for end in range(start, len(SOURCE)):
        if SOURCE[end] == "{":
            depth += 1
        elif SOURCE[end] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[position:end + 1]
    raise AssertionError("unterminated " + signature)


update_helper = body("update_rule_and_commit(")
assert "int saved_errno = 0;" in update_helper
update_init = update_helper.index("iptc_init(table)")
update_init_save = update_helper.index("saved_errno = errno ? errno : EIO;", update_init)
update_init_log = update_helper.index("syslog(", update_init_save)
update_init_restore = update_helper.index("errno = saved_errno;", update_init_log)
update_replace = update_helper.index("iptc_replace_entry(", update_init)
update_replace_save = update_helper.index("saved_errno = errno ? errno : EIO;", update_replace)
update_replace_log = update_helper.index("syslog(", update_replace_save)
update_commit = update_helper.index("iptc_commit(", update_replace)
update_commit_save = update_helper.index("saved_errno = errno ? errno : EIO;", update_commit)
update_commit_log = update_helper.index("syslog(", update_commit_save)
update_free = update_helper.index("iptc_free(")
update_final_restore = update_helper.index("errno = saved_errno;", update_free)
assert update_init < update_init_save < update_init_log < update_init_restore
assert update_replace < update_replace_save < update_replace_log < update_free
assert update_commit < update_commit_save < update_commit_log < update_free
assert update_free < update_final_restore
append_helper = body("iptc_init_verify_and_append(")
assert append_helper.index("errno = 0;") < append_helper.index("iptc_init(table)")
for operation, fallback in (
    ("iptc_init(table)", "EIO"),
    ("iptc_is_chain(miniupnpd_chain, h)", "ENOENT"),
    ("iptc_append_entry(miniupnpd_chain, e,", "EIO"),
    ("iptc_commit(h)", "EIO"),
):
    op_at = append_helper.index(operation)
    failure_at = append_helper.index("saved_errno = errno ? errno : " + fallback, op_at)
    log_at = append_helper.index("syslog(", failure_at)
    restore_at = append_helper.index("miniupnpd_restore_errno_on_failure(-1, saved_errno)", failure_at)
    assert failure_at < log_at < restore_at

assert "\nstatic int\nstatic int\niptc_init_verify_and_append(" not in SOURCE
assert "\nstatic int\niptc_init_verify_and_append(" in SOURCE

# The shared NAT redirect getter normalizes errno directly. The indexed
# getter below snapshots backend failures in lookup_errno so logging and
# iptc_free() cannot overwrite them; its distinct contract is checked below.
content = body("get_nat_redirect_rule(", True)
assert content.index("errno = 0;") < content.index('iptc_init("nat")')
assert "errno == 0" in content and "errno = EIO;" in content
assert "errno = ENOENT;" in content
assert content.index("errno = ENOENT;") < content.rindex("return r;")

indexed_getter = body("get_redirect_rule_by_index(")
assert "int lookup_errno = 0;" in indexed_getter
indexed_init = indexed_getter.index('iptc_init("nat")')
indexed_init_capture = indexed_getter.index("lookup_errno = errno ? errno : EIO;", indexed_init)
indexed_init_log = indexed_getter.index("syslog(", indexed_init_capture)
indexed_init_restore = indexed_getter.index("errno = lookup_errno;", indexed_init_log)
assert indexed_init < indexed_init_capture < indexed_init_log < indexed_init_restore

indexed_chain = indexed_getter.index("iptc_is_chain(", indexed_init)
indexed_chain_capture = indexed_getter.index("lookup_errno = errno ? errno : ENOENT;", indexed_chain)
indexed_first = indexed_getter.index("iptc_first_rule(", indexed_chain)
indexed_first_reset = indexed_getter.rfind("errno = 0;", indexed_chain, indexed_first)
assert indexed_chain < indexed_chain_capture < indexed_first
assert indexed_first_reset > indexed_chain

indexed_next = indexed_getter.index("iptc_next_rule(", indexed_first)
indexed_next_reset = indexed_getter.rfind("errno = 0;", indexed_first, indexed_next)
assert indexed_next_reset > indexed_first
indexed_walk_capture = indexed_getter.rindex("lookup_errno = errno ? errno : ENOENT;", indexed_next)
indexed_free = indexed_getter.index("iptc_free(", indexed_walk_capture)
indexed_restore = indexed_getter.index("errno = lookup_errno ? lookup_errno : ENOENT;", indexed_free)
assert indexed_walk_capture < indexed_free < indexed_restore
assert indexed_restore < indexed_getter.rindex("return r;")

# The indexed peer reader is referenced by startup cleanup before its
# definition; select the declaration rather than the first call.
peer_getter = body("get_peer_rule_by_index(", last=True)
assert "errno = 0;" in peer_getter
assert peer_getter.index("errno = 0;") < peer_getter.index('iptc_init("nat")')
assert "lookup_errno = errno ? errno : EIO;" in peer_getter
assert "lookup_errno = errno ? errno : ENOENT;" in peer_getter
assert "if (result < 0)" in peer_getter
assert "errno = lookup_errno ? lookup_errno : ENOENT;" in peer_getter
peer_increment = peer_getter.index("peer_index++;")
peer_next_reset = peer_getter.index("errno = 0;", peer_increment)
peer_next_call = peer_getter.index("iptc_next_rule(", peer_next_reset)
assert peer_increment < peer_next_reset < peer_next_call
assert peer_getter.index("lookup_errno = errno ? errno : ENOENT;", peer_next_call) < peer_getter.index("iptc_free(")
peer_free = peer_getter.index("iptc_free(")
peer_restore = peer_getter.index("errno = lookup_errno ? lookup_errno : ENOENT;", peer_free)
assert peer_free < peer_restore < peer_getter.index("return result;")
assert "if (r < 0)" not in peer_getter


# PCP PEER cannot delete or shorten an outbound mapping. The old PEER
# delete routine was removed; the validator now rejects lifetime zero before
# any mapping lookup or mutation.
assert "static void DeletePCPPeer(" not in PCP
assert "DeletePCPPeer(" not in PCP
peer_validator = PCP[PCP.index("static int ValidatePCPMsg("):]
assert "pcp_msg_info->opcode == PCP_OPCODE_PEER" in peer_validator
assert "pcp_msg_info->lifetime == 0" in peer_validator
assert "PCP_ERR_MALFORMED_REQUEST" in peer_validator
assert "zero lifetime cannot delete or shorten a mapping" in peer_validator

peer_runner = (ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py").read_text()
assert "test_peer_zero_lifetime_is_rejected_without_mapping_checks();" in peer_runner
assert "scripts/test_miniupnpd_pcp_peer_endpoint.py" in WORKFLOW
assert "scripts/check_miniupnpd_iptables_errno.py" in WORKFLOW
print("legacy libiptc redirect errno and PCP PEER no-delete contracts: PASS")
