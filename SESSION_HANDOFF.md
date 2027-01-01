# Session Handoff — 2026-12-31

## Current state
- Repository: `Arlene206/padavan-4.4-2`
- `main` at handoff: `e6735eb43880cc5da43c5b1a62d628d89397d38e`
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen; this session did not write to it.
- Actions for this exact SHA: XY-C1 Firmware Validation: in_progress/pending (53077258985); HTTPD Authentication and Security Regression: completed/success (53077259025); GitHub Actions Workflow File Size Guard: completed/success (53077259047); AI handoff documentation contract: completed/success (53077259006); Wireless radio state regression: completed/failure (53077259021)
- No local firmware build or router hardware test was run in this session. Do not report either as passed.

## Completed in this session
- Added transactional bridge wireless selector capture (radio enable + RT/WL modes from one NVRAM transaction), checked begin/read/end handling, and regression coverage: `7440723`, `bcbfe70`, `35136da`.
- Passed the captured mode into AP startup, preserving checked legacy wrappers and no-5GHz no-op behavior: `4d8fc03`, `a670b9b`, `b24d975`, `392fafc`, `fea00ba`.
- Passed the same captured mode into WDS startup while retaining transactional WDS apply/count reads: `6a15a89`.
- Passed the bridge mode snapshot into AP-client startup and retained its same-transaction SSID/WISP/AP-mode reads: `eceec4d`.
- Updated source-contract checks for changed internal signatures and snapshot wrappers: `5f1370e`, `a152e03`, `a8e11b9`, `9e96165`, `cc9a3d3`, `e6735eb`.

## CI/debug notes
- Earlier `wireless-radio-state` runs exposed stale source-contract assertions for APCLI and WDS snapshot wrappers. Those were corrected in `cc9a3d3` and `e6735eb` respectively.
- Do not infer CI success from those fixes. Recheck the exact current SHA and follow any remaining failing job to its first failing assertion/compile step.
- A prior CI failure from `check_modem_wan_start_status.py` was seen in an earlier run. Confirm whether this check still fails on the current head before changing unrelated code.

## First task for the next session
1. Check the Actions runs for `e6735eb43880cc5da43c5b1a62d628d89397d38e`; diagnose and fix any remaining failure in a small atomic code/test/checker commit.
2. In particular verify the wireless source-contract suite no longer expects legacy APCLI/WDS wrapper arguments for snapshot-aware wrappers.
3. Then inspect whether the APCLI snapshot helper has direct unit coverage for supplied-mode validation, transaction close failure, and read-error precedence; add focused regression tests if missing.

## Recent implementation commit chain
`7440723` → `bcbfe70` → `35136da` → `4d8fc03` → `a670b9b` → `b24d975` → `392fafc` → `fea00ba` → `6a15a89` → `f3516ad` → `7489fee` → `eceec4d` → `5f1370e` → `a152e03` → `a8e11b9` → `9e96165` → `cc9a3d3` → `e6735eb`

---

# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main at handoff creation: `9e96165c5796dfd62e8b041855fe1c3b1edb4d5e`. Latest source commit from this session: `bf71f9018773845a9271c75fa30ba6d59c1af5b6` — `fix(wireless): reuse AP mode snapshot for RT iNIC startup`. Its direct parent was `5f1370e438519e003ff87f51680f8d9669983f81`; this session's expected-SHA non-force update succeeded.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.
- The RT3352 iNIC startup path previously re-read `wan_route_x` from inside `start_wifi_ap_rt_internal()` after bridge setup had already selected AP/router mode. The source fix carries the already-validated mode through `init_bridge()` and the RT AP snapshot wrapper; internal startup no longer makes a second mode read. The standalone wrapper still uses a checked read, preserving its independent API semantics.
- Added `wireless_ap_startup_ap_mode_resolve()` policy coverage for router/AP values, read errors, non-binary mode values and null output. Updated guest-isolation structural checker to assert the bridge-to-RT mode handoff and forbid the internal re-read.
- The earlier LAN runtime gateway generation issue is also fixed: `a406595b188446fd0d9c2732159c1a4a36f2916a` snapshots `wan_route_x`, `dhcp_enable_x` and LAN gateway metadata together. Checker-only commits `d7cfdade62f91d3b8b1b5ef034643d555b41cd56`, `761d4c6c4aa99538cfb88a5afe641e6aa29398bc`, and `26adceef65d6e5440c70768708852eff85c44964` aligned dependent source-contract checks.
- Exact-head Actions observed for `bf71f9018773845a9271c75fa30ba6d59c1af5b6`:
- LAN bridge and wireless settle wait regression #53076144334: success (undefined)
- Process lifecycle inventory - bf71f9018773845a9271c75fa30ba6d59c1af5b6 #53076144827: success (undefined)
- iNIC signal lifecycle stability regression #53076144846: success (undefined)
- AP/router mode checked-consumer regression #53076144402: success (undefined)
- WAN DHCP callback state stability regression #53076144685: success (undefined)
- NVRAM transaction boundary audit #53076144904: success (undefined)
- XY-C1 Firmware Validation #53076144494: failure (undefined)
- Wireless radio state regression #53076144259: failure (undefined)
- No physical-router L4 validation is claimed. Firmware L3 is only valid if Build, TRX verification and artifact upload all pass on the same source SHA.

## Active tasks

1. Poll the exact-`bf71f9018773845a9271c75fa30ba6d59c1af5b6` Actions still queued/in progress and inspect every failure log. In particular verify wireless radio state, iNIC lifecycle, bridge wait, DBDC crossbuild, XY-C1 firmware, WAN DHCP callback, process lifecycle and NVRAM transaction audit.
2. Do not mark source L3 until the matching firmware run passes Build + TRX + artifact upload.
3. Continue from the first new source-backed defect after CI. The bridge AP/router selector is now explicitly handed through to the RT3352 iNIC path; don't repeat that audit without new evidence.

## Verification boundary

- Source/test/CI status must be read from the exact-head Actions above; queued or in-progress runs are not PASS.
- No local compilation result is claimed in this handoff.
- No physical-router L4 result is claimed.

## Exact first action for the next GPT

Fetch Actions for the current main SHA and for `bf71f9018773845a9271c75fa30ba6d59c1af5b6`, inspect the wireless-radio/iNIC/bridge and firmware jobs, and fix the first actual failure. Preserve concurrent main advances using expected-SHA non-force updates.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, validation boundary, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
