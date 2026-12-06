# Session handoff — 2026-12-06 UTC

## Current repository state

- Live `main` at this checkpoint: `c688a25b2895ef018468e20a2b4ca79a9ff70b81`. This is a production-source change after the previously verified WAN/IPv6 firmware baseline `0c9c048...`: RStats now uses checked WISP classification and skips history mutation when classification is UNKNOWN. Exact RStats host validation passes; this combined firmware SHA is still building under XY-C1 #47597354052.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged.
- Development remains main-only. No force push, development branch, PR or backup mutation. Multi-file tasks are committed as one complete tree and one commit, then main is compare-and-swap updated using the expected parent SHA.
- There is no local repository checkout or target firmware toolchain in this execution environment. Host regressions and firmware build claims below are based only on exact-head GitHub Actions results.

## Completed prior task — tri-state WAN status and WAN LED retry

The WAN IPv4/AP-client/LED reliability slice is complete through exact XY-C1 Build, TRX verification and artifact upload on production source SHA `0c9c04834245c1a243f012d7c0e53eeed37a5132`.

- Production commit `989fad8452dde124751d49d9f3b3231e7a87992c` introduces checked WAN IPv4 address/gateway status. It prevents NVRAM/interface lookup errors from being collapsed into “no IP” in Internet detection and WAN LED state. Unknown WAN IP returns from the Internet probe before per-host state is modified.
- Production commit `fbc48580291b2996312ed47d24def1fb41e93e23` introduces checked AP-client association status around `SIOCGIWAP`, preserving negative errno failures rather than reporting disconnected. WISP status propagates AP-client query errors.
- Production commit `dc4f7c9b35942256fb685046fce6dc75a867de30` updates the AP-client wait loop to use the checked query and abort promptly on ioctl failure instead of converting it to a timeout.
- Production commit `0c9c04834245c1a243f012d7c0e53eeed37a5132` makes WAN LED reporting fail closed on unknown modem/WISP/gateway/IP state and retries the checked snapshot on later timer cycles. It fixes the first implementation’s stale-LED edge case: an UNKNOWN result could previously preserve the old LED indefinitely if link state did not change. The retry latch is cleared when a complete known snapshot returns, including known link-down.
- Test-contract follow-ups: `73cf0d6aa296b1807120e10225365ff2810a8d69` fixes USB modem identity assertions after the LED logic stopped guessing non-modem on an identity read failure; `915db104331a4ea90361f0dd6604ee0a1254589b` updates the WAN route contract for checked AP-client status; `71e8c033147f59fe4fe01d71adced7687c8a6063` updates the HTTPD-embedded contract to inspect the checked Ralink ioctl caller; `63a03a834d87c9f623dbd7fcfc7249636d5cb957` updates the USB modem LED contract to follow the new shared retry helper. These are test-only commits.
- The WAN IPv4 regression covers absent versus UNKNOWN address/gateway states and verifies that transient errors do not overwrite the WAN LED or per-host Internet result. The AP-client regression covers zero/nonzero peer MAC, errno mapping, invalid arguments and `INT_MIN`; source contracts verify error propagation through the WISP and wait paths.
- The checked WAN getter intentionally treats a missing NVRAM key as an empty value (the existing `rc_wan_nvram_copy_value()` contract), not as a backend error. Only checked-read failures remain UNKNOWN.


## Active task

Review and validate the RStats WISP history classification hardening on the current `main` SHA.

- Production commit `c688a25b2895ef018468e20a2b4ca79a9ff70b81` replaces the legacy Boolean `get_wan_wisp_active()` call in `rstats.c::iterate_netdev()` with `get_wan_wisp_active_status()`. A transient read or AP-client classification failure is now UNKNOWN, so the code skips WAN history mutation for that sample instead of recording it as WISP; speed-counter sampling still advances to avoid a large later catch-up delta.
- New `rstats_wisp_history_policy.h` maps negative query status to EIO, preserves positive errno statuses, accepts only 0/1 classification, and clears the eligibility output on every error. GNU89/ASan/UBSan tests cover active/inactive, EACCES, ENODEV, negative status, invalid Boolean and NULL output.
- Exact RStats host workflow #47597354074 passes all steps, including persistence/signal policy regression, cross-process lifecycle lock regression, and deferred-dispatch/storage/applet source contract.
- No additional production edit was made in this checkpoint; continue only if a distinct caller-backed issue is found.

## Verification boundary

- Current production-source SHA: `c688a25b2895ef018468e20a2b4ca79a9ff70b81`.
- Exact RStats workflow #47597354074: `completed/success`; all three substantive host steps PASS.
- Exact XY-C1 firmware run #47597354052 on `c688a25b2895ef018468e20a2b4ca79a9ff70b81`: firmware-input detector step #42 PASS; `Build XY-C1` step #43 IN_PROGRESS at last poll; TRX verification #44 and artifact upload #45 PENDING. Do not claim L3 for this combined source tree until Build, TRX and artifact all PASS.
- Other exact-`c688a25` Actions completed PASS: PID 1 notification queue #47597353995, AI handoff docs #47597354066, process inventory #47597354003, HTTPD security #47597354191, RStats #47597354074, AP/router checked-consumer #47597354019, workflow-size guard #47597354098, process lifecycle umbrella #47597354190, and NVRAM boundary audit #47597354030.
- Earlier XY-C1 #47596242904 completed SUCCESS on production SHA `0c9c048...`: Build #43, TRX #44 and artifact #45 PASS; artifact ID `15965281526`, 12,947,891 bytes, SHA-256 `3acfca13d1fc31008ce7fabf3b820a2d1a989a2dc66676840950a3d03719d63a`. This validates that prior WAN/IPv6 source baseline, not the newer RStats production change in `c688a25`.
- No device was flashed or tested. Physical hardware/router L4 is NOT VERIFIED.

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
- XY-C1 run #47596242904 completed SUCCESS on exact production SHA `0c9c04834245c1a243f012d7c0e53eeed37a5132`: firmware-input detection, Build XY-C1, TRX verification and artifact upload all PASS. Artifact `15965281526` is 12,947,891 bytes (SHA-256 `3acfca13d1fc31008ce7fabf3b820a2d1a989a2dc66676840950a3d03719d63a`). The same build ran IPv6 cleanup/sysctl/reload/publication regressions in steps #29–33; all PASS.
- ZeroTier lifecycle run #47595788098 completed SUCCESS on source `dc4f7c9b35942256fb685046fce6dc75a867de30`; its bounded lifecycle regression explicitly passed the post-snapshot executable-same-argv replacement case. This closes the recorded same-argv host regression at L2; live overlay and router hardware L4 remain unverified.
- Current RStats production follow-up `c688a25...` has exact host regression PASS but its own XY-C1 Build/TRX/artifact chain is pending as detailed above.
- No physical router validation was performed; hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then poll XY-C1 run #47597354052 for production SHA `c688a25b2895ef018468e20a2b4ca79a9ff70b81`; inspect final MIPS diagnostics and confirm TRX verification plus artifact upload. If any step fails, retrieve its job logs and repair the actual source defect with a focused regression and one atomic commit. While it remains pending, continue a separate source-backed P1 review: trace other live consumers of checked WISP classification and only replace Boolean wrappers where UNKNOWN could change persistent history or a mutating decision. Do not rewrite display-only compatibility callers or repeat completed bootstrap audits.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and checkpoint exact-head test/CI evidence before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information that must be reflected in the next handoff. If the task, CI boundary and first action remain accurate, do not create a no-op commit merely to rewrite the handoff.

## Cross-session execution mandate

Continue source repair, targeted regression tests, and Git data API writes that create all blobs, one tree, one commit: one atomic main commit per logical task, followed by a non-forced compare-and-swap update using the expected live parent SHA. Never create half-file commits, force-push, create branches/PRs, or touch the frozen backup. Keep all CI evidence attached to its exact `head_sha`.

Before context exhaustion, finish the current safe slice, commit it, inspect the exact-SHA Actions state, and leave the next GPT the concrete first task, production SHA, test results and CI boundary.
