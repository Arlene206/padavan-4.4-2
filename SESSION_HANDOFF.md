# Cross-session developer handoff

## 2026-12-31 — latest continuation: reject unsupported IPTV startup modes

- Parent main SHA: `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`. `wan_viptv_config_snapshot_read()` reads `viptv_mode` and, for Static IP, address/netmask/gateway plus WAN MAC in one checked NVRAM transaction. This slice rejects mode values outside 0..2 before dependent reads, closes the transaction, and returns no partial snapshot.
- Parent callback workflow #53004604750 failed at inline source assertion 1494 because it sliced raw source using compact-string offsets. Commit `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131` corrected that assertion; its exact callback run #53004971529 was queued at last check. Parent AI handoff #53004604719 and workflow-size #53004604706 passed.
- Exact first action: inspect this commit's WAN DHCP callback, WAN route, WAN teardown and AI handoff Actions using exact `head_sha`; resolve FAILs from their own job logs. Pending unrelated runs do not block independent work.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local C/Python test, firmware L3 or router L4 is claimed.

## Current source task / next actions

1. Verify exact-head WAN DHCP callback, WAN route, WAN teardown and AI handoff Actions for this atomic commit. The callback workflow checks the transactional IPTV snapshot and invalid-mode regression.
2. Continue the WAN bridge/VLAN snapshot review in `config_vinet_wan()` and `launch_viptv_wan()`: dependent selectors, VIDs and priorities must remain from one NVRAM generation before topology mutations. Implement only evidenced defects with focused tests.
3. Host regressions and Actions do not imply firmware L3; L3 requires Build, TRX verification and artifact upload on the same source SHA. Wireless DBDC and router L4 are separate evidence.

## This session's source commit

- THIS COMMIT, parent `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`: reject persisted IPTV mode values outside 0..2; add negative/above-range C regressions; require the range check in the shared WAN checker and callback workflow.
- All code, tests, workflow, archive, index, log and handoff blobs are included in one complete Git tree and one main commit. No per-file intermediate commits or backup mutation.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this slice: `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`; resolve THIS COMMIT from the live branch during recovery.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- Canonical continuity files are `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, root `dev_log.md` and indexed `docs/dev-log/YYYY/MM/part-NNN.md` shards.

## Active task — WAN IPv4/IPTV and bridge/VLAN snapshot consistency

IPTV mode and associated static tuple/WAN MAC are captured under one checked transaction; only UI values 0, 1 and 2 are accepted. Static values are validated/copied before VLAN probing or stale-VLAN teardown. Static address configuration, NVRAM publication, default route and multicast startup preserve the static-start policy order. WAN bridge/VLAN selectors and selected LAN VID/priority values were moved to generation-consistent snapshots before topology changes. Continue checking remaining consumers.

## Exact first action for the next GPT

1. Fetch live `main` and inspect push Actions whose `head_sha` exactly matches it, prioritizing WAN DHCP callback and WAN route/teardown.
2. Read every failing job log; fix only the demonstrated defect and continue independent work while unrelated runs remain pending.
3. Continue WAN bridge/VLAN snapshot review from current source; do not repeat the mode-range guard or compact-offset correction.

## Verification boundary

- Parent `1a7c0ae0035ce3a2c8caf26b15359dfdf1304131`: AI handoff #53004604719 PASS; workflow-size #53004604706 PASS; callback run #53004971529 was queued after the compact-offset repair. Earlier callback run #53004604750 failed only in the Python source contract, after C regression steps passed.
- This commit adds a source guard and C regression, but no local C or Python execution was run. Its exact-head Actions must confirm behavior.
- No XY-C1 firmware Build/TRX/artifact, Wireless DBDC build, or physical-router test is claimed for this source SHA.

## Completed work to avoid repeating

- WAN static IPTV settings and bridge selected-LAN VID/priority use generation-consistent NVRAM snapshots. The stale VLAN, static IPTV and callback workflow source assumptions are reconciled in recent commits.
- PPPoE-MWAN cleanup, PPP endpoint validation, PPP IPv6 teardown fencing, DNSMasq/UDPXY/XUPnPD snapshots and Process/daemon lifecycle changes remain in detailed log history. Revisit only on new evidence.
- Preserve the frozen backup; do not reopen PR #1.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending, then reconcile the exact current source SHA and relevant Actions.

Before context exhaustion, preserve the first actionable task, source SHA, test evidence and unresolved CI boundary. Use one atomic main commit per logical source/test or justified documentation repair. Do not create a no-op commit. If the checkpoint facts and first action remain accurate, leave the file untouched. A relevant exact-head Action moving from PENDING to PASS/FAIL is checkpoint information and must be reconciled.

# Cross-session execution mandate

This repository is one continuous development stream across GPT conversations. Continue implementation, not just analysis or documentation. A pending Actions run is not a stop condition.

- One logical source/test task per atomic commit. For multi-file work, create every blob, one complete Git tree, one commit with current main as parent, then update main using `force:false` and `expected_sha`.
- Never force-push, mutate the frozen backup, or expose a multi-file half-commit. If expected-SHA update fails, inspect live main and rebuild; never force.
- For each source or justified documentation commit, add a newest-first log record with parent/result SHA (or THIS COMMIT), paths, defect/fix, actual tests, exact-head Actions, risks and next action.
- Preserve historical log records. Rotate only at protocol thresholds; index each shard with exact size and Git blob SHA.
- Do not claim tests, compilation, firmware artifacts or hardware results that were not observed.
