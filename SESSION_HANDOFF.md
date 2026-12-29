# Cross-session execution mandate

Continue autonomous development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent SHA for this checkpoint: `7b125f9492bdfd158e2d91b6583a25b40aba0a51`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Never force-push, create a development branch/PR, or modify the frozen backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 remains closed and unmerged; its CA trust-store correction is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- The secondary M2U source checker was corrected at `7b125f9492bdfd158e2d91b6583a25b40aba0a51`, but its exact Wireless run #52620838539 then exposed the next stale assertion: `test_guest_isolation_failure_preserves_errno();` at line 340. The real `wireless_radio_policy.c` test-suite invocation is `test_guest_isolation_failure_preserves_errno() ||`. This follow-up aligns that marker; no product C or regression-test logic changes.
- The same SHA #52620838539 passed all preceding workflow steps, including the inline guest/M2U source contract and AP/802.1X checks, then failed only in `scripts/check_wireless_radio_control_error.py` at that guest-isolation assertion.
- The AI handoff run #52620838501 on SHA 7b125f9 failed because a concurrent handoff rewrite accidentally omitted the required `## Verification boundary` heading. This commit restores a concise but complete boundary and exact next action.
- IPv6 caller-ordering fix is in product commit `427451dd978f811feeb4530c4e04b98cf59d290a`. It snapshots/publishes LAN IPv6 configuration before destructive global address flush; snapshot failure prevents the flush, while a successful snapshot still attempts LAN reload after a flush error. Callback regression tests ran GNU89/Werror/ASan/UBSan successfully, and exact IPv6 service-type run #52620670124 on checker-corrected SHA `debc7b940bda81ab3761264a52476971739e4d48` passed the full tests and source-order checker.
- Exact debc7b9 XY-C1 run #52620670132 failed at the additional `Verify LAN IPv6 NVRAM publication failures propagate` source checker, inline Python line 141. Build/TRX/L3 must not be claimed from that run; diagnose that checker against the actual call sites before any product conclusion.

## Verification boundary

- Exact SHA `7b125f9492bdfd158e2d91b6583a25b40aba0a51`: PASS — 802.1x #52620838538; HTTPD #52620838563; MiniUPnP network/lease #52620838552, options #52620838526, UDP #52620838536, NFQUEUE #52620838529, select #52620838512 and SSDP #52620838744. FAIL — Wireless #52620838539 at the stale guest-isolation test invocation marker; AI handoff #52620838501 because the handoff lacked the required Verification boundary section.
- Exact SHA `debc7b940bda81ab3761264a52476971739e4d48`: IPv6 service-type #52620670124 PASS; XY-C1 #52620670132 FAIL at the workflow's post-build source assertion, Python line 141. Other debc Actions are archived in run records; do not transfer results between SHAs.
- Firmware L3 remains verified only for older product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The later IPv6 product fix has no successful same-source XY-C1 Build/TRX/artifact evidence yet. Physical-router L4 is NOT VERIFIED.
- Prior completed IPv6 scopes are closed: WAN start/stop, DHCPv6 callback generation fencing, SIT rollback, and LAN6 snapshot/reset internals. The new IPv6 issue was specifically the destructive caller order.
- The frozen backup remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this guest-marker/handoff correction. Require Wireless radio state and AI handoff to PASS; inspect any exact-SHA failure from the first causal log line.
2. Diagnose XY-C1 run #52620670132 at inline Python line 141 in the workflow's LAN IPv6 publication contract. Determine whether the expected source assertion is stale or the production call graph is incorrect; do not weaken the checked propagation contract.
3. Continue another independent source fix only after preserving the IPv6 regression and current verification boundary. L3 needs same-source XY-C1 Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending.

## Required execution rules

- One logical source/test/checker slice, one complete Git tree, one atomic main commit.
- Modify source, add meaningful regression coverage, test, commit with non-forced expected-SHA update, then inspect Actions for that exact SHA.
- PENDING does not block independent work. Never fabricate tests, commits, builds, firmware artifacts, or hardware validation.
