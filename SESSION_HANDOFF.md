# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only.
- This checkpoint is based on parent `f11287f428b64f14f7ba209ab8b62ed1ece325c7` and is committed atomically with the Android stat64 compatibility guard and its source-contract regression. At the next session start, read this file and fetch the live `main` ref once before acting.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, force-update, or delete it.
- PR #1 is historical, closed and unmerged. Do not resume it.
- For every logical multi-file change: create all blobs, create one complete tree, create one parented commit, then update `main` only with `force:false` and the exact expected SHA. Never create partial file commits or force-push.
- No local MIPS/uClibc cross-toolchain or physical router is available. Do not claim firmware/TRX or router validation.

## Active task

### Aria2 descriptor-rooted storage I/O

The firmware package builds upstream Aria2 1.37.0 with `trunk/user/aria2/storage-path-confinement.patch`. Service descriptors fd7 and fd9 anchor config/session state and the download root.

Implemented and covered in the host workflow:

- Download paths: parent components are walked from fd9 with `openat(O_DIRECTORY|O_NOFOLLOW)`; missing parents are created with `mkdirat`; final leaves must be regular files and are opened without following symlinks. Absolute and traversal outputs are rejected.
- Special files: managed opens are nonblocking before the regular-file check, so FIFOs are rejected without stalling the daemon.
- Sidecars and sessions: plain `.aria2` progress files, legacy session input, gzip session output, and gzip input lists use the descriptor-rooted fd7/fd9 open path. Stale `__temp` entries are removed via descriptor-relative unlink before atomic publication.
- DHT: managed cache paths skip path-based `File::mkdirs()`; the pinned stream opener creates missing parents beneath fd7. Unmanaged DHT paths retain their ordinary directory-creation behavior.
- Rename/removal: managed paths use `renameat`/`unlinkat` relative to pinned parent descriptors; cross-root managed rename fails closed.
- Managed File::utime opens the leaf through the fd7/fd9 descriptor walker, validates a regular singly-linked inode, and updates that same opened inode with futimens(fd). It no longer re-resolves the leaf pathname between validation and mutation. A deterministic host probe replaces the checked pathname with an external hardlink at the futimens boundary and verifies only the original opened inode receives the timestamp.
- On non-Android Linux, managed File metadata routes through File::fillStat to pinnedpath::statFile, which uses descriptor-rooted fstatat(AT_SYMLINK_NOFOLLOW). This covers exists(), exists(err), isFile(), isDir(), size(), mode() and getModifiedTime(); final symlink leaves are reported as symlinks, symlinked parent components fail closed, and multiply-linked regular leaves are rejected with EPERM. Android retains upstream stat64 metadata behavior because its a2_struct_stat is struct stat64; the helper accepts struct stat and is intentionally excluded there. The host probe pins method routing, symlink behavior and hardlink rejection under both fd7 and fd9.
- Managed fd7/fd9 opens reject pre-existing multiply-linked regular-file leaves for read-only and writable access, and managed timestamp updates reject hardlinks. Writable truncation remains deferred until after descriptor-backed regular-file and st_nlink == 1 checks. Host regressions cover read/write/utime rejection, valid single-link writes, and fd9 download overwrite against an external hardlink sentinel.

## Exact verification history

- `79b0f5830f4592c22039e4f5671af62c72485a02`: parent-directory walker and nested output host regression PASS (Aria2 run #47829475481).
- `adaf4dde9a4e71da6a778dc24109a6ae43905923`: fixed global `::close(fd)` call; Aria2 build and progress/session metadata symlink tests PASS (run #47835397466).
- `177aee26dbd03ae220fd1afbf1f3964b133ed406`: plain/gzip sessions, legacy resume, progress metadata and BitTorrent-triggered DHT confinement PASS (run #47839891882, job #146700449151).
- `24afc226cc975ee9fda6c2d2d3cbde7082270268`: nonblocking FIFO leaf regression and build PASS (run #47840405646).
- `a585f77959d9b3635026adfa2fc3acbacc56fc4d`: merged DHT patch section and unmanaged-cache compatibility PASS (run #47841486854). The earlier `c92b9c3c24ac21c0b1b9d15ad70e15c6e6fd4910` failed at patch application due a duplicate DHT hunk; this was corrected in `a585...`.
- Parent `6d7beca8e517a82af08c8788f0e5df0d47ddc989`: added a compressed input-list symlink regression; Aria2 run #47842008526 was still running at checkpoint creation (process lifecycle workflow #47842008497 passed).
- Source baseline for the writable-hardlink slice: ba1e1c00d3604765d8b113ed46a68eabf3c67f01. Its exact-head Aria2, handoff-contract, process inventory and related project Actions all passed. This extension rejects hardlinks on read-only as well as writable managed opens and adds a read-only regression; check its own exact-head Actions.
- L3 MIPS/uClibc firmware build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.

## Verification boundary

- L1/L2 host CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions.
- L3 MIPS/uClibc firmware build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Fetch live main once, then inspect exact-head Aria2 Actions for this Android stat64 compatibility guard. Also verify descriptor-bound timestamp commit `e4389a192985e9eb7952ca9c5b6ede922dbbc91c` (run #47858965867) and fd9 test correction `f11287f428b64f14f7ba209ab8b62ed1ece325c7` (run #47859314769); both Aria2 jobs were pending at handoff. Require patch application, Aria2 1.37.0 compilation, the full fd7/fd9 metadata regressions and deterministic futimens-boundary hardlink replacement test. The earlier fd9 metadata probe failed with exit 16 due a missing slash; f11287f fixes the test path.
2. If a relevant job fails, inspect that exact job log and repair the observed failure. Do not infer from a parent or checker-only SHA.
3. If PASS, continue auditing any remaining managed storage operations that cross from descriptor validation back to pathname resolution. Keep concurrent hardlink creation and privileged mount/filesystem replacement races explicit.
4. Preserve the frozen backup and use small atomic commits on main only.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
