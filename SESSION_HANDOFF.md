# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Before context exhaustion, finish the current safe slice, record exact-SHA test and Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the MBIM QMI-checker signature repair: `a64596bdf0ffd5a9ea3c32d875c5beec75565a29`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged. Only `main` and this backup branch exist.
- No local checkout is mounted; no local full firmware build or hardware L4 result is claimed.
- Legacy PR #1 remains closed/unmerged. Preserve GPT Session Rotator.

## Active task

Commit `6cc074d32372588dd859477650c377424c04ff22` makes `cdc_mbim` a required-control NDIS transport: missing matching `cdc-wdm` returns `ENODEV`; the unsupported backend returns `EOPNOTSUPP`; DHCP must not start without the control session. Its GNU89 modem WAN policy regression (including MBIM missing-node and unsupported-backend cases) passed in the USB modem workflow before the final source checker failed.

Exact-SHA USB modem workflow #46298763266 failed at its final QMI source-contract extraction: two remaining boundary markers still searched for `mbim_control_network(const char* control_node`, while the implementation signature is `const char *control_node`. This correction updates both remaining markers. It changes validation only, not production behavior or test semantics.

## Verification boundary

- Exact SHA `6cc074d32372588dd859477650c377424c04ff22`: USB modem #46298763266 failed only at the final QMI source-checker boundary lookup after all preceding compile/run policy fixtures and source checks passed, including the new MBIM regression.
- On subsequent exact SHA `a64596bdf0ffd5a9ea3c32d875c5beec75565a29`: AI handoff docs #46299027320 PASS; HTTPD select descriptor bounds #46299027339 PASS. Process inventory #46299027303, NVRAM #46299027549, HTTPD auth/security #46299027420 and XY-C1 #46299027294 were in progress at last poll.
- XY-C1 #46299027294 had not yet completed Build/TRX/artifact at last poll. No firmware L3 or physical L4 claim.

## Exact first action for the next GPT

1. Fetch current `main` and exact-SHA Actions for this MBIM checker correction. Require USB modem identity and AI docs to PASS; inspect any failure logs and correct actual defects.
2. Poll XY-C1 #46299027294, NVRAM #46299027549, process inventory #46299027303 and HTTPD auth/security #46299027420. Distinguish Build, TRX and artifact stages; L3 requires all three to pass on one SHA.
3. Continue an independent stability/security fix outside the completed MBIM/iNIC/UDHCP slices. Do not repeat audits already marked PASS.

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
