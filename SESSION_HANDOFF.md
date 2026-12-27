# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `832ec35870d85c35103bc9088b5c17b2c22bd5b7` (`test(rc): normalize WAN restart source checks`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Exact f98 bridge #52168255499 PASSed. Exact f98 WAN route #52168255440 passed checked-WAN-PVID, bridge membership, VLAN topology fail-closed and IPv6-disable tests but failed its final source check because a wrapped rc_bridge_init_switch_power_status() helper call was expected on one line. Fixed in SHA 832ec35870d85c35103bc9088b5c17b2c22bd5b7 with whitespace normalization.
- Exact f98 Process inventory #52168255489 failed only at step 132, embedded source checker line 396: it still asserted direct operation_status = switch_config_vlan(1) in PID1 init_bridge(). The same workflow contained three other stale contracts for that VLAN1 call, the policy callback final return, the runtime VLAN restart VLAN0 call/cleanup retry, and WAN restore helper. All known stale assertions are updated in this slice, including compacted whitespace for multi-line helper calls.
- f98 Process inventory before the failed source step passed procfs/PID identity, PID1 boot gates, Optware lifecycle, RWFS UBI/mount and Optware readiness integration, shared-library/RC integration and flash MTD prototype checks. Remaining later test steps were skipped after the failure.
- f98 XY-C1 #52168255691 had passed RC errno-helper include scope, RWFS/Optware integration and the other source contracts, with Build XY-C1 running and TRX/upload pending at last poll. DBDC #52168255669 had both JCG-836PRO and JCG-Q10Pro cross-builds running, TRX and uploads pending. NVRAM transaction #52168255456 and HTTPD Security #52168255417 completed PASS; other completed f98 network, wireless, switch, firewall, process inventory and doc checks mostly PASSed. The new 832 exact-head workflows were QUEUED at last poll.
- Older production-input SHA 549050e971202a57b9bc327584ed430d42c82bfd is fully firmware validated: XY-C1 Build/TRX/artifact upload PASS; DBDC both JCG board builds, TRX/binary checks and artifact uploads PASS. Those artifacts apply to SHA 549 only. No physical router L4 result is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect the exact-head Process workflow on this commit. Require step 132's embedded LAN/VLAN/PID1 source-contract checks and the later downstream regressions to complete PASS. Also verify the queued exact 832 WAN route and AI docs workflows.
2. Re-poll exact f98 XY-C1 and DBDC firmware jobs. At last poll, XY-C1 build and both DBDC cross-builds were in progress, TRX/artifacts pending. Require Build, TRX and upload PASS on the same source SHA before L3 credit. SHA 549 already has full artifacts, but not for subsequent production changes.
3. Continue the caller error-propagation audit for phy_vlan_pvid_wan_get() from restart_switch_config_vlan() through full_restart_wan_with_start_status() and PID1 notification result merging. Confirm the negative PVID read return is intentionally preserved as the first action error; add focused tests if a conversion or overwrite defect is found. Keep complete-tree atomic commits on main with expected-SHA non-forced updates; backup stays immutable.

