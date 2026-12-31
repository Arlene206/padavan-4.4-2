# Cross-session developer handoff

## 2026-12-31 — latest continuation: snapshot LAN soft-bridge configuration as one generation

- Parent main SHA: `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`. `config_soft_bridge_lan()` previously read `ether_igmp`, `ether_m2u`, `wan_stb_x` and `lan_hwaddr` separately, then used them together during a bridge/VLAN transition. A UI update could therefore mix generations.
- Added `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE`: one checked NVRAM transaction captures bridge mode, multicast switches and (only when bridge mode is enabled) LAN MAC override. Read or close failure invalidates the complete snapshot. The call path validates the selector before probing/changing the interface.
- C regression cases cover generation stability despite a concurrent mutation, no MAC read on disabled bridge, and failure close/output clearing. Shared source checker now enforces the snapshot use and bans the old independent reads.
- Parent `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`: all exact-head Actions PASS, including WAN DHCP callback #53005627917 and AI handoff #53005627865. This commit's WAN route job will execute the new host regression; no local C test was run.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. Firmware L3 and router L4 are NOT VERIFIED.

## Current source task / next actions

1. Inspect exact-head WAN route, WAN teardown and WAN DHCP callback Actions for this commit; repair only concrete failures from their logs.
2. Continue examining any remaining LAN/WAN bridge topology consumers for selectors and dependent values that are fetched in separate NVRAM generations before mutation.
3. Do not wait on pending Actions. Firmware L3 still requires Build, TRX verification and artifact upload on the same source SHA; physical-router L4 is separate.

## This session's source commit

- THIS COMMIT, parent `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`: makes LAN soft-bridge configuration generation-consistent by extending the checked WAN VLAN snapshot policy, refactoring `config_soft_bridge_lan()`, adding focused C tests and updating the source checker.
- This source fix and its regression/checker/log/handoff are to be committed in one complete Git tree and one commit; no intermediate file commits or backup changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this slice: `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`; next recovery must fetch the live head.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- Canonical continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`, and indexed `docs/dev-log/YYYY/MM/part-NNN.md`.

## Active task — WAN VLAN bridge configuration

LAN soft-bridge mode, IGMP snooping, multicast-to-unicast and optional LAN MAC override now come from one checked NVRAM generation. WAN IPv4/IPTV selectors and dependent VID/priority values are already covered by their own snapshot paths. Continue checking only remaining topology transition consumers, especially WAN soft-bridge isolation and other call paths that construct VLANs from separate settings.

## Exact first action for the next GPT

1. Fetch live `main`; inspect push Actions for that exact `head_sha`, prioritizing WAN route and teardown.
2. On failure, read the exact job log and fix the demonstrated source or contract defect. Do not repeat the LAN soft-bridge split-read repair.
3. Resume the bridge/VLAN source review from current main and add an atomic source+regression commit only for a confirmed issue.

## Verification boundary

- Parent `aa23cd6b8ae7343eb439da5cabe7f6729789ec8b`: all 11 exact-head workflows/checks completed PASS, including WAN DHCP callback #53005627917, workflow-size #53005627889 and AI handoff #53005627865.
- Current source change has structural checks in this preparation, but no local C compiler or test execution is available. Exact-head WAN route Action must run the added C regressions.
- No XY-C1 firmware Build/TRX/artifact upload or physical-router test is claimed.

## Completed work to avoid repeating

- Static IPTV configuration is captured and validated transactionally; unsupported IPTV modes fail closed.
- WAN VLAN/bridge selected-port VID/priority settings are read consistently, and LAN soft-bridge selector/multicast/MAC values now use the same transaction.
- PPPoE-MWAN cleanup, PPP endpoint/IPv6 teardown, DNSMasq/UDPXY/XUPnPD snapshots and Process lifecycle work remain in detailed development logs. Revisit only with new failure evidence.
- Preserve frozen backup and do not reopen PR #1.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending, then reconcile exact current SHA and relevant Actions.

Preserve first actionable task, source SHA, real test evidence and unresolved CI boundary before context exhaustion. Use one atomic main commit for each logical source/test change. Do not create no-op commits. A relevant exact-head Action moving from PENDING to PASS/FAIL must be reconciled.

# Cross-session execution mandate

Continue implementation as one continuous repository development stream. A pending Actions run is not a stop condition.

- For multi-file work, create all blobs, one complete Git tree and one commit with the current main parent; update main with `force:false` and `expected_sha`.
- Never force-push, mutate the frozen backup, or expose multi-file partial commits. If expected SHA fails, inspect live main and rebuild.
- Every source/documentation commit gets a newest-first dev-log entry with parent/result SHA or THIS COMMIT, paths, defect/fix, actual tests, exact Actions, risk and next action.
- Preserve old records and index any archived shard with exact byte count and Git blob SHA. Never claim unobserved tests, firmware artifacts or hardware results.
