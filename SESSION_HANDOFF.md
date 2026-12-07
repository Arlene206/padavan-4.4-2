# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; current main parent for this slice: 69dcd4b0104a50f8109771227877a2f313a40a07. Main-only development.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; sentinel checked previously, do not modify/delete. PR #1 is closed/unmerged historical AliDDNS work.
- Latest parent hardens descriptor inheritance: do not pass BusyBox start-stop-daemon -b/--background through storage_file_ops_exec, because its background path closes extra descriptors. The shared launcher fixture rejects those flags.
- Exact-parent Actions on 69dcd4b0104a50f8109771227877a2f313a40a07: USB storage #47810807871 PASS; storage-file no-follow #47810807802 PASS; process inventory #47810807736 PASS; HTTPD #47810807684 PASS; AP/router mode #47810807780 PASS; NVRAM transaction boundary #47810807731 PASS. XY-C1 #47810807685 was IN_PROGRESS at last inspection.
- On c7ccb26854efabc4560a09e8455faa5090563fd0, Aria process identity, 802.1x, MiniUPnP UDP/select/NFQUEUE, HTTPD, process lifecycle/inventory, storage-file no-follow and AI handoff checks passed. USB #47811720328 failed only at a stale Aria storage source-order assertion; the combined launcher/BusyBox ash checks were skipped. XY-C1 #47811720036 was still in progress at last poll.
- Aria2 1.37.0 configuration supports command event hooks. HTTPS mode selects SVC_ROOT=1; its config is stored on the removable-media tree. The active slice rejects configured hook commands in root mode only, retaining nobody-mode compatibility.
- Filesystem compatibility concern remains: automount uses umask=0 for VFAT/exFAT and NTFS-3G fallback; effective chmod semantics on ANTFS/UFSD are unverified. Keep private-mode checks fail-closed.
- No local MIPS/uClibc toolchain or physical router is available. Do not claim L3/L4 without exact artifact/hardware evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Remove Aria2's HTTPS root execution requirement

- HTTPS was the only reason the launcher selected `SVC_ROOT=1`: it needed to read `/etc/storage/https/server.crt` and `server.key`. The daemon can keep its normal unprivileged identity by opening those fixed credentials before launch and passing inherited read-only descriptors 5/6 to aria2.
- HTTPS and HTTP modes now both use `nobody`; root opens the TLS material before `start-stop-daemon -c nobody` execs aria2. The explicit `storage_file exec-keep-fds` mode preserves caller-opened fd 5/6 while it installs fd 3/4 for config/session; HTTPS deliberately does not reserve fd5 for the optional log leaf. This avoids having to trust removable-media config/session path settings while root.
- Regressions must prove HTTPS still launches with all six configured hooks under nobody, descriptors 5/6 reach the daemon launcher, and a missing private key fails before daemon invocation. Existing config/session descriptor and no-follow tests remain mandatory.
- After this slice, review remaining Aria configuration/input-file path behavior and Transmission persistence paths; do not claim all path controls are constrained merely because the daemon is unprivileged.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: parent 69dcd4b0104a50f8109771227877a2f313a40a07 USB #47810807871, storage-file #47810807802, process inventory #47810807736, HTTPD #47810807684, AP/router #47810807780 and NVRAM #47810807731 passed; XY-C1 #47810807685 was still in progress. 13119eb0117696bb2e78919e2d7d5ee0337341c3 exact-head USB #47812324899 passed all storage-hotplug steps including combined POSIX/BusyBox ash launcher tests, process inventory #47812324902 passed, and MiniUPnP UDP/select/NFQUEUE, 802.1x and AI handoff checks passed. cb340eb97a49b1810c3cdd4c71243ce5be8b89cf HTTPS TLS change failed the USB launcher at `exec: 10: not found`; the 24025450 follow-up moved to POSIX fd 5/6 but USB #47814555970 exposed a stale source matcher and storage-file #47814556104 exposed an fd 5/6 collision in the new unit fixture. Both test defects were corrected in b911dfd3523e96884a6a7e21d50d461846a4f3fb; a final review also corrected the fixture's temporary-fd cleanup ordering. Rerun both exact-SHA workflows.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head USB and storage-file runs. USB must pass the updated Aria dynamic exec-mode source contract and the combined POSIX/BusyBox ash launcher tests. Storage-file no-follow must pass its ASan/UBSan unit test, including TLS fd 5/6 preservation with FD_CLOEXEC initially set.
2. Confirm Aria HTTPS runs as `nobody`, carries certificate/key descriptors 5/6 into start-stop-daemon, retains hooks, and fails closed if the private key is missing.
3. Continue Aria input-file/config path audit and Transmission resume/torrents/blocklists/settings persistence. Main-only atomic commits, `force:false`, expected SHA; frozen archive untouched.
