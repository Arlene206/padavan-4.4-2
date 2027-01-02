# Session handoff — 2027-01-02

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`
- Main before this handoff-documentation commit: `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54`
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; do not modify).
- This handoff update is a docs-only atomic commit. No feature branch, PR, or force push was used.
- Latest source/checker changes are already on `main`; do not repeat the startup recovery or re-audit completed work below.

## Completed source fixes in this work period
1. `8e3cc6a24cb33db752df9b18b818aba9ba477b5f` — pin DHCPv6 DUID/IAID hardware identity to the same regular-WAN startup snapshot as its DHCP flags.
2. `e1345425e314cd518cf9e412c0d12db7b414211e` — align exported DHCPv6 start checker with the captured MAC input.
3. `d760c1651e0dec26365a8e77888de1c0cc1e6013` — use one shared checked reader for DHCPv6 flags, exact DNS mode selector and MAC in both regular WAN activation and exported `start_dhcp6c()`; add same-generation, no-op and error regressions.
4. `67c49beaf36386907dec373bd8b1c121111e1a15` — update DHCPv6 source-contract workflow/checks for the shared reader.
5. `50cc78eef99ce56db31e9858538a7942b04ed1b5` — move optional `ip6_service`/6rd option selection into the same DHCPv4 WAN startup NVRAM snapshot as hostname, VCI and dynamic-route intent; IPv4-only builds pass no IPv6 selector.
6. `9a222c48e7b8cce5cbf4eb0e48fe5e3065d17cfa`, `73cab2a6a8cd5ab096f32f902cb36c3f84584c13` — update IPv6/DHCPv4 source-contract assertions and regression expectations.
7. `76fccb77055a019903d234b23b639d0a85a8026a` — fix leftover removed DHCPv6 integer-buffer macro references which blocked XY/DBDC compilation.
8. `40d3e4bba66700533d6c73c85befba9523f490c3`, `f2fdb3383e689c3b42b8854dcf3981065fc7750d`, `91fababce494b246ee51b02203e7d839b9c6ce77` — align DHCPv4 route/VLAN checkers with the expanded startup snapshot and fix checker ordering.
9. `065dfba53b13d349b942000b1d023292d4425ffd` — make `wan6_down()` read `ip6_service` and unit-specific `wanN_ifname6` in one checked NVRAM transaction before selecting teardown interfaces; add host policy regressions for generation flips, missing legacy values, read/begin/end failures and argument validation.
10. `84b34c5fb0b704c909f99b9fa783c78fb290071b`, `c4e7faf25dd0387fb0339b5a78181c29722b754c`, `a34780140804994acdc2832471d788f82c3f3d83`, `98bd95b8511ee692d6433b237ba245e1c332c263`, `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54` — update workflows and source-contract checks for atomic teardown, correct sanitizer include paths, and deduplicate route-workflow path filters. The latest route-status inline checker was changed from split NVRAM reads to the new teardown snapshot order.
 
## Exact-SHA CI snapshot before this documentation commit
- FRP asynchronous startup lifecycle regression: completed / success (run 53275251675, 9e3bb2550fe922e30e77d3eecb5d874eae2f8b54)
- HTTPD Authentication and Security Regression: completed / success (run 53275251627, 9e3bb2550fe922e30e77d3eecb5d874eae2f8b54)
- Process lifecycle inventory - 9e3bb2550fe922e30e77d3eecb5d874eae2f8b54: completed / success (run 53275251678, 9e3bb2550fe922e30e77d3eecb5d874eae2f8b54)

Do not infer PASS from queued/in-progress runs or from an older SHA. Recheck the Actions associated with the new docs commit and then continue the current exact-SHA validation loop. The host regression binaries are wired into Actions; this assistant session did not run the target firmware toolchain locally. Do not claim L3 unless the required XY-C1 build, TRX validation and artifact upload all pass for the same SHA. Physical L4 remains NOT VERIFIED.

## First next task
1. Check the Actions for the documentation commit SHA and fix any genuine failing job/checker before proceeding. Do not wait on PENDING jobs; work on independent source items.
2. Continue the roadmap's RC/PID1 startup-result propagation review, starting with `init_router_result_policy.h`, its production consumers in `init.c`/RC startup paths, and the existing host tests. Find and implement a concrete caller/aggregation defect with a regression test; do not stop at an audit report.
3. Keep each logical source task atomic: source + regression test + source contract/workflow changes in one Git tree/commit, then update `main` with `expected_sha`. Verify the exact new SHA.
4. Do not redo DHCPv6 flags/DUID snapshot, DHCPv4 6rd snapshot or WAN IPv6 teardown consistency work unless a new, specific regression demonstrates a defect.

## Verification and constraints
- Frozen backup branch is immutable.
- Preserve GNU89 compatibility and existing architecture/legacy defaults.
- Test with the repository's sanitizer-backed host workflows and target firmware Actions. Do not misreport a test/CI result.
- No physical router/hardware verification was performed in this session.

---

# Current session handoff — 2027-01-02

## Verified repository state
- Live `main` at this checkpoint: `3c6e631c30085d1fe66651cee7d88934fa1b3fbd`. Fetch the live ref before every subsequent write; concurrent sessions are advancing main.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; rechecked unchanged. Do not modify.
- No force-push. For every source or documentation slice: create all blobs, one complete Git tree, a parented commit, then non-force update `main` with `expected_sha`.

## Current production work
- `fe45baf44234c9f387767909f08d5e9b2570a645` fixes an RT3352 iNIC guest teardown hole: a disable request formerly detached only the bridge candidate implied by the current AP/router mode, which could leave stale membership on the other candidate after a mode transition. Disable and rollback now attempt both AP and router candidate detaches; unknown/invalid mode remains fail-closed. The GNU89 policy regression and source contracts were updated.
- `f92cfc458be253770e0b6a4ec80d15b087f46da1` synchronizes the second, duplicate embedded wireless workflow contract with that dual-port cleanup behavior.
- The current main descendant `3c6e631c30085d1fe66651cee7d88934fa1b3fbd` also contains the USB printer/modem notification retry fix from `3c6e631`; it reuses the existing deferred hotplug retry policy for add/remove events.
- Frozen backup remains unchanged. PR #1 is closed/legacy.

## Exact-SHA CI on current main
The following runs are for the exact current head `3c6e631c30085d1fe66651cee7d88934fa1b3fbd`:
- PASS: AI handoff documentation #53270393546; workflow-size guard #53270393694; AP/router mode consumer #53270393561; Process lifecycle inventory #53270393560; HTTPD security #53270393518; USB modem identity #53270393599; MiniUPnP receive framing #53270393515/#53270393567/#53270393578/#53270393589/#53270393607/#53270393566; 802.1x safety #53270393547.
- PENDING at last inspection: XY-C1 firmware build #53270393551 (Build XY-C1 step); Wireless DBDC cross-build #53270393539 (both board cross-build steps); USB storage hotplug stability #53270393516 (BusyBox/Optware lifecycle step); NVRAM transaction boundary audit #53270393582 (raw ioctl/API audit step).
- The RT3352 disable/rollback regression passed on ancestor `f92cfc4...`: Wireless radio state #53270213170 PASS, XY-C1 #53270213144 PASS. The USB hotplug production changes in current main make the current-head XY-C1/DBDC builds above the release evidence to reconcile.
- Earlier failure on `fe45...` Wireless run #53270088897 was a stale assertion in the duplicate embedded workflow block. It was updated in `f92cfc4...`; exact descendant Wireless run #53270213170 passed. Do not reopen this unless a newer exact-head failure appears.
- No local full firmware toolchain or physical router is available. Do not infer hardware behavior. L4 is NOT VERIFIED; current-main L3 is pending the current-head XY-C1 and both DBDC build/TRX/artifact outcomes.

## Exact first action for the next GPT
1. Fetch live `main` and confirm the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Reconcile exact-current-head Actions #53270393551 (XY-C1), #53270393539 (both DBDC boards), #53270393516 (USB storage), and #53270393582 (NVRAM audit). If any fails, inspect the first failed step/log and fix the concrete cause. Only claim L3 when XY-C1 Build + TRX verification + artifact upload, or both DBDC Build/TRX/artifact pipelines, pass on the same current C-bearing SHA.
3. Continue the next independent roadmap source defect with regression tests and one atomic commit; do not wait on PENDING runs.
4. Keep L4 marked NOT VERIFIED until a physical router is actually flashed and exercised.

## Mandatory checkpoint and execution rules
- At session end, inspect live main, frozen backup, and relevant exact-head Actions. Do not create a no-op commit if the checkpoint is already accurate.
- Source change → regression test → atomic commit → exact-SHA Actions. PENDING does not block other work; FAIL must be diagnosed from first cause.
- Preserve architecture, compatibility, safety, GNU89 constraints and required tests. Never invent test/build/artifact/hardware results.
- The older material below is historical; retain it for continuity, but use the current section above as the active handoff.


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
