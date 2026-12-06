## Current repository state

- Live main at the last checkpoint: `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`. The immediately preceding commit `b974f63cebc9ee180b589c197e6f6c5b3f19e287` hardened Samba passdb cleanup against interrupted `unlink()`: eight-bounded EINTR retries, ENOENT idempotency and preservation of other errors. Exact Samba share stability run #47676668561 PASS on descendant `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state presence fix `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV proves absence; other probe errors remain UNKNOWN.
- MAC converters are fixed end-to-end: compact `mac_conv()` and colon-form `mac_conv2()` validate raw input before formatting. Exact MAC #47675817187 PASS on `1ee420a80e01dfab9fe6e04c12499b25c4fca767`.
- HTTPD manual-commit protection `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3` replaces unchecked `nvram_get_int("nvram_manual")` with checked access and fail-closed read-error handling. Exact HTTPD security #47676347673 PASS.
- Storage home-link hardening `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: `restore_home_dir()` now uses `lstat()` and replaces only a managed symlink or missing path; it refuses to unlink an unrelated regular file or special node. This commit was parented by the Samba passdb fix `b974f63cebc9ee180b589c197e6f6c5b3f19e287`.
- Exact `cf1ecf1` verification at the last poll: Samba share stability #47676668561 PASS; storage workflow syntax #47676668628 PASS; USB storage regression #47676668648 was still running before its new storage-eject test (step 33); XY-C1 #47676668933 was still before Build step 44; NVRAM audit #47676668622 and Process/other host regressions were still in progress or queued. No L3 claim for cf1ecf1.
- Physical router L4 remains NOT VERIFIED.

## Active task

1. Inspect exact-head USB storage #47676668648 through the storage home-link ASan/UBSan regression and source-order contract. Fix any genuine failure rather than treating pending as success.
2. Poll exact-head XY-C1 #47676668933, Process and NVRAM runs. L3 requires Build, TRX verification and artifact upload on the same exact production SHA.
3. Continue with a distinct caller-backed P1/P2 defect; main-only atomic commits, backup immutable.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- Exact `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; its XY-C1 #47675817200 had not completed Build/TRX/artifact at last recorded poll.
- Exact `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD security #47676347673 PASS; XY-C1 #47676347518, NVRAM #47676347656 and Process #47676347525/#47676347569 were pending/in progress at last poll, so no L3.
- Exact storage commit `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561 and storage-workflow syntax #47676668628 PASS; storage host regression, NVRAM and XY-C1 still pending/in progress at last poll.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and poll exact-head USB storage #47676668648. Confirm the new home-link test accepts symlink/missing entries and rejects non-symlink entries, and confirm production `lstat()`/policy checks precede `unlink()`. Then poll the same SHA's XY-C1 Build/TRX/artifact and NVRAM/Process workflows without carrying evidence across SHAs.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
