# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent `main`: `7b25e8089fba046461745838dfba7e29d8b9900e`; this commit separates raw-source VPN listener authorization assertions from normalized compacted-body ordering assertions. The preceding commit aligned VPN lifecycle startup/reapply/PPTP contracts with the transactional selector snapshot.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; marker read, branch immutable. Development remains main-only. PR #1 is closed and unmerged.
- Production VPN C source is unchanged. Startup/reapply final enable/backend pair remains a single NVRAM snapshot; transaction close precedes output publication and listener authorization.

## Active task

Validate the full VPN transactional selector slice on the next exact `main` SHA. Inspect VPN server lifecycle and Firewall Startup logs first; then reconcile pending NVRAM transaction, process inventory, and XY-C1 firmware runs. Fix causal failures without weakening transaction or fail-closed behavior; continue independent repository work when Actions are pending.

## Verification boundary

- Parent SHA `7b25e8089fba046461745838dfba7e29d8b9900e`: Firewall Startup #53080547281 FAILED at line 345 because the checker compared a compacted string against a raw source body. This commit restores the raw literal and keeps compacted `"VPNserver"` only in order assertions.
- Parent VPN lifecycle #53080547267 had no visible failure in the latest log tail and had reached its process-presence checks; its final job conclusion must be read live, not inferred from the log tail.
- Earlier c29 Firewall Startup #53080441136 failed on the normalized listener order token; 7b25e80 repaired that compacted token but accidentally changed two raw assertions. The current commit resolves the distinction.
- Parent d06 VPN lifecycle #53080383423 failed obsolete type-reader expectations; later lifecycle contract update 7b25e80 now checks the transactional helper. Parent NVRAM #53080383424, Process inventory #53080383427 and XY-C1 #53080383446 were still running at their last recorded check; reconcile exact SHA and inspect XY-C1 Build/TRX/artifact.
- Local GNU89/ASan/UBSan and Python tests NOT RUN (no local checkout; container cannot resolve GitHub). Exact-head Actions are the executable validation gate. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and exact push Actions for THIS COMMIT. Inspect VPN lifecycle and Firewall Startup first: confirm the policy binary, snapshot-aware startup/reapply/PPTP contracts, close-before-output semantics, fail-closed listener containment, and distinct raw/compacted listener assertions. Then reconcile NVRAM transaction, Process inventory, XY-C1 Build/TRX/artifact, AI handoff and workflow-size-guard. Fix any causal failure, and proceed with independent high-priority roadmap work while checks are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live `main`, frozen backup, exact-head Actions, validation boundary and exact next action. Update this file only when those facts materially change; otherwise leave untouched and create no no-op commit.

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
