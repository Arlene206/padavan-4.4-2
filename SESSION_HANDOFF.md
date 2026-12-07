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

### Correct effective RPC authentication detection in Aria2 config

- Aria2 1.37.0 uses the last occurrence of a repeated option. The old launcher grepped for any non-empty `rpc-secret`, `rpc-user` or `rpc-passwd` line, so a later empty duplicate could silently override the only credential while the launcher incorrectly considered the all-interface RPC listener authenticated. The listener check also treated any earlier `rpc-listen-all=true` as effective.
- The parser now needs to extract the last values and require the effective secret or both effective username and password. Unknown listener values fail closed; add regression coverage for duplicate/cleared fields.
- The HTTPS-root issue is implemented: both HTTP/HTTPS launch under `nobody`; fd 5/6 carry the fixed root-opened TLS credential files, `storage_file exec-keep-fds` preserves them while installing config/session on fd 3/4, and the daemon receives the credentials using `/proc/self/fd/5` and `/proc/self/fd/6`. Missing-key, six-hook, custom-log and descriptor tests are present.
- After the RPC parser repair, audit Aria's persistent input/session path controls. In particular, aria2 1.37.0 input-file entries accept per-download `dir` values that override the global download directory; assess confinement to the pinned downloads root without breaking supported session behavior. Continue the Transmission resume/torrents/blocklists/settings path review.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: historical gates remain as recorded above. On b911dfd3523e96884a6a7e21d50d461846a4f3fb, USB storage #47814818954 passed the full storage-hotplug workflow, including Aria storage symlink and app startup status checks; the storage-file unit initially failed on that SHA, then its follow-up fixture ordering fix passed on a01a00b901c407dbfabafa00436589e0dc2fbe05 as #47814931260. Exact-a01 process inventory #47814931343, MiniUPnP UDP #47814931310/NFQUEUE #47814931306/select #47814931356, 802.1x #47814931297, HTTPD #47814931332, AP/router #47814931270 and AI handoff #47814931454 passed. XY-C1 #47814931346 passed host validation, but firmware Build/TRX/artifact steps were skipped because no production firmware inputs changed; this is not L3. NVRAM transaction audit #47814931398 was still IN_PROGRESS at last poll.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect the exact-head Actions for the RPC last-value parser commit. The storage-hotplug workflow must execute all duplicate-secret/user/password/listener fixtures, and the storage-file, process inventory, HTTPD, AP/router, MiniUPnP, 802.1x and XY-C1 host gates must remain green. Recheck the NVRAM audit status; do not wait on PENDING jobs.
2. Continue Aria input/session path confinement review. The official 1.37.0 manual permits a per-download `dir` option in the input file, so check session restoration and runtime RPC behavior against the pinned downloads directory.
3. Finish the Transmission persistence audit (resume, torrents, blocklists and settings), retaining the pinned config tree, no-follow leaf checks and firmware compatibility. Main-only atomic commits, `force:false`, expected SHA; frozen archive untouched.
