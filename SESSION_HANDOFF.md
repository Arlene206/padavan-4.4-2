# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- The previous recovery checkpoint referenced `bc5dabb79630bd1f62d379248a722a38ef2307d`; later live main history is authoritative. Exact-head host runs exposed two source-contract false failures and both are fixed on main: USB storage #47771145292 failed at the whole-caller-graph checker on a line-wrapped `open("/media", ...)` assertion, repaired by `b4be97c9a6504c3a9a23e1a13832f830db41b826`; the same USB run on b4be passed that graph but exposed the equivalent literal-format assumption in `scripts/check_storage_safe_remove.py`, repaired by `425a028fa9f17c96fb44d44124bb7d76dffd158b`. No firmware behavior or security assertion was weakened.
- USB storage #47773293788 on b4be failed only at the final safe-remove checker due to that same wrapped-source assertion; all prior runtime regressions passed, including Aria process identity, Aria storage-root symlink regression, Transmission syntax/start-status, BusyBox ash Optware lifecycle, MTD storage regressions and the complete storage caller-graph checker. Storage workflow syntax #47773293784, AI handoff #47773293847, workflow-size guard #47773293841, MiniUPnP select #47773293798, 802.1x #47773293854, HTTPD #47773293776, MiniUPnP NFQUEUE #47773293757 and MiniUPnP UDP #47773293699 all PASS on exact b4be. Re-run USB storage on the checker-fix descendant; do not transfer the b4be failure to later SHAs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, immutable and read-only. PR #1 is closed; its valid changes were already ported to main.
- There is no local firmware checkout/toolchain or physical router. No production MIPS image or hardware result is claimed. XY-C1 L3 and router L4 remain NOT VERIFIED unless exact-head Actions prove otherwise.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Continue Aria storage path and permission hardening

- This commit adds independent descriptors for the volume root, Aria config directory and download directory. The volume root is fd 6 while checked; config is fd 7; downloads is fd 9. fd 8 remains the C-published root. fd 10 is reserved by dash/ash script execution; multi-digit fd redirections are not POSIX-shell syntax. The publisher's fd-8 service root must match the `aria` child under fd 6, and all child directory opens require a canonical path, stable post-open identity and same-device check.
- Existing sibling `/media/<volume>/Downloads` selection remains supported; when absent or not a directory, the legacy `/mnt/aria/downloads` fallback is created and pinned. A symlinked sibling Downloads folder is rejected.
- Regression additions rename the original config/Downloads directories and replace the visible names with symlinks to an outside directory; writes through fd 7/fd 9 must remain in the original inodes. It also checks fallback selection and pre-existing config symlink rejection.
- Still open: file-leaf TOCTOU in `aria_validate_file_path()`, `touch`, RPC-secret staging/migration and config publication; preserve restrictive RPC-secret permissions. Recursive chmod/chown traversal is now replaced by the shared descriptor-safe `storage_tree_permissions` applet; verify its exact-head CI compile/test and MIPS/uClibc build before closing that item. There is no watch directory variable in the current launcher. Transmission's per-child path/permission traversal remains a separate follow-up.

## Verification boundary

- Parent `0c1f72f066a6ccb1a3602446390e0a9e5da93424`: USB storage #47778412982 PASS; Transmission executable identity lifecycle #47778413213 PASS; XY-C1 Firmware Validation #47778413167 PASS; AI handoff #47778413203 PASS; MiniUPnP select #47778413158 PASS; 802.1x #47778413089 PASS; MiniUPnP UDP #47778413292 PASS; MiniUPnP NFQUEUE #47778413318 PASS; Process lifecycle #47778413289 PASS. Its separate process inventory/fail-closed run #47778413062 initially failed because the NVRAM test used `|` as sed delimiter around literal `||`; commit 5dc889e fixes the fixture, and exact-head rerun must be checked.
- Aria fd-6/7/9 and Transmission fd-4/5/6/7/9 directory pinning passed exact-head USB storage checks on 0c. XY-C1 passed on 0c only; do not transfer that build result to later main commits. Physical-router L4 remains NOT VERIFIED.
- The recursive permission walker is integrated into `rc` and both service launchers on `b888f7aa3134ac54e45c32988ba9261b6171a914`; source-level host regression was independently compiled with C89, `-Wall -Wextra -Werror`, ASan and UBSan and passed before firmware integration. The exact-head CI compile/run step and XY-C1/MIPS-uClibc build are pending.
- No physical router is available. Current-main L3/L4 is **NOT VERIFIED**.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Check the exact push-triggered USB storage run for the newest main SHA and inspect all failed job steps/logs; also check XY-C1 on that exact production SHA.
2. If Aria directory pinning passes, continue with no-follow file-leaf publication for `aria2.conf`, `incomplete.lst`, `aria2.rpc-secret` and log paths, preserving compatibility and the RPC secret's restrictive mode. Then replace/limit recursive permission operations, with tests for nested symlink races and daemon readability/writability.
3. Transmission child-directory pinning is implemented using fd 4 for the volume parent and fds 5/6/7/9 for config/Downloads/incomplete/watch. The process/lifecycle run on 5859 exposed a regression because pinning preceded checked NVRAM port reads; the latest correction moves pinning after both ports are successfully read. Validate exact-head Actions, then audit recursive ownership/permission traversal.
4. Do not claim L3 until Build, TRX verification and artifact upload all pass on one exact production SHA; physical-router L4 remains unverified.
5. Use complete Git trees and non-forced expected-SHA updates only. Frozen backup unchanged.
