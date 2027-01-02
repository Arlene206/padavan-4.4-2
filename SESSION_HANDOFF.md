# Cross-session execution mandate

## Current repository state

- Live `main`: `81e340439c3fd83cead53c7dacb90552ece8729c`.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build every logical slice as complete blobs + one tree + one commit; update `main` non-force with `expected_sha`. Never create partial per-file commits or force-push.
- No local full firmware toolchain/build environment or physical router is available. Physical hardware L4 is NOT VERIFIED.

## Active task

### WAN/IPTV DHCP and ZeroConf stale callback teardown fencing

Two destructive callback windows were closed:

- `e867d4a4e5ddfeed3237435af386d9e525346562` — `fix(wan): fence stale IPTV deconfig callbacks`. Both `udhcpc_viptv_deconfig()` and `zcip_viptv_deconfig()` now revalidate the published IPTV mode/interface immediately before address, route, metadata and multicast teardown. Added source-order checker coverage, registered policy regression coverage, and workflow path filters.
- `b2a7354f31fe1fa86608bf54a70430dd1603d96c` — `fix(wan): fence stale WAN deconfig callbacks`. `udhcpc_deconfig(wan_ifname, is_zcip)` now revalidates current WAN protocol/manual mode and logical/transport interface before any destructive deconfig. Added source contract and same-interface DHCP-to-static/PPPoE-MAN regression.
- The added forward declarations exposed a checker bug: `check_wan_ifname_bounds.py` selected prototypes instead of function definitions. Checker-only intermediate commits `68ef3eef`, `02c648ff`, and `786f2950` each failed their own exact-SHA run due to prototype/newline-anchor selection errors. Final correction `81e340439c3fd83cead53c7dacb90552ece8729c` uses `rindex("\\nstatic int\\n...")` to locate the actual definitions. The final exact-source run passes.
- Do not repeat the WAN callback teardown audits unless a new test or code change exposes a concrete defect.

### Next implementation priority

Continue with a new, independent source slice only after inspecting its production call chain and existing tests. The LAN-bound daemon paths (`infosvr`, `lld2d`, `networkmap`) were reviewed at their helper and restart boundaries: each has a helper-level LAN readiness check, with restart paths checking readiness before stopping the current daemon. No new defect was established in that pass. Do not manufacture a change; look for another concrete race or error-propagation defect, then add a regression before committing.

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
  - XY-C1 Firmware Validation #53240202669 was still IN_PROGRESS at last poll (last update 2027-01-02 03:11:51 UTC).
  - Wireless DBDC production cross-build #53240202663 was still IN_PROGRESS at last poll (last update 2027-01-02 03:12:45 UTC).
  - These two firmware runs target the exact C-bearing source SHA `b2a7354...`; poll their current states and inspect Build/TRX/artifact stages before making any L3 claim. PENDING/IN_PROGRESS is not PASS.
- Exact source SHA `e867d4a4e5ddfeed3237435af386d9e525346562` is superseded by the general WAN deconfig fix `b2a7354...`; do not treat its older in-progress firmware runs as current release evidence.
- Firmware L3 for the new WAN deconfig fixes is NOT VERIFIED until exact `b2a7354...` XY-C1 Build, TRX verification and artifact upload (and DBDC if required) all complete successfully.
- Physical-router flash/behavior L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read the live `main` head and confirm the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; another session may have advanced `main`.
2. Poll XY-C1 run #53240202669 and Wireless DBDC run #53240202663 for exact C-bearing SHA `b2a7354f31fe1fa86608bf54a70430dd1603d96c`. Diagnose any failure from the first causal job step; for success, verify the TRX and artifact-upload steps. Do not claim firmware L3 while either required stage is pending or failed.
3. Continue with an independent concrete defect investigation. The recent LAN-bound daemon review found no new issue; do not re-audit already completed WAN deconfig work.
4. For every source slice: edit source, add GNU89/runtime regression and source contract, run tests, create one atomic commit, then inspect exact-SHA Actions. PENDING does not block independent work. Use non-force `expected_sha` updates only.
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
