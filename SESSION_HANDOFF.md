## 2026-12-28 continuation checkpoint — current

## Current repository state

- Product source/test baseline: `7a546f6e1cbe8e25b359ffb315f84b4234a86f82`. Regression fixture fix: `983bb1dd78a3e2b91a3363e6a7809507cda8d20a`. Production storage rollback fix `829844baef69806bf786dd87caf06c915cb2f96c` restores whole-device nodes and child partitions independently.
- Safe-remove checker formatting commits: `06f0005c831b023589dade939bab145e1ff1a514`, `07f05c5f66faa65317ea9657f7545442bb3b8e13`, and `5cfa7814679449e60f078114d4056801956964f3`. The exact `5cfa` USB storage run passed all 65 compiled and source-order checks, including the whitespace-tolerant snapshot transfer assertion, but failed the final checker assertion because it referenced undefined `storage_stop_policy`. The file is already loaded as `policy`; the new correction uses that existing binding.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Startup recovery and backup-branch audit were already completed; do not repeat.
- Main-only atomic workflow: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Re-fetch live main before every ref update.

## Active task

Close the final USB storage exact-head checker failure.

- Exact-head USB storage run #52455181633 on `5cfa7814679449e60f078114d4056801956964f3` passed all preceding regression tests and the storage caller-graph contract. `scripts/check_storage_safe_remove.py` then raised `NameError: storage_stop_policy is not defined` at line 4090.
- The checker already binds `policy = read("trunk/user/rc/src/storage_service_stop_policy.h")`; that header defines `storage_safe_remove_snapshot_transfer_allowed()`. The new correction switches the assertion from the nonexistent `storage_stop_policy` name to the existing `policy` binding. The paired `storage_start_test` assertion remains unchanged.
- Exact-head AI handoff docs #52455181517 PASS. XY-C1 #52455181644 PASS as host-only validation: firmware Build, TRX verification and artifact upload were skipped because this slice only modifies a source checker and documentation. No L3 claim. Exact-head 802.1x, HTTPD and MiniUPnP regressions passed.
- Prior exact-head storage run #52454556599 passed all compiled tests but exposed a formatting-sensitive function-call assertion; that was normalized in `5cfa`. The present NameError is a separate final assertion binding defect.

## Verification boundary

- The policy-binding correction, dev log and this handoff update have not yet run on Actions. Require exact-new-head USB storage and AI handoff documentation PASS before closing the checker slice.
- No product/runtime source changed in `5cfa` or its checker-only follow-up. The most recent production storage code was not given a same-source XY-C1 Build/TRX/artifact pass in this session. Physical-router L4 remains NOT VERIFIED.
- Firmware rollback behavior remains covered by host regression and source integration; do not claim physical router verification.

## Exact first action for the next GPT

Inspect exact-head USB storage hotplug and AI handoff documentation Actions for the existing-policy binding fix. If either fails, inspect its job log and fix the causal issue. Once both pass, resume a distinct caller-backed P1 reliability fix from the roadmap; do not repeat startup recovery, PID 1 notification-queue review, or completed storage rollback analysis.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical source/test slice. This requires one complete tree and one atomic main commit, followed by a non-forced expected-SHA update; never expose partial multi-file states. Before context exhaustion, finish the current safe slice, commit and check exact-SHA Actions, then leave a factual first action for the next GPT. Continue across conversations; recover once, then execute. Do not ask the user what to do next.
