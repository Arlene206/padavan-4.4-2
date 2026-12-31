# Cross-session developer handoff

## 2026-12-31 — latest continuation: isolate LAN soft-bridge snapshot from VLAN-only inputs

- Parent main SHA: `e2bbb09d2e132878bd9084bc3ba120d9c9097641`. The checked snapshot path now avoids reading `vlan_filter` and `vlan_vid_cpu` when the caller requests only `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE`. Those values do not participate in LAN bridge membership or multicast setup, so their errors must not block this operation.
- Soft-bridge regressions now provide malformed VLAN-only settings and assert the bridge snapshot succeeds with only its own keys read. The same generation, disabled-MAC and read-failure tests remain.
- Parent WAN route #53006483375 and AI handoff #53006483398 were in progress at last poll. Check this commit's exact-head Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local tests, firmware L3 or router L4 are claimed.

## Current source task / next actions

1. Inspect exact-head WAN route, WAN teardown and WAN DHCP callback Actions; repair concrete failures.
2. Continue checking other bridge transitions for split-generation NVRAM reads.
3. Pending Actions do not block independent source work.

## This session's source commit

- THIS COMMIT, parent `e2bbb09d2e132878bd9084bc3ba120d9c9097641`: remove unnecessary VLAN filter/CPU VID dependencies from soft-bridge-only snapshots and strengthen tests/checker to guarantee this isolation.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`; branch `main`; resolve new head from live ref.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 closed/unmerged.
- Continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md` and indexed archives.

## Active task — WAN VLAN bridge configuration

LAN soft-bridge mode, IGMP, M2U and optional MAC are read in one checked transaction. The soft-bridge-only request does not read unrelated VLAN selector, CPU VID or port settings. MAC is selected before interface probing. Continue reviewing remaining bridge consumers only.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head WAN route/teardown/callback Actions.
2. Inspect exact failed job logs; do not reintroduce VLAN-only reads in soft-bridge mode.
3. Continue source audit for other topology changes using multiple NVRAM generations.

## Verification boundary

- Parent `e2bbb09d2e132878bd9084bc3ba120d9c9097641` WAN route and AI handoff were pending at last poll.
- This commit strengthens host C regressions and the checker, but no local test was run. Exact-head WAN route Actions must confirm.
- No firmware Build/TRX/artifact or physical-router test is claimed.

## Completed work to avoid repeating

- IPTV settings and WAN bridge VID/priority are captured transactionally.
- LAN soft-bridge mode/IGMP/M2U/MAC now share one transaction and ignore unrelated VLAN-only settings.
- Historical PPP/DNSMasq/MiniUPnP/daemon work remains in the dev log.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, preserve the source SHA, exact-head Actions, test evidence and first next action.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not stop independent work. Make one complete tree and one commit per multi-file logical fix. Every logical task lands as one atomic main commit; update main non-forced with expected_sha. Never force-push or mutate frozen backup. Record actual tests/Actions, preserve and index history, and never claim unobserved results.
