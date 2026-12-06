# Session handoff — 2026-12-06 UTC

## Current repository state

- Live source parent for this checkpoint: `0c9c04834245c1a243f012d7c0e53eeed37a5132`. The current `main` head before this documentation-only commit is `63a03a834d87c9f623dbd7fcfc7249636d5cb957`; that follow-up only updates a stale USB modem workflow assertion and does not change production sources.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged.
- Development remains main-only. No force push, development branch, PR or backup mutation. Multi-file tasks are committed as one complete tree and one commit, then main is compare-and-swap updated using the expected parent SHA.
- There is no local repository checkout or target firmware toolchain in this execution environment. Host regressions and firmware build claims below are based only on exact-head GitHub Actions results.

## Active task

Validate the new tri-state WAN IPv4/AP-client reporting and recovery-safe WAN LED retry path in the XY-C1 firmware build.

- Production commit `989fad8452dde124751d49d9f3b3231e7a87992c` introduces checked WAN IPv4 address/gateway status. It prevents NVRAM/interface lookup errors from being collapsed into “no IP” in Internet detection and WAN LED state. Unknown WAN IP returns from the Internet probe before per-host state is modified.
- Production commit `fbc48580291b2996312ed47d24def1fb41e93e23` introduces checked AP-client association status around `SIOCGIWAP`, preserving negative errno failures rather than reporting disconnected. WISP status propagates AP-client query errors.
- Production commit `dc4f7c9b35942256fb685046fce6dc75a867de30` updates the AP-client wait loop to use the checked query and abort promptly on ioctl failure instead of converting it to a timeout.
- Production commit `0c9c04834245c1a243f012d7c0e53eeed37a5132` makes WAN LED reporting fail closed on unknown modem/WISP/gateway/IP state and retries the checked snapshot on later timer cycles. It fixes the first implementation’s stale-LED edge case: an UNKNOWN result could previously preserve the old LED indefinitely if link state did not change. The retry latch is cleared when a complete known snapshot returns, including known link-down.
- Test-contract follow-ups: `73cf0d6aa296b1807120e10225365ff2810a8d69` fixes USB modem identity assertions after the LED logic stopped guessing non-modem on an identity read failure; `915db104331a4ea90361f0dd6604ee0a1254589b` updates the WAN route contract for checked AP-client status; `71e8c033147f59fe4fe01d71adced7687c8a6063` updates the HTTPD-embedded contract to inspect the checked Ralink ioctl caller; `63a03a834d87c9f623dbd7fcfc7249636d5cb957` updates the USB modem LED contract to follow the new shared retry helper. These are test-only commits.
- The WAN IPv4 regression covers absent versus UNKNOWN address/gateway states and verifies that transient errors do not overwrite the WAN LED or per-host Internet result. The AP-client regression covers zero/nonzero peer MAC, errno mapping, invalid arguments and `INT_MIN`; source contracts verify error propagation through the WISP and wait paths.
- The checked WAN getter intentionally treats a missing NVRAM key as an empty value (the existing `rc_wan_nvram_copy_value()` contract), not as a backend error. Only checked-read failures remain UNKNOWN.

## Verification boundary

- Host policy executables and source-contract Actions listed above passed on their exact SHAs. The production snapshot still awaiting full firmware evidence is `0c9c04834245c1a243f012d7c0e53eeed37a5132`; the test-only workflow follow-up is `63a03a834d87c9f623dbd7fcfc7249636d5cb957`.
- XY-C1 run #47596242904 remains IN_PROGRESS: latest observation is the MIPS `Build XY-C1` step; TRX verification and artifact upload remain pending. Treat firmware build and L3 validation as NOT VERIFIED until the run completes successfully.
- No device was flashed or tested. Hardware L4 is NOT VERIFIED.

## This session’s commit sequence

- `989fad8452dde124751d49d9f3b3231e7a87992c` — `fix(rc): preserve unknown WAN IPv4 connectivity state`; 9 files, including policy/header/source changes, regression test, checker, workflow and XY-C1 path filter.
- `fbc48580291b2996312ed47d24def1fb41e93e23` — `fix(wifi): preserve AP-client association query errors`; 8 files, including checked Ralink API, WISP propagation, policy tests and CI.
- `73cf0d6aa296b1807120e10225365ff2810a8d69` — USB modem identity workflow assertion update (test only).
- `dc4f7c9b35942256fb685046fce6dc75a867de30` — checked AP-client wait propagation (3 files).
- `915db104331a4ea90361f0dd6604ee0a1254589b` — WAN route source-contract update (test only).
- `71e8c033147f59fe4fe01d71adced7687c8a6063` — HTTPD-embedded Ralink ioctl source-contract update (test only).
- `0c9c04834245c1a243f012d7c0e53eeed37a5132` — WAN LED retry/recovery correction (2 files).
- `63a03a834d87c9f623dbd7fcfc7249636d5cb957` — USB modem workflow contract updated to inspect the extracted retry helper (test only).

## Exact-SHA validation

- SHA `989fad8452dde124751d49d9f3b3231e7a87992c`: WAN IPv4 #47595246194 PASS; detect-internet #47595246038 PASS; detect-link #47595245995 PASS. The USB modem identity run on this intermediate SHA failed because it still asserted the old non-modem fallback; the source was intentionally fail-closed and the contract was corrected in `73cf0d6...`.
- SHA `dc4f7c9b35942256fb685046fce6dc75a867de30`: AP-client status #47595788123 PASS. WAN route and HTTPD runs exposed stale source assertions, corrected in `915db104...` and `71e8c033...`.
- SHA `915db104331a4ea90361f0dd6604ee0a1254589b`: WAN route #47595864122 PASS.
- SHA `0c9c04834245c1a243f012d7c0e53eeed37a5132`: detect-link #47596242915 PASS; WAN IPv4 #47596242871 PASS; AP/router checked-consumer #47596242860 PASS; process lifecycle inventory #47596242922 PASS; HTTPD #47596242859 PASS; USB storage #47596242870 PASS; NVRAM audit #47596242889 PASS; process inventory/lifecycle #47596242981 PASS. USB modem identity #47596242954 FAILED only in its embedded source-contract check because it expected modem identity lookup inline in `dl_handle_link_wan()`; that check was stale after refactoring to `dl_refresh_nonwisp_wan_led()`.
- The stale USB modem assertion was repaired in `63a03a834d87c9f623dbd7fcfc7249636d5cb957`. Exact-head checks on that follow-up all PASS: USB modem identity #47596582267, workflow-size guard #47596582288, AI handoff docs #47596582264, HTTPD #47596582297. No production C file changed in this follow-up.
- XY-C1 production build run #47596242904 is still IN_PROGRESS on exact production SHA `0c9c048...`. Latest observed steps: host regressions passed; `Build XY-C1` is in progress; TRX output verification and artifact upload are pending. Its build log had reached MIPS dependency compilation (libiconv) without a reported failure at the last log read. Do not claim firmware-build/TRX/artifact PASS or L3 evidence until this exact run completes those steps successfully.
- No physical router validation was performed; hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then poll XY-C1 run #47596242904 for production SHA `0c9c04834245c1a243f012d7c0e53eeed37a5132`. Inspect the final MIPS build diagnostics, confirm TRX verification and artifact upload. If it fails, retrieve the failing job logs, fix the actual production issue in a separate atomic source/test commit, and rerun the relevant checks. In parallel, continue an independent high-value source repair; do not idle waiting on Actions and do not repeat this session’s completed repository bootstrap/audits.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and checkpoint exact-head test/CI evidence before ending. This checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information that must be reflected in the next handoff. If the task, CI boundary and first action remain accurate, do not create a no-op commit merely to rewrite the handoff.

## Cross-session execution mandate

Continue source repair, targeted regression tests, and Git data API writes that create all blobs, one tree, one commit: one atomic main commit per logical task, followed by a non-forced compare-and-swap update using the expected live parent SHA. Never create half-file commits, force-push, create branches/PRs, or touch the frozen backup. Keep all CI evidence attached to its exact `head_sha`.

Before context exhaustion, finish the current safe slice, commit it, inspect the exact-SHA Actions state, and leave the next GPT the concrete first task, production SHA, test results and CI boundary.
