# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the firmware product-ID alignment slice: `b0c71ac2a308b1d10c6f6719b807ba19bfa04e3b`. Main-only development continues with complete-tree atomic commits and non-forced expected-parent compare-and-swap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched/read-only.
- The ifconfig errno fix `cd398ede090f10051e8739e40b297e7168a279bb` has same-SHA XY-C1 #47585275982 SUCCESS: production-input detector, firmware Build, TRX verification and artifact upload all PASS. This is the first fully confirmed L3 on the current series; it does not cover later product-source commits.
- Demand-PPP local-address fail-closed source change `ca34e46f2479a811ddaf534b312a794ada80b356` had WAN route #47586328442 fail at an outdated source-contract whitespace assertion; checker correction `b0c71ac2a308b1d10c6f6719b807ba19bfa04e3b` has exact WAN route #47586414521 PASS. XY-C1 #47586328348 for `ca34e46` was still IN_PROGRESS at last poll (Build underway, TRX/artifact pending).
- No physical-router test has been done; hardware L4 is NOT VERIFIED.

## Active task

- Firmware image identity was inconsistent end-to-end. HTTPD compared a 12-byte prefix, but `mkimage` defines and writes a 23-byte product field. This rejected valid 13-byte PIDs such as NETGEAR-R7450 and could accept a different product sharing a prefix.
- More importantly, Ralink's mkimage invocation used `CONFIG_FIRMWARE_PRODUCT_ID` (the board directory name), while HTTPD checks `BOARD_PID`. The JDCLOUD-RE-CP-02 directory uses PID `RE-CP-02`, so the generated stock image and the updater's expected identity did not agree.
- This slice derives `BOARD_PID` from the selected `board.h`, passes it to mkimage, and makes HTTPD compare the full zero-padded 23-byte field. Regression covers 13-byte and maximum-length IDs, prefix/suffix collisions, overlong IDs and empty configuration.

## Exact-head verification

- Inspect HTTPD security workflow on the exact new SHA; its GNU89 ASan/UBSan image-header test and production source contract must pass.
- Inspect exact same-SHA XY-C1 run: production-input detector, Build XY-C1, TRX verification and artifact upload must all PASS. A maker change without that full L3 gate is not validated.
- Also inspect workflow-size and AI handoff-doc checks; roadmap must stay under 131,072 bytes.

## Verification boundary

The policy tests prove byte-level matching behavior on the host and source contracts prove the maker/updater use the same selected BOARD_PID. They do not prove every board's full firmware installation or physical-router behavior. Exact XY-C1 Build/TRX/artifact remains required for this commit; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the exact firmware-ID commit SHA.
2. Inspect HTTPD image-header sanitizer/source-contract results and repair any concrete failures.
3. Inspect exact-SHA XY-C1 production detector, Build, TRX and artifact independently.
4. Confirm the handoff and workflow-size gates; then continue an independent P1 source defect.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
