## Current repository state

- Parent for current production wiring fix: `c7d2d400e00ee389f903e8f6ad3318412bcda351`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state implementation `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV means absent, other interface-probe errors remain UNKNOWN and propagate.
- Production RC link include fix `7f689b47e9e8fe8726726706e4e87fe906d781a3`: exact XY-C1 #47673931116 Build/TRX/artifact PASS, L3 only for that exact SHA.
- MAC colon-form validation `25861037576e4ce3315349f818bfeaa0c6e6bbfa` initially failed MAC #47675230279 because hyphen input passed a length-only guard. Strict colon/hex parser `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6` passed exact MAC #47675424526 and its source checker.
- Compact 12-hex policy/test was then added on `c7d2d400e00ee389f903e8f6ad3318412bcda351`, but exact MAC #47675669935 failed source checker step 4 because `common_ex.c::mac_conv()` still used the old length-only check; the helper had not been wired into production. Its preceding C policy test passed. Exact XY #47675670001 was in progress before target Build at last poll. No L3 claim for c7.
- Current production correction wires compact MAC validation into `mac_conv()`, removes redundant output-buffer sentinel checks, and strengthens source-contract checks. Exact new SHA/Actions must be refreshed after this commit.
- Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify the new source checker confirms both production functions call their format-specific policy before conversion.
2. Fetch exact-head MAC, Process/NVRAM and XY-C1 Actions. Require MAC sanitizer and checker PASS; require XY Build/TRX/artifact on one exact SHA before L3.
3. Continue with a distinct caller-backed issue only after this is closed; atomic main commits and frozen backup immutable.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for this SHA.
- Exact `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6`: MAC #47675424526 PASS with strict colon/hex tests; XY #47675424610 in progress before Build at last poll.
- Exact `c7d2d400e00ee389f903e8f6ad3318412bcda351`: MAC C policy sanitizer step PASS, checker step failed because `mac_conv()` was not yet wired to compact-form policy; XY #47675670001 still in progress before Build step 44 at last poll.
- Current source wiring correction: exact-head Actions pending; no L3 claim.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and poll exact current-head MAC, Process and XY-C1 runs. Confirm both `mac_conv()` and `mac_conv2()` call the right format validator before copying, the C sanitizer tests/source checker pass, and the XY Build/TRX/artifact all pass on the same SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
