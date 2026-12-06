## Current repository state

- Main-only continuous development. The new LPRng Checkwrite error slice is committed in THIS COMMIT; fetch live main and verify its SHA before any further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent MTD unlock slice `4d5a1f364c099de10ee47f01e684410b41ce109d`: Flash MTD #47656613865 PASS, including bounded retry and optional-unlock fault-injection tests plus source contract; AI handoff #47656613780 PASS; process inventory #47656613868 PASS; workflow-size guard #47656613877 PASS; MiniUPnP NFQUEUE #47656613898 PASS; AP/router #47656614019 PASS; 802.1x #47656613919 PASS; MiniUPnP UDP #47656613916 PASS; EEPROM MTD #47656613920 PASS; MiniUPnP select #47656614007 PASS. Process regression #47656613901, HTTPD #47656613900 and NVRAM #47656614145 were IN_PROGRESS at last poll.
- Exact parent XY-C1 #47656613952 is IN_PROGRESS. It is attached to parent `4d5a1f3`, not THIS COMMIT, so it cannot establish L3 for the new LPRng source change.
- LPRng `Checkwrite()` now captures a deterministic `EISDIR` when it rejects a directory after `fstat()`; previously the saved errno could remain stale or zero after successful `open()`. The new GNU89/ASan/UBSan regression and source contract are part of `lprng-checkread-open.yml`.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head `LPRng Checkread FIFO and Checkwrite symlink-creation safety` workflow for THIS COMMIT; require source contract and GNU89/ASan/UBSan runtime PASS.
2. Poll a fresh exact-head XY-C1 run for THIS COMMIT through Build, TRX verification and artifact upload. All three must pass on the same production source SHA before claiming firmware L3.
3. Continue independent reliability fixes while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `4d5a1f3`: Flash MTD optional-unlock regression #47656613865 PASS; exact-head AI, Process inventory, Workflow-size, MiniUPnP NFQUEUE/UDP/select, AP/router, 802.1x and EEPROM MTD checks listed above PASS. Process lifecycle regression, HTTPD, and NVRAM were still running at last poll.
- Parent XY-C1 #47656613952 was IN_PROGRESS at Build at last poll; it does not validate this LPRng change.
- LPRng Checkread/Checkwrite and XY-C1 checks for THIS COMMIT are pending at publication. No L3 claim is made.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, resolve THIS COMMIT to its actual SHA, and confirm the frozen backup SHA. Poll the LPRng `lprng-checkread-open.yml` run and the XY-C1 run attached to that exact SHA. Diagnose any failure from its job log before continuing; do not reuse parent `4d5a1f3` XY-C1 as validation for the LPRng change.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.