# Cross-session execution mandate

Continue autonomous development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent SHA for this checkpoint: `7b125f9492bdfd158e2d91b6583a25b40aba0a51`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Never force-push, create a development branch/PR, or modify the frozen backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 remains closed and unmerged; its CA trust-store correction is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Latest live main before this downstream-checker update: `1efab18b1a7653d3b5c9deb150de0db216fe81f3`.
- Wireless invocation checker fix is on main at `1efab18b1a7653d3b5c9deb150de0db216fe81f3`: M2U and guest-isolation contracts now match the actual `() ||` test-suite invocations; the required handoff verification-boundary heading is restored. Exact Actions are running (Wireless #52621209990 and AI handoff #52621209574 were IN_PROGRESS at last check).
- IPv6 production fix is on main at `427451dd978f811feeb4530c4e04b98cf59d290a`; its policy regression passes GNU89/Werror/ASan/UBSan and IPv6 integration checker passes on exact descendant `debc7b940bda81ab3761264a52476971739e4d48` (#52620670124 PASS).
- Two downstream source contracts were stale on 427451d: XY-C1 #52620359278 asserted the former direct `reset_lan6_vars()`/success-gate sequence; WAN route #52620359353 expected direct `operation_status = clear_all_addr6();`. This commit updates both to verify the snapshot-before-flush helper callback order, reload after reset success, and no reload gate on clear success. Verify both workflows against the new exact main SHA.
- Firmware L3 remains verified only on `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The IPv6 source commit still needs its own XY-C1 Build/TRX/artifact before L3 is established. Physical-router L4 NOT VERIFIED.
- Previously reviewed IPv6 subscopes: WAN start/stop, DHCPv6 callback generation fencing, SIT rollback, LAN6 helper/snapshot/reset internals. This task fixes their destructive caller sequencing.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. PR #1 remains closed/unmerged; CA trust-store change is on main.

## Verification boundary

- Exact SHA `7b125f9492bdfd158e2d91b6583a25b40aba0a51`: PASS — 802.1x #52620838538; HTTPD #52620838563; MiniUPnP network/lease #52620838552, options #52620838526, UDP #52620838536, NFQUEUE #52620838529, select #52620838512 and SSDP #52620838744. FAIL — Wireless #52620838539 at the stale guest-isolation test invocation marker; AI handoff #52620838501 because the handoff lacked the required Verification boundary section.
- Exact SHA `debc7b940bda81ab3761264a52476971739e4d48`: IPv6 service-type #52620670124 PASS; XY-C1 #52620670132 FAIL at the workflow's post-build source assertion, Python line 141. Other debc Actions are archived in run records; do not transfer results between SHAs.
- Firmware L3 remains verified only for older product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The later IPv6 product fix has no successful same-source XY-C1 Build/TRX/artifact evidence yet. Physical-router L4 is NOT VERIFIED.
- Prior completed IPv6 scopes are closed: WAN start/stop, DHCPv6 callback generation fencing, SIT rollback, and LAN6 snapshot/reset internals. The new IPv6 issue was specifically the destructive caller order.
- The frozen backup remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unc## Exact first action for the next GPT

1. Check exact-head XY-C1 firmware and WAN route Actions for the latest main SHA. Their source contracts must verify the snapshot/flush helper sequence; continue XY-C1 through Build, TRX verification and artifact upload.
2. Check ongoing Wireless #52621209990 and AI handoff #52621209574 for `1efab18`; confirm both short-circuit invocation assertions pass and the restored verification-boundary section is accepted.
3. Only claim firmware L3 when XY-C1 Build/TRX/artifact passes on the exact current product SHA. Until then L3 applies only to `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`; physical-router L4 remains NOT VERIFIED.

RIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending.

## Required execution rules

- One logical source/test/checker slice, one complete Git tree, one atomic main commit.
- Modify source, add meaningful regression coverage, test, commit with non-forced expected-SHA update, then inspect Actions for that exact SHA.
- PENDING does not block independent work. Never fabricate tests, commits, builds, firmware artifacts, or hardware validation.
