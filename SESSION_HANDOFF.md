# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `b2db586082516352b879aca82a8c7cff5fc4042c` (`test(rc): align WAN switch callback contracts`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Production linker blocker is fixed in SHA `80f172cafca549a02b2a09433c4af0977996db8e`: the premature `#undef RC_BRIDGE_CAPTURE_STATUS` after `init_bridge()` was removed so later `switch_config_link()`, `switch_config_storm()`, `switch_config_vlan()` and runtime VLAN restart callers are expanded correctly. `scripts/check_bridge_init_waits.py` guards macro scope.
- Exact f98 XY-C1 #52168255691 and DBDC #52168255669 failed the RC link with undefined references to `RC_BRIDGE_CAPTURE_STATUS`; JCG-836PRO was the failing DBDC board. The root cause was the premature preprocessor `#undef`, not the firmware toolchain.
- Exact 832 WAN route #52168724325 passed all checked WAN-PVID, bridge membership, topology fail-closed and IPv6-gate executables, then failed an obsolete bridge policy source assertion. The assertion was updated in b2db, but its new exact-head workflow run #52169604714 failed before scheduling any job because the second Python assertion in the embedded YAML block was accidentally written without the required ten-space block indentation. This follow-up restores the script indentation; no test PASS is claimed for b2db.
- Exact 80f actions at last poll: LAN bridge/wireless settle #52169373750 PASS; XY-C1 #52169373788, DBDC #52169373805 and WAN route #52169373593 were still in progress; Process regression #52169373669 and inventory #52169373865 were queued/in progress. They validate 80f only, not b2db or this repair.
- Exact f98 Process #52168255489 had failed outdated PID1 checker assumptions; 1e3 aligned the embedded tests. Exact 1e3 Process #52169024269 was in progress when superseded.
- Older SHA `549050e971202a57b9bc327584ed430d42c82bfd` has complete XY-C1 and both JCG DBDC Build/TRX/binary/artifact passes only for that SHA. No physical router L4 validation is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Verify the repaired exact-head WAN route workflow now parses and reaches the source-contract test, then require its C/sanitizer and inline checks to PASS. Poll Process, XY-C1 and DBDC exact-head workflows; firmware credit requires same-SHA Build + TRX/binary checks + artifact upload.
2. If the production builds fail, inspect the first compiler/linker error. Do not treat the b2db zero-job YAML failure as a source-code failure or a PASS.
3. Continue the negative-PVID error path audit through `switch_status_vlan_pvid_read_error()`, `restart_switch_config_vlan()`, and `rc_notify_merge_action_result()`. Verify errno and first-error precedence. Keep atomic complete-tree commits on main with non-forced expected-SHA updates; backup remains immutable.
