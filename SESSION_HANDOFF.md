## Current repository state

- Main-only continuous development. This Checkwrite fd-zero errno repair is parented to main SHA fd4271abc0768da28cba70cb0f60a661b684abf4; fetch live main and exact-head Actions before any next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Exact parent fd427 LPRng Checkread/Checkwrite workflow #47657201438 PASS (source contract, GNU89 ASan/UBSan compile and runtime); process inventory #47657201414 PASS; HTTPD #47657201453 PASS; 802.1x #47657201392 PASS; MiniUPnP select #47657201475, NFQUEUE #47657201376 and UDP #47657201430 PASS. NVRAM #47657201508 was in progress at last poll.
- Parent 1bf LPRng EISDIR production fix and fd427 test invocation are validated on host. A further edge was found: the fd==0 normalization branch dup()'d descriptors even when status was already negative, overwriting saved EISDIR with ambient errno. This follow-up only duplicates fd 0 while status >= 0; failed paths close the original descriptor.
- New fd-zero policy/test/source contract and exact-head LPRng run are pending at commit time.
- XY-C1 #47657053526 is still building on earlier main 1bf56255; it cannot validate this later Checkwrite source edge. Require new exact-head firmware Build/TRX/artifact if the workflow triggers; physical-router L4 NOT VERIFIED.

## Active task

1. Verify the exact-head LPRng workflow including the fd-zero errno regression and source-contract assertion.
2. Poll the current NVRAM run #47657201508 to completion and inspect any failure.
3. Verify a fresh XY-C1 run for the current source if triggered; no firmware L3 until Build, TRX and artifact all pass on the same SHA. Preserve frozen backup.

## Verification boundary

- Parent fd427: LPRng Checkread/Checkwrite #47657201438 PASS; process inventory #47657201414 PASS; HTTPD #47657201453 PASS; 802.1x #47657201392 PASS; MiniUPnP select/NFQUEUE/UDP #47657201475/#47657201376/#47657201430 PASS.
- NVRAM #47657201508 was IN_PROGRESS at last poll.
- New fd-zero production policy/test/source checker and exact-head Actions are PENDING; no PASS is claimed for this slice.
- XY-C1 #47657053526 belongs to older main 1bf56255; it is not current-source validation. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and verify backup SHA 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll the exact-head LPRng Checkread/Checkwrite workflow until source contract, GNU89 ASan/UBSan compile and runtime PASS. Inspect NVRAM #47657201508. Check whether a fresh XY-C1 run exists for this SHA; do not reuse #47657053526 for the newer LPRng source fix. Continue independent source-backed work while any unrelated Actions are pending.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.