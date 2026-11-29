## 2026-11-29 — Bound EINTR retries in the DHCP lease-file writer

- Parent main SHA: `be7ca299df8aa80c7bc3e96457bf3bd125eccf99`. The previous LPRng production-path correction is now verified at L2: exact-head LPRng run #46259126746 PASS on this SHA. It covers the active `Link_file_read()` bounded local-spool writer and unknown-length socket-read error handling.
- At last inspection, XY-C1 run #46259126735 and NVRAM transaction audit #46259126784 were still IN_PROGRESS on `be7ca299df8aa80c7bc3e96457bf3bd125eccf99`; neither result transfers to a later source SHA. No same-SHA Build/TRX/artifact L3 result is claimed.
- New independent P2 defect: `udhcp_lease_file_write_all()` retried `EINTR` with an unbounded `continue`, so a sustained signal-interruption storm could keep `udhcpd` stuck while persisting its lease file. The helper now caps consecutive retries at eight, resets the counter after any positive write, and preserves `EINTR` on exhaustion.
- Added deterministic GNU89 fault-injection cases: an interrupted-write storm must terminate on call nine and preserve the old lease file; a partial successful write must reset the retry budget so a second eight-interruption sequence can still complete. The source contract pins the bound and both scenarios.
- No local checkout/host execution was performed in this session. Exact-head DHCP lease-file atomic-write Actions and XY-C1 Build/TRX/artifact are required; no target or hardware result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development only on `main`.
- Startup protocol and handoff recovery completed once. Do not repeat completed audits.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Legacy PR #1 remains closed/unmerged.
- Active source slice: bounded `EINTR` retry in the DHCP lease-file atomic writer.

## Active task

1. Inspect this commit's exact-head `DHCP lease-file atomic-write validation` result first. Fix only the first causal failure.
2. Inspect exact same-SHA XY-C1 Build, TRX verification and artifact upload; L3 requires all three to pass on that source SHA.
3. Reconcile the prior LPRng PASS #46259126746 and the parent-SHA XY-C1/NVRAM runs against their own `head_sha`; do not infer a transfer to this commit.
4. Continue the next independent P1 stability/security defect from the repository-wide ledger; do not repeat closed LPRng parser, reaper, or DHCP lease-clock audits.

## Verification boundary

- LPRng active control-file writer/read-error integration: PASS on parent source SHA `be7ca299df8aa80c7bc3e96457bf3bd125eccf99` (run #46259126746).
- DHCP atomic-writer host regression and source contract: added here; no local execution claimed; exact-head Actions PENDING until observed.
- XY-C1 Build/TRX/artifact for this source SHA: PENDING until all three steps pass on the same SHA.
- L4: NOT VERIFIED; no physical DHCP/printer/router validation is claimed.

## Exact first action for the next GPT

Fetch live `main`, identify the exact push run for `udhcp-lease-file-atomic.yml` and inspect its GNU89 ASan/UBSan fault-injection and source-contract steps. Then inspect the matching XY-C1 Build/TRX/artifact steps. If either workflow remains pending, continue an independent whole-userland P1 task rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when the active task, validation, blocker or first action materially changes. Do not make docs-only commits for routine CI transitions.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
