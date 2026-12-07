## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; all development remains on `main`. Current parent for this slice: `e8a105804177b8dfaf45cb7b779ce3a0bc104c70` (`Correct Aria startup test ordering for identity selection`).
- Only non-main branch: immutable archival `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; sentinel checked; never modify/delete. PR #1 is closed/unmerged historical AliDDNS work.
- Transmission config uses pinned FD5, mode-0700 enforcement with effective `stat`, initial recursive owner transfer to `nobody` before strict tree validation, safe `resume`/`torrents`/`blocklists` creation, no-follow settings leaf, pinned log FD3, and config-confined PID file. On exact previous main `6b2a81...`: USB #47805928712, Transmission identity #47805928804, Process lifecycle #47805928682, Process inventory #47805928597 and HTTPD #47805928574 passed; XY-C1 #47805928564 was still building at last inspection.
- Aria latest concurrent work `1c48ef4...` + `e8a105804177b8dfaf45cb7b779ce3a0bc104c70`: pin config/download directories, enforce config mode/owner, strictly validate config tree, migrate settings/session/log operations to descriptor-based applet, and repair its source-order test so identity selection precedes managed-root validation. Exact-head USB #47807736292 and Process inventory #47807736192 were in progress at last inspection.
- Filesystem compatibility concern: `automount.sh` mounts VFAT/exFAT and NTFS-3G fallback with `umask=0`; this may not permit per-directory 0700 ownership/mode semantics. NTFS-3G fallback does not enable `permissions` or user-mapping. Keep runtime `stat` fail-closed; ANTFS/UFSD semantics are unverified.
- No local repository checkout, target MIPS/uClibc toolchain or physical router is available. No current L3/L4 firmware claims.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Verify removable-filesystem config privacy and preserve fail-closed behavior

- Parent main: `e8a105804177b8dfaf45cb7b779ce3a0bc104c70`. Current Transmission and Aria code rejects config directories unless `chmod 700` is reflected by `stat`. Do not remove or relax this gate.
- `automount.sh` uses `umask=0` for VFAT, kernel exFAT, and NTFS-3G fallback. These mount-wide permission models may make chmod a successful no-op; proprietary ANTFS/UFSD behavior needs target confirmation.
- This slice extends `storage_app_start_status.sh`: a chmod stub reports success but leaves the Transmission config directory at 0777; Transmission must fail before daemon launch. Both POSIX sh and optional BusyBox ash use the same fixture. Test-only; production behavior remains unchanged.
- No local shell execution is available. Exact-head USB Actions are the acceptance gate. After this regression, decide how Transmission/Aria persistent private state can work on non-POSIX media (e.g. separate persistent private config storage) without weakening the trust boundary.
- Continue the Transmission persistence audit: resume/session files, torrent metadata, blocklists and PID-file lifecycle, including restart/stop and settings overrides that may redirect security-sensitive paths.

## Verification boundary

- L1: source review and static fixture-structure validation only; no local shell execution.
- L2: exact-head USB test pending; parent USB #47807736292 and Process inventory #47807736192 were in progress at last inspection.
- L3: NOT VERIFIED — no complete target MIPS/uClibc firmware/TRX for current source.
- L4: NOT VERIFIED — no physical-router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect exact-head USB storage and Process inventory runs for this slice. If USB fails, read the failed job log and repair the first causal failure; verify both POSIX sh and BusyBox ash paths.
2. Revisit VFAT, kernel exFAT, NTFS-3G, ANTFS and UFSD permission semantics on target. Maintain fail-closed mode enforcement; determine whether private persistent configuration must live outside removable FAT-like media.
3. Finish Transmission resume/session, torrent metadata, blocklist and PID-file persistence audit. Verify restart/stop and custom-setting path behavior; add focused regressions for confirmed gaps. Keep main-only, one complete tree/commit per slice, `force:false` plus expected SHA, and frozen backup unchanged.

