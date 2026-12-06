## Current repository state

- Main-only continuous development. The U2EC UDP reply retry slice is committed in THIS COMMIT; verify live main before subsequent writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `1e477b35d9d31116e5aeb4303cd018e246592481`: U2EC UDP receive framing workflow #47657694084 PASS (GNU89/ASan/UBSan regression and source checker); AI handoff #47657694031 PASS; Process inventory #47657694008 PASS. XY-C1 #47657694230 and NVRAM #47657694100 remained IN_PROGRESS at last poll.
- This follow-up closes the adjacent discovery-response gap: `sendto()` was single-shot and lost replies on transient EINTR. The new wrapper retries bounded EINTR and rejects short positive sends; its host test passed locally under GNU89/ASan/UBSan.
- Physical printer/router L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head U2EC socket stability workflow for THIS COMMIT; require GNU89 ASan/UBSan runtime and production source contract PASS.
2. Poll exact-head XY-C1 through Build, TRX verification and artifact upload. All three must pass on the same SHA before claiming firmware L3.
3. Continue independent source-backed work while other Actions are pending. Preserve frozen backup.

## Verification boundary

- Parent `1e477b35d9d31116e5aeb4303cd018e246592481`: exact-head U2EC receive regression #47657694084 PASS, AI handoff #47657694031 PASS and Process inventory #47657694008 PASS. XY-C1 #47657694230 and NVRAM #47657694100 were in progress at last poll.
- Focused U2EC sendto helper compiled and passed locally with GNU89, ASan and UBSan. The exact-head integrated U2EC workflow and XY-C1 checks for THIS COMMIT are pending at publication. No firmware L3 claim is made.
- Physical-printer/router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT to its exact SHA; confirm the frozen backup SHA. Poll the U2EC socket stability workflow and XY-C1 run attached to that exact SHA. Diagnose any compile, sanitizer or source-contract failure from its job log before continuing; do not reuse parent `1e477b3` runs to validate this send-path change.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.