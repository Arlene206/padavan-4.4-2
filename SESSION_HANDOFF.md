# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `80f172cafca549a02b2a09433c4af0977996db8e` (`fix(rc): keep switch status macro in scope`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Production linker blocker fixed in main SHA `80f172cafca549a02b2a09433c4af0977996db8e`: the premature `#undef RC_BRIDGE_CAPTURE_STATUS` after `init_bridge()` was removed so subsequent `switch_config_link()`, `switch_config_storm()`, `switch_config_vlan()` and runtime VLAN restart callers are expanded correctly. `scripts/check_bridge_init_waits.py` now guards the macro's scope.
- Evidence motivating the fix: exact f98 XY-C1 #52168255691 and DBDC #52168255669 failed at the RC link with undefined references to `RC_BRIDGE_CAPTURE_STATUS`; JCG-836PRO was the failing DBDC board while JCG-Q10Pro had not completed at the last poll. These are source compile/link failures, not test harness errors.
- Exact 832 WAN route #52168724325 passed the checked WAN-PVID, bridge membership, VLAN topology fail-closed and IPv6-gate executables, then failed only at the inline policy contract because it expected direct `return ops->set_bridge_mode(...)` and `return power_wan(1)`. Production now captures/normalizes both callbacks. This slice updates those two obsolete assertions to require the errno-normalized policy calls.
- Exact 80f Actions at last poll: LAN bridge and wireless settle wait #52169373750 completed PASS; XY-C1 #52169373788 and DBDC #52169373805 were building; WAN route #52169373593 was still running through its compiled regressions; Process lifecycle #52169373669 and Process inventory #52169373865 were queued/running; remaining host workflows were queued or in progress. These statuses are exact-head only and are not PASS claims.
- Exact 1e3 host Actions had AI docs, HTTPD, 802.1x, workflow-size guard and completed MiniUPnP checks PASS; Process #52169024269 was still in progress when superseded. f98 XY/DBDC failures remain diagnosis evidence only; they do not represent the fixed 80f source.
- Older production-input SHA `549050e971202a57b9bc327584ed430d42c82bfd` has complete XY-C1 and both JCG DBDC Build/TRX/binary/artifact passes. They validate SHA 549 only. No physical router L4 validation is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-head WAN route, Process lifecycle, XY-C1 and DBDC Actions after the macro-scope fix and WAN checker repair. Require all source and host regressions to pass, then verify Build + TRX/binary checks + artifact upload on the same SHA for XY-C1 and both JCG boards.
2. If a board still fails, inspect the first causal compiler/linker error and implement a source fix. Do not reuse SHA 549 artifacts as validation for later source.
3. Continue the PVID error audit from `phy_vlan_pvid_wan_get()` through `switch_status_vlan_pvid_read_error()`, `restart_switch_config_vlan()`, and PID1 action-result merging. Verify negative error convention, errno preservation and first-error precedence; add focused regression coverage if a real loss exists. Keep main-only complete-tree commits with non-forced expected-SHA updates and leave backup immutable.
