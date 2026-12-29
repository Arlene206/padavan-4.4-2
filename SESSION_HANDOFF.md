# Current authoritative handoff — 2026-12-29 (procfs identity and rollback validation)

## Current repository state

- Main parent at the start of this checkpoint: `6e48e3cfe329b0e8fff8abbf142552b6bb148773`; the current documentation-contract run on this exact SHA failed because required handoff checkpoint headings/wording were omitted. Correct that contract before treating documentation CI as green.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Startup recovery and one-time main/backup audit were already completed; do not repeat them.

## Newest authoritative override

- Main at checkpoint: `693413f140e0e9c8abcd5dc56fe15f71870a79d4`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not write it or force-push.
- Startup recovery, relay-record reading, and the one-time main/backup audit have already been completed in this development period. Do not repeat them.
- The earlier handoff's first IPTV proxy rollback caller-audit task is complete. The callers in `net.c` were checked; the rollback helper preserves primary startup errno, stop status/errno, final process state, and scan error. No production defect was found in that caller slice.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, then execute. Use one atomic main commit per logical slice; create the complete Git tree before committing. Before context exhaustion, leave an accurate handoff checkpoint with the first next task and exact verification boundary. Do not stop at analysis when a safe source fix and regression are clear.

## Completed work in this development period

- `1edb203f1aabb2aec39bee3a2a056275106a3de2` — procfs fallback skips unrelated tasks rather than rejecting a usable snapshot.
- `2625f7c52fdbb200899a3fb931dd361fa097a4b8` — validates truncated daemon script names through NUL-delimited argv identity.
- `df87d6d4b8c90ce844af8bd965ac42747bad601d` — re-reads procfs stat identity after argv sampling and adds a deterministic PID-generation replacement regression.
- `8836bd783347317022a95e45ae674296e1d9b685` — additionally rejects an exec replacement that changes cmdline during identity sampling, with a deterministic no-signal regression.
- `fec39faaba1cf0d3a3b8dcb1fc1a3d9b16f02c45` — makes the PPPoE rollback checker whitespace-tolerant.
- `630d786761f1b75cd8c5992427e56763ba037d51` — corrects IPTV rollback declaration checks after production declarations were independently formatted.
- `693413f140e0e9c8abcd5dc56fe15f71870a79d4` — fixes the remaining IPTV checker mismatch: the checker removes whitespace from the whole C function, including string literals, so its expected diagnostic strings must also be whitespace-compacted. Production code is unchanged in this final checker repair.
- The shared procfs fallback fixture was also corrected at `e3bacb93727468f950e6165c20538ee95600685b`; this was an independent concurrent commit.

## Exact-head CI and firmware verification

All 12 Actions runs below completed `success` with `head_sha=693413f140e0e9c8abcd5dc56fe15f71870a79d4`:

- Process inventory and lifecycle fail-closed regression: #52429060113.
- Service lifecycle ESRCH race regression: #52429060116.
- AI handoff documentation contract: #52429060101.
- HTTPD Authentication and Security Regression: #52429060169.
- 802.1x event-loop, descriptor and RADIUS safety: #52429060138.
- LLTD daemon lifecycle stability: #52429060253.
- MiniUPnP SSDP M-SEARCH header bounds: #52429060075.
- MiniUPnP network and lease text input safety: #52429060262.
- MiniUPnP NFQUEUE SSDP packet framing: #52429060158.
- MiniUPnP options parser whitespace and pointer safety: #52429060285.
- MiniUPnP select descriptor bounds: #52429060081.
- MiniUPnP UDP datagram receive framing: #52429060147.

- XY-C1 firmware workflow #52427786259 completed `success` on source SHA `8836bd783347317022a95e45ae674296e1d9b685`. The only later commits to current main (`630d...` and `693413...`) changed test/checker and dev-log content, not firmware source. Do not describe this as a build on the exact current SHA.
- The earlier Process run on `630d...` failed only because of stale source-checker matchers. Those were repaired and the exact `693413...` Process workflow now passes. The old failure is not evidence of a current product failure.

## Active task

Complete the end-to-end teardown/rollback audit of `stop_lan_with_teardown_state()` and `full_restart_lan()` in `trunk/user/rc/src/net_lan.c`. The initial pass reviewed AP DHCP stop/monitor handling, route/conntrack/IPv6/bridge cleanup, router restoration gates, DNSMasq process postconditions, and DNSMasq lock release; the remaining callers and error/errno propagation need verification. Repair a confirmed defect with a focused regression and exact-SHA CI.

## Current source-audit boundaries

- The PID 1 startup-result propagation, signal/reap polling, console recovery path, and `start_services_once()` error/rollback aggregation were reviewed in this period; no new production defect was confirmed. Do not repeat the completed PID 1 and optional-daemon rollback audit.
- `net_wan6.c` uses checked transactional startup snapshots; no direct unchecked NVRAM getter call was found in that source.
- The `net_wan.c` direct legacy getter sites traced to the single-unit fallback helper and an unused integer helper; active runtime interface reads use checked snapshot helpers. No actionable defect was confirmed.
- In `firewall_ex.c`, the raw-read `foreach_x` macro has no call sites and the older direct-read section is disabled. In `net_wifi.c`, the legacy `get_mlme_radio_wl/rt()` wrappers have no demonstrated caller; do not change them without finding a real caller.
- `start_lan()` was checked for bridge-readiness gating, checked identity snapshots, and first-error accumulation. `stop_lan_with_teardown_state()` has had a partial review of AP DHCP stop ordering, teardown flags, and error aggregation; its full rollback matrix remains the next focused task.

## Verification boundary

- GitHub Actions results above are observed exact-head CI results, not local test claims.
- No local firmware compilation, physical router boot, network-interoperability test, or hardware validation was performed in this session.
- The XY-C1 build result is tied to SHA `8836bd...`, not current main `693413...`; later changes are checker/documentation-only.
- Keep UNKNOWN process state distinct from ABSENT. A failed/unknown scan must never authorize PID-scoped cleanup or be described as confirmed absence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform a handoff checkpoint before ending. Inspect live repository state and the exact relevant CI result; change the file only when the recorded first action, SHA, CI state, or verification boundary needs correction.

1. Fetch live `main` before any write. Build multi-file changes as complete blobs plus one Git tree and one commit; update `main` with `force=false` and `expected_sha=<live parent>`. Never force-push or create per-file partial commits.
2. For every commit, inspect Actions for that exact SHA. PASS permits continuing; FAIL must be diagnosed and repaired; PENDING does not block independent work. Never infer status from a nearby commit.
3. First next task: finish the end-to-end teardown/rollback review of `stop_lan_with_teardown_state()` and `full_restart_lan()` in `trunk/user/rc/src/net_lan.c`, using `lan_restart_policy.c` and `bridge_init_policy.c` as the regression baseline. Check each AP DHCP stop, monitor pause/resume, route/conntrack/IPv6/bridge failure, router-mode restoration, DNSMasq restart, and lock-release path. If a concrete state/errno defect is found, implement the source fix and targeted regression in the same atomic commit.
4. Do not repeat the completed PID 1, start_lan readiness, procfs identity, or IPTV proxy caller audits unless new evidence appears. Keep each new slice small and update this file after its source change, tests, exact SHA and CI state are known.

## Exact first action for the next GPT

Fetch live `main`, then check the AI handoff documentation workflow triggered by the current handoff-contract repair SHA. After that, resume the LAN teardown/rollback audit from the `Active task` section without repeating startup recovery.
