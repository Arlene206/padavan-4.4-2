## 2026-12-28 continuation checkpoint

- Live `main` before this handoff commit: `ca459d78abefe991a475db715668162641b3b5bf`. Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains the previously read-only reference; do not move it.
- Storage startup errno product fix: `8ce2f29e2b12b6ebce98326cab962fa2a842be05`. It captures the first failing daemon/firewall-start errno across all seven independent service starts and restores that errno on nonzero aggregate return. C policy regression passed in the exact Actions runs.
- Checker-only follow-ups: `194a5aede3286882c692c5429c81425d84ab986b` fixed the ambiguous `start_stor_apps()` source signature; `e3fd4ce62436408675c0783050fdd5f0baa52e30` fixed whitespace normalization in the expected header signature. These do not change production C behavior. The next GPT must poll exact-head Actions for `e3fd4ce62436408675c0783050fdd5f0baa52e30` and record whether the source checker now reaches PASS; the prior exact runs failed only in the Python checker after the C policy regression passed.
- Earlier Inadyn fix `fe69f3ee7f46b727352a0c017ef0feb4eda326f4`, Firefly PR path-filter fix `f59c204f2f2ab84c6426b1f19a66f02476b90548`, and DNSMasq/LAN regression checkpoint `78355a1c8a7f1d770ceadb211d204b49e7752c95` remain completed slices.
- Active next task: continue reviewing `safe_remove_stor_device()` and `safe_remove_all_stor_devices_with_snapshot()` rollback, retry-marker, queued PID 1 restart and `storage.lock` release paths. Do not redo startup recovery or repeat the completed LAN DNSMasq / Inadyn / Firefly work.

# Current authoritative handoff — 2026-12-28

## Current repository state

- Live `main` parent of this source slice: `3b652bb50d188a346b4d535ee7930694955da9b8`. Latest product source before this slice: `fe69f3ee7f46b727352a0c017ef0feb4eda326f4`; Firefly PR path-filter correction `f59c204f2f2ab84c6426b1f19a66f02476b90548` and handoff/CI checkpoint `3b652bb50d188a346b4d535ee7930694955da9b8` follow it.
- Superseded test-integration draft `305cd6dd7b4227eafea4331fddd090946ebb82bd` is historical and invalid; the reconstructed DNSMasq lock regression at `78355a1c8a7f1d770ceadb211d204b49e7752c95` passed exact-head checks.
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

### Inadyn executable-filtered process inventory

- `fe69f3ee7f46b727352a0c017ef0feb4eda326f4` fixes the all-decoy filter case in `inadyn_process_inventory_scan()`: after rejecting same-name candidates that are not the installed `/bin/inadyn`, the empty snapshot's identity array is released before publishing ABSENT. This restores the generic lifecycle invariant (`count == 0`, `items == NULL`) so `stop_ddns_locked()` does not misclassify a valid no-Inadyn state as UNKNOWN.
- Added retained-identity, all-decoy release-callback, invalid-count and generic lifecycle snapshot-invariant regressions; extended `scripts/check_inadyn_lifecycle.py`.
- Exact Inadyn workflow #52436858308 passed on this SHA. The broader source SHA matrix had 27 successful runs and three still active at the last poll (see below).

### Firefly pull-request CI coverage

- `f59c204f2f2ab84c6426b1f19a66f02476b90548` adds `firefly_process_identity_policy.h` and `tests/firefly_process_identity_policy.c` to the `pull_request.paths` filter in `.github/workflows/firefly-config-stability.yml`. The push filter already covered these paths, but PR changes to either file alone could skip the Firefly executable-identity regression.
- Exact-head Firefly configuration/identity workflow #52437710356 passed; all four push-triggered checks on this SHA passed. This commit changes CI path coverage only, not router C source behavior.
### LAN restart teardown and errno preservation

- `ab23b7c1f2b78ff7745475ba3cc8e99377b12779` — `full_restart_lan()` now clears errno before the VPN-server preflight stop, captures its negative-status errno, and preserves that cause on abort rather than replacing it with generic EIO.
- `6f26c5c109902f4507b54f2e97ec147572eb31f0` — the common LAN restart status recorder captures errno before logging and normalizes negative operation statuses into the first-error accumulator, so later restoration/cleanup steps cannot overwrite the original cause.
- `b16e8fb35b85552455f5bbc3f27314776db76bde` — repaired the LAN source checker after the first checker-only run exposed stale variable/helper references. The LAN policy regression passed on this SHA.
- `201d2c3a38e497414e16d64c5f474ed021b50697` — diagnostics now print the normalized errno actually stored by the accumulator, rather than a potentially stale raw errno; the policy test verifies that a positive errno-style status overrides a different stale errno.
- The LAN teardown review covered AP rollback after DHCP/detect-WAN/route/bridge failure, router-mode interface restoration gating, conntrack/route/IPv6/bridge cleanup, DNSMasq absence/UNKNOWN checks, first-error accumulation, VPN/DNSMasq lock ordering and all five DNSMasq lifecycle-lock release paths. No production lock-order violation was found. The linker-injected unlock/close regression and all five source-contract paths passed exact-head CI on `78355a1c8a7f1d770ceadb211d204b49e7752c95`.

#### DNSMasq lifecycle-lock release audit

- Audited the complete `full_restart_lan()` control flow against `dnsmasq_lifecycle_lock.h` and the public/locked helpers in `services_ex.c`: one successful acquisition leads to exactly one release on each of five mutually exclusive paths. All `start_dns_dhcpd_locked()` / `stop_dns_dhcpd_locked()` calls remain under the lock; VPN and other lock-order-sensitive restoration happens after release. No production defect was found.
- Added deterministic linker-injected `F_UNLCK` and `close()` failure cases to `dnsmasq_lifecycle_lock.c`, plus source-contract assertions for all five release paths and errno capture before diagnostics. The DNSMasq lifecycle workflow now links the syscall wrappers.
- Exact-head DNSMasq lifecycle workflow #52435763391 on `78355a1c8a7f1d770ceadb211d204b49e7752c95` passed, including the GNU89/Werror linker-wrapped C regression and the extended five-branch LAN source checker. HTTPD security #52435763473 also passed its shared non-wrapper compile. The earlier malformed-YAML and test-integration failures are historical attempts only; no local firmware build or hardware result is claimed.


## Verification boundary and exact-SHA CI

- Source SHA `201d2c3a38e497414e16d64c5f474ed021b50697`: all 30 push-triggered runs are terminal (29 `success`, 1 `cancelled`, 0 `failure`, 0 active). LAN bridge/wireless #52431611437, Process lifecycle fail-closed #52431611377, Process inventory #52431611401, XY-C1 Firmware Validation #52431611260 and Wireless DBDC cross-build #52431611378 succeeded. AI handoff documentation #52431611337 was cancelled, not failed.
- Parent `main` SHA `a3c39f980458bf23412d6def9b451a95b7ddab46`: all 8 push-triggered runs completed successfully, including AI handoff documentation #52434047846.
- Regression SHA `0fb956e4ceaf17ae95fac3e7a8ce019ce3939d2d`: 11 push runs reached terminal state, 9 success and 2 failure. AI handoff contract #52435057967 and workflow-size guard #52435057922 passed. DNSMasq lifecycle #52435058008 ran its C tests and earlier policy checks successfully, then the extended LAN source checker failed because the normal-path test slice omitted the `release_status =` prefix. HTTPD security #52435057863 failed its shared DNSMasq lock-test compile because the newly added `__wrap_fcntl` / `__wrap_close` referenced linker-only `__real_*` symbols unconditionally, while that workflow compiles the same test without `--wrap`. The remaining 9 workflows passed.
- The preceding `794a013cee73ef3e387a3a1ae2ee3487158c5b8e` run #52434918649 created zero jobs due invalid YAML indentation; it did not execute tests. The `0fb956e` run is the actionable test evidence: fix the normal-path source slice and gate syscall wrappers/injected cases behind `DNSMASQ_LIFECYCLE_LOCK_TEST_WRAP_SYSCALLS`, enabled only in the dedicated DNSMasq workflow. The HTTPD workflow can then continue compiling the baseline cross-process test without linker wrappers.
- Parent SHA `a3c39f980458bf23412d6def9b451a95b7ddab46` had 8/8 push workflows pass. Source SHA `201d2c3a38e497414e16d64c5f474ed021b50697` had 30 terminal push runs (29 success, 1 cancelled, no failures). Those parent results do not replace exact validation of the regression commits.
- Commit `305cd6dd7b4227eafea4331fddd090946ebb82bd` is superseded and must not be treated as validated: a pre-CI source review found duplicated unconditional wrapper definitions and a truncated child-lock statement in that transient draft. The new follow-up reconstructs the test from the intact `0fb956e` version and guards the optional fault-injection code. Validate only the new exact SHA.
- Exact main SHA `78355a1c8a7f1d770ceadb211d204b49e7752c95`: all 14 push-triggered Actions runs completed successfully (14 success, 0 failure, 0 cancelled, 0 active). This includes DNSMasq lifecycle #52435763391, HTTPD security #52435763473, Process lifecycle inventory #52435763479, XY-C1 Firmware Validation #52435763388, 802.1x #52435763374, AI handoff #52435763410 and NVRAM audit #52435763424.
- Exact source SHA `fe69f3ee7f46b727352a0c017ef0feb4eda326f4`: 30 push runs total; 29 completed successfully, 0 failed, 0 cancelled, and one remained `in_progress` at the latest poll: Process inventory/lifecycle regression #52436858392. Wireless DBDC production cross-build #52436858118 and XY-C1 Firmware Validation #52436858435 completed successfully. Inadyn fail-closed lifecycle #52436858308 passed, as did NVRAM transaction boundary audit #52436858458 and AI handoff #52436858328.
- Exact main SHA `f59c204f2f2ab84c6426b1f19a66f02476b90548`: all four push-triggered Actions passed (4 success, 0 failure/cancelled/active): Firefly configuration/identity #52437710356, HTTPD security #52437710351, AI handoff #52437710238, workflow file-size guard #52437710261. This validates the Firefly pull-request path-filter edit on push; actual PR path-filter matching is addressed by the workflow configuration itself.
- No local firmware build, router boot, network interoperability test or physical-device verification is claimed.

## Active task

Review `safe_remove_stor_device()` / `safe_remove_all_stor_devices_with_snapshot()` rollback and error propagation after this start-errno fix. Trace stop failure, unmount failure, queued PID 1 restart, Optware retry-marker handling and `storage.lock` release. Compare rollback gating against existing storage eject/hotplug policies and callers; change source only for a reproducible transaction-state or errno defect, add a focused regression, and verify the exact SHA.

## Exact first action for the next GPT

Fetch exact-head Actions for the storage start/stop errno regression commit and inspect its test/checker steps. Verify all seven `start_stor_apps()` stages clear errno before invocation, capture the first failed stage before diagnostics/probes, and restore it on a nonzero aggregate return. The pending Process inventory run #52436858392 on `fe69f3e` is independent; it should not block work. Then inspect the safe-removal rollback paths and their retry/marker state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending any development session, inspect live main, record the exact commit SHA, test outcomes and per-SHA Actions states, and leave the next concrete source task. Never mark PENDING as PASS or infer CI results from a nearby SHA.

1. Before every write, fetch live main and use that SHA as the parent.
2. Create all changed blobs and one complete Git tree, then one commit. Update main with `force=false` and `expected_sha=<parent>`. Never force-push or create per-file intermediate commits.
3. For every source/test commit, inspect Actions for that exact commit SHA. PASS permits the next task; FAIL requires diagnosis and repair; PENDING does not block independent work.
4. Keep the backup branch read-only. Preserve architecture, compatibility, safety and necessary regression requirements.
