## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current `main` baseline before this slice: `b69f8322623c0ecb47d934504c5253205d761abc`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit were completed earlier; do not repeat.
- PID 1 recovery-console global child-polling fix is in `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57`. GNU89/Werror/ASan/UBSan PID 1 policy tests passed; the mdev source-contract follow-up `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b` has exact run #52462359431 PASS.
- PID 1 emergency-shutdown source-checker follow-ups are active. The compiled synchronous-wait and PID1 signal policy tests passed on runs #52462272714 and #52462557186, but both source-contract runs exposed stale assertions; the latest a327 repair still failed because it searched for a return expression beginning before its search offset. This slice replaces that assertion with a direct check of the tracked-PID restore-failure branch and the separate synchronous fallback path.
- The Internet probe/Router-AP same-generation snapshot fix is in `6649a0a3b21ef7bd700e369051e380949158df55`; exact-head detect-internet signal lifecycle run #52461780643 PASS (host-only; not firmware L3).
- LAN retry source-contract follow-up `128d06b806bcafa9fbebebbb0767cc64e2dcabe8` also adjusted the HTTPD embedded PID1 call check; HTTPD run #52462557154 was in progress at the last observation.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Align PID 1 emergency-shutdown source checks with actual child-supervision control flow.

- In `run_shell()`, a failed post-fork signal-mask restore retains the registered shell PID, sets `pid1_sigchld_reap_polling` and `signal_state.reap_pending`, and returns that PID so the normal-context global reaper can drain it. It must not perform an exact-child blocking wait in that failure branch.
- When mask preparation fails before fork, `nowait` is cleared and synchronous exact-child supervision remains the fallback. The emergency-shutdown contract now checks these two distinct cases separately.
- The prior checker attempted to find `returnpid1_sync_child_wait_with(...)` starting at the callee token, which starts six characters later than the complete return expression; the exact-head run #52462557186 exposed that checker bug after both compiled tests passed.
- The AI handoff contract previously failed on #52462272824 because the literal `Before context exhaustion` was absent; it has been restored in the cross-session mandate.

## Verification boundary

- Exact-head PID 1 emergency-shutdown and AI handoff runs must pass on the new commit before this slice is closed. Latest predecessor PID1 run #52462557186 failed only in the Python source-contract check; its two compiled host tests passed. AI docs #52462557175 was queued at the last observation.
- HTTPD security #52462557154 was in progress on `a3273d4db9032801fe7e53d4041bc9584923cf6d`; inspect its exact run and all workflows triggered by the new commit.
- XY-C1 firmware validation #52462359324 remains the relevant Build/TRX/artifact run on `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. L3 is not established until Build XY-C1, TRX verification and artifact upload all succeed on one exact production SHA. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Inspect the exact-head `Process inventory and lifecycle fail-closed regression` run for this workflow-selector fix, along with every other newly triggered Action. The prior failure on `21809c1` was only the stale `run_shell()` function-body selector; verify the new exact-head run passes all its compiled tests and source contracts. Poll XY-C1 run #52462359324 on its older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; even a PASS there is L3 evidence for that SHA only, not current main. After verification, continue with another independent caller-backed reliability defect. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6 and PPP reviews.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Update this handoff when the first task or verification facts materially change; avoid no-op documentation commits.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect the exact-SHA Actions results. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit for each logical source/test task: create all blobs, one complete tree, and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
