# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `c846bfe92f38f6a5d6b069310ddd1f99627aa2b1` (`test(rc): align bridge VLAN capture contracts`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Production commit `df1f65c04c666e874c5db76dffe676e3ac825d16` normalized switch return conventions (`-1/errno` and Linux-style `-errno`), captured errno at bridge caller/callback boundaries, and added GNU89 policy regressions. Exact-head Process inventory #52167116096 PASSed.
- df1f65 Actions exposed source-contract drift after intentional `RC_BRIDGE_CAPTURE_STATUS` conversions: bridge wait #52167116160 expected raw iNIC isolation; wireless radio #52167116002, Firewall Startup #52167116107 and WAN route #52167116041 expected direct `switch_config_vlan(1)`; HTTPD #52167115969 and Switch CLI #52167116078 expected direct runtime VLAN restart. Those checker markers are updated here.
- WAN VLAN policy checker also rejected the new per-callback errno capture/normalization sequence. It now verifies exactly three capture/normalize boundaries while retaining WAN quiesce, ordered rule application, fail-fast handling and bridge-mode-last checks.
- AI handoff docs #52167115968 failed because the mandatory `## Verification boundary` section had been dropped from the shortened handoff. Restored the complete prior handoff structure and retained the required checkpoint/governance rules. Parent c846's 12 exact-head push workflows were all QUEUED at last poll.
- No local compiler, MIPS/TRX/artifact or physical router result is claimed. Exact-head Actions after these checker repairs remain required.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-head Actions for `c846bfe92f38f6a5d6b069310ddd1f99627aa2b1` and this follow-up commit. Require bridge wait, guest LAN isolation, WAN route, Firewall Startup, HTTPD auth, Switch CLI and AI handoff docs to pass after the source-contract/structure repairs.
2. Verify same-SHA XY-C1 and DBDC firmware workflows independently. The 549 XY-C1 #52166221221 and DBDC #52166221470 runs had passed their host-side checks and were still building firmware; TRX and artifact upload had not been confirmed. Do not grant L3 unless Build, TRX and upload all PASS on one exact production-input SHA.
3. Continue the switch ABI audit around `phy_vlan_pvid_wan_get()`, especially `restart_switch_config_vlan()`, `full_restart_wan()` and switch CLI consumers. Trace negative errno across read failure, VLAN reconfiguration, WAN reconciliation and cleanup. Add focused regression coverage before changing call sites. Keep main-only atomic trees, expected-SHA non-forced ref updates, and the immutable backup unchanged.

