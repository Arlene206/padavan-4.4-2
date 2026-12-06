## Current slice — Retry managed /home/admin link removal

- Parent: `8f2e66c8a5246717670a34f54c45c59e1e1fadeb`. A source audit found the last raw unlink in `services_stor.c`: `restore_home_dir()` safely gates `/home/admin` with `lstat()` (only a managed symlink or missing path is replaceable), but used one raw `unlink()`. EINTR left the managed link in place and made storage teardown fail rather than restoring `/home/root`.
- This commit routes removal through `config_file_unlink_staged("/home/admin")`, retaining the existing lstat/non-symlink protection. Captures errno only on helper failure, because helper success on ENOENT is idempotent and should not be misreported as an unlink error.
- Extended `config_file_sync_parent_path.c` with injected pathname-unlink tests for transient EINTR recovery, bounded persistent EINTR with path retained, ENOENT idempotency and EACCES preservation. Existing descriptor-relative unlinkat test from the parent remains.
- Storage workflow source contract now requires safe lstat preflight plus shared helper, rejects raw `unlink("/home/admin")`, and requires both pathname and unlinkat fault-injection test cases.
- Parent exact 8f Actions: storage hotplug #47678548459 queued; XY-C1 #47678548275 in progress before target build; NVRAM parent f06 #47678087003 subsequently PASS. Parent f06 NFS #47678087103, storage #47678086902, storage-enable #47678087078 and Samba #47678086849 PASS. No L3 claim; physical router L4 NOT VERIFIED.

## Current repository state

- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- `f06e5348fdd4673c5b488f3afb4a1f17861e9a44` NFS exports cleanup: NFS #47678087103 PASS; Storage #47678086902 PASS; storage-enable #47678087078 PASS; Samba #47678086849 PASS; NVRAM #47678087003 PASS. XY #47678086764 still in Build (TRX/artifact pending).
- `8f2e66c8a5246717670a34f54c45c59e1e1fadeb` mount-link rollback: storage #47678548459 queued; XY #47678548275 in progress before target build; no exact-host result yet.
- Earlier established fixes retained: USB NDIS tri-state; MAC source validation; HTTPD checked NVRAM mode reads; Samba EINTR cleanup and transaction journal; storage home link replacement guard; XY-C1 RC path trigger `trunk/user/rc/src/**`.
- Current managed home-link unlink helper change: exact-host/XY Actions pending. Physical router L4 NOT VERIFIED.

## Active task

1. Verify the exact-head storage-hotplug sanitizer/source-contract run for both path and descriptor-relative cleanup helpers.
2. Poll parent 8f's storage #47678548459 and XY #47678548275 separately; check parent f06 XY #47678086764 after Build.
3. Continue an independent production reliability defect once these checks advance; main-only atomic commits, frozen backup immutable.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS (sanitizer and production source contract).
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD security #47676347673 PASS.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage #47676668648, storage syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI #47676668546 and NVRAM #47676668622 PASS; XY #47676668933 had not finished TRX/artifact.
- `2d18855146fca807551208f8a36207bf24702c4e`: Samba #47677725454, AP/router #47677725419, MiniUPnP select #47677725469, UDP #47677725458, NFQUEUE #47677725444, AI #47677725410, 802.1x #47677725459, Process #47677725457 and HTTPD #47677725479 PASS; NVRAM/XY were still in progress at that earlier poll.
- `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`: NFS #47678087103, storage #47678086902, storage-enable #47678087078, Samba #47678086849 and NVRAM #47678087003 PASS; XY #47678086764 at Build, TRX/artifact pending.
- `8f2e66c8a5246717670a34f54c45c59e1e1fadeb`: exact storage #47678548459 queued; XY #47678548275 in progress before target build. No host/firmware completion claimed.
- Current managed `/home/admin` cleanup retry: exact-head Actions pending. Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Read live main and inspect the exact-head storage-hotplug run. Confirm `restore_home_dir()` still lstat-gates the path then invokes `config_file_unlink_staged()`, and both C fault-injection tests pass under ASan/UBSan. Poll the parent 8f and f06 XY runs independently; only claim L3 when Build, TRX validation and artifact upload pass on a single exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
