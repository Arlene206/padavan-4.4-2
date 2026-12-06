## Current repository state

- Main-only continuous development. This checker-only repair follows the networkmap ARP send retry implementation; resolve the new commit SHA from live main before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `e0f27b83d8146787c1c912adc691f79924f788fc`: U2EC UDP, NVRAM audit, AI handoff and process inventory were PASS on exact SHA. Networkmap workflow #47658753198: all 13 GNU89 ASan/UBSan runtime regressions PASS, including ARP send retry; final source checker FAILED only because it still expected the previous one-shot `sendto(raw_sockfd,...)` call. The checker had already been extended to require the new helper but the old positive assertion was left behind. This follow-up removes the stale assertion and retains a negative assertion forbidding direct one-shot sends.
- Parent XY-C1 #47658753297 was IN_PROGRESS at production Build; the exact-head build/TRX/artifact chain remains unverified.
- Physical router and USB printer hardware L4 remain NOT VERIFIED.

## Active task

1. Poll the exact-head networkmap signal-stability workflow for THIS COMMIT; require the entire GNU89 ASan/UBSan suite and all production-source contracts to PASS.
2. Poll a fresh exact-head XY-C1 run for THIS COMMIT through Build, TRX verification and artifact upload before claiming firmware L3.
3. Continue independent source-backed fixes while Actions are pending; preserve the frozen backup.

## Verification boundary

- Parent `e0f27b83d8146787c1c912adc691f79924f788fc`: networkmap workflow #47658753198 had all runtime tests PASS; source contract failed only on the stale direct-sendto positive assertion. U2EC, NVRAM, AI handoff and process inventory were PASS on the same parent SHA.
- Parent XY-C1 #47658753297 was still IN_PROGRESS in production Build at last poll; TRX verification/artifact upload not verified.
- The checker correction in THIS COMMIT has not yet been run by exact-head Actions. No L3 or physical-device L4 claim is made.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT to its full SHA; confirm the backup SHA. Poll the networkmap signal-stability workflow attached to this exact SHA and verify source contract PASS. Also poll XY-C1 attached to the same SHA through Build, TRX verification and artifact upload. If networkmap still fails, inspect the exact source-checker log before modifying production code; the preceding parent failed only due to the obsolete assertion described above.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.