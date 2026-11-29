# Cross-session execution mandate

Continue the same authorized Padavan maintenance work across cross-conversation sessions. Before context exhaustion, finish the current safe slice, inspect its exact-SHA Actions and leave the next task below. Each logical source/test/workflow slice lands as one atomic main commit: create every changed blob, one complete tree, one commit, then a non-forced compare-and-swap ref update. Finish the safe current slice and inspect its exact-SHA Actions before handing off. Pending CI never blocks independent work.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for this AI handoff contract correction: `f97916cbab8735dd4ddaa11f849ac68874184449`.
- Latest production code baseline: `ac9e077136dd43476554e99bda6514a0e613b855`, which adds RT3352 iNIC radio-off startup isolation before bringing `rai0` up. The current main head also includes the wireless source-contract corrections through `1f9c2e5b79069c2eb6762e3dccac46de60bbee15` and subsequent handoff-contract repairs.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged.
- No local full checkout is mounted. Do not claim full firmware builds or RT3352 hardware L4 unless exact evidence exists.
- Legacy PR #1 remains closed/unmerged; do not import its stale delta blindly.

## Active task

The immediate task is to close the AI handoff documentation contract failure on exact SHA `f97916cbab8735dd4ddaa11f849ac68874184449`. Its workflow #46297371689 failed because the handoff used `## Active engineering context` where `scripts/check_ai_handoff_docs.py` requires the exact section heading `## Active task`. The preceding correction already restored the required `Before context exhaustion` wording. This slice restores the required heading and records the exact-SHA verification state.

The iNIC source work itself is already covered: `ac9e077136dd43476554e99bda6514a0e613b855` isolates the RT3352 iNIC switch port and requests `RadioOn=0` before `rai0` interface-up; the policy attempts power-off even when isolation fails and preserves isolation failure as primary. The latest wireless checker repair is `1f9c2e5b79069c2eb6762e3dccac46de60bbee15`.

## Verification boundary

- On exact SHA `1f9c2e5b79069c2eb6762e3dccac46de60bbee15`: wireless radio state regression #46297223924 PASS; MiniUPnP descriptor-bounds regression #46297223925 PASS. The corrected iNIC teardown source contract and GNU89 host fixtures therefore pass on that SHA.
- On exact SHA `f97916cbab8735dd4ddaa11f849ac68874184449`: MiniUPnP #46297371714 PASS; AI handoff docs #46297371689 FAIL solely because `## Active task` was renamed to `## Active engineering context`. This commit restores the validator-required heading; exact-head AI docs rerun is required.
- XY-C1 #46297223944 on `1f9c2e5b` completed successfully as a workflow, but Build XY-C1, TRX verification and artifact upload were all SKIPPED and only the host-validation report ran. This is not L3 firmware evidence. No RT3352 physical hardware L4 validation is established.

## Exact first action for the next GPT

1. Require AI handoff documentation workflow to PASS on the exact SHA created by this heading correction; inspect its log and repair any remaining contract mismatch without weakening assertions.
2. Wireless radio #46297223924 and MiniUPnP #46297371714 already PASS on their stated exact SHAs; do not repeat those checks unless source inputs change.
3. XY-C1 #46297223944 was host-only because Build/TRX/artifact steps were skipped. Trigger and verify a real production-input Build/TRX/artifact on a source SHA when the next firmware-source slice lands.
4. Continue an independent stability/security fix outside the completed iNIC and UDHCP descriptor/transport slices; pending CI must not block that work.

## Operating rules

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`; only `main` is writable.
- Re-fetch main SHA/tree before each write; create all blobs and one complete tree, one commit with exact parent, then update `main` non-forced with exact `expected_sha`. Reconcile concurrent changes after a rejected lease.
- No feature/checkpoint branches, PRs, force push, reset/rebase/amend or per-file commits. Preserve the archive branch untouched.
- Keep source/host L1-L2, firmware L3 and hardware L4 evidence distinct. Never claim unrun tests.
- Preserve GPT Session Rotator. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.
