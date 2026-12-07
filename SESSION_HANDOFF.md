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

- Exact-key log parsing and its ignored-whitespace regression passed USB startup checks on host sh and BusyBox ash at ccb56e766344cd4de1e4f33119e611c8b67b7cb0.
- Commit 7da01c1092bb0acc3b66115c374743c83c93e1ca adds a C unit regression that passes config/session/log fds3/4/5 through the storage-file exec while proving pinned directory fds7/9 survive, support a session-temp rename, and accept a download write. Storage-file sanitizer workflow passed.
- This follow-up adds an end-to-end Aria startup check at the start-stop-daemon boundary for fds7/9; its exact-head Actions are pending.
- Aria session saves use /proc/self/fd/7/incomplete.lst; downloads root uses fd9. Downloads permissions are applied on every start. RPC credentials and log selection both use upstream-exact key matching and last-value semantics.
- Next audit per-download/session and runtime RPC paths (dir, out, index-out, metadata writes). A naive session filter would break resume, so implement confinement only if supported RPC and resume behavior can be preserved. Transmission's pinned persistence paths were reviewed; no additional concrete defect has been proved.

## Verification boundary

- L1: the c7 USB failure was a stale source-order assertion and was repaired in 13119eb0117696bb2e78919e2d7d5ee0337341c3; exact-head USB #47812324899 and process inventory #47812324902 passed. cb340 TLS descriptor/drop-privileges slice failed in the shell fixture because fd 10/11 redirections are not POSIX; this fix switches to fd 5/6 and an explicit keep-fds mode. No local shell execution is available.
- L2: exact SHA 7da01c1092bb0acc3b66115c374743c83c93e1ca: storage-file leaf no-follow #47822157871 PASS (including sanitizer build with the new fd7/fd9 preservation test), AI handoff #47822157969 PASS, MiniUPnP UDP #47822157898 PASS, MiniUPnP select #47822157885 PASS. USB storage #47822158013, process lifecycle #47822158015, HTTPD #47822157866, AP/router #47822157955, 802.1x #47822158034, NFQUEUE #47822158044, NVRAM audit #47822158018 and XY-C1 #47822158119 were in progress/queued at last poll. Previous exact SHA ccb56e766344cd4de1e4f33119e611c8b67b7cb0 had USB #47821006514, HTTPD #47821006603, process lifecycle/inventory #47821013724/#47821006455, storage-file #47821006475, AI handoff #47821006508, Aria executable identity #47821006692, MiniUPnP UDP/NFQUEUE/select #47821006580/#47821006541/#47821006586 and 802.1x #47821006595 all PASS.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head USB hotplug Actions for the new start-stop-daemon fd7/fd9 assertions in host sh and BusyBox ash. Also inspect XY-C1 and the other queued workflows above.
2. Continue Aria per-download/session and authenticated-RPC path behavior review (dir, out, index-out, metadata writes and per-GID options). Establish whether a practical confinement policy can preserve supported resume and RPC semantics; don't add a brittle filter.
3. Main-only atomic commits, expected SHA, force:false; frozen backup untouched. No physical router validation has been performed.
