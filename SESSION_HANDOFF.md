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

### Continue Aria2 per-download/session path confinement review

- The log-file selector now follows aria2 1.37.0's exact config-key parser, just like the RPC parser. Only exact `log=` directives can select custom log behavior; ignored whitespace-prefixed keys can no longer disable the no-follow `aria2.log` descriptor. A startup regression covers valid descriptor-backed logging followed by an ignored indented key.
- Aria session saves use the directory-relative `/proc/self/fd/7/incomplete.lst` target because aria2 appends `__temp` and renames a sibling; session input remains on no-follow fd4.
- Aria downloads directory mode 0777 is now applied on every start, not only when the default config is created; the existing-config mode-0755 fixture passes on both host shell and BusyBox ash.
- RPC auth parsing matches upstream exact-key/last-value semantics and tests duplicate/cleared credentials plus ignored whitespace keys.
- Next audit per-download/session and runtime RPC paths (`dir`, `out`, `index-out`, metadata writes) without breaking supported resume behavior. Transmission's pinned persistence paths were reviewed; no additional concrete defect has been proved.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: exact SHA 6a5e2c110186f907074fbe4bfa3c2cd7992625c1: USB storage #47819932541 PASS (startup regression passed in host sh and BusyBox ash), HTTPD #47819932306 PASS, process lifecycle inventory #47819932421 PASS, XY-C1 #47819932498 SUCCESS for host validation. XY-C1 production Build and TRX output were skipped because no production firmware inputs changed; this is not a full firmware/TRX/L3 result. Prior exact SHA 9390f091e06ed031bd68c8522db0aab5cf8559a0: storage-file #47819764497 PASS, AI handoff #47819764518 PASS, but USB #47819764326 was cancelled by the subsequent push while compiling BusyBox/ash; superseded by full 6a USB PASS. Frozen backup last verified at 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head Actions for the exact-key log-selector regression. USB storage should pass the new ignored-indented-log fixture in host sh and BusyBox ash, while retaining custom log compatibility.
2. Continue the Aria per-download/session and RPC path audit: `dir`, `out`, `index-out`, metadata writes and per-GID session options. Verify upstream option semantics before proposing confinement; do not break resume behavior.
3. Keep commits atomic on main with expected SHA and force:false. Do not modify the frozen backup; do not claim a firmware/TRX or physical-router result when the workflow skips production build inputs.
