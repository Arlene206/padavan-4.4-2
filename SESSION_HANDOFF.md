## Current repository state

- Parent for the current storage home-link hardening slice: `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3` (`fix(httpd): fail closed when manual commit mode is unreadable`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state presence fix `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV proves absence; other probe errors remain UNKNOWN.
- MAC parser series: `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6` strict colon/ASCII-hex validation; `1ee420a80e01dfab9fe6e04c12499b25c4fca767` wires compact validation into `mac_conv()`; exact MAC #47675817187 PASS.
- HTTPD manual-commit protection: `nvram_commit_safe()` now uses checked `nvram_manual` NVRAM access and fails closed on backend read errors; exact HTTPD security run #47676347673 on 1e7 PASS.
- New storage finding: `restore_home_dir()` previously unlinked every non-directory `/home/admin` entry, including an unrelated regular file or special node. Current patch adds `lstat()` and permits replacement only for an existing symlink or an absent path; non-symlink entries are preserved and return EEXIST.
- Exact 1e7 Actions at last poll: USB storage #47676347765, Process umbrella #47676347525, Process inventory #47676347569, NVRAM audit #47676347656 and XY-C1 #47676347518 were IN_PROGRESS; HTTPD #47676347673 PASS. No L3 claim until Build/TRX/artifact all pass on one exact production SHA.
- This storage patch's exact-head sanitizer/source-contract and XY-C1 Actions are pending. Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify the exact-head storage regression: GNU89 ASan/UBSan policy test and the production `restore_home_dir()` lstat-before-unlink source contract must PASS.
2. Poll exact-head USB storage, Process, NVRAM and XY-C1 runs. L3 requires Build XY-C1, TRX verification and artifact upload on the same exact SHA.
3. Continue with another distinct caller-backed P1/P2 defect; keep main-only atomic commits and leave the backup untouched.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- Exact `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; the associated host regressions are recorded in `dev_log.md`, but XY-C1 #47675817200 had not yet completed its Build/TRX/artifact gate at last poll.
- Exact `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD security #47676347673 PASS; USB storage, Process, NVRAM and XY-C1 were still running at last poll. Its XY run is not an L3 result yet.
- Current storage home-link guard: exact-SHA host/source and firmware gates pending.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch the live `main` SHA and inspect the exact current-head USB storage regression for the new `lstat()` preflight and policy test. Then poll that SHA's Process/NVRAM and XY-C1 jobs; do not claim L3 unless Build, TRX verification and artifact upload all pass on the same SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
