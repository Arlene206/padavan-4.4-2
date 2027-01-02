# Cross-session execution mandate

## Current repository state

- Live `main` immediately before this checkpoint: `04cbeed4478366cf3eb3bb2e3db2ab20e2e60920`; fetch the ref again before every write.
- Previous product commit `01b868ee43da2904d545d33eddbc78ca89894bc1` fixed split NVRAM selector reads in `manual_wan_disconnect()` with a coherent one-transaction snapshot and five GNU89 regression cases.
- `04cbeed4478366cf3eb3bb2e3db2ab20e2e60920` refreshed the USB modem and WAN DNS/route checker contracts after they still expected the deleted independent readers. Exact-head run query for `04cbeed...` returned no push runs; do not claim its contracts passed.
- Current commit adds a checked snapshot for Ethernet link-restored DHCP renew selectors in `notify_on_wan_ether_link_restored()`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged. Never modify it. PR #1 remains closed/legacy.
- Main-only. One full blob set + tree + commit per logical task, then non-forced `update_ref(expected_sha)`; no branches, partial commits or force push.
- No local checkout, target toolchain or physical router. Local suite NOT RUN; hardware L4 NOT VERIFIED.

## Active source slice: Ethernet link-restored DHCP renew consistency

- The old function read `wan0_proto`, global `x_DHCPClient` and `wan0_ifname_t` independently, then decided whether to call `renew_udhcpc_wan(0)`. Concurrent changes could mix protocol, manual-client override and physical interface generations.
- New `wan_ether_link_restore_snapshot_read_with()` in `trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h` reads only the selector values needed by the active branch under one NVRAM transaction. Static protocol skips manual/interface reads; manual DHCP disabled skips interface read; enabled dynamic protocol reads the transport ifname.
- The helper preserves missing-key exact-match semantics for `x_DHCPClient == "0"`, transaction-close handling, first-error precedence and output invalidation.
- `notify_on_wan_ether_link_restored()` now uses only snapshot fields for protocol/manual/USB-net decisions; WISP state and renew signaling remain runtime checks after the coherent config snapshot.
- Five GNU89 tests cover successful dynamic tuple, manual-DHCP-disabled path, static path, read-error/close precedence and close-error invalidation. Source checker verifies transaction API use/order and forbids the split getters.

## Verification history

- On source SHA `01b868ee43da2904d545d33eddbc78ca89894bc1`, PASS: WAN DHCP #53259402419, WAN DNS #53259402209, WAN teardown #53259402528, AI handoff #53259402211, HTTPD #53259402482 and process inventory #53259402443 plus multiple unrelated tests.
- On that SHA, USB modem #53259402225 failed after 18 passing GNU89 regression steps because an embedded checker still expected removed `get_usb_modem_wan_status()` in manual disconnect. WAN route #53259402478 failed after preceding route/PPP/DNS tests because `check_wan_dns_read_status.py` still expected split modem/protocol reads. Both failures were stale checker contracts, now edited in `04cbeed...`.
- XY-C1 #53259402274, Wireless DBDC #53259402232, NVRAM audit #53259402210 and process inventory fail-closed #53259402361 were IN_PROGRESS on `01b868...` at last observation. Exact `04cbeed...` push-run query was empty.
- This current commit changes product C, policy and tests, so check all exact-`head_sha` Actions. Confirm XY-C1's sanitizer/GNU89 host test and build/TRX/artifact stages; inspect WAN route, USB modem and DBDC too.
- Older XY-C1 #53258221909 / DBDC #53258221938 passed on source SHA `8de85c...`; they are not evidence for current source.

## Exact first action for the next GPT

1. Fetch live `main` and verify frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect push Actions matching the new main SHA: XY-C1 host/C89 sanitizer + firmware, Wireless DBDC, WAN route, USB modem identity, WAN DHCP, WAN teardown and source/workflow guards. For any FAIL, read the first causal step log and fix it atomically.
3. If link-restored selector tests pass, continue reviewing other WAN runtime callbacks for concrete multi-key decision tuples; avoid duplicating snapshots already implemented. Keep independent PENDING jobs from blocking safe work.
4. Update this handoff with exact source SHA, tests run, CI conclusions and any remaining Build/TRX/artifact state before context ends.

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
