# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git Data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the wireless inline contract correction: `1168028e31824b50c5ba11ea3ede3e3cc30920a4`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged. Only `main` and this backup branch exist.
- No local checkout is mounted; do not claim local firmware or hardware L4 results.
- Preserve GPT Session Rotator; legacy PR #1 is closed/unmerged.

## Active task

The RT3352 radio-off startup change is in `ac9e077136dd43476554e99bda6514a0e613b855`. It isolates the iNIC port and requests `RadioOn=0` before bringing `rai0` up. The latest follow-up `1168028e31824b50c5ba11ea3ede3e3cc30920a4` repaired the iNIC checker whitespace token.

Remaining failure in wireless-radio #46296917083 is another stale inline contract: an ordering tuple still tries to locate the removed direct `doSystem(...RadioOn=0)` statement, raising `ValueError` even though the wireless policy binaries all passed. This correction replaces that tuple element with the shared `wireless_inic_radio_disable_hardware()` helper. The iNIC signal/source contract #46296917128 and AI docs #46296917086 PASS on `1168028e`.

## Verification boundary

- Exact SHA `1168028e31824b50c5ba11ea3ede3e3cc30920a4`: iNIC signal lifecycle workflow #46296917128 PASS; AI handoff docs #46296917086 PASS. Wireless radio #46296917083 FAILED only at the inline stale substring lookup; GNU89 policy binaries and preceding radio/config/bridge/guest policy tests passed.
- XY-C1 firmware #46296917091 was still at checkout/ccache/build at last poll. No TRX/artifact completion for `1168028e` yet.
- Older XY-C1 run #46295599086 on `79a7d909` completed successfully including Build XY-C1, TRX verification and artifact upload; it does not validate later commits. No RT3352 physical L4 result.

## Exact first action for the next GPT

1. Fetch current `main` and exact-SHA Actions after this checker correction. Require Wireless radio state and AI docs to PASS on its exact SHA.
2. Check XY-C1 #46296917091 for Build, TRX and artifact upload separately; do not infer firmware L3 until all stages pass on the same source SHA.
3. Continue an independent stability/security issue outside the completed iNIC startup isolation and UDHCP descriptor slices.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action against this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed or a conversation is ending. Correct actual validator/governance blockers or materially stale handoff facts only.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`; re-fetch HEAD/tree before each write. Create all blobs and one complete tree, then one commit with exact parent and non-forced `update_ref` using `expected_sha`.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
