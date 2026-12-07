# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; main parent inspected for this slice: a01a00b901c407dbfabafa00436589e0dc2fbe05. Main-only development.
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

### Verify Aria2 runtime path and persistence behavior

- The session-save target now uses /proc/self/fd/7/incomplete.lst; aria2 1.37.0 SessionSerializer appends __temp and renames a sibling file, so /proc/self/fd/4 was invalid for saving. The input still uses no-follow fd4.
- The RPC auth parser now matches aria2's exact config-key parser and last-value semantics; duplicate and ignored whitespace-key credentials are covered by startup regressions.
- The downloads permission gap is fixed: previously fd9 mode 0777 was applied only when aria2.conf did not exist. Existing config with a root-owned 0755 sibling Downloads/fallback left the nobody daemon unable to create or resume files. The permission walker now runs after successful config setup on every start; startup tests assert fd9 mode 0777 before exec.
- Next audit Aria per-download/session and runtime RPC paths (dir, out, index-out, metadata writes) without breaking supported resume behavior. Transmission's pinned persistence paths were reviewed; no new concrete issue has yet been proved.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: befdfbb02a119348e8f1232ff0e5446903c025c7 exact-head runs currently have Storage file leaf no-follow #47818651398 PASS and MiniUPnP UDP #47818651640 PASS; USB storage #47818651449 and XY-C1 #47818651491 were in progress (USB had completed Aria launcher syntax/start-status step). Process lifecycle #47818651468, AI handoff #47818651697, MiniUPnP select #47818651609, Aria identity #47818651412, MiniUPnP NFQUEUE #47818651504, 802.1x #47818651503, process inventory #47818651573 were pending/in progress at last poll. Previous exact SHA 36debae641efd86903df67a9a4a7094e36d44b25: USB storage #47818126072 PASS, storage-file #47818125966 PASS, process inventory #47818125935 PASS, process lifecycle #47818126117 PASS, Aria identity #47818126044 PASS, HTTPD #47818126155 PASS, MiniUPnP UDP/NFQUEUE/select #47818126062/#47818127000/#47818126092 PASS, 802.1x #47818126148 PASS, AI handoff #47818126024 PASS; XY-C1 #47818126032 still in progress.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head Actions for the per-start Aria downloads permission change. USB storage must pass the startup harness on host sh and BusyBox ash, including the existing-config fixture starting with Downloads mode 0755 and proving fd9 becomes mode 0777 before exec.
2. Continue Aria per-download/session and runtime RPC path confinement. The upstream 1.37.0 implementation allows per-download dir overrides, and session serialization persists per-GID options; avoid a naive text filter that breaks resume semantics.
3. Check XY-C1 build run #47818651491 and any previously running 36de build #47818126032 for their final results. Keep production firmware/TRX and physical router validation claims separate. Main-only atomic commits, expected SHA, force:false; frozen backup untouched.
