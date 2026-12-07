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

### Prevent root-mode Aria2 event-hook execution from removable configuration

- HTTPS mode sets SVC_ROOT=1, and aria2c reads aria2.conf from the managed removable-volume config directory. aria2 1.37.0 supports startup command hooks: on-download-start, on-download-pause, on-download-stop, on-download-complete, on-download-error and on-bt-download-complete. A crafted config can therefore select a command that runs with the daemon's root privileges.
- Reject non-empty hook directives before daemon launch only in root mode. Retain hook compatibility when the service runs as nobody; do not change the established custom-log behavior.
- The regression exercises all six hook names in root mode and asserts no daemon launch, then checks a configured hook is still accepted in nobody mode. New exact-head USB must pass both POSIX sh and firmware BusyBox ash/Optware execution.
- Review the Aria session-input/save-session and pinned DHT paths after this fix. Do not redirect persistence outside the protected config descriptor without a concrete compatibility analysis.

## Verification boundary

- L1: c7 production hook guard is implemented, but test acceptance is incomplete because USB #47811720328 stopped at an outdated source-order assertion. This follow-up aligns the test contract; no local shell execution is available.
- L2: parent 69dcd4b0104a50f8109771227877a2f313a40a07 USB #47810807871, storage-file #47810807802, process inventory #47810807736, HTTPD #47810807684, AP/router #47810807780 and NVRAM #47810807731 passed; XY-C1 #47810807685 was still in progress. New commit's exact-SHA workflows are pending.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect the new exact-head USB run after the Aria source-contract fix. It must execute all six privileged Aria2 hook rejections and the unprivileged compatibility case under POSIX sh and firmware BusyBox ash/Optware. On failure, inspect the first causal log and repair it.
2. Check exact-head process inventory, HTTPD, AP/router, NVRAM and XY-C1 status; distinguish host validation from firmware/TRX artifacts.
3. Continue Aria session-input/save-session and DHT persistence review, plus Transmission resume/torrents/blocklists/settings path behavior. Preserve private-mode fail-closed checks and nobody compatibility. Main-only atomic tree/commit updates, force:false, expected SHA; frozen backup untouched.
