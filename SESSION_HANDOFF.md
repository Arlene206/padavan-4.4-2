## Current repository state

- Main-only continuous development. This MTD seek slice is parented to main SHA 715136f222055054c4cc05ee79fd5243f98c4e8f; fetch live main and exact-head Actions before the next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- MTD metadata ioctl and /dev/mtdN open retry are host/ACTIONS VERIFIED on exact SHA 465b: Flash MTD #47654110960 PASS, including GNU89/ASan/UBSan regressions and source contract; EEPROM MTD #47654110949 PASS.
- Exact 465b checks PASS: Process lifecycle #47654110987, process inventory #47654111000, NVRAM #47654110915, AI handoff #47654111002, HTTPD #47654110910, AP/router #47654111007, 802.1x #47654111109, MiniUPnP UDP #47654111048, NFQUEUE #47654111100, select bounds #47654110963 and workflow-size #47654111033.
- Main's latest parent commit 715136f adds an AliDDNS target-BusyBox mv -T compatibility contract and workflow path filter. Exact AliDDNS #47654665763 and AI handoff #47654665691 were IN_PROGRESS at the MTD slice checkpoint; no pass is claimed for those runs.
- New MTD source slice adds an absolute SEEK_SET-only wrapper in process_io_retry_policy.h and routes all five flash_mtd.c lseek call sites through bounded EINTR retry. The GNU89 fault-injection tests cover transient interruption recovery, exact retry exhaustion, hard-error non-retry and missing callback. The Flash MTD workflow watches the shared retry header for push and pull_request.
- The new exact-head Flash MTD host regression and XY-C1 are PENDING at commit time. Parent XY-C1 #47654110988 for 465b was still IN_PROGRESS at Build XY-C1, with TRX/artifact pending; it does not validate this new seek change. Require exact-head Build, TRX verification and artifact upload PASS before firmware L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head Flash MTD ioctl/open/absolute-seek regressions and the complete source contract.
2. Verify exact-head XY-C1 Build, TRX verification and artifact upload for the MTD source.
3. Poll the separate AliDDNS BusyBox mv -T run #47654665763 and AI handoff #47654665691; inspect failures if any. Continue independent source-backed work while unrelated Actions run. Keep frozen backup read-only.

## Verification boundary

- Exact parent SHA 465b255deea8320207ccdfd69071881ce91cd27d: Flash MTD #47654110960 PASS (metadata ioctl and device-open retry), EEPROM MTD #47654110949 PASS, Process lifecycle #47654110987 PASS, Process inventory #47654111000 PASS, NVRAM #47654110915 PASS and AI handoff #47654111002 PASS.
- New absolute-seek helper, tests, checker and exact-head Actions are PENDING at commit time; no host PASS or firmware L3 is claimed for this slice.
- Parent XY-C1 #47654110988 was still building before the new SEEK_SET production source; it cannot be used as the current-source gate.
- Latest AliDDNS BusyBox target compatibility run #47654665763 and AI handoff #47654665691 were pending at the checkpoint.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and confirm the frozen backup SHA remains 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll the exact-head Flash MTD workflow until the GNU89/ASan/UBSan tests and full source-contract checks PASS; confirm all five flash_mtd.c seek sites use the SEEK_SET-only helper. Poll exact-head XY-C1 through Build, TRX verification and artifact upload; no L3 until all pass on this exact source SHA. Also inspect AliDDNS #47654665763 and AI handoff #47654665691. Repair any failed exact-SHA check rather than borrowing a parent result.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.