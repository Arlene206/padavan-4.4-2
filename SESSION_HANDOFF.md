# Session handoff — 2027-01-02

## Verified repository state
- Repository: Arlene206/padavan-4.4-2.
- Parent main before this firmware-validation checkpoint: bb1c54446f47bf6f7edbf031bfb1a3b49ac22e3d; frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Product firmware source input: `9f125cf6618fd326438a12532a5dbeb24d0b6090`. Compare to current main shows only CI workflow, source-checker, tests and handoff/dev-log changes after that input; no production C source changes in this slice.
- Startup recovery and branch inventory completed once; do not repeat.
- Main-only, complete-tree parented commits and non-force expected-SHA updates.

## Completed source slices
- WAN DHCP DAD CI contract: `179dbf25fb1a5754d972b742bbe14fe04a01e0ab`.
- Network sysctl first-status/errno retention: `7981e76f7a856899873c8420feabe25f8836f821`.
- TCP tweak first-errno retention: `30563f09fd7aa38034f488d019e66bad9eae1f7a`.
- USB modem module probe INT_MIN hardening: `e255c498e94d1a004f0d47aa9fb6289d66555c46`.
- Wireless restart status INT_MIN hardening: `fb6bffe7a97a578bb1de301f5dadb57e0baf1c40`.
- Wireless radio status/errno INT_MIN hardening and GNU89 ASan/UBSan coverage: `9f125cf6618fd326438a12532a5dbeb24d0b6090`.
- Workflow/checker repairs: `820aaef5afe214b1630b7f1bca4c3f15fd75b8ab`, `1f3713916da3498cfaf62dcfc175c0db643a6d1e`, `52218036a3cc532e6da5aaf5f091cfdab31bffa7`, `09e3072435ff8b61a911c7b25fac587497e36e82`.

## Exact-SHA validation checkpoint
- Firmware L3 PASS on source SHA `9f125cf6618fd326438a12532a5dbeb24d0b6090`:
  - XY-C1 Firmware Validation #53287267988: job SUCCESS (67/67 steps); Build XY-C1, Verify TRX output and upload-artifact all SUCCESS. Artifact `XY-C1-firmware-9f125cf6618fd326438a12532a5dbeb24d0b6090` (13,104,962 bytes).
  - Wireless DBDC production cross-build #53287267905: both JCG-836PRO / BOARD_MT7615_DBDC and JCG-Q10Pro / BOARD_MT7915_DBDC jobs SUCCESS; cross-build, DBDC RC binary/TRX verification and artifact upload all SUCCESS. Artifacts: 21,693,886 and 18,560,208 bytes.
  - Process lifecycle inventory #53287267874 PASS; its source audit includes USB-printer daemon readiness and firmware rollback contracts.
- Checker/test CI on descendant `09e3072435ff8b61a911c7b25fac587497e36e82`: all 10 push-triggered Actions SUCCESS. Wireless radio #53288097550 passed all 28 steps without failures/skips; GNU89/ASan/UBSan radio-policy regression, APCLI/WDS errno contracts, HW-NAT rollback and 802.1X checks passed. AI handoff #53288097652 and the other eight MiniUPnP, 802.1X and HTTPD Actions also passed.
- Historical failures were in checker/workflow text, not production firmware build: #53287267799 exposed malformed embedded Python syntax; #53287702863 exposed stale WDS errno expectation; #53287875133 exposed the missing parenthesis in the compacted WDS check. Subsequent checker fixes culminated in the passing exact-SHA run #53288097550.
- Firmware L3 is confirmed for XY-C1 and both DBDC boards. Physical router hardware L4 remains NOT VERIFIED. NVRAM audit #53287267947 was CANCELLED; a later audit #53287501208 on checker-only descendant `820aaef...` passed.

## First tasks for next GPT
1. Continue the roadmap P1 RC/PID 1 startup-result propagation only from a new, caller-backed defect; the startup recovery and traced init_main_loop(), init_router(), start_services_once(), stop_misc() and firmware rollback review were already completed. Do not repeat the broad audit.
2. Continue the next independently reproducible service-lifecycle or USB-printer defect; preserve caller semantics, rollback, errno provenance and PID/start-time identity.
3. Keep each logical fix small: implementation + focused GNU89 regression + relevant semantic source contract, then exact-SHA Actions. Preserve first-error and fail-closed semantics.

## Verification discipline
- Preserve GNU89, firmware compatibility, fail-closed behavior and first-error semantics.
- Match Actions by exact head_sha and push event; PENDING does not block independent work.
- Do not infer physical hardware results from firmware cross-builds.
- Preserve historical continuity below.

## Continuity
The older handoff material below is historical and is superseded by this current section. Preserve the frozen backup and archives. No force-push; construct complete trees and update `main` with a non-force expected-SHA lease.

---

# Cross-session execution mandate

## Current repository state

- Live main at the start of this slice: c7a6bad2de77c07c4ea3125d6442dec7fbee7139; fetch it again before every write.
- WAN teardown uses one coherent modem NVRAM snapshot. NDIS stop is bound to the selected interface, USB port and devnum; only confirmed interface absence is idempotent ENOENT, while an extant interface with unresolved identity fails closed.
- Recent commits: b0f9f8c introduced snapshot-bound NDIS stop; a30acf7 added fail-closed interface preflight; 60e3497 fixed teardown order contract; b20f235 / a73b983 / c7a6bad corrected WAN and USB source checker expectations.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; verified unchanged. Never modify it. PR #1 remains closed/legacy.
- Main-only atomic blob → complete tree → parented commit → expected-SHA non-force update. No local full firmware toolchain or router; XY-C1 L3 needs Build + TRX + artifact PASS on one C-bearing SHA; hardware L4 NOT VERIFIED.

## Active task

### WAN-down snapshot integration and CI contract repair

- `wan_down_internal()` now calls `wan_modem_identity_snapshot_status(..., USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` once and aliases the result to `proto_status` and `modem_status`. This prevents protocol/modem identity decisions from crossing NVRAM generations while retaining conservative lease-route/auth cleanup.
- This commit updates two duplicate PPPoE-MWAN contracts to expect the runtime snapshot and shared status accumulation.
- USB modem workflow source assertion now expects accumulation of `identity_status`, not a second accumulation of `modem_status`.
- LAN DHCP checker token expectations now match the whitespace-compacted function body; the source already contains both PID-scoped SIGUSR2 and SIGKILL calls.

## Verification boundary

- Exact SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139:
  - WAN route #53264042243 PASS.
  - USB modem identity #53264042317 PASS.
  - WAN DHCP callback #53264042287 PASS.
  - Firewall startup policy #53264042250 PASS.
  - AI handoff #53264042267 PASS.
  - Process inventory #53264042302 FAIL at `scripts/check_process_lifecycle_integration.py:3019`: stale checker expected NDIS disconnect/ifdown to remain inside legacy `stop_wan_usbnet()`; production has factored it into `stop_wan_usbnet_interface()`. This commit updates that checker and the related ordering assertions.
  - XY-C1 #53264042349 had passed all host regressions and reached `Build XY-C1`; TRX verification and artifact upload were pending at last poll. No final L3 status yet.
- Earlier exact SHA `60e3497aafb81f314abd50e86749c59f36915dc6`: WAN teardown #53263496573 PASS. Exact SHA `3ff3b2c0b31a019259de09b966c61f6edb359ee8`: WAN route #53263884820 PASS and AI handoff #53263884784 PASS.
- No local C/firmware build; hardware L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the frozen backup still points to `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the process lifecycle regression run triggered by this checker update. Confirm it passes line 3019 and reaches the subsequent modem RAS checks; fix any next stale contract or true source issue.
3. Reconcile XY-C1 run #53264042349 for SHA `c7a6bad2de77c07c4ea3125d6442dec7fbee7139`: Build XY-C1, TRX output verification and artifact upload must all PASS on that same SHA to establish L3.
4. Continue independent source review only after those gates close; do not weaken behavior assertions to make the check green.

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
