# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active parent for this fix: `cc3c465a50ecae6ff67cbdd26fc2a4cd5fe9a02a`. Main-only development.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` stays at `72f4f157a084f8184b9597ca5bf334b8080e5807`; sentinel checked, do not modify/delete. PR #1 is closed/unmerged historical AliDDNS work.
- Transmission security work includes pinned config FD5, effective mode-0700 verification, owner lock before strict tree validation, safe `resume`/`torrents`/`blocklists`, no-follow config leaves, pinned log FD3 and config-confined PID. `d8dff8e...` adds a successful-but-ineffective chmod regression for Transmission.
- Aria security work pins config/download roots, enforces private mode/ownership, validates tree, descriptor-safe config/session/log operations, pins HOME/XDG cache to FD7, and explicitly pins IPv4/IPv6 DHT persistence under `.cache/aria2`.
- Exact parent `cc3c465a50ecae6ff67cbdd26fc2a4cd5fe9a02a`: USB #47809256463 FAIL at step 14 because the newly added Aria fixture's two sed continuation lines ended with two backslashes, causing `sed: can't read \\: No such file or directory`. The Aria chmod-no-op case itself had not executed. Process inventory #47809256467 PASS; HTTPD #47809256432 PASS; AI handoff contract #47809256448 PASS; XY-C1 #47809256452 remained IN_PROGRESS at last inspection.
- Previous parent `6723889...`: USB #47808750809 PASS; Aria identity #47808751272 PASS; Process lifecycle inventory #47808751255 PASS; storage-file no-follow #47808751258 PASS; HTTPD #47808751269 PASS; Process lifecycle fail-closed #47808751271 was still IN_PROGRESS at last inspection.
- Filesystem compatibility concern remains: `automount.sh` mounts VFAT/exFAT and NTFS-3G fallback with `umask=0`; NTFS-3G fallback does not enable `permissions`/user mapping. Keep chmod+effective-stat fail-closed; ANTFS/UFSD behavior is unverified on hardware.
- No local repo checkout, MIPS/uClibc toolchain or physical router available. Do not claim current L3/L4.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Repair the Aria chmod-no-op test command and rerun exact-head USB

- The test-only Aria case mirrors Transmission: chmod exits successfully but the config directory remains 0777, and launcher must fail before aria2c daemon invocation.
- Exact parent USB #47809256463 failed only at the combined launcher status test with `sed: can't read \\: No such file or directory`. Inspection confirmed the two multiline sed continuation lines contained two backslashes; remove one from each. No production source change is needed.
- Current fix corrects shell continuations; structural checks confirm both no-op cases and DHT path regressions remain. No local shell execution.
- Exact-head USB must pass POSIX sh and firmware BusyBox ash/Optware test.

## Verification boundary

- L1: corrected two shell continuation characters and static fixture structure; not executed locally.
- L2: parent USB FAIL #47809256463; this commit's exact-head USB pending. Parent inventory/HTTPD/AI docs passed.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX result.
- L4: NOT VERIFIED — no physical router validation.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect exact-head USB run for this repair. It must pass the combined POSIX sh launcher test and firmware BusyBox ash/Optware test. If it fails, inspect logs and fix the first causal failure.
2. Confirm exact-head Process inventory/lifecycle, HTTPD, AI handoff and XY-C1 status; do not overstate firmware artifact status.
3. Continue Transmission resume/torrent/blocklist/PID persistence and Aria session/DHT state/config-path audit. Keep private permissions fail-closed on VFAT-like filesystems. Main-only atomic commits, no force push, expected-SHA updates, frozen archive untouched.

