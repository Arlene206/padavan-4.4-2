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

### Validate Aria2 lexical/output confinement and leaf no-follow behavior

- The daemon passes fixed `--dir="$DIR_DL1"` after config parsing. The `PREF_DIR` initial/global/reserved flags are removed to prevent AddUri/AddTorrent/AddMetalink request options, session entries and runtime RPC changes from replacing the pinned root.
- `PREF_OUT`/`PREF_INDEX_OUT` reject absolute and traversal components via upstream `util::detectDirTraversal`; safe nested relative paths are intended to remain supported.
- The no-follow patch adds `O_NOFOLLOW` to existing-file and create/truncate output opens; the host test checks a pre-existing final-component symlink against an external sentinel. Parent-directory symlinks/races remain unaddressed.
- Exact SHA `3af636c3c426a12fb336a30d47551e3f4c20cb45` passed patch application and compile, but host test failed before path checks because this build disables optional `file://` support. Diagnostic: `Unrecognized URI or unsupported protocol: file:///tmp/...`.
- Current slice uses a loopback Python HTTP fixture, adds Python 3 to workflow dependencies, and guarantees fixture cleanup. Next exact-head Actions must run safe nested transfer, traversal rejection and final-leaf no-follow.
- After those pass, continue parent-directory symlink/race review. Do not claim complete filesystem sandboxing.

## Verification boundary

- Exact SHA `b38c8d696399c408422619eb0abbbda51e72eaea`: Aria2 run #47824171977 applied patches and compiled, then safe nested test failed but the original script suppressed the aria2 log.
- Exact SHA `f24383b019dd3ac586e8a5fc102efcf440a972df`: Aria2 run #47824941671 failed applying a broad-context `AbstractDiskWriter.cc` hunk; compile/test skipped.
- Exact SHA `b1d28705b8aef9951386732b8ea9ee0edc4f0333`: Aria2 run #47825404756 failed patch parsing because patch lacked a final newline; compile/test skipped.
- Exact SHA `3af636c3c426a12fb336a30d47551e3f4c20cb45`: patch application and compilation PASS, but host test FAILED before path assertions because `file://` was unsupported by this build profile. Diagnostic: `Unrecognized URI or unsupported protocol: file:///tmp/...`.
- Exact SHA `0913f70fc951db0c9ec3e392568442785ab0009d`: Aria2 patch apply/idempotency validation and configure/compile/test were IN_PROGRESS at last poll. Its successor test switches to HTTP due the protocol limitation.
- No Aria2 functional path regression has PASS status yet.
- L3: NOT VERIFIED — no complete current MIPS/uClibc firmware/TRX artifact evidence.
- L4: NOT VERIFIED — no physical router validation; intermediate-directory symlinks and parent traversal races remain unresolved.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check exact-head Aria2 path-confinement workflow. It must parse/apply the full patch, prove the forward second-apply dry-run is rejected and reverse dry-run accepted, compile, and reach the safe nested output and final-leaf-symlink tests.
2. If nested output still fails, use the newly printed `safe.log` to identify the actual option/path behavior; do not assume the validator caused it without evidence.
3. After the host regression passes, continue parent-directory symlink/race review. Main-only atomic commits with expected SHA and `force:false`; frozen backup untouched. No physical router validation.
