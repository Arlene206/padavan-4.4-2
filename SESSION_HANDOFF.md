# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `a158282880d1e6ec1bb935d1a2586bdf5f4c6134` (`test(rc): align errno capture regression contracts`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Production source slice `df1f65c04c666e874c5db76dffe676e3ac825d16` normalized switch return conventions (`-1/errno` and Linux-style `-errno`) and captured errno at bridge caller/callback boundaries. Exact-head Process inventory #52167116096 PASSed.
- Exact a158 bridge #52167934674 passed GNU89/ASan/UBSan bridge policy tests, then its final checker failed at line 101 because `rc_bridge_init_switch_phy_reconcile()` now invokes `rc_bridge_init_switch_power_status(power_all, 1)` rather than directly calling `power_all(1)`. This checker expectation is updated.
- Exact a158 WAN route #52167934568 passed checked-WAN-PVID sanitizer, bridge ownership, VLAN topology fail-closed and IPv6 gating tests, then its source checker failed at line 586 because it still expected direct `switch_config_vlan(0)` instead of the capture wrapper. The checker is updated, and its WAN restore callback assertion now follows the same normalization helper.
- Exact a158 AI handoff docs #52167934526, Wireless radio #52167934596, Firewall Startup #52167934659, HTTPD Security #52167934699, Switch CLI #52167934593, and the MiniUPnP, 802.1x and workflow-size checks all PASS. Process inventory #52167934561 and XY-C1 firmware #52167934525 were still IN_PROGRESS at last poll.
- Independent exact-source production validation completed on SHA `549050e971202a57b9bc327584ed430d42c82bfd`: XY-C1 run #52166221221 PASSed Build XY-C1, TRX verification and artifact upload; DBDC run #52166221470 PASSed both JCG-Q10Pro (MT7915_DBDC) and JCG-836PRO (MT7615_DBDC) cross-build, TRX/binary verification and artifact uploads. Their artifacts are attached to SHA 549; they do not represent later source changes. Physical router L4 remains unverified.
- The runtime VLAN restart's final best-effort WAN re-quiesce still called `phy_ports_wan_power(0)` directly, which could leak Linux-style negative errno into diagnostics. This slice routes that cleanup callback through `rc_bridge_init_switch_power_status()`; the existing policy regression already exercises negative-errno normalization at this helper boundary, and the WAN checker now requires the wrapper.
## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-head bridge, WAN route, Process inventory and XY-C1 Actions for the commit produced by this slice. Require the bridge switch-power checker and runtime VLAN restart checker to pass; do not treat Process/XY-C1 while pending as complete.
2. The older production-input SHA `549050e971202a57b9bc327584ed430d42c82bfd` has exact-SHA firmware validation: XY-C1 #52166221221 PASSed Build, TRX and artifact upload; DBDC #52166221470 PASSed both board builds, TRX/binary verification and both artifact uploads. This validates SHA 549 only. Inspect exact artifact IDs in Actions if download/review is needed.
3. Continue the switch ABI audit in `restart_switch_config_vlan()` and `full_restart_wan()`: trace PVID read failures, cleanup error precedence, WAN PHY restoration and caller-visible first status. Preserve main-only atomic complete-tree commits, expected-SHA non-forced updates, and immutable backup.

