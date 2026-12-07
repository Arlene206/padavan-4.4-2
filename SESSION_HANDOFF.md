# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; this slice resumes from the current live main parent `07fde2771e041bb7d6c5f8c2080c782ad531cb45`. Main-only development.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; sentinel checked previously, do not modify/delete. PR #1 is closed/unmerged historical AliDDNS work.
- Latest parent hardens descriptor inheritance: do not pass BusyBox start-stop-daemon -b/--background through storage_file_ops_exec, because its background path closes extra descriptors. The shared launcher fixture rejects those flags.
- Exact-parent Actions on 69dcd4b0104a50f8109771227877a2f313a40a07: USB storage #47810807871 PASS; storage-file no-follow #47810807802 PASS; process inventory #47810807736 PASS; HTTPD #47810807684 PASS; AP/router mode #47810807780 PASS; NVRAM transaction boundary #47810807731 PASS. XY-C1 #47810807685 was IN_PROGRESS at last inspection.
- On c7ccb26854efabc4560a09e8455faa5090563fd0, Aria process identity, 802.1x, MiniUPnP UDP/select/NFQUEUE, HTTPD, process lifecycle/inventory, storage-file no-follow and AI handoff checks passed. USB #47811720328 failed only at a stale Aria storage source-order assertion; the combined launcher/BusyBox ash checks were skipped. XY-C1 #47811720036 was still in progress at last poll.
- The Aria launcher runs as nobody (SVC_ROOT=0) in HTTP and HTTPS modes. HTTPS reserves inherited fds5/6 for TLS material; it does not switch the daemon to root. Keep event-hook validation fail-closed.
- Filesystem compatibility concern remains: automount uses umask=0 for VFAT/exFAT and NTFS-3G fallback; effective chmod semantics on ANTFS/UFSD are unverified. Keep private-mode checks fail-closed.
- No local MIPS/uClibc toolchain or physical router is available. Do not claim L3/L4 without exact artifact/hardware evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Finish Aria2 host regressions, then continue symlink-aware review

- The fixed daemon `--dir="$DIR_DL1"` is passed after config loading; `PREF_DIR` initial/global/reserved flags are removed so AddUri/AddTorrent/AddMetalink options, sessions and RPC changes cannot replace the pinned root.
- `PREF_OUT`/`PREF_INDEX_OUT` reject absolute and traversal components while preserving safe nested relative output paths.
- Host build #47824171977 on b38c8d696399c408422619eb0abbbda51e72eaea successfully applied patches and compiled Aria2, but the safe nested download test failed. f24383b019dd3ac586e8a5fc102efcf440a972df then failed applying the first broad-context `AbstractDiskWriter.cc` no-follow hunk.
- Current slice narrows O_NOFOLLOW insertions to single-line anchors and prints `safe.log` on host-test failure. The next exact-head run must establish patch application, compilation and safe nested output before claiming no-follow behavior.
- When validated, no-follow should reject final-component symlinks in existing and create/truncate opens. Intermediate directory symlinks and races during parent traversal remain separate unresolved risks. Preserve torrent nested paths and session resume; do not claim full sandboxing.

## Verification boundary

- Exact SHA `d3b2dda123c283ac3bd95806253f6eecc9a48b22`: Aria2 build #47823598200 FAILED at patch apply (the first `OptionHandlerFactory.cc` hunk metadata was 9/8 instead of 11/10); other exact-head checks passed except process inventory #47823598183 and XY-C1 #47823598253 still pending at the last poll.
- Exact SHA `b38c8d696399c408422619eb0abbbda51e72eaea`: Aria2 run #47824171977 applied patches and compiled successfully, then failed in the safe nested output test; `safe.log` was not printed. MiniUPnP UDP/select/NFQUEUE #47824171995/#47824172014/#47824172008, AI handoff #47824172010, process lifecycle #47824172042 and 802.1x #47824171896 PASS.
- Exact SHA `f24383b019dd3ac586e8a5fc102efcf440a972df`: Aria2 run #47824941671 FAILED during patch application at the first `AbstractDiskWriter.cc` hunk; configure/compile/test were skipped. Other exact-head jobs were still in progress at last poll.
- Current head run must be inspected against its exact SHA. No Aria2 host regression is PASS yet.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX artifact evidence.
- L4: NOT VERIFIED — no physical router validation; intermediate-directory symlink and parent traversal races are not addressed.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch live main and inspect every push Actions run for that exact SHA, especially the Aria2 host patch/build/path regression and USB storage launcher regression. Inspect failure logs; do not assume success.
2. If host build passes, continue Aria2 runtime symlink/race review for safe relative subdirectories and remaining session, metadata and state-file writes. Keep the fixed global root and preserve resume.
3. Keep commits atomic on main with expected SHA and `force:false`. Do not modify the frozen backup; do not claim firmware/TRX or physical-router validation when production build inputs were skipped.
