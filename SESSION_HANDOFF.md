## Current slice — Retry mount-link rollback after incomplete inventory

- Parent: `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`. `create_mp_link_impl()` may create a media link before it finishes reading `/proc/mounts`; malformed later rows or read/close errors make the inventory incomplete, so it must roll the link back. Both old rollback branches used raw `unlinkat()`/`unlink()`; one EINTR could leave the rejected mount link visible.
- This commit routes the pinned-parent branch through `config_file_unlink_staged_at(link_directory_fd, link_name)` and the path fallback through `config_file_unlink_staged(link_path)`. ENOENT is idempotent success; EINTR gets the shared bounded retry; other errors remain visible.
- Added fault-injected `unlinkat` regression to `config_file_sync_parent_path.c`: transient EINTR recovery, persistent EINTR bounded to max+1 calls with symlink retained, ENOENT idempotency, and EACCES on one call with link preserved. Storage workflow source contract requires both helpers and forbids raw rollback syscalls.
- Exact f06 parent: NFS #47678087103 PASS; Storage hotplug #47678086902 PASS (including existing config-file sync regression and storage graph); storage-enable #47678087078 PASS; Samba #47678086849 PASS. XY-C1 #47678086764 remained at Build (TRX/artifact pending); NVRAM #47678087003 remained at raw ioctl/kernel caller audit. No L3. Physical router L4 NOT VERIFIED.

## Current repository state

- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- Prior NFS exports cleanup commit `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`: exact NFS lifecycle #47678087103 PASS; Storage hotplug #47678086902 PASS; storage-enable #47678087078 PASS; Samba #47678086849 PASS. The NFS source-contract verifies all staged cleanup uses shared EINTR-safe helpers.
- f06 other jobs were still active at last poll: XY-C1 #47678086764 at Build, TRX/artifact pending; NVRAM #47678087003 at raw ioctl/kernel audit; MiniUPnP select #47678086983, Process #47678086999, Firewall #47678087043, IPv6 #47678086881, USB modem #47678086865, 802.1x #47678086811, AI #47678086834, UDP #47678086782, NFQUEUE #47678086818, HTTPD #47678086839, vsftpd #47678086784, libdisk #47678086781, MiniDLNA #47678086802 were in progress/queued.
- Current mount-link rollback fix changes storage production behavior and syscall regression; exact-head host and XY-C1 Actions pending. No L3 transfer from parent. Physical router L4 NOT VERIFIED.

## Active task

1. Verify exact-head storage-hotplug source contract and injected `unlinkat` regression.
2. Poll parent f06 XY-C1 Build/TRX/artifact and NVRAM audit; inspect new exact-SHA workflows.
3. Continue another source-backed reliability slice after gates progress. Main-only atomic commits; frozen backup stays immutable.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS (ASan/UBSan plus source contract).
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD security #47676347673 PASS.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage #47676668648, storage syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI #47676668546 and NVRAM #47676668622 PASS; XY #47676668933 had not finished TRX/artifact.
- `2d18855146fca807551208f8a36207bf24702c4e`: Samba #47677725454, AP/router #47677725419, MiniUPnP select #47677725469, UDP #47677725458, NFQUEUE #47677725444, AI #47677725410, 802.1x #47677725459, Process #47677725457 and HTTPD #47677725479 PASS. NVRAM #47677725559 and XY #47677725507 were still in progress at last check.
- `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`: NFS #47678087103, Storage #47678086902, storage-enable #47678087078 and Samba #47678086849 PASS. XY #47678086764 at Build; TRX/artifact pending. NVRAM #47678087003 auditing raw ioctl/kernel callers. No L3.
- New mount-link rollback commit: exact-host/XY checks pending; physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Read live main and inspect the exact-head storage-hotplug run. Require the new injected `unlinkat` tests and source assertions to PASS. Poll f06's exact XY-C1 and NVRAM attempts separately, then the new SHA's XY Build/TRX/artifact; only claim L3 for a single exact SHA with all three PASS.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
