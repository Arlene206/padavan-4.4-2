# Cross-session developer handoff

## 2026-12-31 — latest continuation: fix callback source-test assertion scope

- Parent main SHA: `bec8dbe133c4eb85ef7c28db88aedcc589cd177c`; the production mode-range guard and C regression are already committed there. This slice fixes only the callback workflow's early test-file assertion.
- Exact callback #53005384586 failed at inline Python line 1512 with `NameError: static_test`, because the assertion appeared before `static_test` assignment at line 1540. All earlier test/build steps in that job passed, including the static IPTV startup regression. The assertion now reads the test file directly.
- Parent WAN route #53005384948 and WAN teardown #53005384619 were in progress at last poll; Process inventory #53005384722 and AI handoff/workflow-size checks were pending. Verify this commit's exact-head Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local tests, firmware L3 or router L4 are claimed.

## Current source task / next actions

1. Inspect this commit's WAN DHCP callback, WAN route, WAN teardown, AI handoff and workflow-size Actions against its exact `head_sha`; fix any concrete failures from their own logs.
2. Continue review of remaining WAN bridge/VLAN snapshot consumers in `config_vinet_wan()`, `config_soft_bridge_lan()` and `launch_viptv_wan()`. Check that each topology transition uses a generation-consistent set of selectors, VID/priority and dependent values before mutation.
3. Do not block on pending Actions. Host regressions do not imply firmware L3; L3 requires Build, TRX verification and artifact upload on the same source SHA. Wireless DBDC and router L4 are separate.

## This session's source commit

- THIS COMMIT, parent `bec8dbe133c4eb85ef7c28db88aedcc589cd177c`: corrects the callback workflow's mode-regression test assertion to read the file before the later `static_test` binding. No production source change.
- Parent production fix `bec8dbe133c4eb85ef7c28db88aedcc589cd177c` rejects IPTV modes outside 0..2 and includes the C regression plus shared source-contract checks.
- The older 100 development-log records are preserved in indexed `docs/dev-log/2026/12/part-099.md`; root `dev_log.md` currently has 20 dated entries plus this record.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this slice: `bec8dbe133c4eb85ef7c28db88aedcc589cd177c`; resolve THIS COMMIT from live main at next recovery.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- Canonical continuity files are `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`, and indexed `docs/dev-log/YYYY/MM/part-NNN.md` shards.

## Active task — WAN IPv4/IPTV and bridge/VLAN snapshot consistency

IPTV mode plus static address/netmask/gateway and WAN MAC are read in one checked transaction; only 0 (DHCP), 1 (ZeroConf), and 2 (Static IP) are accepted. Static values are validated/copied before VLAN probe or old-VLAN cleanup. The WAN bridge configuration snapshots the selected LAN port VID/priority values before creating VLANs. Continue checking the remaining LAN/WAN bridge consumers for mixed-generation reads and fail-closed behavior.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect only push Actions whose `head_sha` equals that SHA; prioritize WAN DHCP callback, WAN route and WAN teardown.
2. For each FAIL, read the exact failed job log; do not repeat the already corrected compact-offset or `static_test` ordering bugs.
3. Continue the source review of `config_soft_bridge_lan()` and other remaining bridge consumers. Add a coherent snapshot and regression only if the mixed-generation risk is confirmed in a complete call path.

## Verification boundary

- Parent `bec8dbe133c4eb85ef7c28db88aedcc589cd177c`: callback #53005384586 failed only at an inline Python `NameError` after all preceding compile/regression steps passed; WAN route #53005384948, WAN teardown #53005384619, Process inventory #53005384722 and documentation-size checks had not completed at last poll.
- The production IPTV mode guard and negative/above-range regression are in the parent; the callback failure was an assertion-scope error. This commit changes only the workflow and docs.
- No local C/Python test, firmware Build/TRX/artifact or physical-router test is claimed.

## Completed work to avoid repeating

- WAN IPTV settings and bridge selected-LAN VID/priority values use generation-consistent checked NVRAM snapshots; unsupported IPTV startup modes fail closed.
- Static IPTV snapshot checks and callback workflow checks were aligned with the transactional implementation. Previous PPPoE-MWAN, PPP endpoint/IPv6 teardown, DNSMasq/UDPXY/XUPnPD and Process/daemon lifecycle work remains in the detailed development log.
- Keep the backup frozen and do not reopen PR #1.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending, then reconcile exact current SHA and relevant Actions.

Before context exhaustion, preserve the first actionable task, source SHA, test evidence and unresolved CI boundary. Use one atomic main commit per logical source/test or justified documentation repair. Do not create no-op commits. A relevant exact-head Action moving from PENDING to PASS/FAIL must be reconciled before handoff.

# Cross-session execution mandate

This repository is one continuous development stream across GPT conversations. Continue implementation instead of stopping at analysis or documentation. A pending Actions run is not a stop condition.

- For multi-file work, create all blobs, one complete Git tree and one commit with the current main parent; update main using `force:false` and `expected_sha`.
- Never force-push, mutate the frozen backup, or expose a multi-file half-commit. If an expected-SHA update is rejected, inspect live main and rebuild.
- Every source or justified documentation commit gets a newest-first `dev_log.md` record with parent/result SHA or THIS COMMIT, changed paths, defect/fix, actual tests, exact Actions, risks and next action.
- Preserve historical records and index archived shards with exact byte count and Git blob SHA. Do not claim unobserved tests, firmware artifacts or hardware results.
