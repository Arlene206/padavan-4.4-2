## Current repository state

- Live main at the start of this slice: `47e770bf0619b6b649283188e15fbe747f35c6ce`; this was a handoff-only checkpoint commit, whose AI documentation contract #47676800103 PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS tri-state probe `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV proves absence; all other ioctl failures remain UNKNOWN. RC include/link correction `7f689b47e9e8fe8726726706e4e87fe906d781a3` passed exact XY-C1 Build/TRX/artifact #47673931116; L3 only for that SHA.
- MAC converters now validate raw data before conversion. Exact MAC #47675817187 on `1ee420a80e01dfab9fe6e04c12499b25c4fca767` passed the GNU89 ASan/UBSan regression and both production source contracts.
- HTTPD NVRAM manual-commit fix `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3` prevents an unreadable `nvram_manual` setting from being treated as auto-commit; exact HTTPD auth/security #47676347673 PASS.
- Samba passdb cleanup fix `b974f63cebc9ee180b589c197e6f6c5b3f19e287` adds bounded EINTR retry, ENOENT idempotency and non-EINTR error preservation. Exact Samba #47676609759 on b974 PASS; descendant cf1 #47676668561 Samba regression PASS.
- Storage home-link fix `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152` uses `lstat()` and refuses to unlink an unexpected non-symlink `/home/admin` entry. Exact storage hotplug #47676668648 PASS, including sanitizer regression and source contract; workflow syntax #47676668628 and Process inventory #47676668787 PASS.
- Identified a firmware-validation coverage hole: `trunk/user/rc/src/samba_passdb_policy.h` is a production header (`is_non_firmware_input()` correctly returns false), but it was absent from the XY-C1 workflow's top-level `paths` trigger. Its dynamic fail-safe detector cannot help if GitHub never starts that workflow. The passdb-only b974 change therefore had no exact-head XY-C1 run; descendant cf1 triggered for unrelated `services_stor.c`. This commit adds the header to the workflow trigger and a path-detector unit test.
- Exact cf1 XY-C1 #47676668933 was still building at Build XY-C1; TRX/artifact pending. NVRAM audit #47676668622 still in its raw userland/kernel audit step. No L3 claim for cf1. Physical router L4 NOT VERIFIED.

## Active task

1. Verify the detector unit test for the new Samba production-header path and inspect the exact-head XY-C1 Build/TRX/artifact triggered by this workflow change.
2. Poll parent cf1 XY-C1 #47676668933 and NVRAM audit #47676668622 without transferring results to this new SHA.
3. Continue with another caller-backed production defect; atomic main commits only, frozen backup untouched.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; its own XY run had not completed Build/TRX/artifact at last recorded poll.
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD auth/security #47676347673 PASS. Its XY/NVRAM/Process jobs were still pending/in progress at last poll.
- `b974f63cebc9ee180b589c197e6f6c5b3f19e287`: Samba share stability #47676609759 PASS; no exact-head XY run due the missing workflow path trigger fixed in this commit.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage hotplug #47676668648, storage-workflow syntax #47676668628, Process #47676668787, HTTPD #47676668644 and AI docs #47676668546 PASS. XY #47676668933 Build pending; NVRAM #47676668622 in progress. No L3 claim.
- This workflow-trigger regression fix's exact-head XY validation is pending. Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main SHA. Verify `test_samba_passdb_policy_header_triggers_xy_c1_build` passes on the exact head and inspect the newly triggered XY-C1 run; require Build, TRX verification and artifact upload on one SHA before L3. Poll cf1's previous XY/NVRAM attempts separately. Then continue an independent source-backed fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
