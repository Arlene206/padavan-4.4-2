# Cross-session execution mandate

## Current repository state

- Latest code-bearing main baseline (no firmware-source or source-checker changes after it): `118a38aeba0f21ebd67972d0abc31a73f7e20899`. The production-source change is `90bebddb1fc6c493583f005caf0896e02d76e11a`; checker descendants `e086378`, `7d34685`, `bd992c5` and `118a38a` only update source-contract checks/workflow filters. Documentation-only descendants: `33481326c9f0a57a0d7136e665e43b73f597fd22` (handoff/dev log/roadmap), `7f0b3d673440fd39c0ffdc202c1f0caf122895a4` (validator-compatible heading), and `a3456c5c26e66d7e2b4d8ae478d73d43dd02cb1f` (records successful docs validation). AI handoff Actions #53234449226 on `7f0b3d6` and #53234764475 on `a3456c5` both PASS; no workflow-size Action was triggered because no workflow file changed. This final handoff-only update is also a documentation descendant of `a3456c5`; re-read the live ref before every write.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build complete blobs and one tree/commit per logical slice, then non-force update with `expected_sha`. No force-push or partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Exact Actions establish firmware L3; physical hardware L4 is NOT VERIFIED.

## Active task

### Firmware-update miscellaneous service shutdown

- Production commit `90bebddb1fc6c493583f005caf0896e02d76e11a` fixes a teardown race: watchdog callbacks can spawn a one-shot `ntpd -qt` process while watchdog termination is deferred. A single combined `kill_services(ntpd, detect_wan, watchdog, gpio_btn)` inventory could then report a changed process set and abort firmware update spuriously.
- `stop_misc()` now stops GPIO/watchdog first and waits for their complete lifecycle transaction. Only confirmed `SERVICE_LIFECYCLE_STOPPED` permits a fresh stop transaction for watchdog-owned ntpd plus detect_wan. If supervisor stop is not confirmed, ntpd is deliberately left alone (watchdog may still respawn it), while detect_wan and SkipDBv2 are still attempted. First-error/status preservation remains intact.
- Added pure policy `service_lifecycle_dependent_stop_allowed()` and GNU89 regression coverage for STOPPED versus FAILED/UNKNOWN/TIMEOUT/CHANGED and invalid values.
- Checker synchronization is complete: `e086378` updates watchdog/GPIO/HTTPD contracts; `7d34685` adds the policy header to GPIO checker and both workflow filters; `bd992c5` refreshes process/HTTPD source checks; `118a38a` corrects the three `RECORD_SERVICE_STOP` macro occurrences in the process checker.

### LAN DHCP IAPP restart retry

- Production commit `bb485b672e33aa95a5e75c4809f10a9ea0344602` adds a PID 1 incomplete-action marker after `iappd.sh restart` fails following a LAN DHCP lease commit. Unchanged RENEW retries; marker probe errors conservatively request retry; marker create/clear uses existing locked marker operations.
- GNU89 + ASan/UBSan policy compile and test passed. Exact callback #53230337758 and later production-tree callback #53230949179 PASS.

### DHCPv6 IA-PD withdrawal and natural expiry

- `b9340dee0ced861653c7456e5c8a528171ef425d` fixed accepted-Reply withdrawal: a confirmed clean address miss publishes the empty `lan_addr6` sentinel only inside checked native-DHCPv6 + automatic-LAN mode.
- `26a609201a11f354bef6295341c0a46e31c3e91a` completes natural valid-lifetime expiry: timer expiry queues a retryable LAN-only callback, preserves DHCPv6 DNS state, fences by interface/generation, retries prefix deletion/callback delivery, and cancels stale work after lease refresh.
- DHCPv6 IA retry #53228074854, XY-C1 #53228074826 and Process #53228075109 PASS on the relevant source/validation commits. The older follow-up note in `dev_log.md` has been corrected to reflect completion.

### WAN SYN-cookie and early TCP sysctl error handling

- `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf` changed WAN startup to use `nvram_get_checked()` + `rc_network_sysctl_parse_syncookies_status()`; malformed, signed, whitespace, out-of-domain, overflow and backend-error values fail closed before WAN side effects.
- Production commit `87a9c635b55405492d6da270ea9ea84e262ee325` fixed early boot TCP tweak error handling. `write_tcp_tweak()` captures raw write errno before diagnostics; `rc_tcp_tweaks_apply()` preserves the first failure after attempting later independent writes. GNU89 regressions cover first-ENOSPC preservation across later EIO and EIO fallback when errno is absent.
- `eec865fed1092bc94c05a6c681e0cd008809b7e3` added the new init/TCP policy/test inputs to both WAN-route workflow filters. Exact WAN route #53231096220 PASS.

## Verification boundary

- Production source SHA `90bebddb1fc6c493583f005caf0896e02d76e11a`:
  - XY-C1 #53233006623 completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS. Artifact #18439511323, `XY-C1-firmware-90bebddb1fc6c493583f005caf0896e02d76e11a`, 13,101,870 bytes.
  - Wireless DBDC #53233006688 completed SUCCESS on both boards. JCG-Q10Pro/MT7915 Build, binary/TRX verification and upload PASS; artifact #18438354905 (18,557,687 bytes). JCG-836PRO/MT7615 Build, binary/TRX verification and upload PASS; artifact #18439438127 (21,690,370 bytes).
  - These exact production-source Build/TRX/artifact runs establish firmware L3 for XY-C1 and both DBDC boards. They do not establish hardware L4.
- Latest checker-only main SHA `118a38aeba0f21ebd67972d0abc31a73f7e20899`:
  - Process inventory/lifecycle #53233879692 completed SUCCESS. Relevant steps: service lifecycle all-target preflight #17 PASS; watchdog signal notification #72 PASS; firmware-update notification status propagation #133 PASS.
  - HTTPD security #53233879707, Service lifecycle ESRCH race #53233879754 and LLTD lifecycle #53233879702 completed SUCCESS.
  - Earlier checker synchronization: watchdog #53233449900 PASS and GPIO #53233449840 PASS on `e086378`; GPIO #53233537196 PASS on `7d34685`; HTTPD #53233673138, AI handoff #53233673162 and workflow-size guard #53233673190 PASS on `bd992c5`.
- Initial source-SHA runs #53233006649 (Process), #53233006408 (watchdog), #53233006351 (GPIO) and #53233006569 (HTTPD) exposed stale source assertions after the stop-order change; the source itself was not the failing test. The assertion chains were updated atomically and corresponding exact-descendant checks now pass (#53233879692, #53233879707, #53233449900, #53233449840, #53233537196).
- Physical-router flash/behavior L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read the live `main` and confirm frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. The source/checker baseline remains `118a38a`; production source remains `90bebdd`. Docs validators #53234449226 (`7f0b3d6`) and #53234764475 (`a3456c5`) both PASS. Inspect the exact-head AI handoff Action for this final handoff-only descendant, then continue development.
2. Do not repeat the firmware stop_misc race, DHCPv6 withdrawal/expiry, IAPP retry, strict SYN-cookie parser or early TCP errno fixes; their source and relevant regressions/builds are complete.
3. Continue with a distinct, proven network/WAN/wireless or RC/PID 1 lifecycle defect. Trace the complete caller/state/error/rollback path before changing code; add focused GNU89 regression coverage and a source contract.
4. Keep each logical change atomic, update `main` using expected-SHA and force=false, and inspect Actions for the exact resulting SHA. PENDING never blocks independent work.
5. Never claim physical L4 without device evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant tests, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
