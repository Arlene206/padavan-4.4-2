## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main baseline before this source slice: `082bb74fa19f18049435a0a9e069c712385ce253`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit were completed earlier; do not repeat.
- PID 1 recovery-console global child-polling fix is in `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57`. GNU89/Werror/ASan/UBSan PID 1 policy tests passed; exact PID1 mdev follow-up `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b` has run #52462359431 PASS.
- PID1 emergency-shutdown #52463019059, AI handoff docs #52463019098, HTTPD security #52463019085 and 802.1x #52463019071 all PASS on exact SHA `b69f8322623c0ecb47d934504c5253205d761abc`. MiniUPnP packet/parser/descriptor safety workflows also PASS on that SHA.
- Latest predecessor `082bb74fa19f18049435a0a9e069c712385ce253` only updates the process-lifecycle boot source selector plus this handoff/log. Its AI docs #52463404714 and workflow file-size guard #52463404730 PASS; process inventory/lifecycle #52463404745 was IN_PROGRESS at last check. Other exact-head MiniUPnP, HTTPD and 802.1x runs PASS.
- XY-C1 run #52462359324 on exact production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b` is now PASS, including all host regressions, `Build XY-C1`, `Verify TRX output` and artifact upload. This is L3 evidence for that production SHA only; later production-source changes require a new exact-SHA build. Physical-router L4 remains NOT VERIFIED.
- Frozen branch must not be changed. Main-only work uses one complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Fix the missing independent fallback timer in normal deferred MTD Optware startup/retry supervision.

- `start_rwfs_optware()` schedules an initial five-second result poll, and the firewall-revocation branch of `retry_rwfs_optware()` re-arms it on every pending path. The normal startup branch did not: a RUNNING result returned without another alarm, and UNKNOWN/read-error, backoff, failed group retirement, listener-authorization deferral and relaunch handling likewise could return with the one-shot alarm already consumed.
- The worker's SIGALRM is intended as the fast completion notification, not the only mechanism that can wake PID1. If that signal is lost/consumed while PID1 is busy with other alarm users, the pending result or exponential retry deadline can remain indefinitely dormant until an unrelated future SIGALRM.
- Re-arm the existing earliest-deadline-preserving five-second poll on every deferred normal-path return, and after every relaunch attempt. Extend `scripts/check_rwfs_mount_integration.py` so the source regression covers each branch.

## Verification boundary

- Exact predecessor process-lifecycle run #52463404745 on `082bb74fa19f18049435a0a9e069c712385ce253` was still running at the last observation; its AI docs and workflow-size guard passed. Check its final status and all exact-head runs for the new commit.
- XY-C1 Build/TRX/artifact run #52462359324 PASS on exact production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. The Optware retry source change in this slice is a new firmware production input and remains L3 PENDING until Build XY-C1, TRX verification and artifact upload all pass on the same new source SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll every Action attached to the new main SHA, especially Process inventory/lifecycle and XY-C1. Verify the new Optware rearm source contracts and all host regressions, then inspect the exact-SHA Build XY-C1, TRX verification and artifact upload steps. Diagnose failures from their job logs; while unrelated workflows are pending, continue another independent caller-backed reliability fix. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6 and PPP audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. If facts or the first action materially changed, update this handoff; otherwise leave it untouched and do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect the exact-SHA Actions results. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit for each logical source/test task: create all blobs, one complete tree, and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
