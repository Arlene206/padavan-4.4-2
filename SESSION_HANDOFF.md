# Cross-session execution mandate

## Current repository state

- Current code-bearing main head: `61dcd74775a786a1ba8e6b1df683fde16022c087` (`fix(wan): revalidate ZeroConf before address apply`). This extends the ZeroConf WAN callback's lease snapshot with current `wan%d_ifname`, `wan%d_ifname_t`, `wan%d_proto`, `wan%d_pppoe_man` and `wan%d_man_ipaddr`; mode and logical/transport identity are checked before interface mutation. Parent: `d5e63ce18cdb3b70954fa302d57925b7efcb452a`.
- Recent WAN DHCP callback source fixes/checker synchronization: `a76d262c63f6e5e702cc8b68f56db1d04324fa0e`, `38cabac30e7746c8558020f41a20815f626d23d5`, `b38591ec3b92fe68cd7186067ad161fd4ce3f5ca`, `b5824a532ef24d47b1505bdc3eef9f896198fd71`, `d5e63ce18cdb3b70954fa302d57925b7efcb452a`. This session also created workflow-checker commits `9491ddc66028e52ea10273a4a93b58a1e5a0fc3d` and `6a48dba02535a365137adfd0d1c8a9252f49eba5`. Earlier source fixes by other sessions include iNIC mode snapshot `7665e0ffd877a7b8a49c517fa37a07e258483b52` and DHCPv6 callback-generation ABA fix `cbc2fd59dbef15b3595f1231e04467f88b2e82e8`.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build complete blobs and one tree/commit per logical slice, then non-force update with `expected_sha`. No force-push or partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Exact Actions establish firmware L3; physical hardware L4 is NOT VERIFIED.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build complete blobs and one tree/commit per logical slice, then non-force update with `expected_sha`. No force-push or partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Exact Actions establish firmware L3; physical hardware L4 is NOT VERIFIED.

## Active task

### WAN ZeroConf callback stale-mode/interface fence (latest source slice)

- `zcip_main()` validated current ZeroConf mode/interface at callback entry, but `zcip_bound()` later snapshotted only the previous `wanx_*` lease tuple. A detached config event could pass the entry check, then apply a link-local address after WAN mode/interface changed.
- Commit `61dcd74775a786a1ba8e6b1df683fde16022c087` extends the same transaction as the previous ZeroConf lease tuple with current logical/transport interface, protocol, PPPoE MAN selector and MAN address. It requires ZeroConf mode and a callback-interface match before previous-route preflight or `dhcp_wan_interface_apply()`. Added GNU89 policy regression coverage and source-contract ordering checks.
- Exact-head Actions were QUEUED/IN_PROGRESS at last poll. Do not claim this slice is CI-verified until #53239186792 and the relevant build/validation jobs complete.

### WAN DHCP callback stale-mode/interface fence (source + checker complete)

- `udhcpc_main()` fenced detached clients at entry, but `udhcpc_bound()`/`udhcpc_renew()` later took another identity snapshot without revalidating current DHCP/manual mode and logical/transport interface. A same-ifname DHCP→static/PPPoE-MAN reconfiguration could leave a stale callback authorized to apply a lease.
- Commits `a76d262`, `38cabac`, `b38591e`, `b5824a5` add protocol/manual/interface checks to the lease-handler identity transaction. The extra interface reads are scoped to protocol-aware lease handlers; the legacy resolver-only path retains its behavior. Regression and source checker verify same-transaction ordering.
- Exact WAN DHCP callback run #53238721264 on `d5e63ce18cdb3b70954fa302d57925b7efcb452a` completed SUCCESS; AI handoff contract #53238721241 also completed SUCCESS. Intermediate #53238636440 on `b5824a5` failed only because the USB checker still expected the old combined guard string; its GNU89 ASan/UBSan policy executable passed. The checker was updated in `d5e63ce`, after which the exact descendant callback run passed.

### Earlier active work (completed; retained as continuity context)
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

- WAN DHCP callback follow-up SHA `d5e63ce18cdb3b70954fa302d57925b7efcb452a`: callback regression #53238721264 SUCCESS; AI handoff #53238721241 SUCCESS. This verifies the DHCP mode/interface snapshot and corrected USB identity source contract, not hardware L4.
- Current ZeroConf source SHA `61dcd74775a786a1ba8e6b1df683fde16022c087`: WAN DHCP callback #53239186792 QUEUED; AI handoff #53239186865 QUEUED; XY-C1 #53239186689 QUEUED; Wireless DBDC #53239187099 QUEUED; radio-state #53239187056 QUEUED; USB modem WDM/NDIS #53239186603 IN_PROGRESS (last status read 2027-01-02 03:02 UTC). On the same SHA, WAN interface teardown #53239186430 and DNSMasq lifecycle #53239186691 completed SUCCESS. Queued/in-progress runs are not PASS.
- Intermediate WAN callback #53238636440 on `b5824a532ef24d47b1505bdc3eef9f896198fd71` failed at a stale USB checker token `if (status == 0 && require_protocol && *modem_unit_id == 0)`; the preceding GNU89 ASan/UBSan policy executable passed. Checker synchronization in `d5e63ce` fixed the stale expectation, and exact descendant run #53238721264 passed.
- Production source SHA `90bebddb1fc6c493583f005caf0896e02d76e11a`:
  - XY-C1 #53233006623 completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS. Artifact #18439511323, `XY-C1-firmware-90bebddb1fc6c493583f005caf0896e02d76e11a`, 13,101,870 bytes.
  - Wireless DBDC #53233006688 completed SUCCESS on both boards. JCG-Q10Pro/MT7915 Build, binary/TRX verification and upload PASS; artifact #18438354905 (18,557,687 bytes). JCG-836PRO/MT7615 Build, binary/TRX verification and upload PASS; artifact #18439438127 (21,690,370 bytes).
  - These exact production-source Build/TRX/artifact runs establish firmware L3 for XY-C1 and both DBDC boards. They do not establish hardware L4.
- Historical checker-only descendant SHA `118a38aeba0f21ebd67972d0abc31a73f7e20899` (superseded by the WAN callback work recorded above):
  - Process inventory/lifecycle #53233879692 completed SUCCESS. Relevant steps: service lifecycle all-target preflight #17 PASS; watchdog signal notification #72 PASS; firmware-update notification status propagation #133 PASS.
  - HTTPD security #53233879707, Service lifecycle ESRCH race #53233879754 and LLTD lifecycle #53233879702 completed SUCCESS.
  - Earlier checker synchronization: watchdog #53233449900 PASS and GPIO #53233449840 PASS on `e086378`; GPIO #53233537196 PASS on `7d34685`; HTTPD #53233673138, AI handoff #53233673162 and workflow-size guard #53233673190 PASS on `bd992c5`.
- Initial source-SHA runs #53233006649 (Process), #53233006408 (watchdog), #53233006351 (GPIO) and #53233006569 (HTTPD) exposed stale source assertions after the stop-order change; the source itself was not the failing test. The assertion chains were updated atomically and corresponding exact-descendant checks now pass (#53233879692, #53233879707, #53233449900, #53233449840, #53233537196).
- Physical-router flash/behavior L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read the live `main` ref and confirm the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not assume this handoff commit remains the head if another session has advanced it.
2. Poll exact-head WAN callback #53239186792, AI handoff #53239186865, XY-C1 #53239186689, Wireless DBDC #53239187099, radio-state #53239187056 and USB modem #53239186603 for `61dcd74775a786a1ba8e6b1df683fde16022c087`. Diagnose any failure from the first causal job step; do not call queued/in-progress jobs PASS.
3. Next source investigation: trace `udhcpc_viptv_main()`→`udhcpc_viptv_bound()` and `zcip_viptv_main()`→`zcip_viptv_bound()` to determine whether `viptv_mode`/`viptv_ifname` are revalidated in the same NVRAM transaction as the `manv_*` lease snapshot. Do not assume the VLAN snapshot API is interchangeable with the general WAN transaction; inspect its begin/get/end callbacks before editing.
4. Continue one logical source slice per atomic tree/commit; use `update_ref(force=false, expected_sha=<live main>)`; add GNU89 regression and source-contract checks; inspect Actions for the exact source SHA. PENDING does not block independent work.
5. Earlier completed work includes the firmware stop_misc race, DHCPv6 withdrawal/expiry, IAPP retry, strict SYN-cookie parser, early TCP errno, iNIC bridge-mode snapshot, DHCPv6 callback-generation ABA fix, and WAN DHCP callback mode/interface fence. Do not repeat those audits.
6. Never claim physical L4 without device evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant tests, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
