# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; current main parent for this slice: `6723889c688f8195a8c30998adbef618324acb83`. All development remains on `main`.
- Only non-main branch: frozen archival `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; sentinel checked; never modify/delete. PR #1 is closed/unmerged legacy AliDDNS work.
- Transmission config: pinned FD5, mode-0700 effective-stat check, initial recursive owner transfer to `nobody` before strict validation, private `resume`/`torrents`/`blocklists`, no-follow settings leaf, pinned log FD3 and config-confined PID. Commit `d8dff8e...` adds a host chmod-success/no-op test for Transmission.
- Aria commits `1c48ef4...`, `e8a105...`, `257bdee...` and `6723889c688f8195a8c30998adbef618324acb83`: pin config/download roots, enforce private mode/ownership, validate tree, use descriptor-safe config/session/log operations, pin `HOME`/`XDG_CACHE_HOME` to config FD7, and explicitly pin IPv4/IPv6 DHT files beneath `.cache/aria2`. aria2 1.37.0 creates the parent directory when saving DHT tables; do not remove the explicit protected paths.
- Exact parent `6723889c688f8195a8c30998adbef618324acb83` Actions: USB #47808750809 queued; Process lifecycle inventory #47808470949 PASS; Transmission identity #47808470940 PASS; Process lifecycle regression #47808470958 and XY-C1 #47808470803 were pending/in progress at last check. Earlier `fc1fb05...` USB #47808470737 was still in the BusyBox ash/Optware step. Exact `d8dff8e...`: Process inventory #47808140857, HTTPD #47808141115, AI handoff #47808140996 PASS; USB #47808140921 CANCELLED.
- Filesystem compatibility concern: `automount.sh` mounts VFAT/exFAT and NTFS-3G fallback with `umask=0`; NTFS-3G fallback does not enable `permissions` or user mapping. Retain fail-closed `stat` checks; ANTFS/UFSD behavior unverified on target.
- No local checkout, MIPS/uClibc toolchain or physical router. Do not claim L3/L4 without exact artifact/hardware evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Test chmod-no-op behavior in both Transmission and Aria

- Both launchers enforce `chmod 700 "$DIR_CFG"` and verify the effective mode using `stat`; if the storage driver leaves the directory at 0777, startup must fail before daemon launch.
- Shared fixture simulates chmod returning success while the config directory remains 0777. Transmission coverage was committed in `d8dff8e...`; this slice adds the analogous Aria regression using the same POSIX/BusyBox runner.
- Never relax the private-mode gate to accommodate FAT-like filesystems. `automount.sh` mounts VFAT, kernel exFAT and NTFS-3G fallback with `umask=0`; proprietary ANTFS/UFSD semantics still need target confirmation.
- No local shell execution is available. Exact-head USB Actions must exercise both apps under POSIX sh and BusyBox ash. Then decide whether private persistent state must live outside removable FAT-like media or those services should reject unsupported filesystems.
- Continue Transmission resume/torrent/blocklist/PID persistence and Aria session/DHT state review, including configuration-controlled path overrides.

## Verification boundary

- L1: source review plus static fixture structure checks only; no local shell execution.
- L2: exact-head USB test pending for the Aria no-op case; parent USB #47808750809 was queued at last inspection.
- L3: NOT VERIFIED — no complete target MIPS/uClibc firmware/TRX result for current source.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect exact-head USB, Process lifecycle/inventory, Transmission identity, HTTPD and XY-C1 Actions. USB must run both chmod-no-op regressions under POSIX sh and BusyBox ash; diagnose the first causal failure from job logs.
2. Keep permission checks fail-closed. Confirm target behavior for VFAT, exFAT, NTFS-3G, ANTFS and UFSD; determine whether private persistent state must be separated from removable media.
3. Continue Transmission resume/torrent/blocklist/PID and Aria session/DHT persistence checks, including custom configuration paths and restart/stop. Maintain main-only atomic tree/commit updates with `force:false` and expected SHA; preserve frozen backup.

