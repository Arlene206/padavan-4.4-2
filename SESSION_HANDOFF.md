# Cross-session execution mandate

Continue the same authorized Padavan maintenance work across cross-conversation sessions. Before context exhaustion, finish the current safe slice, inspect its exact-SHA Actions and leave the next task below. Each logical source/test/workflow slice lands as one atomic main commit: create every changed blob, one complete tree, one commit, then a non-forced compare-and-swap ref update. Finish the safe current slice and inspect its exact-SHA Actions before handing off. Pending CI never blocks independent work.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the MTK iNIC unsupported-capability fix: `2943c9000e19aaae627367b50b462e8c5d2d5385`.
- Latest production code baseline: `ac9e077136dd43476554e99bda6514a0e613b855`, which isolates the RT3352 iNIC switch path and requests `RadioOn=0` before `rai0` interface-up. Current `main` also contains the DHCPv4/v6 transport/descriptor fixes and the corrected wireless radio source contracts.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged.
- No local full checkout is mounted. Do not claim full firmware builds or RT3352 hardware L4 unless exact evidence exists.
- Legacy PR #1 remains closed/unmerged; do not import its stale delta blindly.

## Active task

Fail closed when the MTK ESW switch backend is asked to control an iNIC port. `switch_mtk_esw.c` previously implemented both `phy_isolate_inic()` and `phy_disable_inic()` as `// N.A.` stubs that returned zero. When `USE_RT3352_MII` is enabled with this backend, callers in `net_wifi.c` treat zero as confirmed isolation/RGMII control and can continue startup even though the hardware operation never ran. The backend's `mtk_esw_ioctl()` convention returns positive errno values on failure, so the new shared unsupported-capability policy returns and sets `EOPNOTSUPP`, preserving that convention.

The atomic source slice:
- Adds `inic_switch_backend_policy.h` and changes both MTK no-op stubs to return its explicit unsupported status.
- Adds a GNU89/Werror ASan/UBSan fixture checking both status and errno.
- Extends `scripts/check_inicd_signals.py` to assert the two stubs call the fail-closed helper and never return success.
- Adds exact path triggers and the fixture compile step to `.github/workflows/inicd-signal-stability.yml`.

This affects only the MTK switch backend when the iNIC control path invokes these functions; it does not change the RTL8367 ioctl implementation. The repository's board config scan did not establish an actively shipped board using this combined configuration, so treat this as defensive fail-closed backend correctness rather than claim a currently deployed board regression.

## Verification boundary

- Exact SHA `2943c9000e19aaae627367b50b462e8c5d2d5385`: AI handoff documentation #46297550827 PASS and MiniUPnP descriptor bounds #46297550970 PASS.
- The MTK unsupported-capability fixture passed locally with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. No full RC build or firmware build was run locally.
- XY-C1 production-input build run #46296756687 on source SHA `ac9e077136dd43476554e99bda6514a0e613b855` was still running at last poll: Build XY-C1 in progress; TRX and artifact upload pending. Docs-only/host-only workflows on later SHAs skipped firmware steps and are not L3 evidence.
- No RT3352 physical hardware L4 validation is established.

## Exact first action for the next GPT

1. Fetch this commit's exact-SHA `inicd-signal-stability` run and AI handoff docs run; require the unsupported-capability fixture and source contract to PASS.
2. Check terminal status of XY-C1 production-input run #46296756687 on source SHA `ac9e077136dd43476554e99bda6514a0e613b855`. Verify Build, TRX and artifact upload separately; do not transfer evidence to a different SHA.
3. Continue another independent stability/security defect outside UDHCP descriptor/transport and iNIC startup/backend handling. Pending CI does not block independent work.
4. If a build or host regression fails, inspect the exact failing step/log and repair the real cause before recording PASS.

## Operating rules

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`; only `main` is writable.
- Re-fetch main SHA/tree before each write; create all blobs and one complete tree, one commit with exact parent, then update `main` non-forced with exact `expected_sha`. Reconcile concurrent changes after a rejected lease.
- No feature/checkpoint branches, PRs, force push, reset/rebase/amend or per-file commits. Preserve the archive branch untouched.
- Keep source/host L1-L2, firmware L3 and hardware L4 evidence distinct. Never claim unrun tests.
- Preserve GPT Session Rotator. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.
