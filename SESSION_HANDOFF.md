# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `1e3beb65b57d26a27ab7dfd43f134a2e7a346db0` (`test(rc): align PID1 VLAN error contracts`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- A production build exposed a blocker that host policy tests/source checks had not caught: exact f98 XY-C1 #52168255691 and DBDC #52168255669 both failed while linking rc because net_lan.o referenced undefined symbol RC_BRIDGE_CAPTURE_STATUS from switch_config_link/storm. In net_lan.c the macro is defined at line 700, used by init_bridge(), then explicitly #undef'd at line 1391 before later switch_config_* functions at lines 1552 onward use it. The preprocessor therefore left later invocations as function calls.
- This slice removes the premature #undef and retains the macro for later switch configuration functions. The bridge source checker now rejects any premature #undef and verifies the macro remains in scope through switch_config_link(). The macro itself already declares its errno snapshot in its do/while block, so no caller-local state is required.
- Exact f98 bridge #52168255499 PASS; WAN route #52168255440 passed C tests but had a whitespace-only source assertion failure, addressed in 832. Process inventory #52168255489 passed RWFS/Optware integration and earlier PID1 checks, then failed stale source assertions; 1e3 updated the embedded workflow contracts. The current 1e3 Process exact-head job is pending and will be cancelled/replaced by this production fix if concurrency policy applies.
- Firmware validation on source f98 proves the failure: XY-C1 Build link error and DBDC JCG-836PRO link error both report undefined RC_BRIDGE_CAPTURE_STATUS; no L3 result. Earlier source SHA 549 had passed XY-C1 and both DBDC builds, but that does not cover later changes. All build artifacts for the newly fixed source must be regenerated.
- No physical router L4 result is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-SHA XY-C1 and DBDC Actions for this fix. Confirm the linker no longer sees RC_BRIDGE_CAPTURE_STATUS as an external function, both firmware builds complete, TRX/binary validation passes, and artifacts upload. Reconcile exact-head Process, WAN route and LAN bridge regressions as well.
2. Re-poll the outstanding 1e3 Process, NVRAM and other tests, noting if any are cancelled by the production commit. Do not infer PASS from skipped steps or stale SHA.
3. Continue the PVID/error-propagation audit only after build-gate recovery: trace negative errno from phy_vlan_pvid_wan_get through restart_switch_config_vlan, full_restart_wan_with_start_status and PID1 result merging. Keep main-only atomic trees, expected-SHA non-forced updates, immutable backup.

