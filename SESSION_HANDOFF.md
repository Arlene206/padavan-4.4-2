## 2026-12-28 continuation checkpoint — current

## Current repository state

- Product source/test baseline: `7a546f6e1cbe8e25b359ffb315f84b4234a86f82`. Regression fixture fix: `983bb1dd78a3e2b91a3363e6a7809507cda8d20a` (the whole-disk restore callback consumes and validates the expected `sda` slot before the child-partition calls). Storage production rollback fix `829844baef69806bf786dd87caf06c915cb2f96c` restores active whole-disk nodes and child partitions independently.
- Checker syntax/format corrections: `06f0005c831b023589dade939bab145e1ff1a514` and `07f05c5f66faa65317ea9657f7545442bb3b8e13`. Exact SHA `07f05c5` still failed one final source-contract assertion because it compared a multiline function call as one literal string; the call is correctly wrapped in `services_stor.c`. The next change uses whitespace-tolerant matching while preserving both required phase arguments.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Startup recovery and backup-branch audit were already completed; do not repeat.
- Main-only atomic workflow: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Re-fetch live main before every ref update.

## Active task

Close the final USB storage exact-head source-contract failure.

- On `07f05c5f66faa65317ea9657f7545442bb3b8e13`, USB storage run #52454556599 completed all host C regressions and the full storage caller-graph checks successfully, then failed at the last `scripts/check_storage_safe_remove.py` assertion.
- Job log identifies the exact issue: checker required the literal one-line string `storage_safe_remove_snapshot_transfer_allowed(storage_apps_stopped, storage_eject_attempted)`, while the correct production code wraps the two arguments on separate lines inside the guard. Function order, phase flag declaration, and regex for the guard all pass. Update only the checker to tolerate whitespace without weakening the required function name or argument identity.
- Exact-head AI handoff docs #52454556614 PASS. Exact-head HTTPD #52454556473, 802.1x #52454556528 and MiniUPnP checks #52454556510/#52454556530/#52454556533/#52454556626/#52454556666/#52454556693 PASS.
- XY-C1 #52454556457 completed host-only; firmware Build, TRX verification and artifact upload were skipped. This is not L3 firmware evidence. USB storage #52454556599 is FAIL due solely to the stale formatting-sensitive assertion, not a C regression.

## Verification boundary

- The upcoming checker/doc/log correction has not yet been validated. Require exact-new-head USB storage and AI handoff documentation PASS before closing this slice.
- Existing product change SHA `829844baef69806bf786dd87caf06c915cb2f96c` has not yet been granted a new exact-source firmware Build/TRX/artifact pass in this session. XY-C1 on `07f05c5` was host-only and does not verify product L3. Physical router L4 remains NOT VERIFIED.
- The earlier test fixture mismatch was fixed in `983bb1d`; the current failure is strictly a checker formatting assumption.

## Exact first action for the next GPT

Inspect exact-head USB storage hotplug and AI handoff documentation Actions for the whitespace-tolerant snapshot-transfer assertion. If either fails, inspect its job log and correct the causal issue. Once both pass, continue a distinct caller-backed P1 reliability slice from the roadmap; do not repeat startup recovery, PID 1 notification-queue review, or completed storage rollback analysis.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical source/test slice. This requires one complete tree and one atomic main commit, followed by a non-forced expected-SHA update; never expose partial multi-file states. Before context exhaustion, finish the current safe slice, commit and check exact-SHA Actions, then leave a factual first action for the next GPT. Continue across conversations; recover once, then execute. Do not ask the user what to do next.
