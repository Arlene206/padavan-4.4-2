# Cross-session execution mandate

## Current repository state

- This update is based on `main` checkpoint `9e7b5038e1fb7968edfa6ee0762734603de69f68`; it is one atomic documentation child. Always re-read the live ref before the next source or docs write.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Use one complete Git tree and one commit per logical slice, then a non-forced update with `expected_sha`. No force-push or partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Full builds and artifacts must be established by exact-head Actions; physical L4 is not verified.

## Active task

### Verify the LAN DHCP IAPP restart retry and close remaining build gates

- Production commit `bb485b672e33aa95a5e75c4809f10a9ea0344602` adds a private marker in PID 1's incomplete-action directory after a failed `iappd.sh restart` following LAN DHCP lease commit. An unchanged later RENEW retries; probe errors conservatively retry; marker create/clear uses the existing locked operations.
- The policy regression compilation/execution completed under GNU89 + ASan/UBSan. The first WAN DHCP callback run #53229938505 failed only because the checker expected an assignment on one line while C wraps it across lines. Commit `9e7b5038e1fb7968edfa6ee0762734603de69f68` normalizes whitespace in that assertion; exact WAN DHCP callback #53230337758 now PASS.
- Remaining build gates: XY-C1 #53229938523 on `bb485b6` and XY-C1 #53230337699 on descendant `9e7b503`; both-board Wireless DBDC #53229938738. Inspect each Build, TRX and artifact step; do not infer L3 from a run that skips target build. Process lifecycle #53229938783 and NVRAM transaction audit #53229938547 have completed successfully.

### Recently completed adjacent source work

- DHCPv6 accepted-Reply IA-PD withdrawal fix `b9340de`; natural valid-lifetime expiry reconciliation completed in `26a609201a11f354bef6295341c0a46e31c3e91a`. Expiry queues a retryable LAN-only callback, preserves DHCPv6 DNS state, fences by interface/generation, retries prefix deletion/callback delivery and cancels stale work after successful lease refresh. DHCPv6 IA retry #53228074854 PASS and XY-C1 #53228074826 SUCCESS on `26a6092`.
- WAN SYN-cookie startup now uses `nvram_get_checked()` and `rc_network_sysctl_parse_syncookies_status()` in production commit `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf`, so malformed boolean selectors fail closed before WAN side effects instead of being coerced by truthiness. Existing GNU89 tests cover malformed, signed, whitespace, out-of-domain, overflow and backend-error values. Checker-only follow-ups: `e09cfd`, `03d36d6`, `43a31a9`, `5c707a1`, `b526cd2`.
- WAN DHCP callback #53229811709 and WAN route #53229811703 PASS on validation descendant `b526cd2`. The direct XY-C1 run on `3dfee` stopped at a stale source-checker marker before Build; use the current descendant production run(s) to close L3.

## Verification boundary

- Current checker/docs checkpoint before this update: `9e7b5038e1fb7968edfa6ee0762734603de69f68).
- Exact WAN DHCP callback #53230337758 PASS after the whitespace-normalized checker assertion. WAN route #53229938578 PASS on IAPP production checkpoint `bb485b6`; HTTPD #53229938604 and Firewall Startup #53229938545 PASS there.
- AI handoff check #53230337730 FAILED because the previous shortened handoff omitted the required mandatory-checkpoint section and canonical headings. This update restores the contract; the new exact-head documentation check must be polled.
- XY-C1 #53229938523 and #53230337699, DBDC #53229938738 were IN_PROGRESS at last poll. Process lifecycle #53229938783 and NVRAM transaction audit #53229938547 are PASS.
- The XY-C1 run on checker-only SHA `b526cd2` skipped target Build/TRX/artifact and is not L3 evidence. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Read live `main` and confirm the frozen backup still equals `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Poll AI handoff documentation check on this commit; diagnose any failed assertion from its log, and ensure the exact mandatory-checkpoint contract remains.
3. Poll XY-C1 #53229938523 and #53230337699 and both-board DBDC #53229938738 through terminal Build/TRX/artifact status. Prefer the run that actually builds the current production tree.
4. Do not repeat the DHCPv6 IA-PD expiry or SYN-cookie fixes. Once IAPP/build gates are closed, continue a separate P1 network/wireless/router-state or RC/PID 1 service-lifecycle defect with direct source evidence.
5. Keep source changes small and atomic; use the current expected SHA and never force-push.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant test outcomes, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
