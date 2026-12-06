## Current repository state

- Main-only continuous development. This test-integration repair is committed in THIS COMMIT; fetch live main and resolve its SHA before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production LPRng directory-error fix is in parent `1bf56255b02a15940ae93bd9a6ecf2a273028adb`: `Checkwrite()` now returns deterministic `EISDIR` when it rejects a directory after `fstat()`. Exact parent LPRng workflow #47657053403 FAILED only at GNU89/ASan/UBSan compile because the new test function was defined but not invoked; its source-contract step PASSed. This follow-up wires the test into `main()` and makes the checker require the call.
- Parent `1bf56255` AI handoff #47657053448 PASS; LPRng SIGCHLD #47657053397 PASS; HTTPD #47657053389 PASS; process inventory #47657053440 PASS. NVRAM #47657053393 was IN_PROGRESS at last poll.
- Parent XY-C1 #47657053526 is IN_PROGRESS but does not include this follow-up commit. A fresh exact-head XY-C1 run is required for the latest main SHA.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head LPRng Checkread FIFO / Checkwrite regression for THIS COMMIT. Confirm both source contract and GNU89 ASan/UBSan compile+run PASS.
2. Poll a fresh exact-head XY-C1 run for THIS COMMIT through Build, TRX verification and artifact upload. All three must pass on the same production source SHA before claiming L3.
3. Continue independent reliability fixes while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `1bf56255`: LPRng workflow #47657053403 FAILED at compile because the new test function was unused; source contract PASS. Exact-head AI handoff, LPRng SIGCHLD, HTTPD and Process inventory checks PASS. Parent XY-C1 #47657053526 was IN_PROGRESS and is not a valid gate for THIS COMMIT.
- The test-runner invocation and checker assertion in THIS COMMIT are not yet verified by Actions at publication. No firmware L3 is claimed.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT to its full SHA; confirm the frozen backup SHA. Poll the LPRng `lprng-checkread-open.yml` and XY-C1 runs attached to that exact SHA. If LPRng fails, inspect its compile/runtime log and repair it before declaring PASS. Do not reuse parent `1bf56255` XY-C1 as validation for the latest tree.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.