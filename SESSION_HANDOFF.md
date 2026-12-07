# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- The live main handoff commit is the child of production-source checkpoint `9a81d396c6064012fb1089a4febb540eda8580e4` (source commit parent: `a96bbabf56dd0aeecce28eb82af2cd1906d16244`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, unchanged.
- No local firmware checkout/compiler or physical router is available. No local C/shell execution, firmware L3, or hardware L4 is claimed for the current source slice.
- Legacy PR #1 is closed/unmerged. Do not port its superseded CA/HMAC work.

## Active task — storage home-link restoration must not follow unrelated symlinks

### Defect and implementation

- In `trunk/user/rc/src/services_stor.c`, `restore_home_dir()` previously called stat-based `check_if_dir_exist_status("/home/admin", ...)` before checking whether the path was the exact managed symlink. Because `stat()` follows symlinks, an unrelated symlink to any existing directory was misclassified as a real directory and returned success before the managed-target check.
- The fix starts with `lstat("/home/admin", ...)`. A real directory and the exact `/home/root` symlink are preserved; an unrelated symlink, regular file or other node is rejected. A failed `lstat` is accepted as absence only for `ENOENT`; other inspection and `readlink` errors propagate.
- Once absence is confirmed, the code creates the managed symlink directly. It no longer unlinks `/home/admin` after an absence check, avoiding deletion of an entry that races into the path.
- Added `storage_home_link_policy.h` and GNU89 C regression cases for real directories, the exact managed symlink, an unrelated symlink to a directory, missing versus inaccessible paths, non-directory nodes, readlink failures, symlink creation errors and invalid inputs. Updated the Python storage source checker and the storage workflow's inline source contract.
- Six files were committed together in production-source commit `9a81d396c6064012fb1089a4febb540eda8580e4`:
  `services_stor.c`, `storage_home_link_policy.h`, `tests/storage_home_link_policy.c`, `scripts/check_storage_safe_remove.py`, `.github/workflows/storage-hotplug-stability.yml`, and `dev_log.md`.
- Production-source commit parent: `a96bbabf56dd0aeecce28eb82af2cd1906d16244`; complete tree: `cb3d0a9ef7bbc2499b69d348282bd348e3f12bce`. The commit was published to main with a non-forced expected-SHA update.

### Exact-head Actions for source SHA `9a81d396c6064012fb1089a4febb540eda8580e4`

- **PASS** — AI handoff documentation contract #47754224838.
- **PASS** — storage workflow syntax #47754224863.
- **PASS** — GitHub Actions workflow file-size guard #47754224825.
- **PASS** — Process lifecycle inventory #47754224849.
- **PASS** — Process inventory and lifecycle fail-closed regression #47754224831.
- **PASS** — the other completed host workflows returned for this exact head, including Samba configuration, NFS start/reload, Firefly, MiniUPnP, AP/router checked-consumer, firewall, NVRAM, HTTPD authentication, 802.1x and USB modem checks.
- **IN_PROGRESS at last poll** — USB storage hotplug stability regression #47754224840, job #146413814704. Its only completed step was job setup; `actions/checkout@v4` was still running. The source-specific storage tests, including the new C policy regression and Python source contract, had not run yet. No failure was reported.
- **IN_PROGRESS at last poll** — XY-C1 firmware validation #47754224875, job #146413814792, at `Build XY-C1`. TRX verification and artifact upload were still pending.
- The combined-status endpoint returned no status contexts. Do not treat that as PASS.
- **L3 NOT VERIFIED**: the same-SHA Build, TRX verification and artifact upload have not all passed. **Physical-router L4 NOT VERIFIED**.

## Verification boundary

- The source change is committed; its dedicated USB storage regression remains pending at checkout as recorded above. No local test result is claimed.
- Never transfer CI or firmware evidence across SHAs. For L3, require Build XY-C1, TRX verification and artifact upload to all pass on one exact production-source SHA.
- The frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue an independent task. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Recover the repository startup protocol once. Confirm the live main head and frozen backup head without modifying the backup.
2. Re-poll the exact-source runs `47754224840` (USB storage hotplug) and `47754224875` (XY-C1) for SHA `9a81d396c6064012fb1089a4febb540eda8580e4`.
3. For storage failure, inspect the failing job log and fix the source/test contract. In particular, confirm the new `storage_home_link_policy.c` regression executes and `scripts/check_storage_safe_remove.py` accepts the exact lstat-first source. Do not call an in-progress checkout a test result.
4. For XY-C1, require Build, TRX verification and artifact upload all to pass on the same production source SHA before recording L3. Hardware L4 remains separate.
5. Once pending exact-head CI is accounted for, continue with a distinct caller-backed P1/P2 storage or RC reliability defect. Do not repeat the completed home-link audit or the already-passing AliDDNS keeper work.
6. Keep backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only; use complete-tree commits and non-forced expected-SHA updates only.
