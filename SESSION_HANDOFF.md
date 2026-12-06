## Current repository state

- Main-only continuous development. This /proc/mtd reliability slice is parented to main SHA d4c6a6bc7dd3575dc38eca00fff6e33ae48de74b; fetch live main and exact-head Actions before the next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Production MTD SHA 55d633c50c3ef380fa723e435a5746e1bbcc9239 passed Flash MTD host #47654922934 (GNU89/ASan/UBSan ioctl/open/absolute-seek tests), shared-stdio #47654922918 and Process lifecycle #47654922969. EEPROM MTD #47655252205 PASS after its checker was aligned with SEEK_SET helper.
- Exact parent d4c6: Flash MTD workflow dependency/filter contract #47655503872 PASS; AI handoff #47655503914 PASS; HTTPD #47655252210 PASS. AliDDNS target BusyBox 1.24 mv -T/source contract #47654665763 PASS; retry-lock lifecycle #47653083753 PASS.
- New source slice replaces mtd_dev_idx() stdio /proc/mtd enumeration with incremental reads through bounded process_io_open_with_retry()/process_io_read_with_retry(). New policy header preserves partial lines, skips overlong rows, preserves hard errors and only returns ENOENT after a completed scan. Six new fault-injected tests and source/workflow path contracts are part of the pending exact-head host check.
- Parent XY-C1 #47654923041 for production source SHA 55d633c is still IN_PROGRESS at Build, TRX/artifact pending. It predates the new /proc/mtd parser and does not validate this slice. Require a new exact-head XY-C1 Build/TRX/artifact PASS before firmware L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head Flash MTD GNU89/ASan/UBSan tests and source-contract coverage for bounded /proc/mtd discovery, including the new header in push and pull_request filters.
2. Verify a fresh exact-head XY-C1 Build, TRX output and artifact upload for the updated MTD production source.
3. Inspect any failures from exact-SHA logs and continue independent source-backed fixes while unrelated Actions are pending. Keep frozen backup read-only.

## Verification boundary

- Exact parent d4c6: Flash MTD workflow dependency/path-filter contract #47655503872 PASS; AI handoff #47655503914 PASS; HTTPD #47655252210 PASS.
- Prior production source 55d633c: Flash MTD host #47654922934 PASS for ioctl/open/absolute-seek helper tests, shared-stdio #47654922918 PASS, Process lifecycle #47654922969 PASS and EEPROM source contract #47655252205 PASS. These do not exercise the new /proc/mtd parser.
- New procfs policy, production integration, six injected tests and exact-head Actions are PENDING at commit time; no host PASS is claimed for this slice.
- XY-C1 #47654923041 remains in progress on the older production source; no firmware L3. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and verify frozen backup SHA 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll the exact-head Flash MTD workflow until every GNU89/ASan/UBSan test and procfs/source-contract step PASS; inspect any failure log. Poll the new exact-head XY-C1 through Build, TRX verification and artifact upload, requiring all PASS on this source tree before L3. Parent d4c6 MTD and AI workflow checks passed, but they predate the procfs source change.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.