## Current repository state

- Main-only continuous development. The networkmap ARP send retry slice is committed in THIS COMMIT; resolve the actual SHA from live main before future edits.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `8504b8e88fabe33a4be993669b0efbf559702b49`: U2EC UDP send/receive workflow #47657956277 PASS (GNU89, ASan/UBSan and production contract); NVRAM transaction-boundary workflow #47657956317 PASS (all host regressions and raw ioctl/kernel caller audit); AI handoff #47657956298 PASS; process inventory #47657956442 PASS. XY-C1 #47657956302 remains IN_PROGRESS at production Build; all host regression/source contracts completed successfully, TRX verification and artifact upload are pending.
- Networkmap finding: AF_PACKET ARP sends were single-shot. EINTR used the existing failed-probe short-delay path and skipped the current probe. This slice retries bounded EINTR and treats only a full-length frame send as success. Physical router L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head `networkmap-signal-stability.yml` run for THIS COMMIT; require GNU89 ASan/UBSan regressions and the source contract to pass.
2. Poll the exact-head XY-C1 run for THIS COMMIT through Build, TRX verification and artifact upload; all must pass on the same SHA before claiming firmware L3.
3. Continue independent source-backed reliability work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `8504b8e88fabe33a4be993669b0efbf559702b49`: exact-head U2EC UDP send/receive workflow #47657956277 PASS; NVRAM transaction boundary #47657956317 PASS; AI handoff #47657956298 PASS; Process inventory #47657956442 PASS. Parent XY-C1 #47657956302 is IN_PROGRESS in Build; host regressions and production-source checks are complete, but TRX verification and upload have not run.
- The networkmap helper's focused regression is integrated into the existing `networkmap-signal-stability.yml`; this new exact-head Actions run is pending at publication. No firmware L3 claim is made.
- Physical-router/USB-printer L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and resolve THIS COMMIT to its full SHA; confirm the frozen backup SHA. Poll the networkmap signal-stability workflow and XY-C1 run attached to this exact SHA. Diagnose any compile, sanitizer, source-contract or TRX verification failure from its exact job log before continuing; do not reuse parent `8504b8e` XY-C1 for this ARP send-path change.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.