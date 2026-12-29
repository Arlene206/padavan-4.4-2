# Current authoritative handoff — 2026-12-28

## Current repository state

- Latest source/test checkpoint: `201d2c3a38e497414e16d64c5f474ed021b50697`. The current `main` tip is a documentation-only checkpoint on top of that source tree; do not create SHA-only documentation churn.
- Read-only backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify or force-push it.
- Startup recovery, relay-record reading and the initial main/backup comparison were already completed once. Do not repeat those startup audits.
- The latest LAN source slice is committed and has an exact-head LAN regression result (see CI section). Keep subsequent commits small and atomic.

# Cross-session execution mandate

Continue as the same autonomous repository developer across conversations. Before context exhaustion, finish the current safe slice, publish its atomic commit, and leave the next GPT an accurate handoff; do not wait for literal context exhaustion. Use one atomic main commit per logical source/test slice. Spend work time on source changes, focused regression tests, atomic commits and exact-SHA Actions verification rather than repeated planning or summaries. If a concrete safe defect is found, fix it in source and add a regression before committing. Do not ask the user what to do next.

## Completed work relevant to this checkpoint

### Process inventory and lifecycle

- `1edb203f1aabb2aec39bee3a2a056275106a3de2` — procfs fallback ignores unrelated tasks rather than rejecting an otherwise usable snapshot.
- `2625f7c52fdbb200899a3fb931dd361fa097a4b8` — validates long daemon/script names using NUL-delimited argv identity.
- `df87d6d4b8c90ce844af8bd965ac42747bad601d` — revalidates procfs PID generation after cmdline sampling and adds deterministic PID-reuse coverage.
- `8836bd783347317022a95e45ae674296e1d9b685` — rejects an exec replacement during cmdline sampling and tests that the raced PID is never signalled.
- Related follow-up commits repaired source-contract checks for PPPoE, Optware and IPTV rollback. These were checker-only mismatches; the old failing runs must not be reported as current product failures.
- `693413f140e0e9c8abcd5dc56fe15f71870a79d4` passed the Process inventory/lifecycle fail-closed regression and the other recorded exact-SHA checks.

### LAN restart teardown and errno preservation

- `ab23b7c1f2b78ff7745475ba3cc8e99377b12779` — `full_restart_lan()` now clears errno before the VPN-server preflight stop, captures its negative-status errno, and preserves that cause on abort rather than replacing it with generic EIO.
- `6f26c5c109902f4507b54f2e97ec147572eb31f0` — the common LAN restart status recorder captures errno before logging and normalizes negative operation statuses into the first-error accumulator, so later restoration/cleanup steps cannot overwrite the original cause.
- `b16e8fb35b85552455f5bbc3f27314776db76bde` — repaired the LAN source checker after the first checker-only run exposed stale variable/helper references. The LAN policy regression passed on this SHA.
- `201d2c3a38e497414e16d64c5f474ed021b50697` — diagnostics now print the normalized errno actually stored by the accumulator, rather than a potentially stale raw errno; the policy test verifies that a positive errno-style status overrides a different stale errno.
- The active LAN teardown review covered AP rollback after DHCP/detect-WAN/route/bridge failure, router-mode interface restoration gating, conntrack/route/IPv6/bridge cleanup, DNSMasq absence/UNKNOWN checks, first-error accumulation and VPN/DNSMasq lock ordering. Continue the remaining lock-release edge-case audit below rather than repeating completed paths.

## Exact-SHA CI and verification boundary

- On `201d2c3a38e497414e16d64c5f474ed021b50697`, the LAN bridge/wireless settle workflow #52431611437 completed `success`. This exercises the current LAN source checker and policy regression path.
- At the latest exact-head Actions poll, this SHA had 30 workflow runs: 27 completed successfully, zero completed failures, and three still active. The active runs observed were Process inventory/lifecycle fail-closed #52431611377, XY-C1 Firmware Validation #52431611260, and AI handoff documentation #52431611337. Recheck their terminal states before claiming a clean full matrix.
- The preceding LAN checker-only repair SHA `b16e8fb35b85552455f5bbc3f27314776db76bde` also passed its LAN workflow #52431265444.
- XY-C1 firmware validation #52427786259 passed on source SHA `8836bd783347317022a95e45ae674296e1d9b685`; this is not a build of the newer LAN source changes. The XY-C1 workflow on current main was still active at the last poll.
- Exact Actions results are not local test or physical-device results. No local firmware compilation, router boot, network interoperability test, or hardware verification is claimed.

## Active task

Finish the LAN teardown/restart audit in `trunk/user/rc/src/net_lan.c`, concentrating on the DNSMasq lifecycle lock's failure paths. In `full_restart_lan()`, trace every lock acquire/release and every early abort/restore branch. Verify each path releases the lock exactly once, preserves the release errno, does not call a helper whose name/contract requires the lock after it has been released, and does not restart DNSMasq while another lifecycle operation can race. Compare the contract against `dnsmasq_lifecycle_lock.h`, `services_ex.c`, and the existing LAN/DNSMasq regression tests. If a concrete violation exists, implement the source fix and targeted test in one atomic commit.

## Exact first action for the next GPT

Fetch live `main` and inspect the exact-head Actions state for `201d2c3a38e497414e16d64c5f474ed021b50697`. Then read the full `full_restart_lan()`, `dnsmasq_lifecycle_lock.h`, and the locked DNSMasq start/stop helper implementations together; map every lock-release branch before changing code. Do not repeat startup recovery, procfs identity work, the PID 1 audit, or the already-completed VPN-stop errno fix without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending any development session, inspect live main, record the exact commit SHA, test outcomes and per-SHA Actions states, and leave the next concrete source task. Never mark PENDING as PASS or infer CI results from a nearby SHA.

1. Before every write, fetch live main and use that SHA as the parent.
2. Create all changed blobs and one complete Git tree, then one commit. Update main with `force=false` and `expected_sha=<parent>`. Never force-push or create per-file intermediate commits.
3. For every source/test commit, inspect Actions for that exact commit SHA. PASS permits the next task; FAIL requires diagnosis and repair; PENDING does not block independent work.
4. Keep the backup branch read-only. Preserve architecture, compatibility, safety and necessary regression requirements.
