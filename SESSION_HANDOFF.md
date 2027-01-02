# Cross-session execution mandate

## Current repository state

- Product-source checkpoint: `d8a19777f83fae0374c4ca23e52dbd40bfcc5a00`; the docs checkpoint itself is commit `36bdffd018bf769dadf5ddb5900e9a1d22291c96`. Re-fetch live `main` before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must not be modified. Historical refs and PR #1 remain untouched.
- Main-only development. Build each logical slice as complete blobs + one tree + one commit; update `main` non-force with `expected_sha`. Never create partial per-file commits or force-push.
- Latest product-source slice is based on `f3eebe6eb15f908dcba0f5ee63247f379ca48c67`; commits `30eee621`, `db29f59a`, `49a79b0c`, `74d73581`, and `d8a19777` after it only changed workflow/checker files.
- No local full firmware toolchain or physical router is available in this session. Physical hardware L4 is NOT VERIFIED.

## Active task

### Watchdog radio/guest schedule generation consistency (P1 network/wireless)

- Fixed a real race: watchdog radio scheduling and guest-AP scheduling previously used separate NVRAM transactions. A concurrent WebUI update could let the watchdog combine a radio schedule from one generation with guest settings from another.
- Added `wireless_watchdog_schedule_snapshot_status()` in `trunk/user/rc/src/net_wifi.c`, declared in `rc.h`; it samples local time once, reads radio and conditionally-needed guest settings under one NVRAM transaction, and resolves independent radio/guest status outputs.
- Both `watchdog_wireless_band_timecheck()` and `watchdog_update_wireless_cache()` now consume the combined snapshot. Transaction-close failures invalidate requested consumers; an earlier read failure retains precedence; a guest-only failure does not suppress an otherwise valid radio transition.
- Added `wireless_watchdog_schedule_snapshot_resolve()` and GNU89 policy cases for success, disabled/OFF short-circuiting, radio and guest read failures, transaction-close failures, first-error precedence and invalid output.
- Source commit `f3eebe6eb15f908dcba0f5ee63247f379ca48c67`; checker/contract follow-ups: `30eee621a70e52f8f936ec94b39f083065b8262e`, `db29f59a9fb48f9c4d5bc15853ca1e15564c73db`, `49a79b0cd9157a2dd58607e7b83297fdfda2eb63`, `74d735812815e1f4345d10cb7af85ded780808c8`, `d8a19777f83fae0374c4ca23e52dbd40bfcc5a00`.
- The earlier Firewall VTS per-entry snapshot is already complete: immutable indexed rows are read once and shared by IPv4 NAT/filter generation; selector/count are revalidated in the row transaction. Exact Firewall Startup Stability #53254841645 on source `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` passed, including the VTS per-entry GNU89 regression and translation-port regression. Do not reopen this closed item without new evidence.

## Verification boundary

- `NVRAM transaction boundary audit` #53256255851 on exact source SHA `f3eebe6eb15f908dcba0f5ee63247f379ca48c67`: SUCCESS.
- `Firewall Startup Stability Regression` #53256255460 on the same exact source SHA: SUCCESS.
- `Wireless radio state regression` #53256329001 on workflow/checker descendant `30eee621a70e52f8f936ec94b39f083065b8262e`: SUCCESS; wireless host policy/source checks passed. The separate XY-C1 workflow #53256329041 on that checker-only descendant explicitly SKIPPED Build XY-C1, TRX verification and artifact upload; it is host-only evidence, not L3.
- `watchdog signal lifecycle stability regression` #53256783237 and `HTTPD Authentication and Security Regression` #53256783223 on exact current head `d8a19777f83fae0374c4ca23e52dbd40bfcc5a00`: SUCCESS.
- Direct firmware gates on product source SHA `f3eebe6eb15f908dcba0f5ee63247f379ca48c67` were still IN_PROGRESS at the latest inspection: XY-C1 #53256255910 (Build XY-C1) and Wireless DBDC #53256255865 (both JCG-836PRO/MT7615_DBDC and JCG-Q10Pro/MT7915_DBDC builds). Recheck their jobs, TRX verification and artifact-upload steps before drawing an L3 conclusion.
- No firmware L3 claim is made while those direct source gates are pending. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Re-query XY-C1 run #53256255910 and DBDC run #53256255865, both tied to product source SHA `f3eebe6eb15f908dcba0f5ee63247f379ca48c67`. Inspect every job and, on failure, the first causal log; do not treat host-only run #53256329041 as firmware evidence.
2. If either exact source run remains PENDING, continue an independent P1 network/wireless slice rather than waiting. The next concrete review target is the remaining multi-key WAN startup/runtime decisions in `trunk/user/rc/src/net_wan.c` downstream of the checked WAN IPv4 startup snapshot; verify selectors and dependent values are not re-read across separate NVRAM generations. Implement only a reproducible mismatch, with GNU89 regression and source-contract coverage.
3. For any new slice, preserve first-error/close semantics, update the matching workflow push/PR filters, and use one complete tree + commit with non-force `expected_sha`; then inspect Actions attached to that exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect live `main`, the frozen backup and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Continuous execution mandate

- Continue across conversations as one developer; recover once, then execute.
- One logical source slice, one atomic main commit; tests precede commit and exact-SHA Actions follow it.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, finish the safe current slice and record exact main SHA, tests, CI state and the next first action.
- Preserve safety, architecture, compatibility, GNU89 constraints and required tests. Do not invent tests, commits, builds, artifacts or hardware results.
- Do not ask the user what to do next.


## Earlier active work (completed; retained as continuity context)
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

- Exact latest-main SHA `81e340439c3fd83cead53c7dacb90552ece8729c`:
  - WAN DHCP callback state stability #53240597264 — completed SUCCESS. This includes the WAN interface checker, DHCP interface rollback policy, and IPTV DHCPv4/ZeroConf deconfig errno regression steps.
  - HTTPD Authentication and Security #53240597277 — completed SUCCESS.
- C-bearing source SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c`:
  - Most focused push checks completed SUCCESS, including Process lifecycle inventory #53240202609 and NVRAM transaction boundary audit #53240202789.
  - WAN DHCP callback #53240202390 failed because the checker was still anchoring a callback helper prototype; the fix is in descendant checker SHA `81e3404...`, and exact latest WAN callback #53240597264 now passes.
  - XY-C1 Firmware Validation #53240202669 completed SUCCESS on exact source SHA `b2a7354...`: `Build XY-C1`, `Verify TRX output`, and artifact upload all passed. Artifact #18443325347 (`XY-C1-firmware-b2a7354f31fe1fa86608bf54a70430dd1603d96c`, 13,102,304 bytes).
  - Wireless DBDC production cross-build #53240202663 completed SUCCESS on exact source SHA `b2a7354...` for both boards. Each `Cross-build firmware`, `Verify DBDC RC binary and TRX`, and artifact upload step passed: JCG-Q10Pro artifact #18442272351 (18,558,224 bytes); JCG-836PRO artifact #18441738697 (21,691,319 bytes).
  - These runs were triggered by the C-bearing source SHA `b2a7354...`; all required Build/TRX/artifact stages are complete and successful. They establish L3 for that source SHA.
- Exact source SHA `e867d4a4e5ddfeed3237435af386d9e525346562` is superseded by the general WAN deconfig fix `b2a7354...`; do not treat its older in-progress firmware runs as current release evidence.
- Firmware L3 for the WAN deconfig fixes IS VERIFIED on exact source SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c`: XY-C1 Build + TRX verification + artifact upload passed; both DBDC board builds + TRX verification + artifact upload passed. This is cross-build/firmware artifact evidence, not physical-device validation.
- Physical-router flash/behavior L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read the live `main` head and confirm the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; another session may have advanced `main`.
2. The exact-source firmware gates for `b2a7354f31fe1fa86608bf54a70430dd1603d96c` are complete: XY-C1 #53240202669 and both DBDC builds #53240202663 passed Build/TRX/artifact upload. Preserve these artifacts as L3 evidence; physical L4 remains unverified.
3. Continue with an independent concrete defect investigation. The recent LAN-bound daemon review found no new issue; do not re-audit already completed WAN deconfig work.
4. The documentation checkpoint parent `a6a71863c37de29e64f6b01cc9a34fda650672f6` passed AI handoff contract #53241517914 and all seven concurrently triggered MiniUPnP/802.1x safety workflows (#53241517867, #53241517910, #53241517859, #53241517959, #53241517899, #53241517946, #53241517894). For every source slice: edit source, add GNU89/runtime regression and source contract, run tests, create one atomic commit, then inspect exact-SHA Actions. PENDING does not block independent work. Use non-force `expected_sha` updates only.
5. Update `SESSION_HANDOFF.md` before context exhaustion with the verified head SHA, exact tests/Actions, and the next first action. Keep hardware L4 marked NOT VERIFIED absent device evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant tests, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
