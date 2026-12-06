## Current repository state

- Main-only continuous development. Current MTD integration follow-up is parented to main SHA 189ac9650ed744a6a075e4594d3be523db5bc1ad; fetch live main and exact-head Actions before the next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- MTD metadata ioctl, /dev/mtdN open and all five absolute SEEK_SET retry sites are host/ACTIONS VERIFIED for production source SHA 55d633c50c3ef380fa723e435a5746e1bbcc9239: Flash MTD #47654922934 PASS with GNU89/ASan/UBSan tests and source contract; shared-stdio #47654922918 PASS; Process lifecycle #47654922969 PASS.
- AI handoff #47655092054 PASS after correcting the roadmap hard-size regression. The corrected REFACTOR_ROADMAP.md is 130952 UTF-8 bytes (under the 131072-byte limit). Previous AI failures #47654665691 and #47654923036 were solely the previous 131086-byte roadmap size.
- AliDDNS target BusyBox 1.24 mv -T/source contract #47654665763 PASS; retry-lock runtime/lifecycle #47653083753 PASS.
- EEPROM MTD run #47654923122 failed only because its production checker expected two raw lseek(SEEK_SET) expressions that were replaced by process_io_lseek_set(). Its policy/runtime tests passed. Checker script has now been updated to require the new SEEK_SET helper at both production read paths; exact-head rerun is pending.
- XY-C1 #47654923041 remains IN_PROGRESS at Build XY-C1, with TRX verification and artifact upload pending. Require both to PASS on the production-source tree before firmware L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head EEPROM MTD production-contract checker after changing its expectations from raw lseek to process_io_lseek_set().
2. Continue polling XY-C1 #47654923041 through Build, TRX verification and artifact upload.
3. Preserve the verified Flash MTD/host source boundary; investigate any new exact-head failure from logs. Keep the frozen backup read-only.

## Verification boundary

- Exact production source SHA 55d633c50c3ef380fa723e435a5746e1bbcc9239: Flash MTD #47654922934 PASS (GNU89/ASan/UBSan errno/ioctl/open/absolute-seek regressions and full source contract); shared-stdio #47654922918 PASS; Process lifecycle #47654922969 PASS.
- AI handoff #47655092054 PASS; roadmap size 130952 UTF-8 bytes. AliDDNS target BusyBox mv -T/source contract #47654665763 PASS.
- EEPROM MTD #47654923122: runtime/policy tests PASS; production integration checker FAIL only because it asserted obsolete raw lseek text. The checker is repaired in this follow-up; new exact-head EEPROM Actions result is pending.
- XY-C1 #47654923041 is IN_PROGRESS at Build; TRX/artifact pending. No firmware L3 claim yet.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and verify backup SHA 72f4f157a084f8184b9597ca5bf334b8080e5807. Poll the new exact-head EEPROM MTD run and require all compile/runtime and production integration steps PASS. Continue polling XY-C1 #47654923041 through Build, TRX and artifact. Flash MTD host and AI handoff have passed on their recorded exact source/document commits. Investigate any exact-head failure from its job log; do not borrow a parent run.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.