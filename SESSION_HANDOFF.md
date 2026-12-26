# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Current main before this handoff/checker follow-up: d0cab64825c6890738d5d82a8964092a700cf517. The correction is published in THIS COMMIT; fetch live main before every later write.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename, or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active task

Complete exact-head CI validation for the LAN bridge fail-closed guest-isolation gate. Production commit a133f2f688fd393cb6b9ceff60dd382f7442bbe4 defers br0 activation until after radio settle/config restoration, guest isolation and guest-AP rollback verification. The bridge-wait checker was updated on d0cab64825c6890738d5d82a8964092a700cf517; this commit corrects its index comparisons to use one normalized source string. The handoff also restores the exact required headings and checkpoint wording from the AI documentation contract.

## Prior exact-head Actions

- Production SHA a133f2f688fd393cb6b9ceff60dd382f7442bbe4 had 31 push runs. LAN bridge/wireless settle run 51930270705 failed only its stale Python source assertion; its four C/DHCP regression steps passed. Process inventory run 51930270631 passed. Process inventory/lifecycle run 51930270671 was still in progress at last poll.
- AI handoff documentation run 51930270623 failed because the handoff lacked the exact mandatory end-of-session checkpoint wording required by check_ai_handoff_docs.py. This commit restores '## Active task', '## Verification boundary', and 'The checkpoint is mandatory; a document edit is conditional.'
- Other workflow statuses on a133 must be refreshed as needed; do not apply results from a different SHA.

## Verification boundary

- L1 source review: bridge wait checker now compares positions only within bridge_compact and requires wait -> radio settle/config restoration -> guest isolation -> rollback -> bridge gate -> br0 UP. C policy tests and other C steps passed on production SHA a133f2f688fd393cb6b9ceff60dd382f7442bbe4.
- Local Python test execution: NOT RUN (no local checkout). Exact-head Actions for this commit are required to validate the checker and handoff updates.
- No new L3 firmware build or L4 hardware verification is claimed.

## Exact first action for the next GPT

Fetch live main and inspect every Action whose head_sha exactly equals THIS COMMIT. Confirm LAN bridge/wireless settle and AI handoff docs pass, plus the current Process inventory/lifecycle and guest isolation results. For any failure, inspect the first causal job log and make a separate atomic repair. Once validation is green, resume the roadmap P1 PID 1 startup-result propagation task, then continue to another caller-backed lifecycle/network defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, compare live main, production source baseline, exact-head Actions, validation boundaries, blockers and next task. Update this file only if facts materially change; do not create a no-op commit.
