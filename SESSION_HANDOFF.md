# Session handoff — 2027-01-02

## Verified repository state
- Repository: Arlene206/padavan-4.4-2; authorized development branch: `main`.
- Current main before this handoff refresh: `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc`. The latest code/test commits in this slice are `3805c1c801693a80c51aedcbac8ee31b2857108f` (BusyBox killall fail-closed fix), `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e` (FRP atomic snapshot fixture support), and `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc` (snapshot-specific failure diagnostic assertion).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup recovery, branch inventory and active handoff restoration were completed once. Do not repeat the broad recovery/audit.
- Earlier production SHA `40653ac05f70d6d32e776fec94e7c3250fe03ace` remains fully L3-validated: XY-C1 #53290827701 built and verified TRX/artifact; DBDC #53290827732 built and verified both JCG-836PRO and JCG-Q10Pro TRX/artifacts. Artifacts: XY #18462284099, DBDC #18462952247 and #18463228056. Hardware L4 remains NOT VERIFIED.

## Completed source fix — BusyBox killall procfs completeness
- Commit: `3805c1c801693a80c51aedcbac8ee31b2857108f`.
- `procps_killall_inventory_is_complete()` no longer accepts `matched_self` as an alternative to an independent non-init PID. A partial `/proc` view containing PID 1 and killall itself can no longer be mistaken for a complete inventory; self-match remains solely in `procps_killall_name_result()`.
- Added C regression, static source-checker contract, XY-C1 build input/filter and DBDC push/PR build inputs.
- Exact SHA BusyBox procps regression #53298854351 PASS (GNU89/ASan/UBSan C regression + static checker). The failure is closed by host CI.

## Active follow-up — FRP atomic NVRAM snapshot test fixture
- Production already reads `frpc_enable` and `frps_enable` in one `nvram get_snapshot_checked -- ...` transaction. The autostart shell regression fixture still only implemented `get_checked`, which skipped FRP dispatch; follow-up commit `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e` added the two-key snapshot command and an explicit second-key failure case.
- Exact process run #53299248493 (SHA `9bbabcd...`) then exposed one remaining stale assertion: the test expected the old `NVRAM read failed for frpc_enable` log instead of the production atomic snapshot diagnostic `FRP enable snapshot read failed (status=9)`. Commit `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc` corrected only that assertion. No production FRP source was changed.
- Exact process-lifecycle run #53299482661 for SHA `49a5620...` is IN_PROGRESS; poll the `Verify optional add-on boot startup status propagation` step and fix any next failure without weakening the production contract. HTTPD #53299482697 PASS; process-lifecycle inventory upload #53299482600 PASS.
- Firmware source SHA `3805c1...` still has XY-C1 #53298854452 and DBDC #53298854264 in progress at last observation. XY Build/TRX/artifact and both DBDC board cross-build/TRX/artifact gates are not yet complete; do not claim L3. Hardware L4 NOT VERIFIED.

## Next tasks
1. Poll process-lifecycle #53299482661 for exact SHA `49a5620...`; the autostart shell regression must pass, including both `frpc_enable` and `frps_enable` snapshot failures.
2. Poll XY-C1 #53298854452 and DBDC #53298854264 (both exact head SHA `3805c1...`) through Build, TRX verification and artifact upload. A workflow still IN_PROGRESS is not PASS.
3. When these gates close, continue a distinct caller-backed P1 service/PID1/process-lifecycle issue; do not repeat the broad startup audit.

## Verification discipline
- Match Actions by exact `head_sha` and `push` event.
- Keep each logical fix atomic: complete blobs -> one base tree -> one parented commit -> non-force expected-SHA update to `main`.
- Preserve GNU89 compatibility, first-error/errno semantics, fail-closed/tri-state inventory and PID/start-time identity.
- Do not alter the frozen backup; never force-push or create development branches/PRs.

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
