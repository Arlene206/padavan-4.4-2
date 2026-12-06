## Current repository state

- Main-only continuous development. Current source commit is 55d633c50c3ef380fa723e435a5746e1bbcc9239; this documentation-only size correction is parented to it. Fetch live main and exact-head Actions before the next source change.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- MTD metadata ioctl, /dev/mtdN open and absolute SEEK_SET retries are exact-head HOST/ACTIONS VERIFIED on 55d: Flash MTD #47654922934 PASS, including GNU89/ASan/UBSan fault-injection tests and the source contract. EEPROM MTD #47654110949 PASS on the prior source tree; current exact-head EEPROM rerun is pending.
- The five MTD seek call sites now use the shared SEEK_SET-only helper; no relative seek API is exposed. Destructive MEMERASE/MEMUNLOCK operations are not retried.
- AI handoff checks #47654665691 (on 715) and #47654923036 (on 55d) FAILED only because REFACTOR_ROADMAP.md was 131086 UTF-8 bytes, 14 bytes above its 131072 hard cap. The AliDDNS roadmap row was corrected and now measures 130952 UTF-8 bytes. Exact-head AI handoff rerun after this documentation correction is still required; do not claim it passed yet.
- AliDDNS target BusyBox 1.24 mv -T/source contract run #47654665763 PASS. It confirms CONFIG_MV, -T option parsing and rename(source,dest) semantics for the retry-lock publication path.
- Exact 55d XY-C1 run #47654923041 is IN_PROGRESS; require Build XY-C1, TRX verification and artifact upload to PASS before MTD firmware L3. Parent 465b XY-C1 #47654110988 also remained in progress and is not a gate for newer source.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the exact-head AI handoff workflow after the roadmap size correction; the revised file is 130952 UTF-8 bytes, below the 131072-byte limit.
2. Verify exact-head XY-C1 #47654923041 through Build, TRX verification and artifact upload.
3. Keep the MTD host PASS boundary for SHA 55d633c50c3ef380fa723e435a5746e1bbcc9239; inspect any exact-head failures and continue independent source work while firmware CI runs. Keep frozen backup read-only.

## Verification boundary

- Exact SHA 55d633c50c3ef380fa723e435a5746e1bbcc9239: Flash MTD #47654922934 PASS, including GNU89/ASan/UBSan errno/ioctl/open/absolute-seek tests and full source-contract step.
- AI handoff #47654923036 FAILED at the roadmap byte-size guard (131086 > 131072); the latest roadmap blob reduces it to 130952 UTF-8 bytes. No successful AI handoff rerun is claimed yet.
- XY-C1 #47654923041 is in progress; Build/TRX/artifact must all pass on the exact current production source before L3.
- AliDDNS BusyBox compatibility contract #47654665763 PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and verify frozen backup SHA 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll the latest AI handoff documentation workflow for successful full check after the roadmap trim; confirm the hard-size guard passes. Poll XY-C1 for #47654923041 through Build, TRX verification and artifact upload; require all three PASS on the exact production-source tree before L3. The MTD host regression already passed on 55d633c50c3ef380fa723e435a5746e1bbcc9239. Continue independent tasks while unrelated runs remain pending.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.