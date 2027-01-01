# SESSION HANDOFF — 2027-01-01 continuation

## Repository state
- Repository: Arlene206/padavan-4.4-2
- Product-source commit: `cd71a7c5106acbd397b2eeac8cd042b703566d8a` — BusyBox procps scanner comm first-byte correction.
- `main` parent for this handoff checkpoint: `cd71a7c5106acbd397b2eeac8cd042b703566d8a`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Startup protocol, branch inventory and old PR state were recovered once. Do not repeat the startup audit without new evidence.
- No local checkout/test runner is present in this environment. Do not claim local build/test results. Remote exact-head Actions are the verification source.

## Source fix completed
- `procps_stat_comm_bounds()` returns `comm_start = open_paren + 1`, the first byte of the process command name. Its parser test validates the exact pointer and bytes.
- The production `procps_scan()` caller incorrectly copied `comm1 + 1` into `sp->comm`, silently dropping the first character from every `/proc/PID/stat` comm value. This broke exact process-name matching across BusyBox consumers including `find_pid_by_name()`, `pgrep/pkill` helpers and name-based `killall` paths. The source checker had reinforced the same wrong offset.
- Commit `cd71a7c5106acbd397b2eeac8cd042b703566d8a` changes the scanner copy to use `comm1` unchanged, tightens `scripts/check_busybox_procps_stat.py` to require that pointer and reject `comm1 + 1`, and adds an empty-comm stat/start-time parser fixture. No other production source changed in this slice.
- A focused follow-up audit of the BusyBox process-name caller graph and PID 1 recovery-shell synchronous wait/event loop found no second reproducible defect. Do not reopen those reviewed paths without new evidence.

## Exact-head Actions on product-source SHA cd71a7c5106acbd397b2eeac8cd042b703566d8a
PASS:
- BusyBox procps stat parser stability regression #53110260323 — 48/48 job steps.
- Process lifecycle inventory #53110260282 — 5/5.
- Process inventory and lifecycle fail-closed regression #53110260356 — 158/158.
- USB storage hotplug stability regression #53110260275 — 70/70.
- NVRAM transaction boundary audit #53110260285 — 25/25.
- AI handoff documentation contract #53110260278.
- HTTPD authentication/security #53110260293.
- 802.1x event-loop/descriptor/RADIUS #53110260373.
- MiniUPnP NFQUEUE packet framing #53110260381, network/lease text input #53110260358, select descriptor bounds #53110260299, SSDP header bounds #53110260313, UDP datagram framing #53110260322, and options parser whitespace/pointer safety #53110260316.
PENDING, no failure observed:
- XY-C1 Firmware Validation #53110260280 is on this exact `head_sha`; 59/66 steps have passed, and step 60 “Build XY-C1” is still running. TRX verification (step 61) and artifact upload (step 62) are pending. Do not claim firmware L3 until Build, TRX and artifact upload all PASS on this product-source SHA. No physical-router L4 claim.

## First task next
1. Fetch the live `main` SHA and exact-head push Actions. This handoff-only checkpoint may create a docs successor commit; firmware evidence above is specifically for the unchanged product-source SHA `cd71a7c5106acbd397b2eeac8cd042b703566d8a`.
2. Continue/poll XY-C1 run #53110260280. If Build/TRX/artifact all pass, record exact artifact metadata and claim only source-build L3. If any step fails, inspect the first failed step/job log and fix only the actual cause.
3. Once XY-C1 is closed, resume the next distinct P1 item in the roadmap (RC/PID1 startup-result propagation or service lifecycle/rollback), but require new source-backed evidence; do not repeat LAN identity, MiniUPnP, WAN snapshot, PID1 SIGHUP or the just-reviewed recovery-shell wait paths.

## Verification boundary
- Static preflight for the procps pointer correction, source-checker guard and empty-comm parser regression passed before commit.
- Exact-head BusyBox procps regression, Process inventory/lifecycle, USB storage hotplug and NVRAM audit all PASS as listed above.
- No local GNU89/ASan/UBSan build, Python checker or documentation validator was executed in this runtime. Exact Actions evidence is remote.
- XY-C1 Build/TRX/artifact still PENDING on the exact product-source SHA. Firmware L3 and hardware L4 are NOT YET VERIFIED.

## Commit discipline
One complete Git tree and one parent per logical task. Update `main` only with `force=false` and `expected_sha` equal to the fetched parent. Keep the frozen backup untouched. Preserve the repository's mandatory end-of-session checkpoint and cross-session handoff instructions below.

# SESSION HANDOFF — continuation snapshot (2026-12-31)

This note supersedes older handoff details only where the current repository state below is newer. Do not repeat the already completed startup audit.

## Git state at this snapshot
- `main` before this handoff commit: `03695473f28f8fc33826bf7272e2af0f90bb8606`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it.
- The following documentation update is an atomic child of the above main SHA; check the live ref after commit before starting work.

## Completed implementation in this development line
The LAN/DHCP startup identity work now captures the exact configured tuple used for successful LAN bridge setup (`lan_ipaddr`, `lan_netmask`, `wan_route_x`), invalidates stale identity before a new start attempt, and only publishes readiness after bridge interface-up succeeds. Runtime snapshot failures on the startup-bound path fail closed; the legacy NULL-tuple wrapper remains compatible. The live readiness gate rechecks the saved tuple against a consistent NVRAM snapshot and makes mismatch sticky.

Bridge-bound daemon startup paths have been tightened so an already-running process cannot bypass LAN readiness: infosvr, LLTD, networkmap, AP IPTV proxies, and MiniUPnP. MiniUPnP uses a shared live-identity preflight that checks startup NVRAM identity, current LAN IP/netmask/MAC/interface state, then rechecks the startup tuple to catch concurrent configuration changes. The preflight is used for MiniUPnP start, update, restart and firewall-table rebuild. A failed firewall preflight returns before listener suppression/table restore so active mappings are preserved.

Important implementation commits in this line include:
- `37242a0bd3ff8cfe1cff0f667ce5191b989c472e` — persist and revalidate LAN startup identity.
- `9ed860ba18bd73c088ea22d1947ba188ac462157` — move idempotent LAN-bound service checks before process-presence shortcuts.
- `97a6d0624b9b45e2c2718d9631fd6fe0d13a3b8f` — AP IPTV readiness gate and source regression.
- `29adc4290435078ebee3e465c4ba73470eedb76f` — shared MiniUPnP live LAN identity preflight.
- `692d0d30c9603d0c4f7c2460856dcf81f046febd` — preserve UPnP mappings when firewall rebuild preflight fails.
- `862a559fe6707b489a4aeed4b54054d76a87b3c9`, `a61184ebc1c92081edec7a2e217b95cb9159c2d8`, `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` — update the MiniUPnP/process/WAN source-contract checkers to the shared live-identity helper.
- `9c538876c0550e2d6482af3042d872f5c54f5b3d` — replace the fragile MiniUPnP restart-body parser assertion in the config-stability workflow with a stable function-boundary check.

Other concurrent main-branch work may exist after these commits; always inspect the actual current head and preserve all newer commits.

## CI state and immediate verification
Exact-SHA Actions visible for the main SHA above at snapshot time:
- AI handoff documentation contract: queued (run 53104675332)
- HTTPD Authentication and Security Regression: in_progress (run 53104675285)
- GitHub Actions Workflow File Size Guard: in_progress (run 53104675339)
- XY-C1 Firmware Validation: in_progress (run 53104675302)
- Wireless radio state regression: in_progress (run 53104675303)

A prior `miniupnpd-config-stability` run on `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` failed in the source-contract step around the restart-preflight assertion. The test was updated in `9c538876c0550e2d6482af3042d872f5c54f5b3d`; that correction must still be verified on an exact-SHA run if the workflow has not been triggered. Do not mark it PASS based on static inspection alone. Earlier failures from stale LAN/WAN/process checker contracts were repaired in follow-up commits; use the newest exact-SHA run logs, not old failures, as the current truth.

No local router firmware or hardware L4 validation was performed in this pass. Build/host regression evidence must come from GitHub Actions; real-device validation remains outstanding.

## First task for the next session
1. Re-read live `main` and poll Actions for the current main/documentation SHA. Confirm the MiniUPnP config-stability workflow actually runs after `9c538876...`; if it did not trigger, make the smallest relevant source/checker-path change that causes the workflow to run, then investigate any FAIL from its logs. Check XY-C1 target build, TRX creation and artifact upload separately; PENDING does not block independent work.
2. After CI triage, continue the P1 PID 1 / startup-recovery slice in `trunk/user/rc/src/init.c`, starting with the existing `pid1_sync_child_wait_policy.h` and `tests/pid1_sync_child_wait_policy.c`. Focus on the remaining process/session/wait contract; do not redo LAN identity or MiniUPnP audits already documented above.

Keep small atomic commits. For every source change, add/update its regression, run the narrow checks, commit one complete Git tree with one parent, advance `main` only with `force=false` and `expected_sha`, then inspect Actions for the exact new SHA. Never claim tests or CI passed without the result.

---

# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was 3af18a1dd21efdf7cce4c4929569903d86bf10c4 immediately before this LAN startup identity fix. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- WAN checker alignment is complete: exact WAN route #53098496633 PASS on SHA 3af18a1dd21efdf7cce4c4929569903d86bf10c4. AI handoff docs #53098496573 and 802.1x #53098496602 PASS. Recheck other exact 3af workflows rather than relying on an earlier PENDING snapshot.
- Exact XY-C1 #53098496607 on SHA 3af was SUCCESS, but Build XY-C1, TRX verification and artifact upload were all SKIPPED; no artifacts were produced. It is not firmware L3 evidence. Production source `4c51c6ac750b4f7335a1bf43005d61e3f728e44b` has DBDC #53095400263 PASS on both JCG boards, but XY-C1 L3 for 4c51 remains NOT VERIFIED until same-source Build/TRX/artifact pass. Older 72803 pass does not validate 4c51; hardware L4 NOT VERIFIED.
- New product defect addressed in this slice: `start_lan()` applies br0 address/netmask/route mode from one NVRAM transaction, then AP DHCP, AP manual and router paths refresh published metadata from a second transaction. An intervening config write could leave physical br0 on the old tuple while runtime `lan_ipaddr_t`/`lan_netmask_t` describes a new tuple. Startup-aware refresh now compares address/netmask/route mode; mismatch returns EAGAIN, marks `lan_interface_start_status` failed and blocks dependent LAN services. Public non-startup `update_lan_status()` and `lan_up_manual()` wrappers preserve their unpinned compatibility behavior.
- Added pure policy tests for exact match, address/netmask/route-mode mismatch, partial expected tuple, empty runtime tuple and legacy all-NULL behavior. `lan-bridge-init-waits.yml` now runs GNU89/-Werror/ASan/UBSan policy regression and `check_lan_runtime_snapshot.py` for the new files.
- Legacy PR #1 is closed/unmerged; OpenSSL3 EVP_MAC/OSSL_PARAM HMAC work needs target OpenSSL/uClibc and secret-handling verification before any port.

## Active task

1. Verify this commit's exact `lan-bridge-init-waits` and dependent Actions. Diagnose first exact failing step; don't claim C/Python success until that step passes.
2. Continue distinct P1 source-level startup/service lifecycle work after LAN snapshot consistency is validated; one reproducible defect and focused regression per atomic commit.
3. Keep XY-C1 L3 for production source 4c51 marked NOT VERIFIED until an exact-source Build, TRX verification and artifact upload pass; DBDC is already PASS both boards.
4. Review PR #1 only for independently verified target-compatible AliDDNS CA/HMAC changes.

## Verification boundary

- This commit changes `net_lan.c`, `lan_dhcp_callback_policy.h`, its C regression, `check_lan_runtime_snapshot.py`, `lan-bridge-init-waits.yml`, handoff and dev log in one complete Git tree/commit.
- In-memory preflight verifies coherent runtime snapshot → exact expected br0 address/netmask/route comparison → mismatch readiness failure → later runtime-mode/gateway metadata publication. Direct AP-DHCP/router refreshes and AP-manual resolver helper receive the original startup tuple. Local C/Python tests are unavailable without a working checkout/toolchain; exact-head Actions are the execution gate.
- WAN route #53098496633 PASS. DBDC L3 on source 4c51 PASS both boards. XY-C1 L3 for 4c51 and physical hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup. Inspect exact push Actions for this LAN startup identity regression, especially GNU89/-Werror/ASan/UBSan and `check_lan_runtime_snapshot.py`. Fix the first exact failure, then continue another distinct P1 source defect. XY-C1 #53098496607 was host-only (Build/TRX/artifact skipped); do not call it a firmware build.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Completed work to avoid repeating

- Exact main SHA `e9a7f6385a91637a6ff827dcf187cd0e41928dc1`: storage hotplug #53027855563 success; XY-C1 #53027855530 success; AI handoff #53027855582 success. XY-C1 build/TRX steps: Install build dependencies=success; Verify Firefly configure failures stop the build=success; Build XY-C1=skipped; Verify TRX output=skipped.
- The iperf3 restart source checker now models branch-local RUNNING/UNKNOWN returns correctly: only ABSENT may continue to `func_start`; single lifecycle lock and error preservation remain enforced.


- Exact d164 USB storage hotplug #53025450949 failed in `check_storage_safe_remove.py` at the generic iperf3 wrapper assertion, not in the production daemon. `restart_iperf3()` validates selector/listener policy and delegates to the already serialized `iperf3.sh` launcher, whose restart path performs complete tri-state process inventory before recovery. The current task updates this stale checker contract.

- Exact d164 DNSMasq #53025451274 and replacement 7fd DNSMasq #53026219939 each passed the GNU89 DNSMasq policy and startup regressions before a stale inline source assertion at line 498 required the old `else if (wins_enabled)` form. The live-nmbd DHCP option helper is the intended replacement; update the checker, not the production code.

- d1642d2 gates local WINS DHCP option 44 on a positive nmbd process inventory result, preserves explicit external WINS IPv4, and refreshes DNSMasq after boot WINS startup and `RCN_RESTART_NMBD`. Its GNU89 policy regression passed before a later stale workflow call-count assertion failed; see the active task.
- Exact d1642d22 Actions: Samba share config #53025451333 PASS; Firewall Startup #53025451269 PASS; Process lifecycle inventory #53025450838 PASS. DNSMasq #53025451274 failed only at the old five-refresh-notification count; earlier policy and lifecycle regressions, including the WINS policy unit, passed. Process inventory fail-closed #53025451214 and XY-C1 #53025450947 were IN_PROGRESS; Wireless DBDC #53025451281 and AI handoff #53025451301 QUEUED at last check.

- KMS `_VLMCS._tcp` advertisement is gated on a positive live `vlmcsd` process scan; DNSMasq refreshes after boot daemon gating and runtime firewall revocation. The exact checker-locator correction was validated by DNSMasq lifecycle #53024975776 PASS on f15ebdff.

- The runtime DNSMasq refresh after protected-listener revocation is committed in a71f728; the first exact prior-head DNSMasq run exposed a test-harness locator issue, not a C regression: the checker matched the earlier `start_services_once()` comment rather than its definition. Correct the locator to the full function signature and re-run.

- DNSMasq KMS SRV publication is now tied to a positive live VLMCSD process-inventory result, not merely `vlmcsd_enable`; `start_services_once()` refreshes DNSMasq after the protected-listener-gated daemon start/skip. Exact commit 71ac52e.
- Runtime protected-listener firewall revocation now refreshes DNSMasq after denied policy transitions so a daemon stopped by centralized containment cannot leave a stale `_VLMCS._tcp` SRV record. Refresh failure is propagated independently of containment state; exact replacement-SHA Actions still required.

- The Process lifecycle LAN/WAN restart contract now asserts the result-returning `switch_config_vlan_with_result(0, &switch_bridge_mode)` call and verifies that the selector is passed to `config_soft_bridge_lan()`. It landed in e4cb2d9; its exact Process run #53022722816 was later CANCELLED by the following main push, not PASS.
- The IPv6 sysctl read loop now uses an eight-retry EINTR budget with GNU89 regression coverage and a source contract. Commit fec900 passed exact-SHA WAN teardown #53023067674 and WAN route #53023067827.

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.
- WAN bridge IPv6 rollback now snapshots prior member and secondary-bridge `disable_ipv6` values; local and batch rollback restore only existing interfaces with confirmed safe detach/membership, skip removed VLANs/new bridges, and leave ambiguous members disabled. The GNU89/ASan/UBSan policy test is covered by exact-SHA WAN teardown Actions #53021012479.
