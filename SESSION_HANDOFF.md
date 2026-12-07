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

### Validate Aria2 per-download/session path confinement and continue symlink-aware review

- Pin effective daemon `--dir` to `$DIR_DL1` on the command line after config loading; upstream `option_processing.cc` parses CLI options after config values, so this overrides any config-file `dir`.
- Remove the upstream `PREF_DIR` initial-option, global-RPC-change and reserved-download-RPC-change flags. This prevents AddUri/AddTorrent/AddMetalink request options, serialized session entries and runtime option APIs from replacing the fixed root. Legacy session entries carrying per-download `dir` are ignored and resume beneath the current global root.
- Upstream `PREF_OUT` and `PREF_INDEX_OUT` reject absolute paths, controls and traversal components via `util::detectDirTraversal`; safe nested relative output names remain valid. Config, CLI, RPC and session option parsing all use these handlers.
- The firmware Makefile applies `storage-path-confinement.patch` idempotently to Aria2 1.37.0, including already extracted trees. The new host workflow applies the same patches to pristine upstream, compiles them and tests a real local-file transfer plus traversal-option rejection.
- Next: inspect this slice's exact-head Actions. Then continue reviewing symlink/race behavior of safe relative subdirectories and remaining Aria2 filesystem writes. Do not claim lexical validation is a complete syscall-level sandbox. Preserve normal resume under the global pinned root.

## Verification boundary

- Exact SHA `d3b2dda123c283ac3bd95806253f6eecc9a48b22`: Aria2 path confinement build #47823598200 FAILED at the patch-application step before configure/compile/test. The `OptionHandlerFactory.cc` hunk header declared 9 old/8 new lines but actually contained 11 old/10 new lines; corrected in the next commit. USB #47823598175 PASS, storage-file no-follow #47823598146 PASS, HTTPD #47823598151 PASS, AI handoff #47823598202 PASS, Aria executable identity #47823598267 PASS, process lifecycle #47823598143 PASS, MiniUPnP UDP/select/NFQUEUE #47823598176/#47823598231/#47823598254 PASS, 802.1x #47823598208 PASS and workflow size guard #47823598168 PASS. Process inventory #47823598183 and XY-C1 #47823598253 were IN_PROGRESS at last poll.
- Previous parent `07fde2771e041bb7d6c5f8c2080c782ad531cb45`: 802.1x #47822601466, AI handoff #47822601414, MiniUPnP select/NFQUEUE/UDP #47822601319/#47822601323/#47822601335, HTTPD #47822601437, process lifecycle #47822601390 and XY-C1 #47822601432 PASS; USB #47822601328 was IN_PROGRESS at last poll.
- The corrected patch's exact-head workflow must still verify patch application, compilation and real local transfers; do not infer PASS from the failed parent run.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX artifact evidence.
- L4: NOT VERIFIED — no physical router validation. USB/exFAT/NTFS-3G permission semantics and runtime symlink races still need device/filesystem validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch live main and inspect every push Actions run for that exact SHA, especially the Aria2 host patch/build/path regression and USB storage launcher regression. Inspect failure logs; do not assume success.
2. If host build passes, continue Aria2 runtime symlink/race review for safe relative subdirectories and remaining session, metadata and state-file writes. Keep the fixed global root and preserve resume.
3. Keep commits atomic on main with expected SHA and `force:false`. Do not modify the frozen backup; do not claim firmware/TRX or physical-router validation when production build inputs were skipped.
