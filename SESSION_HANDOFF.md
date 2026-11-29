# Session handoff — 2026-11-30

## Repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Parent main SHA before this DHCPv6 packet-info slice: `ddd4eff1d77ae44e74addf2e608e6c92c21ccb72`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to, or delete it.
- No local repository checkout is mounted. Only the extracted self-contained DHCPv6 packet-info fixture was compiled locally; no whole-tree or firmware build is claimed.
- Legacy PR #1 is closed and unmerged. Its old 17-commit / 13-file delta must be reviewed file-by-file against current main before any candidate is ported; do not blindly import it.

## Latest production work and CI boundary

- `61da802fb94bd932fe3e658305dcf6887aa716f2`: DHCPv6 startup now fails before PID publication and exchange if `SO_BINDTODEVICE` cannot bind the UDP socket to the configured WAN.
- `680ab902ccded4df34b9a30b045497175a91d9fb`: DHCPv4 T1 unicast renewals and DHCPRELEASE use a new interface-bound UDP sender; the generic kernel sender remains unbound for relaying to remote DHCP servers. GNU89/Werror ASan/UBSan unit policy passed, but the exact-head `udhcpc-script-status` run #46293996417 failed its Python checker because the new `packet.c` and `udhcp_socket_policy.h` paths were missing from the workflow's pull-request filter.
- `ddd4eff1d77ae44e74addf2e608e6c92c21ccb72` fixes that filter parity. Its exact-SHA MiniUPnP #46294140204, udhcpc source/test #46294140277 and AI handoff #46294140199 runs were IN_PROGRESS at last poll; do not treat them as PASS yet.
- On earlier parent `61da802f`, DHCPv6 IA #46292710177, DHCPv6 script retry #46292710128, process inventory #46292710069, AI docs #46292710167, MiniUPnP #46292709935, NVRAM #46292709994, WAN DHCP callback #46292710011 and USB hotplug #46292710055 were PASS. XY-C1 run #46292710042 had Build in progress with TRX/artifact still pending. These historical results do not verify newer SHAs.
- Exact-SHA status must be checked independently for every commit. Do not claim L3 without that SHA's Build XY-C1, TRX verification and artifact upload; no hardware L4 has been run.

## Active slice: required DHCPv6 packet-info

`dhcp6c_socket.c:sock6_init()` called generic `socket_want_pktinfo()`, which deliberately ignores `setsockopt()` failures. DHCPv6 `client6_recv()` requires `IPV6_PKTINFO` ancillary data to populate `sin6_scope_id` and rejects packets without the expected interface index. Failure to enable the ancillary data could therefore let the daemon run while discarding valid Replies.

This atomic slice:
- Adds a DHCPv6-only checked policy that tries modern `IPV6_RECVPKTINFO`, then supported legacy `IPV6_2292PKTINFO`, and aborts startup if neither works.
- Adds a seven-case GNU89/Werror ASan/UBSan fault-injection fixture.
- Extends `scripts/check_dhcp6c_ia_publication.py`, the DHCPv6 IA workflow push/PR filters, and XY-C1 firmware header triggers.
- Updates this handoff, `dev_log.md`, and the LAN DHCP roadmap row together.

## Exact first action after the slice commit

1. Fetch the new main SHA and exact push Actions/check-runs.
2. Require DHCPv6 IA publication / delegated-prefix workflow, AI handoff documentation and all triggered focused regressions to PASS on that exact SHA.
3. Verify Build XY-C1, TRX and artifact on that same SHA before claiming L3. Pending does not block independent review.
4. Fix any exact-SHA failure before recording success.
5. Continue review of DHCPv4 server/relay send paths in `dhcpd.c`, `dhcprelay.c`, `packet.c` and `socket.c`; preserve unbound relay routing where the destination legitimately belongs to another interface. Implement only a separately evidenced defect.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch its HEAD and tree before each write; create complete blobs/tree/one commit, then non-forced `update_ref` with exact `expected_sha`. If HEAD moves, stop and reconcile against the new diff.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend, or partial multi-file commits.
- Never wait idly on pending Actions; continue independent work and report tests/CI/firmware/hardware levels separately.
- Keep the frozen backup untouched. Keep handoff succinct and update it only when active task, first action, validation boundary or blocker changes materially.

