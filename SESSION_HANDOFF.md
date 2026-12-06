## Current repository state

- Current main parent before this checker fix: `3dca4ec7980b39cbd1351548733e58b484f184f1`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Wireless production fix `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` checks persisted radio/guest flags after ambiguous NVRAM setter failures and reconciles runtime only after checked target readback; original setter errno remains primary.
- Wireless #47666568064 on `3dca4ec`: C policy/runtime checks and detailed manual guest checks PASS, GPIO step failed with the remaining stale marker `return-saved_errno;` in its radio marker list. Radio production also uses checked readback, `write_failure_errno`, explicit RT/ WL runtime results and preserves the write error. THIS COMMIT updates that GPIO radio contract to validate the actual readback/gate/runtime/error sequence.
- AI handoff run #47666568204 PASS on `3dca4ec`; workflow-size #47666568043 PASS. XY-C1 #47666568051 was building on `3dca4ec` at last poll; TRX verification and artifact upload were pending. No L3 claim for this SHA until all 3 stages pass.
- XY-C1 L3 is confirmed only on exact production SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, run #47663976954: Build/TRX/artifact upload PASS; artifact 12,956,260 bytes, SHA256 `06ba3027fba168a965517d33b472d9535b7627ceb4d2b6d28695154ac0b8d34c`. Later production cleanup needs fresh exact-SHA firmware validation.
- Legacy PR #1 is CLOSED, unmerged; head `ba48e22609e0c81ad757b06756fe91d05f39cbf6`, merge base `9d5a5cb4ab574c0e610ed7a0815c0b1ad749da74`, 13 changed paths. Review each path against main and port only non-duplicated, valid AliDDNS CA/HMAC work directly to main; don't reopen PR or use its branch.
- Samba ACL change `79348afe130760d44dd252af800870158dae97fd` remains committed; old source contract was stale. Current workflow needs exact-head review before closing that item.
- Completed MTD regressions: #47663201248 PASS on `ae1e573395472925ce58d8070106d9ba42367c2e`; do not re-audit. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Resolve THIS COMMIT exact SHA; require Wireless C tests and GPIO checked-radio source contract PASS.
2. Inspect matching XY-C1 Build, TRX and artifact stages for this production SHA. L3 only if all three PASS on one SHA.
3. Complete PR #1 preservation review across all 13 changed paths; port only valid non-duplicate AliDDNS improvements in separate atomic slices with exact-head tests.
4. Continue a separate caller-backed reliability/security defect while Actions are pending; don't touch frozen backup or re-audit MTD.

## Verification boundary

- Wireless #47666568064: C policy/runtime, manual guest checks PASS; GPIO step failed only on stale radio `return-saved_errno` source marker. The correction is in THIS COMMIT; rerun pending.
- AI docs #47666568204 and workflow size #47666568043: SUCCESS on `3dca4ec`.
- XY-C1 #47666568051 on `3dca4ec`: Build in progress, TRX/artifact pending at last poll. No L3 claim.
- Previous XY-C1 L3 #47663976954 is valid only for exact production SHA `d1d1abb...`; artifact details above.
- Samba ACL GNU89 host policy passed in prior run, but old Python source-contract failure #47644923699 must be reconciled with current workflow and latest main.
- MTD #47663201248 PASS on ancestor `ae1e5733...`; physical L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup; resolve THIS COMMIT full SHA. Inspect exact Wireless step 16 and AI docs; poll the matching XY-C1 Build/TRX/artifact stages. Then complete PR #1's 13-path compare against current main and port only valid missing AliDDNS changes directly to main, each as an atomic commit with exact-SHA CI. Continue an independent caller-backed fix while checks are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branch inventory, source baseline, exact-SHA Actions, verification boundary and next task. Update only materially changed facts; don't create no-op commits.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify frozen backup or create a development branch/PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status. Continue source repair, tests and atomic commits without asking the user to choose the next task.
