# Cross-session execution mandate

## Current repository state

- Live `main` immediately before this checkpoint: `ddb8bc00da8e879d77efb511e61ffea00b6f7a6b`; fetch again before every write.
- Product commit `2d0aeeac28901b276c7f51265310e8cd59d614c5` adds coherent link-restored DHCP renew selector sampling. Test fixture correction `372911960b4c4e19688849bddfe7f5e6b2527716` fixes the GNU89 fake backend. Checker commits `80991d4e3c7a170dc65cf86c64e291e0e2e21e8b` and `ddb8bc00da8e879d77efb511e61ffea00b6f7a6b` repaired first and duplicate link-restored contracts.
- On `ddb8bc...`, WAN route #53260367704 failed because `check_wan_detect_wan_status.py` still expected standalone `get_ap_mode_status()` even though manual disconnect uses the coherent snapshot. This commit fixes that contract and changes product behavior: `wan_down_internal()` now captures modem identity and wired-WAN protocol in one runtime snapshot.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged. Never touch it. PR #1 stays closed/legacy.
- Main-only. Complete blob set → tree → one parented commit → non-force expected-SHA update. No branches, partial commits or force push.
- No local checkout/compiler/toolchain/router. Local tests NOT RUN; hardware L4 NOT VERIFIED.

## Active task

### WAN-down modem/protocol generation consistency (P1 network)

- `wan_down_internal()` previously read `wanN_proto` and modem identity using separate NVRAM transactions, then used potentially mixed values to choose lease-route deletion and authenticator cleanup.
- It now invokes `wan_modem_identity_snapshot_status(wan_ifname, unit, USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` once. The runtime helper captures modem selector, interface identity and protocol (only for wired/non-modem WAN) in one transaction.
- Both prior defensive status variables inherit the same snapshot result. Any read failure still conservatively cleans lease-derived routes and auth state and contributes to returned status; modem paths never require the protocol value they do not use.
- Existing GNU89 `test_runtime_snapshot_reads_protocol_only_for_non_modem_wan()` verifies runtime mode semantics. Source contracts now bind the WAN-down callsite to the runtime snapshot and preserve route/auth cleanup ordering.
- Manual WAN disconnect and link-restored DHCP snapshot fixes remain intact.

## Verification boundary

- Exact SHA `372911960b4c4e19688849bddfe7f5e6b2527716`: XY-C1 host-only validation #53259943201 PASS; WAN IPv4 startup snapshot regression and source checker passed GNU89 + ASan/UBSan. Firmware Build, TRX verification and artifact upload were SKIPPED, so L3 is NOT VERIFIED.
- Exact SHA `80991d4e3c7a170dc65cf86c64e291e0e2e21e8b`: AI handoff #53260126244 PASS; WAN route #53260126144 failed on duplicate stale link-restored getter contract. On child `ddb8bc...`, WAN route #53260367704 failed on a separate stale manual-disconnect AP-mode getter assertion; this commit repairs it.
- Earlier SHA `01b868ee43da2904d545d33eddbc78ca89894bc1`: WAN DHCP #53259402419, WAN DNS #53259402209, WAN teardown #53259402528, AI docs #53259402211, HTTPD #53259402482 and process inventory #53259402443 PASS, but these predate later link-restored / WAN-down changes.
- New source/checker/workflow changes have not yet run in Actions. No local build/test run. Firmware Build/TRX/artifact and physical-router L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and verify frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head WAN route, WAN DNS and AI handoff Actions. Route tests must pass both coherent manual-disconnect and WAN-down runtime snapshot contracts. Read first causal job log for any failure.
3. Check XY-C1/USB modem actions for GNU89 + ASan/UBSan identity policy test. Confirm Build, TRX and artifact upload before any L3 claim.
4. After this slice passes, inspect `stop_wan_locked()` for a separate-generation modem/protocol decision. Preserve conservative cleanup/error aggregation, and update handoff with exact SHA/tests/CI states.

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
