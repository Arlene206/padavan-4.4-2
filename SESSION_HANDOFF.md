# Cross-session execution mandate

## Current repository state

- Live `main` at the start of this slice: `c1726d4f9a51576da4dc54594240e1e2b5aa37e2`; fetch it again before every write.
- The WAN-down path reads one coherent `wan0_modem_dev/modem_type/ifname_t/proto` transaction snapshot. This slice binds NDIS teardown to that captured USB device number, physical USB port and exact transport interface; a WAN without a snapshot-selected NDIS target no longer triggers a global modem-node scan.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; rechecked at the start of this slice and unchanged. Never modify it. PR #1 remains closed/legacy.
- Main-only atomic writes: complete blobs → one tree → one parented commit → non-force expected-SHA ref update. No branches, partial commits or force push.
- No full local firmware checkout/toolchain or physical router is available. Exact-head Actions provide host regression and cross-build evidence; firmware L3 requires XY-C1 Build + TRX + artifact on one product-source SHA. Hardware L4 NOT VERIFIED.

## Active task

### WAN-down snapshot integration and CI contract repair

- `wan_down_internal()` now calls `wan_modem_identity_snapshot_status(..., USB_MODEM_WAN_IDENTITY_RUNTIME, ...)` once and aliases the result to `proto_status` and `modem_status`. This prevents protocol/modem identity decisions from crossing NVRAM generations while retaining conservative lease-route/auth cleanup.
- This commit updates two duplicate PPPoE-MWAN contracts to expect the runtime snapshot and shared status accumulation.
- USB modem workflow source assertion now expects accumulation of `identity_status`, not a second accumulation of `modem_status`.
- LAN DHCP checker token expectations now match the whitespace-compacted function body; the source already contains both PID-scoped SIGUSR2 and SIGKILL calls.

## Verification boundary

- Exact main SHA `c1726d4f9a51576da4dc54594240e1e2b5aa37e2`:
  - WAN DHCP callback #53262198984 PASS, including LAN deconfig policy, callback interface-before-lease publication, and LAN runtime gateway generation checks.
  - AI handoff #53262199003 PASS.
  - Triggered MiniUPnP/parser, HTTPD/security, 802.1x and workflow-size jobs PASS.
- Earlier exact-source WAN checks: WAN route #53261007591 PASS and USB modem identity #53261007476 PASS. WAN DHCP stale source-contract failure on `04218fbb` was repaired and passed on `c1726d4f9a51576da4dc54594240e1e2b5aa37e2`.
- XY-C1 #53261910718 on `04218fbbeca1935d03c06009a597d7571193c936` concluded success as host-only: Build XY-C1, TRX verification and artifact upload were SKIPPED. Do not count it as firmware L3.
- Prior DBDC workflow #53260692134 passed JCG-Q10Pro and JCG-836PRO cross-builds, TRX checks and artifact uploads on its own SHA; that is not XY-C1 validation for this slice.
- New identity policy/test/source-contract changes are not CI verified until their exact-head runs finish. Full local host suite NOT RUN; physical L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and verify the frozen backup still points to `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-SHA Actions for this commit: WAN teardown stability, USB modem identity stability, WAN DHCP callback, and XY-C1 firmware validation. Fix the first causal regression failure rather than weakening behavior assertions.
3. For XY-C1, require `Build XY-C1`, `Verify TRX output`, and artifact upload all PASS on the same C-bearing product-source SHA. A host-only run with these stages skipped is not L3.
4. Once the gates close, inspect other production paths that rediscover or stop NDIS interfaces without binding to a selected USB port/device identity; continue with one source fix + regression per atomic commit.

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
