# Cross-session developer handoff

## 2026-12-31 — latest continuation: finish LAN soft-bridge snapshot consumption

- Parent main SHA: `88c27cd75dd783d15eb98d105a7546bc1e39e12a`. LAN soft-bridge selector, IGMP/M2U switches and optional LAN MAC are now captured under one checked NVRAM generation. This follow-up selects the MAC pointer immediately after bridge-mode validation, before VLAN interface probing, and the VLAN creator consumes that pointer.
- The prior exact-head WAN route run #53006125315 was still queued; other checks were queued/in progress. The new commit's exact-head Actions must confirm source checker and C regression.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local C/Python test, firmware L3 or router L4 is claimed.

## Current source task / next actions

1. Inspect exact-head WAN route, WAN teardown and WAN DHCP callback Actions; fix only concrete log-backed failures.
2. Continue checking other WAN/LAN bridge topology consumers for split-generation reads.
3. Continue independent source tasks while Actions are pending. Firmware L3 and physical-router L4 require separate evidence.

## This session's source commit

- THIS COMMIT, parent `88c27cd75dd783d15eb98d105a7546bc1e39e12a`: select the LAN MAC from the validated soft-bridge snapshot before VLAN inspection and strengthen the source checker to enforce that order. No additional NVRAM reads.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; resolve THIS COMMIT from live ref next recovery.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 closed/unmerged.
- Continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`, indexed `docs/dev-log` archives.

## Active task — WAN VLAN bridge configuration

Soft-bridge mode, IGMP, M2U and optional LAN MAC use one checked transaction. The MAC pointer is selected before interface inspection. Continue reviewing `config_soft_bridge_wan_internal()` and remaining bridge callers for mixed configuration generations before mutation.

## Exact first action for the next GPT

1. Fetch live `main` and exact-head Actions; prioritize WAN route, WAN teardown and WAN DHCP callback.
2. Inspect failure job logs and fix only evidenced defects.
3. Resume NVRAM generation review across remaining bridge calls; no repeated split-read work.

## Verification boundary

- Parent `88c27cd75dd783d15eb98d105a7546bc1e39e12a` Actions were pending/in progress at last observation. Source-contract ordering was checked from fetched code; no local tests ran.
- This commit requires exact-head WAN route Actions. No XY-C1 firmware Build/TRX/artifact or physical router result is claimed.

## Completed work to avoid repeating

- IPTV mode/settings and WAN bridge selected VID/priority use checked transactional snapshots.
- LAN soft-bridge selector, IGMP/M2U and LAN MAC now use one transaction. Old independent reads are removed.
- PPP, DNSMasq, MiniUPnP and process-lifecycle historical fixes remain in detailed dev log. Backup remains frozen.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live repository state and reconcile exact current SHA and Actions before ending. Preserve next task, test evidence and unresolved CI. Avoid no-op commits.

# Cross-session execution mandate

Continue repository implementation across conversations. Pending Actions do not block independent work. Build one complete Git tree and one commit per multi-file logical change; update main with force:false and expected_sha. Never force-push, mutate the backup or expose partial commits. Keep newest-first dev-log records and archive history losslessly with exact index metadata. Never claim unobserved tests, firmware or hardware results.
