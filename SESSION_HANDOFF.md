## Current repository state

- Main-only continuous development. This unlock-safety slice is parented to main SHA 10fbc62a2a95b34d8c82a8751b1257477cdfb97b; fetch live main and exact-head Actions before the next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Exact source 10fbc62: Flash MTD #47655857532 PASS (GNU89 errno + ioctl/open/absolute-seek/procfs fault-injection regression and full source/path-filter contract); EEPROM MTD #47655857376 PASS; AI handoff #47655857451 PASS; process inventory #47655857411 PASS; process lifecycle #47655857598 PASS; NVRAM #47655857370 PASS; HTTPD #47655857530 PASS; AP/router #47655857495 PASS; MiniUPnP select #47655857436, UDP #47655857564 and NFQUEUE #47655857646 PASS; 802.1x #47655857457 PASS.
- Production MTD work includes retry-safe metadata ioctls, /dev/mtdN open, absolute SEEK_SET and incremental /proc/mtd discovery. A new review found MEMUNLOCK failures were ignored before MEMERASE. Kernel mtdcore confirms EOPNOTSUPP means no unlock callback; the new gate accepts only that optional case and aborts before erase on all other unlock failures.
- New optional-unlock policy/test/source-order checks are PENDING at commit time.
- XY-C1 exact source 10fbc #47655857721 is IN_PROGRESS at Build XY-C1, with TRX verification and artifact upload pending at last poll. It predates this unlock change; fresh exact-head firmware L3 is required.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head Flash MTD host workflow, including the new optional-unlock GNU89/ASan/UBSan test and source-order contract.
2. Verify a fresh exact-head XY-C1 Build, TRX output and artifact upload for the new unlock-gated production source.
3. Continue independent reliability fixes while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Exact parent 10fbc62: Flash MTD #47655857532 PASS (all prior procfs/ioctl/open/seek tests and source contract); EEPROM MTD #47655857376 PASS; AI handoff #47655857451 PASS; process inventory #47655857411 PASS; process lifecycle #47655857598 PASS; NVRAM #47655857370 PASS; HTTPD #47655857530 PASS; AP/router #47655857495 PASS; MiniUPnP select/UDP/NFQUEUE #47655857436/#47655857564/#47655857646 PASS; 802.1x #47655857457 PASS.
- New unlock policy/test/source gate and exact-head Actions are PENDING at commit time. No PASS or firmware L3 is claimed for this change.
- Exact 10fbc XY-C1 #47655857721 was in progress at Build before the unlock change and cannot verify it.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and confirm backup SHA 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll exact-head Flash MTD for the optional-unlock policy regression and source-order contract. Poll a new exact-head XY-C1 run through Build, TRX verification and artifact upload; all must pass on the unlock-gated source before L3. Do not reuse XY #47655857721 as a gate for this newer production source.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.