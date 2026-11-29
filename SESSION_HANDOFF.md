# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git Data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the RT3352 radio-off startup correction: `c7dca7f3bb6a3ee8b1ca311ad53b1cf8a1c0e74f`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to or delete it. Only `main` and this preserved backup branch exist.
- No local repository checkout is mounted; no whole-tree/local firmware build or hardware L4 claim is made.
- Legacy PR #1 is closed/unmerged; do not import its stale delta. Preserve GPT Session Rotator.

## Active task

The RT3352 MII startup path in `start_inic_mii()` previously enabled RGMII, brought `rai0` up and updated iNIC settings before issuing `RadioOn=0` when the requested 2.4GHz radio state was off. Unlike health-check/runtime paths, that branch never isolated the iNIC switch port. This left a startup exposure window and could keep the switch port connected to LAN while the WLAN radio was administratively disabled.

This slice adds a shared hardware-disable policy that always attempts switch isolation followed by MLME power-off and preserves isolation failure as the primary error. The radio-off boot path now completes both operations before bringing `rai0` up; a failure enters the existing fail-safe teardown (interface down, bridge detach, isolation, RGMII disable, reset). Runtime radio transitions reuse the same policy. GNU89 regression covers isolation failure with power-off still attempted, power-off failure and success; the iNIC source checker pins ordering before interface-up.

## Verification boundary

- Parent `c7dca7f3bb6a3ee8b1ca311ad53b1cf8a1c0e74f`: DHCPv6 IA #46295958379, udhcpc script status #46295958302, AI handoff docs #46295958350 and MiniUPnP #46295958320 all PASS on the exact SHA.
- XY-C1 run #46295599086 on older source SHA `79a7d9095674626ff64cde348f94b90085566a7a` remained IN_PROGRESS at Build XY-C1 at last poll; TRX verification/artifact upload had not started. This is not evidence for current main. No L3 claim.
- New radio-off startup policy regression, source contract, iNIC signal and wireless-radio workflows plus AI docs require exact-SHA Actions after this commit. No physical RT3352 L4 claim.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this radio-off startup correction. Require wireless-radio policy (including startup isolation cases), iNIC source contract and AI handoff documentation to PASS; fix any genuine failure.
2. Check XY-C1 #46295599086 terminal status on `79a7d909` and report Build, TRX and artifact separately; it does not validate newer product changes.
3. Continue an independent stability/security defect outside the now-covered iNIC startup isolation and completed UDHCP slices.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed, or a conversation is ending. Correct a real validator/governance blocker or materially stale handoff only when it would misdirect the next GPT; do not rewrite accurate documentation.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with the exact parent and non-forced `update_ref` using `expected_sha`. Reconcile a rejected lease before retry.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
