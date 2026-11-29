# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git Data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the iNIC source-contract correction: `ac9e077136dd43476554e99bda6514a0e613b855`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to or delete it. Only `main` and this preserved backup branch exist.
- No local repository checkout is mounted; no whole-tree/local firmware build or hardware L4 claim is made.
- Preserve GPT Session Rotator; legacy PR #1 is closed/unmerged.

## Active task

Commit `ac9e077136dd43476554e99bda6514a0e613b855` introduced the RT3352 radio-off startup isolation correction: the iNIC switch port is isolated and MLME RadioOff is attempted immediately after RGMII enable, before `rai0` is brought up. The shared disable helper preserves isolation failure as primary while still attempting power-off. GNU89 wireless policy binaries passed.

Exact-SHA validation exposed two stale source-contract assumptions, not C/runtime defects:
- Wireless-radio #46296756709 compiled and ran the radio policy, Ralink atomic config, region, bridge and guest isolation tests successfully, then failed because its inline checker still required the removed direct `doSystem(...RadioOn=0)` statement in `start_inic_mii()`. The test contract now asserts the shared helper and its pre-interface-up ordering.
- iNIC signal #46296756683 compiled and ran its signal, guest schedule, daemon readiness and lifecycle-lock fixtures; its source checker failed because its whitespace-normalized call token omitted the space after the helper's opening parenthesis. It now matches the helper and callback arguments independently.
- AI handoff docs #46296756692 PASS on `ac9e077`.

## Verification boundary

- Exact SHA `ac9e077136dd43476554e99bda6514a0e613b855`: wireless policy binary passed but inline source contract failed on the removed direct-command expectation (#46296756709); iNIC signal/guest/readiness/lifecycle test binaries passed but the source contract failed on a whitespace token (#46296756683); AI docs #46296756692 PASS.
- XY-C1 #46296756687 was still in the build/ccache stage at last poll; do not infer TRX or artifact status. The previous XY-C1 run #46295599086 on `79a7d909` subsequently completed success, but that SHA predates the iNIC and later product changes.
- No L3 firmware result on `ac9e077` yet and no RT3352 physical hardware L4 result.

## Exact first action for the next GPT

1. Fetch current `main` and exact-SHA Actions for this checker correction. Require wireless-radio #46296756709, iNIC signal #46296756683 and AI docs to PASS on the correction SHA; inspect logs if either fails again.
2. Check XY-C1 #46296756687 on `ac9e077` for Build, TRX verification and artifact upload as separate stages.
3. Continue one independent stability/security defect outside the now-covered iNIC radio-off startup and completed UDHCP slices.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed, or a conversation is ending. Correct a real validator/governance blocker or materially stale handoff only when it would misdirect the next GPT; do not rewrite accurate documentation.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with exact parent and non-forced `update_ref` using `expected_sha`. Reconcile a rejected lease before retry.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
