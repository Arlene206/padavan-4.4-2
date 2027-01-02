## 2027-01-02 — Cover unsupported package listener-read suppression

- Parent main: `7fbe6a96db32f7924ae139c7e4b6e89f2ee80437`.
- Extended the auxiliary snapshot regression to cover both firewall-disabled/no-DMZ and package-unsupported cases. With NAT enabled, only Battlenet/VTS settings are read; absent Transmission/Aria support must suppress all daemon listener reads even when the app-policy gate is set.
- Test runs in the existing GNU89/ASan/UBSan Actions step. Exact-head Actions for THIS COMMIT: PENDING.
- First next task: continue the VTS row-level consistency audit. Capture the exact indexed key format and parser contracts; then share one checked row generation across IPv4 NAT and filter without changing missing/invalid row behavior.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged. L3/L4 NOT VERIFIED.

# Cross-session execution mandate

## Current repository state

- Main parent before this checkpoint: `3703d63ac626106a2e8002f0392d20485136425b`; the live ref is authoritative and must be fetched again on the next takeover.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build every logical slice as complete blobs + one tree + one commit; update `main` non-force with `expected_sha`. Never create partial per-file commits or force-push.
- No local full firmware toolchain/build environment or physical router is available. Physical hardware L4 is NOT VERIFIED.

## Active task

### Firewall rule-generation snapshot coherence (P1 stability)

- The current firewall work is consolidating checked NVRAM inputs into generation-consistent snapshots before generating IPv4/IPv6 rule files. The existing slices already cover shared filter gates (ping/UPnP/XUPNPD), remote listeners (HTTP/HTTPS/SSH/FTP/udpxy), WAN IPv4, NAT/DMZ and VPN selectors. Preserve their checked-read, close-status and fail-closed behavior; do not re-audit completed migrations without new evidence.
- Exact Firewall run #53249453742 for checker-only commit `3703d63ac626106a2e8002f0392d20485136425b` failed at a stale MAC-filter source assertion: both builders already consume the three fields from `firewall_filter_shared_snapshot`. The current workflow now validates those snapshot assignments and ordering; exact-head retest is pending.
- After the firewall workflow passes, inspect the remaining Battlenet/VTS auxiliary gates and Transmission/Aria listener configuration. Build one coherent checked snapshot for those settings, preserving conditional reads and cleanup on read/close failure; add GNU89 regression tests for enabled/disabled combinations, partial reads and close failures.
- VTS's per-entry translation rows are still separately read. Keep that separate audit visible; do not claim full VTS row-generation coherence.
- Before production edits, inspect the snapshot structs/readers, both IPv4/IPv6/NAT generation callers and all workflow/test consumers. If the current test uncovers a real production mismatch, fix the runtime path rather than weakening the contract.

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


## 2027-01-01 — VTS row snapshot handoff (latest verified source head: 9a2c80f123f9)

### Completed implementation
- `firewall_ex.c` now captures the Virtual Server (VTS) indexed rows once and passes one immutable snapshot to both IPv4 NAT and INPUT/FORWARD filter builders. Removed per-builder `proto_conv()`/indexed NVRAM reads.
- Added `firewall_vts_entry_snapshot_policy.h` and `tests/firewall_vts_entry_snapshot_policy.c`. The transactional reader revalidates `vts_enable_x` and `vts_num_x` in the same transaction as the rows; stale enable/count returns `EAGAIN`. When NAT is disabled, dormant VTS keys are not read.
- Preserved destination/source row-skip behavior, source wildcard conversion, default-TCP legacy behavior, and OTHER protocol-number handling. OTHER still reads the external-port key in the legacy read order but does not store/use it.
- Updated the firewall, IP-NVRAM, remote-listener, VPN snapshot and HTTPD workflow contracts for the new shared snapshot ABI. Several stale assertions were migrated as they surfaced in Actions.

### Relevant commits in this session
- `3013c564f2e457dc2e563d88f5087f834b4402dc` — initial VTS row snapshot, regression test and firewall Actions step.
- `ed1832bca823b3993d2387c725425697937af50b`, `57ff0213a4595f10b99e2d42c7ad5a5a00755c99`, `f422c1b6b195a19493c295263b1e79101a99232c`, `efed5e0e98cb5b1bff9863c5a4f486b7fe85a76a` — update source checker, bind row count/enable to row transaction, skip dormant reads when NAT is off.
- `18013646507a5471b18973e9030a49ce56e6ff8b`, `49f52fb8a7ffb530fa70ce81d8dfe514f2a8d70b`, `e127fced850d20b9dbba73f3abe345f9953725a5`, `a3bd26f05783d3996ec792fa6de5cce1a7de00f2`, `25a3c8e4e55bbc5b4b3fad2128bfb199dfb92beb` — bring HTTPD, firewall-startup, remote-listener and source-level CI contracts into line with the new ABI.
- `c03b83c1bc2979cb6ac802fe0bb30d9568f1116a` — ensure OTHER protocol leaves unused external-port storage empty.
- `f55629e4f2e58d846a5544959b1f0acc3eea71a0`, `431636f9f42d01b34f6f4ac8a75cada91a86a1c1` — fix HTTPD address-check accounting and VPN checker snapshot arguments/order.
- `cfdd3696ba63300c07461cd637d6d24ba699f3b3` — define the startup-source extraction before firewall workflow assertions.
- `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` — replace the obsolete direct `firewall_nvram_read_status` assertion with the checked read-status contract in the VTS transaction policy.

### Verification state — do not overstate
- Branch write: `main` update to `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` was accepted with non-force update and `expected_sha` equal to the preceding `cfdd3696ba63300c07461cd637d6d24ba699f3b3`.
- Regression coverage is committed, but the latest exact-SHA Actions result for `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` has not yet been confirmed as terminal PASS in this handoff. The previous relevant Firewall Startup run on `431636f9f42d01b34f6f4ac8a75cada91a86a1c1` failed first on the undefined `startup_source` in the workflow contract; `cfdd...` fixed that. The subsequent run exposed the now-removed stale `firewall_nvram_read_status(...)` assertion; `9a2c80f123f9d1320fa0113912dd2dd5722c9a25` moved that assertion to `firewall_remote_listener_read_status(...)` in the new policy. Re-query Actions for the exact current SHA and inspect every failed job before marking PASS.
- The VTS regression compiled/executed under the workflow's GNU89 + `-Wall -Wextra -Werror` + ASan/UBSan step in CI; the earlier `25a3c8e...` run specifically failed the OTHER external-port expectation, which `c03b83c...` corrected. Do not claim the later exact-SHA VTS step passed until its job log is checked.
- A complete router firmware image build has not been independently run in this session.

### First action for the next session
1. Confirm live `main` still equals `9a2c80f123f9d1320fa0113912dd2dd5722c9a25`; check all Actions runs attached to this exact SHA. Fix any failure and repeat the source → test → atomic commit → exact-SHA Actions loop.
2. Once the VTS pipeline is green, continue the next still-open item from `REFACTOR_ROADMAP.md`; do not repeat the already completed startup recovery/audit. WINS/vlmcsd generation coupling is a candidate only if still marked open in the current roadmap.

Do not modify the backup branch. No force push was used.


## 2027-01-01 — VTS dormant-state edge case and expanded regressions

Latest source SHA: `94dcfeb41bb2f5bc7ef454bf099b3836717dd887`.

- Fixed a configuration edge case in `firewall_vts_entry_snapshot_read()`: with global NAT disabled, the auxiliary snapshot may still legitimately report VTS enabled and a non-zero row count. These settings are dormant and must not prevent firewall startup. The reader now returns an empty snapshot without opening an NVRAM transaction whenever NAT is unavailable, while retaining parameter-range validation. The regression explicitly exercises `settings_available=0, expected_enabled=1, entry_count=1` and verifies zero getter/transaction calls.
- Expanded VTS regression coverage for an NVRAM row-count overflow (`65` > `FIREWALL_VTS_ENTRY_MAX`) and a checked `vts_protono_x0` failure for OTHER protocol; both must close/discard correctly.
- These are separate small source/test commits on top of the previous handoff. No force push; `main` was advanced using the expected parent SHA.

### Exact-SHA Actions lookup at handoff time
- MiniUPnP NFQUEUE SSDP packet framing regression #53255033446: completed/success; NFQUEUE IPv4/UDP framing: completed/success
- MiniUPnP UDP datagram receive framing regression #53255033468: completed/success; udp-receive: completed/success
- 802.1x event-loop, descriptor and RADIUS safety #53255033507: completed/success; Signal deferral, FD_SET and RADIUS datagram bounds: completed/success
- MiniUPnP SSDP M-SEARCH header bounds regression #53255033488: completed/success; ssdp-header: completed/success
- MiniUPnP select descriptor bounds regression #53255033482: completed/success; bounds: completed/success
- MiniUPnP network and lease text input safety #53255033504: completed/success; text-policy: completed/success
- MiniUPnP options parser whitespace and pointer safety #53255033472: completed/success; config-line: completed/success
- AI handoff documentation contract #53255033469: completed/success; validate-handoff-records: completed/success

### Next action
Re-query exact-SHA Actions for `94dcfeb41bb2f5bc7ef454bf099b3836717dd887` and diagnose every failed job. After the VTS regression pipeline is green, resume the next open source task in `REFACTOR_ROADMAP.md` without repeating startup recovery.
