# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Before context exhaustion, finish the current safe slice, record exact-SHA test and Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the MBIM control-path correction: `33660ad54d2dcaa1a9521116808c3fc964973569`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to or delete it. Only `main` and this preserved backup branch exist.
- No local checkout is mounted. Do not claim a local full build, firmware L3 or physical hardware L4.
- Legacy PR #1 remains closed/unmerged. Preserve GPT Session Rotator.

## Active task

Fail closed for NDIS devices using the MBIM transport while the repository still has no MBIM control implementation. In `ndis_control_network()`, the `cdc_mbim` branch previously sat inside the “WDM node exists” block and left `control_required=0`. When `mbim_control_network()` returned 1 (“not supported yet”), `modem_ndis_control_failed(0, 1)` treated this as optional and allowed WAN DHCP to start. If there was no matching WDM node, MBIM also fell through to the optional no-control return.

This atomic source/test/workflow slice moves MBIM detection ahead of the optional-control fallback, marks MBIM control as required regardless of whether its WDM node exists, returns `ENODEV` when the matching control node is absent, and returns `EOPNOTSUPP` when the node exists but the backend is still unimplemented. The required-control gate then prevents DHCP from advertising a WAN without a control session. GNU89 regression covers both missing-node and unsupported-backend statuses; the workflow source contract pins the branch ordering and explicit errors. This does not add MBIM support.

## Verification boundary

- Parent exact SHA `33660ad54d2dcaa1a9521116808c3fc964973569`: LPRng SIGCHLD/receive-job regression #46298114330 PASS; Process lifecycle inventory #46298114470 PASS; NVRAM transaction boundary audit #46298114413 PASS.
- XY-C1 firmware run #46298114500 on `33660ad` was in `Build XY-C1` at last poll; TRX verification and artifact upload were pending. No L3 claim yet.
- The MBIM GNU89/Werror ASan/UBSan test and USB modem identity source contract require exact-SHA Actions after this commit. No local full RC/MIPS build or hardware L4 claim.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this MBIM fail-closed slice. Require the USB modem identity regression and AI handoff documentation contract to PASS; inspect and fix any genuine test/checker failure.
2. Check XY-C1 #46298114500 for Build, TRX verification and artifact upload separately; all must pass on the same source SHA before claiming firmware L3.
3. Continue a concrete stability/security task outside the completed MBIM fail-closed and iNIC/UDHCP fixes. Do not repeat audits already marked PASS.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live source baseline, active task, exact-head Actions, validation boundary, blockers and the exact first action against this file. The checkpoint is mandatory; a document edit is conditional. If these facts remain accurate, do not create a no-op handoff commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed or a conversation is ending. Correct actual validator/governance blockers or materially stale handoff facts only when they would misdirect the next GPT.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with exact parent and non-forced `update_ref` using `expected_sha`.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
