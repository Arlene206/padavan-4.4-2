## 2026-12-07 — Verify CLOEXEC on returned parent descriptors too

- The shared walker now uses atomic `O_CLOEXEC` for both nested-directory opens and final-file opens, and `F_DUPFD_CLOEXEC` for the root descriptor copy. The first regression checked only the final managed file descriptor.
- Extended the host probe to call `openParent()` on a managed regular-file path and assert the returned directory fd has `FD_CLOEXEC` before it is closed. Reopen the file for the existing truncation/write assertion after that descriptor test.
- Parent main: `745f811a11d5076435b74bd9c0d9d4469caa3a56`; its exact-head Aria2 host + MIPS/uClibc link workflow #47864871945 is in progress. This test-only extension will run against its own commit SHA. Full firmware/TRX and router validation remain NOT VERIFIED.

---

## 2026-12-07 — Create Aria2 helper descriptors atomically with CLOEXEC

- The pinned walker previously opened or duplicated transient directory/file descriptors and then set `FD_CLOEXEC` with a separate `fcntl(F_SETFD)`. A concurrent fork/exec in that window could inherit an internal descriptor, leak a service-root traversal handle into a child, or prolong access to a storage inode.
- Use `O_CLOEXEC` on each `openat()` and `F_DUPFD_CLOEXEC` for fd7/fd9 duplication. The service's original fd7/fd9 descriptors remain intentionally inherited; only short-lived helper descriptors are atomically close-on-exec.
- Extend the host source contract to reject the non-atomic pattern and inspect `FD_CLOEXEC` on a returned managed file descriptor. The exact-head Aria2 workflow also cross-links the helper against the shipped MIPS/uClibc toolchain.
- Parent main: `472d02d5a00f5eec934605faba2d9da38aa0a935`. Exact-head Aria2 host and MIPS/uClibc Actions are pending. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Correct the PinnedPath new-file hunk length

- Exact-head Aria2 run `#47863798915` for `944a7a693d92382ba752db046a1c153598b250d0` failed during compilation, before any host regressions ran. The compiler reported an unterminated `#if` / include guard in generated `PinnedPath.h`.
- Root cause was the unified diff new-file header: after adding the exact fd9 root alias, the patch contained 421 added lines but declared `+1,419`. Corrected the hunk header to `+1,421` and verified programmatically that the declared line count equals the actual added-line count.
- The preceding fd7/fd9 root normalization commit `f2207cbc85f7d367b1454e35603e7b66e34983cd` is still awaiting its exact-head compile/host run; this follow-up makes the helper hunk complete.
- Parent main: `944a7a693d92382ba752db046a1c153598b250d0`. New exact-head workflow pending; full firmware/TRX and router validation remain NOT VERIFIED.

---

## 2026-12-07 — Recognize the exact fd9 download-root alias

- The new fd9 root regression exposed an important distinction: service variable `PINNED_DIR=/proc/self/fd/9/.` is the directory object itself, while the file prefix is `/proc/self/fd/9/./`. The initial normalization fixed the suffix after the per-file prefix but did not recognize the exact root spelling because it has no trailing slash.
- Added an explicit exact-path mapping for `/proc/self/fd/9/.` to root fd9 with an empty relative path. File descendants continue to match the slash-terminated prefix; paths outside that spelling remain unmanaged.
- Parent main: `f2207cbc85f7d367b1454e35603e7b66e34983cd`. The previous commit's exact-head workflow is running; its root probe is expected to expose this missing exact-root mapping. This follow-up includes the correction and will be validated on its own SHA.

---

## 2026-12-07 — Normalize pinned descriptor-root aliases

- Auditing Aria2's actual service path variables found the config and download roots are represented as `/proc/self/fd/7/.` and `/proc/self/fd/9/.`, while `decodePath()` only stripped a leading `./` when followed by another component. For the exact root path, the decoded relative string remained `.`, so `statFile()` fell into `openParent()` and rejected it as an invalid component instead of returning the pinned directory's metadata.
- Normalize leading current-directory components in both fd7 and fd9 paths, and map a remaining `.` to an empty relative path. `statFile()` then fstats the pinned root; mutation/open-parent APIs continue to reject the root itself with `EISDIR`.
- Added regression checks against both actual descriptor roots, comparing device/inode metadata to `fstat(7/9)`, plus an assertion that `openParent(root)` fails closed with `EISDIR`.
- Parent main: `f17ec0fd9050fa4652e53eea69e7f43037ac8ab5`. At the last exact-head check, Aria2 patch application had passed and upstream compile was still in progress (run #47862450164); root-alias regression and MIPS/uClibc cross-link are pending on the new commit. L3 firmware/TRX and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Guard the shared Aria2 opener on supported platforms

- `PinnedPath.h` intentionally declares its helpers only on Linux, while macOS also defines `O_NOFOLLOW` and `O_DIRECTORY`. After consolidating `AbstractDiskWriter` onto `pinnedpath::openFile()`, the old broad guards would still compile the wrapper and its call sites on non-Linux systems where the namespace is absent.
- Restricted the download wrapper and its two call sites to `__linux__ && !__MINGW32__`, matching the shared header's platform contract. Non-Linux builds continue through Aria2's ordinary open path.
- Extended the host source-contract test to require all three Linux guards. Parent main: `345df2cd05049087833f5b44a2cfca671afb8556`; exact-head host, target-link and sibling Actions are pending. L3 full firmware and L4 router validation remain NOT VERIFIED.

---

## 2026-12-07 — Reuse the shared descriptor walker for Aria2 downloads

- `AbstractDiskWriter.cc:openPinnedDownloadFile()` had a second handwritten fd9 path walker alongside `PinnedPath.h::openFile()`. The duplicate used the void `util::make_fd_cloexec()` helper without failing closed on CLOEXEC setup errors and did not retry `mkdirat()` when interrupted.
- Retain the wrapper's exact fd9 prefix check and `DL_ABORT_EX3` error-code mapping, but delegate all traversal, parent creation, no-follow leaf opening, regular/single-link validation, deferred truncation and checked CLOEXEC handling to `pinnedpath::openFile()`.
- Extend the host source-contract check to ensure the wrapper delegates to the shared helper and contains no duplicated low-level traversal calls. The existing Aria2 download integration regressions exercise the wrapper end-to-end.
- Parent main: `911586b41aeacf6faa0eb05a0d5ac11722dedd87`. Exact-head patch application, compile and host regression are pending. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Add a real MIPS/uClibc pinned-helper link check

- Exact-head `0853834e22b2049d3ac444aee0dbaa2ea735320a` completed successfully: Aria2 patch application, upstream 1.37.0 compile and full host confinement suite passed (run #47859844692); AI handoff, process inventory, 802.1x and all three MiniUPnP regressions also passed.
- Audited the actual cross-toolchain configuration rather than relying on the README summary. `toolchain/samples/mipsel-linux-uclibc/crosstool.config` selects uClibc-ng 1.0.51, MIPS32r2 little-endian and Linux 4.4 headers; the MIPS board libc config enables LFS and has stubs/time64 disabled.
- Verified uClibc-ng v1.0.51 source: `futimens()` is implemented through `utimensat(fd, NULL, times, 0)`, is declared under X/Open 2008, and is compiled when `__NR_utimensat` exists. Aria2's `AC_USE_SYSTEM_EXTENSIONS` enables that declaration. The repository's MIPS Linux 4.4 `arch/mips/include/uapi/asm/unistd.h` defines `__NR_utimensat` for o32/n32/n64.
- Added a link-only C++ smoke source that references `statFile`, `openFile`, `utimePath`, `renamePath` and `removePath`; the Aria2 workflow downloads the published `mipsel-linux-uclibc` toolchain and links the helper. This catches missing target declarations or symbols, especially `futimens`, without claiming a complete firmware build.
- Parent main: `53a4571cd05935156cc7b6731f0a465fbe349bb6`. New Aria2 host + MIPS/uClibc cross-link workflow and sibling checks are pending. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Record passing Aria2 descriptor-confinement verification

- Exact-head Aria2 run #47859314769 on `f11287f428b64f14f7ba209ab8b62ed1ece325c7` passed upstream 1.37.0 patch application, compilation and the complete host path-confinement suite. This includes the descriptor-bound `futimens(fd)` race regression and corrected fd7/fd9 metadata probes.
- Exact-head run #47859844692 on `0853834e22b2049d3ac444aee0dbaa2ea735320a` passed after Android stat64 guards and source-contract assertions were added; all six sibling project workflows on that SHA also passed. This is not an Android SDK or MIPS firmware build.
- The intermediate `e4389a1` commit compiled but failed the later fd9 metadata case because the test omitted a separator after `/proc/self/fd/9/.`; `f11287f` fixed the fixture and its exact-head suite passed.
- Parent main: `0853834e22b2049d3ac444aee0dbaa2ea735320a`. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED. Next audit: consolidate the duplicated fd9 opener in `AbstractDiskWriter.cc` with `PinnedPath.h::openFile()` without changing behavior.

---

## 2026-12-07 — Preserve Aria2 Android stat64 compatibility

- Upstream Aria2 1.37.0 `src/a2io.h` defines `a2_struct_stat` as `struct stat64` on Android, while ordinary Linux uses `struct stat`. The new managed metadata branch passed `&a2_struct_stat` to `pinnedpath::statFile(struct stat*)`, which is not type-compatible on Android.
- Excluded Android from the `File::fillStat` and `File::isFile` metadata callsite guards. Android therefore retains the upstream stat64 metadata behavior; Padavan's non-Android Linux target continues to use descriptor-rooted no-follow metadata. Added a host source-contract assertion for both guards.
- Parent main: `f11287f428b64f14f7ba209ab8b62ed1ece325c7`. Exact-head fd9 path-fix run #47859314769 and timestamp-source run #47858965867 are still being checked; this compatibility slice has not run yet. MIPS/uClibc and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Correct the fd9 metadata regression path prefix

- Exact Aria2 run #47857990916 on `0c857087164a2b1b7f85a44fb6da238658ab0d99` applied both patches and completed the upstream 1.37.0 build, then failed in the fd7/fd9 metadata probe with exit 16.
- The fd9 test variable is `/proc/self/fd/9/.`; concatenating `"$PINNED_DIR"metadata-link` produced `/proc/self/fd/9/.metadata-link`, which did not match the managed `/proc/self/fd/9/./` prefix. Add the missing separator to all fd9 metadata probe arguments. This was a test fixture path error, not a source regression.
- Parent main: `e4389a192985e9eb7952ca9c5b6ede922dbbc91c`. Exact-head Actions for this correction are pending; the descriptor-bound `futimens(fd)` source fix is also under exact-head validation in this line of work. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Bind Aria2 timestamp updates to the validated file descriptor

- The fd7/fd9 `utimePath` path previously checked the leaf with `fstatat(AT_SYMLINK_NOFOLLOW)` and then called `utimensat` by pathname. A replacement between those syscalls could swap in a hardlink to an outside inode after the single-link check.
- Reuse the descriptor-rooted `openFile` walker to open and validate the regular singly-linked inode once, then call `futimens(fd)` on that exact descriptor. Unmanaged paths retain upstream `utimes()` behavior through the existing `-2` fallback.
- Add a deterministic host regression that interposes the timestamp syscall, replaces the managed leaf with an external hardlink at the mutation boundary, and proves the previously opened inode receives the timestamp while the external inode remains unchanged.
- Parent main: `0c857087164a2b1b7f85a44fb6da238658ab0d99`. Exact-head Aria2 patch application, compilation and full host regression are pending for this slice. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Exercise Aria2 metadata confinement under fd7 and fd9

- The metadata source path is shared by both service roots, but the preceding host probe only exercised fd7. Added fd9 fixtures for final symlink metadata, a symlinked parent, and an external hardlink.
- The same compiled `pinned-stat` probe now binds both descriptor roots and asserts final symlink lstat behavior, parent-symlink rejection and `EPERM` for multiply-linked regular leaves under both `/proc/self/fd/7/` and `/proc/self/fd/9/./`.
- The previous metadata probe's 21-byte fixture mismatch was corrected in parent `cf2005c89c3f2ae7550df4b4a1225c5150994de6` by removing the newline from the test payload. That commit's Aria2 Actions were still building at the time this extension was created.
- Parent main: `cf2005c89c3f2ae7550df4b4a1225c5150994de6`. Exact-head Actions for this fd7/fd9 extension are pending. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Correct Aria2 metadata probe file length

- Exact Aria2 run #47855960893 for metadata commit `dec3401e05b33fc9fe0317a8202b543da038e79b` passed patch application and the complete Aria2 1.37.0 compile, then failed in the new host metadata probe.
- Root cause: the fixture used `printf '%s\\n' 'metadata regular file'`, producing 22 bytes, while the C++ probe correctly expected 21. Changed the fixture to `printf '%s'` so its content length matches the assertion. Also propagate the probe's actual exit code in future failure messages to avoid hiding the failing assertion.
- Parent main: `5c124515d98ec7f6418cb6a65a81efac84aa049c`. Exact-head Actions for this correction are pending. L3 MIPS/uClibc firmware and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Complete the Aria2 metadata-hardlink regression fixture

- A final source-to-test audit found the new `pinned-stat` probe already asserted `EPERM` for a metadata hardlink but its shell fixture had not created the `metadata-hardlink` path. Added the missing hardlink from the external metadata sentinel before invoking the probe.
- Updated the next-session exact-head check to require this hardlink-metadata rejection in addition to symlink metadata and the existing storage regressions.
- Parent main: `0ebde8dff20f457024570d25c863a7f0b3ee0ddb`. Exact-head Actions for this fixture correction are pending. The previous metadata build run is tracked separately; L3 firmware and L4 router validation remain NOT VERIFIED.

---

## 2026-12-07 — Reject hardlinked Aria2 metadata leaves

- Extended the metadata slice after noticing that descriptor-rooted `statFile()` still returned metadata for a pre-existing hardlink to a regular file outside the managed tree. This could expose the outside inode's size, mode or timestamps through File metadata accessors.
- `statFile()` now returns `EPERM` for multiply-linked regular-file leaves while preserving normal directory link counts and final symlink lstat behavior. The host probe creates an external sentinel hardlink, requires metadata rejection and confirms the sentinel remains unchanged.
- Parent main: `dec3401e05b33fc9fe0317a8202b543da038e79b`. Exact-head Aria2, AI handoff and project Actions are pending for this extension; the preceding metadata compile/test workflow is still being checked. No L3 MIPS/uClibc or L4 physical-router validation is claimed.

---

## 2026-12-07 — Route Aria2 managed metadata through pinned no-follow stat

- Exact-head read/write hardlink commit `5f8a8dcde0d10c5d6a70bee2f74a0ed62d9d3d37` passed its Aria2 1.37.0 patch/compile/host regression, AI handoff contract, process inventory, MiniUPnP and 802.1x workflows (Aria2 run #47852668740).
- Found `File::exists()`, `exists(err)`, `isDir()`, `size()`, `mode()` and `getModifiedTime()` still reached pathname-following `a2stat()` through `fillStat()`; final symlinks could therefore expose an outside target's metadata.
- Routed managed `fillStat()` through `pinnedpath::statFile()`; unmanaged paths retain `a2stat()`. Added accessor-routing source checks and host regressions for final symlink, dangling symlink, regular-file metadata and parent-symlink rejection.
- Parent main: `5f8a8dcde0d10c5d6a70bee2f74a0ed62d9d3d37`. Exact-head Actions for this slice will be recorded in SESSION_HANDOFF after validation. L3 MIPS/uClibc and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 23:20 CST (UTC+8) — Reject hardlinks on read-only managed opens

- The preceding writable-hardlink slice `55ed3b421104464b3c936cba2dd4efeaff52e853` passed its exact-SHA Actions: Aria2 patch application, 1.37.0 compilation and full host regression; AI handoff contract; process inventory; MiniUPnP and 802.1x checks.
- The first hardlink fix rejected st_nlink > 1 only on writable opens, leaving read-only managed torrent/input readers able to access an outside pathname through a pre-existing same-filesystem hardlink.
- Both fd7 and fd9 managed open helpers now reject multiply-linked regular files for every access mode. The fd7 host probe explicitly verifies O_RDONLY rejection before write/truncate and utime rejection. Normal single-link managed files remain supported.
- Parent main: `821bb64b42adbbb8cdf0a850c182c81b71df3957`. The new Aria2 and handoff checks are pending for this commit's exact SHA; no MIPS/uClibc firmware build or physical-router L4 is claimed.

---
## 2026-12-07 22:55 CST (UTC+8) — Reject hard-linked Aria2 managed storage leaves

- Continued the Aria2 descriptor-rooted filesystem audit after exact SHA ba1e1c00d3604765d8b113ed46a68eabf3c67f01 passed the path-confinement host job. O_NOFOLLOW prevented symbolic-link traversal but did not reject a pre-existing hard link beneath fd7/fd9 that aliases a second pathname on the same filesystem.
- Both managed write-open paths now remove O_TRUNC before openat, verify the opened inode is regular and singly linked, and only then perform ftruncate. Writable opens reject st_nlink > 1 with EPERM; managed utimePath also rejects multiply-linked leaves before changing timestamps.
- Added descriptor-level regressions for fd7 hardlink write/truncate and timestamp rejection, a valid single-link write, and an fd9 download-overwrite attempt against an external sentinel. The existing Aria2 host workflow compiles upstream 1.37.0 and runs these cases.
- Parent main: ba1e1c00d3604765d8b113ed46a68eabf3c67f01; the exact-head Aria2, AI handoff, process inventory, MiniUPnP and 802.1x Actions all passed. No local MIPS/uClibc build or hardware L4 is claimed.

---
## 2026-12-07 — Correct the managed-utime patch hunk and mandatory handoff contract

- Exact-SHA run for `44b8f286176c2562cd94ef77d0b9597382039705` failed before Aria2 compilation: the new `File::utime` hunk declared 9 new lines but contained 10. Correct the hunk count to 10; the previous Actions run did not validate the implementation.
- The same commit's handoff contract check failed because the refreshed checkpoint had dropped required canonical headings and the explicit mandatory-checkpoint wording. Restore `## Active task`, `## Verification boundary`, `## Exact first action for the next GPT`, and the required checkpoint/continuous-execution contract.
- Re-run exact-SHA Actions on the correction commit. Do not treat the timestamp helper as validated until patch application, Aria2 compile, and the new symlink/regular-file timestamp probe all pass.

---

## 2026-12-07 — Confine Aria2 Last-Modified timestamp updates to pinned roots

- `DirectDiskAdaptor::utime` and `MultiDiskAdaptor::utime` call `File::utime` after an `isFile()` check. The previous pathname-based `utimes()` implementation resolved the path again and followed a final symlink if it was swapped after that check, potentially changing an external target's timestamps.
- Add `pinnedpath::utimePath`: resolve the parent beneath inherited fd7/fd9, reject non-regular leaves with `fstatat(AT_SYMLINK_NOFOLLOW)`, and update timestamps with `utimensat(AT_SYMLINK_NOFOLLOW)`. Managed paths use this helper; unmanaged paths keep upstream behavior.
- Extend the host regression to compile the helper, prove an ordinary managed file receives the requested timestamp, and verify a symlink to an external sentinel is rejected without changing the sentinel mtime.
- Parent `6d7beca8e517a82af08c8788f0e5df0d47ddc989` already has the compressed-input symlink regression; its Aria2 workflow #47842008526 was PENDING when this slice began. This commit's new exact-SHA Actions result must be checked independently.

---

## 2026-12-07 — Walk Aria2 output parents from the pinned directory descriptor

- Final-component `O_NOFOLLOW` did not prevent a symlink in a parent directory (for example `Downloads/nested -> /outside`) from redirecting a relative output outside the pinned Downloads root. The existing path-based `util::mkdirs` also followed parent symlinks before opening the output.
- Add a Linux descriptor-relative walker for the managed `/proc/self/fd/9/./` directory. It duplicates inherited fd9, validates each component, opens parent directories with `openat(O_DIRECTORY|O_NOFOLLOW)`, creates missing parents with `mkdirat`, and opens the final regular file using `openat(O_NOFOLLOW)`. Non-managed paths retain normal Aria2 behavior plus leaf no-follow.
- The host regression passes inherited fd9 as `--dir`, leaves the nested directory absent so the walker must create it, and rejects both final-leaf and intermediate-directory symlinks while checking that no file is written outside the pinned root.
- Scope boundary: this is descriptor-relative and rejects symlinks at each component-open; it is not a complete mount/rename-race sandbox. Physical router validation remains separate.

## 2026-12-07 — Use an HTTP fixture in the Aria2 host regression

- The exact-head host test on `3af636c3c426a12fb336a30d47551e3f4c20cb45` applied the patch and compiled successfully, then failed before exercising output-path behavior: this configure profile does not register the optional `file://` protocol. The aria2 diagnostic was `Unrecognized URI or unsupported protocol: file:///tmp/...`.
- Replace the fixture with a short-lived loopback-only Python HTTP server and use its local URL for the safe nested output, traversal rejection and final-leaf symlink cases. Explicitly install Python 3 and stop/reap the fixture process during cleanup.
- This failure was in the test transport choice, not evidence that `--out` validation or the no-follow patch is faulty. The next exact-head run must reach all path assertions before the slice can be marked PASS.

## 2026-12-07 — Fix Aria2 no-follow patch termination and exercise patch idempotency

- Exact SHA `b1d28705b8aef9951386732b8ea9ee0edc4f0333` failed during patch application with `patch unexpectedly ends in middle of line`; the no-follow patch blob had no final newline. Append the required newline so both `AbstractDiskWriter.cc` hunks are parseable.
- Add a host workflow check that a second forward dry-run fails and the reverse dry-run succeeds after first application. This mirrors the firmware extraction recipe's already-applied handling.
- Keep the previous host-test diagnostic that prints `safe.log` if the safe nested output command fails; the earlier b38 run compiled successfully but its test output was hidden, so no cause is guessed.

---

## 2026-12-07 — Terminate Aria2 patch with a final newline

- The exact-head workflow for `b1d28705b8aef9951386732b8ea9ee0edc4f0333` failed before compilation: patch reported `unexpectedly ends in middle of line` at the final no-follow hunk. The narrow hunk anchors themselves were not evaluated because the patch file lacked its terminating newline.
- Restore the final newline in the patch file. The next exact-head workflow must validate patch application, compile and emit the safe-output diagnostic added in the prior commit.

## 2026-12-07 — Narrow the Aria2 no-follow patch and expose host-test diagnostics

- The host build on b38c8d696399c408422619eb0abbbda51e72eaea applied all patches and compiled Aria2 successfully, but the safe nested local-file download regression failed. The helper deleted the temporary directory without printing the captured aria2 error; print `safe.log` before failing.
- Exact-head f24383b019dd3ac586e8a5fc102efcf440a972df rejected the broad-context `AbstractDiskWriter.cc` no-follow hunk during patch application. The same old context matches the upstream raw tag source, so narrow the two insertions to single-line anchors and retain strict unified-diff hunk-count validation.
- Neither host workflow has established PASS. Safe nested output and symlink-sentinel tests remain unvalidated; use the next exact-head logs to diagnose them.

## 2026-12-07 — Reject symlinked Aria2 output leaves

- Upstream `AbstractDiskWriter::openExistingFile` used plain `open(O_RDWR)`; `createFile` used `O_CREAT|O_TRUNC`. Both followed a symlink at the final output filename, so a pre-created download target could redirect aria2 writes outside the pinned download tree even after lexical `--out` validation.
- Add `O_NOFOLLOW` to both disk-writer open paths when the platform exposes it. This rejects a symlink as the final output component, including the create/truncate path. Extend the host regression to use overwrite mode against a symlink to a sentinel and verify the target and symlink remain unchanged.
- Scope boundary: this protects the leaf component, not symlinks in intermediate parent directories or races while traversing those directories. Keep the nested-directory/openat audit active; do not describe this as a complete filesystem sandbox.

## 2026-12-07 — Correct Aria2 confinement patch hunk metadata

- The exact-SHA host build #47823598200 failed before compilation: the `OptionHandlerFactory.cc` hunk declared 9/8 old/new lines but contained 11/10. The source context itself matched upstream aria2 1.37.0; `patch` rejected the malformed hunk metadata.
- Correct the unified-diff counts to 11/10. The next exact-head workflow must proceed through both patch applications, compilation and the local transfer/traversal tests before this source slice can be considered validated.
- On parent d3b2dda123c283ac3bd95806253f6eecc9a48b22, USB #47823598175, storage-file #47823598146, HTTPD #47823598151, AI handoff #47823598202, Aria executable identity #47823598267, process lifecycle #47823598143, MiniUPnP UDP/select/NFQUEUE #47823598176/#47823598231/#47823598254, 802.1x #47823598208 and workflow-size guard #47823598168 passed. Process inventory #47823598183 and XY-C1 #47823598253 remained in progress at last poll.

## 2026-12-07 — Confine Aria2 download and output paths to the pinned storage root

- Upstream Aria2 1.37.0 accepts `dir` as an initial per-download option, saves it in session records, and permits global/reserved RPC changes. AddUri/AddTorrent/AddMetalink also use the per-request `dir` while writing uploaded metadata. In the managed daemon, RPC or restored session options could redirect downloads and metadata outside the pinned Downloads tree.
- Pin effective daemon `--dir` to `$DIR_DL1` on the command line; Aria2 parses command-line options after config values, so this overrides config-file `dir`. Remove the `PREF_DIR` initial/global-change/reserved-change flags so RPC per-download options, session records and runtime option APIs cannot replace the pinned root. Legacy session entries with per-download `dir` are ignored and resume beneath the current global root.
- Upstream `--out` and `--index-out` handlers previously accepted absolute and traversal paths, then joined them to `dir`. Validate both with the existing `util::detectDirTraversal` before storing them. Safe nested relative output names remain supported; direct absolute and `..` escapes are rejected.
- Add a host workflow that applies the exact firmware patches to pristine upstream 1.37.0, compiles the patched source and runs a real local-file regression covering a safe nested output, CLI-over-config root selection, and unsafe `out`/`index-out` rejection. Firmware patch application is idempotent for already extracted source trees.
- This closes lexical path escapes for the managed Aria2 service. It does not prove protection from runtime symlink races beneath an otherwise safe relative component; keep that as a separate filesystem-confinement review item.

## 2026-12-07 — Verify Aria directory fds survive through start-stop-daemon

- Extend the Aria startup fixture beyond the storage-file helper unit test: the start-stop-daemon stub now verifies /proc/self/fd/7 and /proc/self/fd/9 are still directories at the final launcher boundary, records their resolved targets, and the success assertion requires both traces.
- This covers the complete helper → start-stop-daemon path, proving fd7 config/session and fd9 downloads anchors remain inherited when BusyBox starts aria2 without -b/--background.

---

## 2026-12-07 — Preserve Aria2 directory anchors across storage-file exec

- Aria2 relies on inherited fd7 and fd9 after the storage-file helper remaps config/session/log to fd3/4/5: fd7 anchors config-relative session saves (including aria2's `__temp` plus rename sequence), and fd9 anchors the pinned download root.
- The helper currently leaves unrelated service descriptors untouched, but the unit test previously covered only fds3/4/5 and TLS fds5/6. Document the contract and add a regression that opens directory slots 7/9 before exec, creates/renames a session temp via fd7, and creates a download leaf via fd9.
- This protects the descriptor-relative session-save fix from a future descriptor-cleanup change that could silently break persistence.

---

## 2026-12-07 — Match Aria2's exact parser when selecting the log descriptor

- Follow-up review found `aria_select_log_file_descriptor` still used a permissive whitespace-trimming grep/sed parser even after RPC credential parsing was aligned with upstream. An ignored config line such as ` log=/tmp/other.log` could be mistaken for an effective custom log path, disabling the helper's no-follow `aria2.log` descriptor while aria2 itself ignored that line and continued using the valid configured log.
- Parse only exact `log=` keys and use the same last-exact-value helper as the RPC settings. Preserve deliberate `log=` empty value behavior and custom log paths.
- Add an end-to-end startup fixture with a valid descriptor-backed log path followed by an indented ignored key. Assert the launcher still passes `--log=/proc/self/fd/5` and invokes the helper with `log=aria2.log`.

---

## 2026-12-07 — Apply Aria2 downloads permissions when config already exists

- Found a startup gap: the storage_tree_permissions fd9 mode-777 call was inside the aria2.conf-missing branch. An existing config (including the normal restart path) skipped it, even when the pinned sibling Downloads directory or newly created downloads fallback was mode 0755/root-owned. The daemon always runs as nobody, so it could start successfully but fail to create or resume download files.
- Move the permission preparation after successful config presence/creation so every start applies the same writable-download-tree policy before daemon launch. This mirrors Transmission's unconditional fd6 downloads permission handling.
- Extend the startup harness: the pre-existing-config fixture starts with Downloads mode 0755, the tree-permissions adapter applies the mode to the pinned fd root, and the test requires mode 0777 plus permission preparation before exec. Config-publication failures must not change the downloads tree.

---

## 2026-12-07 — Keep Aria2 session saves on a pinned directory path

- Auditing the pinned fd launcher against aria2 1.37.0's `SessionSerializer::save` found that it appends `__temp` to the configured filename, writes that sibling file, and renames it over the destination. Passing `--save-session=/proc/self/fd/4` therefore makes aria2 try to create `/proc/self/fd/4__temp`, not a temporary file beside the already-open session inode; periodic/final session persistence cannot complete.
- Keep `--input-file=/proc/self/fd/4` for the no-follow opened session input, but pass `--save-session=/proc/self/fd/7/incomplete.lst` so aria2's temp+rename stays within the pinned, owner-locked config directory. Descriptor 7 is inherited by the daemon and is already the anchor for config-relative state.
- Add a source contract regression that requires the directory-relative save target and rejects the invalid fd-file target. Upstream source checked: aria2 tag `release-1.37.0`, `src/SessionSerializer.cc` and `src/File.cc`.

---

## 2026-12-07 — Match aria2's exact config-key parsing for RPC credentials

- Follow-up review of upstream aria2 1.37.0 `OptionParser::parse` found it splits each config line at the first '=' and matches the key exactly; it does not trim leading key whitespace or spaces before '='. The initial RPC last-value helper was more permissive and could accept ignored lines such as ` rpc-secret=fake` or `rpc-secret =fake` as credentials, leaving a real `rpc-listen-all=true` listener unauthenticated.
- Make the RPC key extractor match aria2's exact key syntax, retain exact values, and keep unknown listener values fail-closed. Extend startup tests for indented secret/user credentials, spaced key syntax, and ignored listener override.
- This follow-up is directly security-relevant: only values aria2 itself will apply may satisfy the launcher authentication check.

---

## 2026-12-07 — Respect the effective last RPC directives in Aria2 config

- Aria2 1.37.0 applies the last occurrence of a repeated option. The launcher previously used grep-any-match checks, so an earlier non-empty rpc-secret/user/password could falsely satisfy authentication even when a later empty value overrode it; an earlier rpc-listen-all=true could also override the launcher's assessment of the effective listener.
- Parse the last rpc-listen-all, rpc-secret, rpc-user and rpc-passwd values. Unknown listener values fail closed; authentication requires the effective secret or both effective user and password.
- Add startup regressions for duplicate/cleared secret, user, password and listener directives. Existing RPC migration continues to generate/publish a private token when the effective credentials are absent.

---

## 2026-12-07 — Close temporary TLS descriptors before assigning inherited slots

- A follow-up review of the new unit fixture found that its original key source could occupy descriptor 5. Although stable copies were created above fd 32, closing the old source after `dup2(cert, 5)` would then close the newly installed certificate descriptor. Close source descriptors before installing the stable copies into fd 5/6.
- This is a test-fixture correction to make the inherited-FD regression exercise the intended production ordering; rerun the storage-file and USB actions on the new SHA.

---

## 2026-12-07 — Repair TLS descriptor regression test call-site and Aria source matcher

- Exact-head USB #47814555970 failed only the Aria source-order check: `storage_path_symlink.sh` still searched for the pre-fix literal `storage_file exec` invocation, so its `exec_line` variable was empty after the launcher switched to the dynamic `$aria_exec_mode`.
- Exact-head storage-file #47814556104 compiled successfully but its sanitizer test exited early. The new test opened the second TLS file directly on fd 5, then overwrote fd 5 with the certificate before duplicating the key; use stable temporary descriptors >=32 before installing fd 5/6.
- Update the source contract to require both exec modes, and correct the C fixture's temporary-FD collision. Rerun both workflows on the resulting SHA.

---

## 2026-12-07 — Cover the new storage helper signature and TLS descriptor contract

- Review found three direct unit-test calls to `storage_file_ops_exec()` that still used the old function signature. Those call sites now pass the default `preserve_tls_fds=0`.
- Add a unit regression that marks TLS fds 5/6 `FD_CLOEXEC`, calls the opt-in helper path, and verifies both credentials plus config/session remain readable after exec. This proves the helper explicitly clears close-on-exec rather than relying on shell defaults.
- Keep both HTTP and HTTPS custom-log fixtures inside their respective config trees so unprivileged Aria2 is not expected to write beneath root-only `/var/log`.

---

## 2026-12-07 — Use POSIX descriptor slots for Aria2 HTTPS credentials

- USB run #47813302105 on `cb340eb97a49b1810c3cdd4c71243ce5be8b89cf` reached the launcher regression and failed because Debian `dash` interprets redirections such as `exec 10<file` as an argument to `exec`; POSIX shell redirection numbers are limited to one digit. This was a real production startup defect, not a flaky assertion.
- Move TLS certificate/key descriptors to fd 5 and fd 6. HTTPS deliberately leaves the ordinary log descriptor unused (custom/default log paths continue through aria2 config); a new explicit `storage_file exec-keep-fds` mode preserves caller-opened fd 5/6 while pinning config/session to fd 3/4. Ordinary `exec` retains its prior close-fd-5 behavior.
- The HTTPD, storage-file no-follow, process identity, MiniUPnP and 802.1x exact-SHA checks passed on the failed parent run. The full USB launcher and BusyBox ash matrix must rerun on this repair SHA. No local shell or router test is claimed.

---

## 2026-12-07 — Keep HTTPS Aria2 unprivileged with inherited TLS descriptors

- Aria2 entered root mode solely when HTTPS was enabled so it could read the root-owned server certificate and private key. That left removable-media aria2.conf and incomplete.lst capable of selecting root-level hooks and path writes. Aria2 1.37.0 documents per-download `dir` entries in its input file, which override the global download directory.
- Keep the daemon as `nobody` in both HTTP and HTTPS modes. Open the fixed HTTPS certificate/key as descriptors 10/11 before launch and pass `/proc/self/fd/10` and `/proc/self/fd/11` to aria2; the existing descriptor-safe exec helper preserves these descriptors while reserving 3–5 for pinned config/session/log and 7–9 for pinned directories.
- Update launcher regressions to require `-c nobody` in HTTPS mode, prove both TLS descriptors survive to start-stop-daemon, preserve all six configured event hooks without privilege, and fail before daemon launch when the key cannot be opened. The host/BusyBox Actions are the test gate; no local shell or router run is claimed.

---

## 2026-12-07 — Align Aria storage source contract with root hook validation

- USB #47811720328 on `c7ccb26854efabc4560a09e8455faa5090563fd0` passed earlier hotplug/storage regressions, then the Aria path symlink test failed its source-order assertion with an empty line number. The c7 production change split the previous one-line RPC/log condition across multiple lines and inserted the privileged event-hook guard, while this older test still searched for the obsolete exact string.
- Match the new first condition line and explicitly require the privileged-hook validator in the expected operation list. This updates the stale test contract; it does not relax the production policy.
- USB #47811720328 did not reach the combined launcher/BusyBox ash step. Re-run storage CI on this follow-up SHA before treating the event-hook tests as accepted.

---

## 2026-12-07 — Reject privileged Aria2 event hooks from removable config

- Parent main 69dcd4b0104a50f8109771227877a2f313a40a07 retained Aria2's removable-volume config as the source of startup options while selecting root execution whenever HTTPS mode is enabled. aria2 1.37.0 supports startup event hooks (on-download-start/pause/stop/complete/error and on-bt-download-complete) that execute configured commands; a removable config could therefore make the HTTPS/root daemon run attacker-selected code.
- Fail closed on non-empty event-hook directives only when Aria2 runs as root. Preserve the same settings in nobody mode and keep custom log-path compatibility unchanged.
- Add a POSIX/BusyBox launcher regression for all six hook keys, verifies rejection before daemon invocation, and checks that an unprivileged configured hook remains accepted. Exact-head USB/BusyBox Actions are the execution gate; no local shell, firmware artifact or router test is claimed.

---

## 2026-12-07 — Fix Aria chmod-no-op fixture sed continuation

- Parent `cc3c465a50ecae6ff67cbdd26fc2a4cd5fe9a02a` USB #47809256463 failed at step 14 after the launcher test emitted `sed: can't read \\: No such file or directory`. The two new Aria fixture sed lines each carried a doubled trailing backslash; the shell passed a literal backslash as a sed input filename. The Aria no-op case had not run.
- Remove one trailing backslash on each continuation line. Preserve both app no-op cases and IPv4/IPv6 DHT confinement assertions.
- Parent Process inventory #47809256467, HTTPD #47809256432 and AI handoff contract #47809256448 passed; XY-C1 #47809256452 was still in progress. Test-only repair; exact-head POSIX/BusyBox Actions pending.

---

## 2026-12-07 — Add Aria chmod-no-op fail-closed regression

- Parent `6723889c688f8195a8c30998adbef618324acb83`: USB #47808750809 was queued; Process inventory #47808470949 and Transmission executable identity #47808470940 passed; Process lifecycle regression #47808470958 and XY-C1 #47808470803 were still in progress at last check.
- Extend the shared host launcher test with an Aria case where chmod returns success while config mode remains 0777. Aria must fail before invoking aria2c, complementing the Transmission regression already committed in `d8dff8e...`.
- Test-only change; exact-head USB/POSIX sh and BusyBox ash validation pending. No firmware L3 or router L4 claim.

---

## 2026-12-07 — Test Transmission fail-closed behavior when chmod is ineffective

- Main parent `e8a105804177b8dfaf45cb7b779ce3a0bc104c70` includes Aria persistent-state hardening and its source-order repair. Exact-head USB #47807736292 and Process inventory #47807736192 were in progress; previous `6b2a81...` USB, Transmission identity, Process lifecycle/inventory and HTTPD runs passed.
- `automount.sh` mounts VFAT/exFAT and NTFS-3G fallback with `umask=0`; a successful chmod does not prove POSIX per-directory mode semantics. Keep Transmission's mode-0700 + effective-stat gate fail-closed.
- Extend the shared launcher fixture to simulate chmod returning success while the config directory remains 0777. Assert no daemon launch occurs. Test-only regression; exact-head USB/POSIX sh and BusyBox ash are pending after commit. No L3/L4 claims.

---

## 2026-12-07 — Lock Transmission settings directory and validate settings leaf through storage_file

- Main `2ed7b22e72213ca286b863f292fd1fbb372cdfb3` contains the Transmission log-leaf hardening through `storage_file exec-leaf`, which opens the no-follow log inode and passes it to the daemon via fd3. Aria checker follow-ups `b80fd5772efa89a736737e71336fac5832ed48f6` and `2ed7b22e72213ca286b863f292fd1fbb372cdfb3` replaced stale pathname-only expectations with descriptor applet assertions; their exact-SHA Process inventory and HTTPD runs were still in progress.
- Transmission still reopens `settings.json` by pathname. Lock the pinned config directory to mode 0700 before any settings leaf access; verify effective mode with `stat -L` and fail closed if the medium ignores chmod. Replace path-based `-L/-f` validation with no-follow, single-link `storage_file exists 5 settings.json`, treating only status 1 as absence.
- Add host integration coverage for settings symlink/hardlink refusal, a config-directory chmod failure and successful mode retention, plus source-order assertions. This closes the external directory replacement window around Transmission's later pathname open.
- No production MIPS/uClibc target build or physical-router result is claimed.

---

## 2026-12-07 — Align Aria storage source contract with optional log descriptor

- USB #47793655425 on `7e6aacbe166754290ccfa29b6ac534a33d90f202` reached the Aria storage shell regression after the descriptor helper, process identity and other preceding storage tests passed. The static test failed because its exec-line selector still required a literal `aria2.log`, while the launcher now passes `aria_log_leaf` and `aria_file_owner`. A separate adjacent assertion was updated in #753c0eb, but this stale exec contract remained.
- Update the exec source assertion and expected token list for `aria_select_log_file_descriptor`, optional `aria_log_leaf` and owner mode. The broad USB workflow already watches this test file.
- Parent `753c0eb3f0bb7962cc72b6e2cbfb6f76bb645d3d`; USB #47794184151 was still running. No implementation behavior changes in this test-only follow-up, and no target build/router validation is claimed.

---

## 2026-12-07 17:40 CST (UTC+8) — Export host applet hook callbacks with standalone C linkage

- Static review of the new synchronization callback found its definitions used BusyBox's `UNUSED_PARAM` macro and `static` linkage, while the shared header intentionally declares externally linked test callbacks. The standalone host CLI includes no BusyBox header, so neither assumption is valid.
- Export both test callbacks with the exact header-declared linkage and silence unused parameters explicitly. This is a compile-correctness repair for the test adapter only; the production header still compiles these hooks to no-ops.
- Parent main: `325e7a41359bab4b3ccda7e4740a24377f997693`; USB run #47792016618 was queued when this compile fix was prepared.

---

## 2026-12-07 17:39 CST (UTC+8) — Synchronize concurrent Aria file staging in the host applet adapter

- USB #47791438259 on `8dfd9f0575e0fea2731217d8f4b93ff878eeb673` passed the Aria descriptor/symlink regression and all process-identity checks, then failed at the concurrent startup assertion: the old shell `cat` stub had synchronized both staged files, but the new C helper writes its unique `.storage-file-PID-attempt.tmp` files inside `storage_file_ops_stage()`, so the stub no longer intercepted that boundary.
- Add a test-only callback immediately before both atomic create/link and replace/rename publication. The CLI fixture waits until both writers have staged their own temp file, records the exact simultaneous count, and only then permits publication. Production builds compile the callback to a no-op. Ensure the broad USB workflow watches the helper header as well as the adapter.
- Parent main: `8dfd9f0575e0fea2731217d8f4b93ff878eeb673`; USB result for the new exact SHA is pending. No product behavior is changed by the test-only hook; target build and router behavior remain unverified.

---

## 2026-12-07 17:36 CST (UTC+8) — Preserve Aria atomic-create failure injection in the host applet adapter

- Review of the new host CLI adapter caught a test-fixture compatibility gap before CI completion: the startup suite's `config-rename` case injects the old `mv` failure on a newly created default config, while the new C helper publishes a default config through the `create` operation (not the separate RPC `publish` operation).
- Make the adapter map the existing stream-write injection to create staging and the existing move/publication injection to the create's final link publication as well as RPC config replacement. This retains the two distinct failure cases while exercising the shared C file operations.
- Main parent: `e141a3412d38241e870af9daf5acb458dc5c5746`; USB run #47791310300 for that parent was still in progress when this small follow-up was prepared. The adapter must be rerun on the resulting commit SHA.

---

## 2026-12-07 17:34 CST (UTC+8) — Run Aria startup regression through the descriptor file applet

- USB storage #47790710446 on `e70d13bbf607a1c8ac7a563eee7ef814b2289c3a` passed directory/symlink and Aria process-identity checks, then failed in the shared startup-status suite: its fixture rewrote the permission applet path but still left `/sbin/storage_file` unresolved. The new Aria launcher correctly uses this C applet for session/config/secret/log file leaves, so pathname-only stubs are no longer a valid integration fixture.
- Add a host CLI adapter that calls the production `storage_file_ops.h` functions, rewrite the launcher applet path in the fixture, retain explicit create/publish failure injection, and assert no `.storage-file-*.tmp` staging artifacts survive failures or concurrent startup. Add the adapter source to both USB workflow path filters.
- Parent main: `e70d13bbf607a1c8ac7a563eee7ef814b2289c3a`. The focused C helper sanitizer passed on `b2ef4ae6bb3ff620c0e95eba92c2156859f46302`; the full USB workflow for this correction is pending after commit. No local target build or physical-router result is claimed.

---

## 2026-12-07 17:16 CST (UTC+8) — Remove duplicate storage workflow path filters

- USB storage #47785470290 on exact SHA 75ddd30563ebb9caa1a3b0620dae02cc2a12bb43 passed descriptor walker sanitizer, storage/NFS, Aria and Transmission directory/symlink and launcher status tests, then failed the workflow's own watched-path contract at its 499th Python line. The validator requires every watched path exactly once in both push and pull_request filters; rc.c appeared twice in each filter after an earlier insertion, so the assertion failed before the caller-graph checks.
- Remove the duplicate rc.c entry from each trigger list, preserving a single entry in both. This repairs a real workflow contract defect and does not change product source.
- On exact SHA 75ddd, HTTPD #47785470300 and Process lifecycle #47785470234 passed. XY-C1 #47785470257 passed host validation, while Build XY-C1, TRX output verification and artifact upload were skipped because no production firmware inputs changed.

---

## 2026-12-07 17:08 CST (UTC+8) — Align Aria permission assertions with default-config path

- USB #47784826460 on exact SHA 918f900932b1186e39b2815d146f349ddb3db15b passed the permission walker and storage/NFS regressions, Aria and Transmission symlink tests, and Aria process identity checks. It failed on the new success-case assertion expecting fd 9 mode 777, but that test has a pre-existing config; production correctly invokes the downloads permission helper only while creating a default config.
- Move the fd 9 assertion to dedicated missing-config failure fixtures (config-write/config-rename), where production default-config setup is reached. Keep the existing-config Aria success case checking only fd 7 ownership. No production code changes.
- On exact SHA 918f, HTTPD security, process lifecycle, host-only XY-C1 validation, AI handoff, MiniUPnP UDP/select/NFQUEUE, and 802.1x workflows all passed. Build XY-C1, TRX verification and artifact upload were skipped by the input detector, so no L3 claim is made.

---

## 2026-12-07 17:01 CST (UTC+8) — Pin Aria lifecycle fixture descriptors for applet tests

- Follow-up test review found the Aria lifecycle fixture replaces production directory pinning with a legacy path-only helper. The newly added applet adapter correctly requires inherited directory FDs, so the test helper must open config/download directories on fd 7/fd 9 and pass the same /proc/self/fd paths as production.
- This changes only test fixture behavior, not Aria production code. USB run #47784702053 on SHA 5b8b505bfbef9f291c989fa171ecf21281839ca3 was in progress at the time this correction was prepared.

---

## 2026-12-07 16:55 CST (UTC+8) — Bring launcher status fixtures forward to descriptor applet

- USB storage on exact SHA 27d26c568da8872408b63974242124d1aae332c1 passed the Aria and Transmission directory-symlink regressions, then failed in storage_app_start_status.sh because its launcher fixture still expected pathname chmod/chown commands and provided no stub for the new absolute /sbin/storage_tree_permissions applet.
- Add a test-only adapter at the rewritten absolute applet path. It verifies that the requested inherited fd is open and resolves to a directory; preserves setup-failure injection for config/incomplete ownership and download mode; and records expected descriptor/mode calls for both launchers. Adapt no production code and keep old chmod/chown stubs for remaining pathname operations.
- On exact SHA 8a56c3c1a8f4d711ae8efcf99eef58e226e3bb0b, wireless #47783704407, WAN route #47783704400, HTTPD security #47783704423, process inventory #47783704231 and process lifecycle #47783704354 all passed. USB #47783704744 failed only at the earlier shell continuation typo, superseded by 27d's syntax fix.

---

## 2026-12-07 16:48 CST (UTC+8) — Fix shell continuation in Aria storage regression

- The first checker-repair commit's USB run #47783704744 reached the Aria regression and reported a POSIX syntax error at the expected-guard list: the newly added descriptor-safe command was split onto a second line without a trailing continuation on the previous item.
- Restore the backslash continuation so the for-list remains valid shell. The failure is in the regression script itself; no production Aria behavior or C permission code was reached. Re-run storage CI on this exact follow-up SHA and inspect the other 8a56 checker jobs that were still running.

---

## 2026-12-07 16:44 CST (UTC+8) — Repair storage and RC main source-contract regressions

- Exact USB storage run #47782456020 on source SHA 735518b2491931a5482be15e2b9a4e5612900fd4 passed earlier checks but stopped at the Aria symlink step: the regression still searched for chmod -R 777 after production had moved to /sbin/storage_tree_permissions 9 - 777. The test now asserts the descriptor-safe call and verifies it follows the session-list validation.
- Wireless #47782286443 and process fail-closed #47782286444 on 36b0b19e8c207f83581156ae80a6df93eb2e9d4b, WAN route #47782286550 on the same SHA, and HTTPD #47782456123 on 735518b2491931a5482be15e2b9a4e5612900fd4 failed because text extractors matched storage_tree_permissions_main() as the main() entry point. Anchor each checker to the complete int\nmain(...) signature. No production C behavior changes in this slice.
- XY-C1 #47782455976 on exact source SHA 735 passed its host-only checks, but Build, TRX verification and artifact upload were skipped; L3 remains NOT VERIFIED. Re-run all affected workflows on this commit's exact SHA.

---

## 2026-12-07 13:40 CST (UTC+8) — Ensure checker and workflow edits trigger storage CI

- Include `scripts/check_storage_safe_remove.py` and `.github/workflows/storage-hotplug-stability.yml` in both storage workflow path filters. This ensures changes to the static trust-boundary checker and the test workflow itself are not silently skipped by the push/PR path filter.
- The applet integration, file-scope correction, feature-gated POSIX includes, host regression and checker normalization are now committed; the exact resulting main SHA remains the only valid CI acceptance target.

---

## 2026-12-07 13:28 CST (UTC+8) — Gate storage applet and expose POSIX interfaces explicitly

- Guard the descriptor-walker include and applet helper with `USE_STORAGE` so storage-disabled firmware variants do not acquire unused applet code. Place feature-gated includes after `rc.h` so build configuration macros are already available, and define `_GNU_SOURCE` before all system headers to expose the required `openat/fstatat/fdopendir` interfaces under the legacy GNU89 build.
- The helper remains at file scope before `main()`; the applet dispatch stays inside the existing storage-only branch. Exact-head firmware and host CI remain the acceptance gate.

---

## 2026-12-07 13:18 CST (UTC+8) — Correct normalized C checker expressions

- Static-review follow-up: the new storage permission checker normalizes header whitespace into `tree_permissions_compact`, but two inode/device assertions still searched that compact string with embedded spaces. Those expressions could never match and would fail the checker even when source code was correct. Match the normalized tokens (`opened.st_ino!=before.st_ino` and `opened.st_dev!=before.st_dev`) instead.
- This is checker-only; exact current-head workflow must confirm it and the file-scope rc applet layout.

---

## 2026-12-07 13:05 CST (UTC+8) — Keep rc applet helper at file scope

- Follow-up source review caught an integration-placement defect: the new `storage_tree_permissions_main()` helper had been inserted adjacent to the applet dispatch inside `main()`, rather than at file scope. Move the complete helper before `main()` while keeping the `storage_tree_permissions` dispatch inside the storage-enabled command chain. This is required for standard C compilation and is not a functional redesign.
- Re-run the descriptor-permissions sanitizer regression, storage source checker, firmware build and all current-head Actions; prior CI states do not validate this corrected C translation unit.

---

## 2026-12-07 12:55 CST (UTC+8) — Replace recursive removable-storage permissions with FD traversal

- Transmission and Aria previously used pathname-recursive `chown -R`/`chmod -R` over writable removable-media trees. The source integration on `b888f7aa3134ac54e45c32988ba9261b6171a914` replaces those calls with the storage-enabled `rc` applet `storage_tree_permissions`, passing only the launchers' inherited pinned directory descriptors (5/6/7/9).
- The shared walker duplicates the supplied root FD, applies ownership/mode through `fchown`/`fchmod`, enumerates with `fdopendir`, checks children using `fstatat(AT_SYMLINK_NOFOLLOW)`, and opens relative to the pinned parent with `openat(O_NOFOLLOW)`. It verifies post-open inode/type/device, stays on the root filesystem, skips symlink/special/hard-linked files and bounds recursion depth.
- Add sanitizer-backed host regression for nested permissions, symlink/hardlink containment, non-directory rejection and deterministic directory-to-symlink replacement between stat/open. CI wiring, static source contract and exact-head Actions validation are now being added; MIPS/uClibc and physical-router L4 are not yet verified.

---

## 2026-12-07 16:38 CST (UTC+8) — Fix Transmission NVRAM fixture sed delimiter

- Exact current-main process/lifecycle run #47778413062 failed only at `Verify Transmission startup fails closed on NVRAM read errors`. The source-order repair itself was present; the test fixture's sed expression used `|` as delimiter while the search text contains the shell token `||`, causing GNU sed to report `unknown option to 's'` before the assertions ran.
- Change only that expression's delimiter to `#`, preserving the exact replacement behavior and expected injected exit statuses 41–44. Current-main USB storage, Transmission executable identity lifecycle, XY-C1 firmware validation, AI handoff, MiniUPnP and 802.1x runs all passed on `0c1f72f066a6ccb1a3602446390e0a9e5da93424`; rerun the repaired NVRAM test on this commit.

---

## 2026-12-07 16:20 CST (UTC+8) — Preserve Transmission NVRAM read ordering

- Process/lifecycle run #47777618526 on `5859d7e5ebddc672829cc3e43aa158e2ff662b00` passed all other lifecycle checks but failed `transmission/tests/nvram_read_fail_closed.sh`: the injected `trmd_pport` failure returned 1 instead of 41. The new child-directory pin helper ran before checked NVRAM port reads and short-circuited the established error path.
- Move `transmission_pin_start_directories` to immediately after both required port reads succeed. This keeps child opens before permission/config mutation and daemon use, while guaranteeing required NVRAM port failures retain their exact status and happen before storage-side work.
- The separate NVRAM test fixture was corrected on `34c53f1372c467cff7485f9ae6888cfbc5913b00` to start from its C-managed media-link symlink; rerun the exact-head regression after this production ordering fix.

---

## 2026-12-07 16:13 CST (UTC+8) — Point Transmission NVRAM fixture at its managed-link endpoint

- Review immediately after the fixture adapter commit found its initial exported `DIR_LINK` still pointed at the real storage directory instead of the new `STORAGE_LINK` symlink. The per-case reset already restored the managed symlink, but the first invocation would fail before reaching NVRAM.
- Correct the initial fixture value so every invocation starts from the same realistic `/media/<volume>/transmission` trust boundary. No production code changed; exact-head regression remains pending.
 
---

## 2026-12-07 16:11 CST (UTC+8) — Restore Transmission NVRAM regression under managed-root pinning

- Exact Process lifecycle push run #47777618526 on `5859d7e5ebddc672829cc3e43aa158e2ff662b00` verified the corrected Aria startup source contract but then failed in `transmission/tests/nvram_read_fail_closed.sh`: the fixture still passed a plain temporary directory through `DIR_LINK`, while production now correctly accepts only the C-published `/media/<volume>/transmission` link. The first NVRAM read was therefore never reached (status 1 instead of the injected 41).
- Update the test fixture to create a temporary managed media volume plus symlink, pass that fixture's media root through a narrow sed adapter, and restore the symlink before each independent start attempt because the production root-pin helper rewrites `DIR_LINK` to fd 8. Keep the production guard unchanged and continue asserting exact NVRAM error status/order and absence of config publication/daemon launch.
- Test-only correction; production source unchanged. Exact-head Process lifecycle run required. L3/L4 NOT VERIFIED.

---

## 2026-12-07 16:05 CST (UTC+8) — Align Aria startup checker with descriptor-pinned directories

- Exact Process lifecycle push run #47776569403 on `4f62356d809ff2e38cbd1b700bd52f07273559cb` passed its inventory, process lifecycle, procfs and preceding module regressions, then failed in `scripts/check_optional_app_start_status.py::check_aria2_reload` with `ValueError: substring not found`. The checker still searched for `DIR_CFG=` inside `func_start()`, but the Aria descriptor hardening correctly moved that assignment into `aria_pin_start_directories()`.
- Replace the obsolete placement assumption with explicit call-order assertions: checked NVRAM settings must be read before directory pinning; pinning must occur before `FILE_CONF` selection and session-list mutation. This preserves the fail-closed storage ordering and tests the current helper boundary rather than weakening the contract.
- This is a checker-only correction; no production firmware source changed. The exact-head Process lifecycle regression on the new main commit is required. L3/L4 remain NOT VERIFIED.
 
---

## 2026-12-07 17:43 CST (UTC+8) — Pin Transmission service child directories

- Extend the descriptor trust boundary below the C-published Transmission root (fd 8): pin the volume parent temporarily on fd 4, config on fd 5, selected sibling/fallback Downloads on fd 6, incomplete on fd 7, and watch on fd 9. Require canonical path, matching post-open inode, matching parent device and post-open no-symlink checks; close fd 4 after all selected directories are pinned. All held descriptors remain inherited by the daemon.
- Preserve existing sibling `/media/<volume>/Downloads` selection and `/mnt/transmission/downloads` fallback. Replace pathname-only `transmission_require_dir` calls in startup with the multi-child pin operation. Add regression coverage for rename-plus-outside-symlink replacement at all pinned children, fallback creation, and pre-existing child symlink rejection.
- Exact-head USB storage, startup status and XY-C1 Actions are pending; recursive chown/chmod traversal and file-leaf operations remain separate follow-up work. No production build/router L4 claim.

---

## 2026-12-07 17:27 CST (UTC+8) — Separate Aria test harness source and generated output

- Exact USB run #47775949040 on `19fdba25fa2da561a22542893fdcdc71ca519cab` passed Aria's descriptor/symlink regression and Transmission media-link path checks, then failed when the revised launch-status harness wrote the generated script onto the same pathname used as its cat input (`cat: input file is output file`). This was a test-harness path collision, not a production launcher failure.
- Keep the sed-transformed source as `aria-start-status-source.sh` and write the prepended test adapter to a distinct `aria-start-status-full.sh`. Exact-head rerun pending.

---

## 2026-12-07 17:18 CST (UTC+8) — Adapt Aria launch-status harness to pinned directory setup

- On exact SHA `19fdba25fa2da561a22542893fdcdc71ca519cab`, USB storage run #47775690856 passed the complete Aria storage path symlink regression, including fd-7/fd-9 rename-and-replacement writes and fallback behavior. It then failed later at the general Transmission/Aria startup-status test: that fixture intentionally disables `aria_require_storage_root`, but did not stub the newly required `aria_pin_start_directories`; its synthetic roots therefore lacked the C-published fd-8 context and Aria never reached the daemon-launch status assertions.
- Add an explicit test-only storage-pin adapter in `storage_app_start_status.sh` that preserves the old fixture paths while bypassing only the pin operation. The dedicated `aria2/tests/storage_path_symlink.sh` continues to exercise the production descriptor trust boundary. Transmission test behavior is unchanged. Exact-head Actions are pending.

---

## 2026-12-07 17:04 CST (UTC+8) — Correct Aria symlink-child test fixture

- USB run #47775508218 on `c42a7a1e80c8cd233b730a069e4b60f0c4ff435c` reached the final pre-existing-config-symlink assertion after the new descriptor pinning, rename/replacement writes through fd 7/fd 9, and Downloads fallback setup had completed. The fixture's `ln -s` command targeted an existing real `config` directory; POSIX ln therefore created a symlink inside that directory instead of replacing the directory entry, so the test did not construct its stated adversarial case.
- Move the real config directory aside before installing the symlink, then restore it after the assertion. Production code is unchanged in this test-only correction. Exact-head USB and XY-C1 validation are pending on the new commit.

---

## 2026-12-07 16:52 CST (UTC+8) — Use POSIX-shell-compatible descriptors for Aria directory pins

- Exact USB run #47774773057 on bd3dea2 failed the new Aria directory test. The previous correction still used multi-digit redirection descriptors (20–23); dash parses these as a command token and fails before the guarded redirection can return. fd 10 is also reserved for script input.
- Rework the pinning helpers to use one-digit fds 6 (temporary volume root), 7 (config) and 9 (downloads), preserving fd 8 as the already-pinned service root. Remove the temporary cwd descriptor and restore cwd through the fd-8 path, so no fd 10+ syntax is needed. Update the rename-and-replacement tests to assert fd 7/fd 9.
- A standalone dash smoke check confirms `exec 6<.`, `exec 7<.` and `exec 9<.` work. Full fixture and exact-head CI remain pending; no firmware build or router L4 claim.

---

## 2026-12-07 16:37 CST (UTC+8) — Correct Aria directory descriptor call sites

- The first exact-head Aria directory regression exposed two issues: fd 10 is reserved by dash while executing a script, so pins moved to fds 20–23; the initial replacement then left the helper's call sites passing old descriptor values (9/10/11). Correct the config, volume-parent and downloads arguments to 21/20/22 respectively. Add direct failure messages at the root/directory pin boundary.
- The separate safe-remove checker contract has already been corrected on b4cfc2d to require the symlinkat descriptor-relative path plus the single legacy symlink fallback and normalized errno. The USB storage rerun on this corrected tree is the authoritative result; the earlier Aria FAILs are tied to 84c1049/b4cfc2d only.

---

## 2026-12-07 16:29 CST (UTC+8) — Avoid reserved shell script descriptor numbers in Aria pins

- The first Aria directory-pin run (#47774128970 and repeat #47774237306) stopped in the new regression before later storage checks. Root cause: POSIX `/bin/sh` on the CI host (dash) reserves fd 10 for reading the executing script; assigning fd 10 from the launcher conflicts with that internal descriptor. The same reservation is relevant to BusyBox ash portability.
- Move the temporary cwd, volume, config and downloads descriptors to fd 23, 20, 21 and 22 respectively; retain the established C-published root on fd 8. Update the rename/replacement regression and source assertions. Exact-head syntax, storage, ash and firmware Actions must validate this corrected numbering; no hardware/L3 claim.

---

## 2026-12-07 16:17 CST (UTC+8) — Align media-link errno checker with descriptor-relative creation

- Exact USB storage run #47773861998 on `425a028fa9f17c96fb44d44124bb7d76dffd158b` passed all host regressions and the full storage caller-graph checker, then failed at `check_storage_safe_remove.py`. Its assertion still required two pathname `symlink()` calls even though `create_mp_link_impl()` now uses `symlinkat()` for the pinned-parent path and retains one pathname fallback for the legacy wrapper.
- Replace the obsolete count with explicit assertions for both call forms, the errno reset and normalized errno propagation. This checks both production branches without weakening descriptor-relative creation or the compatibility API. Exact-head validation remains pending on the checker-fix descendant.

---

## 2026-12-07 16:02 CST (UTC+8) — Pin Aria config and download directories

- Aria already pinned the C-published `/mnt/aria` root on fd 8, but then returned to pathname-based `config` and `Downloads` children. A removable-volume writer could replace those leaf names after validation and redirect privileged file/permission operations.
- Open and retain the volume-root descriptor, verify its `aria` child is the exact fd-8 inode, then independently pin the config directory on fd 9 and the selected sibling-Downloads or in-root fallback directory on fd 10. Require canonical path, post-open inode identity and same-device checks; reject symlinked Downloads/config directories. Legacy selection of an existing sibling `Downloads` folder and fallback creation under `/mnt/aria/downloads` is preserved.
- Extended `storage_path_symlink.sh` with rename-and-replacement-symlink regressions for both descriptors, fallback provisioning and a pre-existing config symlink. Exact-head USB storage and XY-C1 Actions are pending; no local firmware/toolchain or router is available, so L3/L4 are NOT VERIFIED.

---

## 2026-12-07 15:45 CST (UTC+8) — Normalize storage-safe-remove descriptor contract

- USB storage exact-head run #47773293788 on `b4be97c9a6504c3a9a23e1a13832f830db41b826` passed the complete storage caller-graph checker but failed the final `check_storage_safe_remove.py` guard. The production `create_mp_link_impl()` correctly opens `/media` with `O_NOFOLLOW`; only the checker expected all arguments on one physical line.
- Normalize whitespace for that single descriptor-open expression. This preserves the no-follow, directory-only and read-only assertions and does not modify firmware source or weaken coverage. The exact-head rerun and dependent checks are pending on THIS COMMIT.

---

## 2026-12-07 15:34 CST (UTC+8) — Normalize removable-media root source contract

- Exact main push USB storage workflow #47771145292 failed in the whole-caller-graph checker after all preceding storage, Aria, Transmission, Optware, MTD and hotplug regressions passed. The failing assertion compared a multi-line `open("/media", ...)` call as a contiguous literal; the production call was correct and only differed by line wrapping.
- Normalize whitespace in the existing `media_inventory` body contract before matching the descriptor-relative `/media` open. Verified the normalized assertion against the exact `services_stor.c` body at parent `f4716318cf1ffca01aba91010adc934279dd8e7c`; no product source or regression was changed.
- Process lifecycle inventory #47771145294 PASS on the same parent SHA. The corrected USB storage workflow and all relevant exact-head checks are pending on THIS COMMIT; no L3/L4 claim.

---

## 2026-12-07 — Align Transmission startup-status fixtures with managed media root

- The exact-head USB storage workflow on `bc5dabb` reached all Aria process-identity tests and the Aria symlink test successfully, then failed when the existing Transmission startup-status fixture injected a plain temporary directory. Production now correctly requires the C-managed `/media/<single-volume>/transmission` symlink, so the old fixture no longer represented the supported layout.
- Updated the lifecycle harness to create a managed removable-media symlink for every Transmission fixture, render its test media root explicitly, and compare injected mkdir/chmod/chown failures by canonical path so `/proc/self/fd/8/.` is tested against the same inode path. No production guard was weakened.
- Exact source/test validation is pending on the follow-up SHA; the failure on `bc5dabb` is a test-fixture mismatch, not a passing runtime result.

---

## 2026-12-07 — Validate and pin Transmission's managed removable-media link

- Resolved the integration contradiction: the C publisher intentionally creates `/mnt/transmission -> /media/<volume>/transmission`, while the service guard previously rejected every symlink and therefore refused its own managed link.
- The new guard accepts only an absolute target matching `/media/<single-volume>/transmission` (or the test-supplied media root), rejects a symlinked/missing volume parent and non-canonical target paths, then opens the resolved directory as fd 8 and changes all subsequent `DIR_LINK` paths to `/proc/self/fd/8/.`.
- The shell regression verifies managed-link acceptance, pinning across a directory rename/replacement symlink, and rejection of arbitrary, dangling, direct-directory and symlink-parent cases. The storage workflow now runs this regression on push/PR, and the source checker asserts the new contract.
- This slice does not yet pin Transmission's child directories or make its recursive ownership traversal descriptor-safe; Aria caller pinning remains pending. Exact-head Actions have not yet been observed for this commit.

---

## 2026-12-07 — Pin removable-media target selection during compatibility-link publication

- Replaced privileged media-link target lookup/creation by pathname `lstat()` and `mkdir_if_none()` with `/media` and mount-relative `openat(O_NOFOLLOW)` descriptors. The target leaf is opened or conditionally created relative to the pinned mount, and different-device children are rejected.
- Retain the target descriptor until after compatibility-link creation; compare `fstat()` against `fstatat(AT_SYMLINK_NOFOLLOW)` so a leaf replaced during publication causes the link to be rolled back and the operation to fail.
- Preserved `force_first_valid`: non-forced calls never create missing media folders. Added a C regression for this behavior and for a renamed target whose visible name is replaced by an outside symlink; work through the open descriptor still reaches only the original inode.
- Updated the host source checker and storage workflow contract. The first exact-head run exposed a test-cleanup defect (`unlink()` was called on the marker directory); the regression now removes it with `rmdir()`. A handoff heading regression was also corrected so the AI docs validator again finds `## Active task`. No local firmware checkout/compiler is available; exact-head host and XY-C1 Actions are the authoritative validation. Residual: the persistent compatibility link is still pathname-based after the publisher exits, so Aria/Transmission caller lifetime pinning and safe privileged file operations remain the next task.

---

## 2026-12-07 — Extend PID 1 signal reset to USB printer daemon forks

- Further caller inspection found `services_usb.c::start_usb_printer_daemon()` also forks directly from PID 1's deferred USB-printer startup path and immediately execs u2ec/lpd/p910nd. Like the Optware workers, that child inherited PID 1's blocked signal mask, so shutdown signals could remain pending in the daemon.
- Added the shared `rc_child_signal_reset_status()` call before `execv()`. If reset fails, the child reports the errno through the existing close-on-exec pipe and exits; the parent follows its existing failed-exec reaping/rollback path.
- Extended the USB storage source contract to require the reset before exec and the shared policy include. The fork regression still covers inherited blocked mask and custom SIGTERM disposition; its local GNU89 compile/run passed. Exact storage/XY actions for the combined source tree are required.

---

## 2026-12-07 — Restore Samba child-wait include contract after signal-helper integration

- Exact Samba run #47765956443 on `419fc8c6d13b4f13859f85c8558c10e74564f57a` failed only at `check_samba_child_wait.py`, which requires the adjacent `rc_io_retry_policy.h` and `samba_child_wait_policy.h` includes.
- The new signal helper include had been inserted between them and the child-wait include accidentally lost its closing quote. Corrected the quote and placed `rc_child_signal_reset_policy.h` before the adjacent pair, restoring the exact checker contract.
- The standalone fork signal-reset regression passed locally with GNU89, `-Wall -Wextra -Werror`. On 419fc8c, AI handoff, storage workflow syntax and workflow-size guard passed; USB storage and XY-C1 were still running at the previous poll and need an exact-head check after this correction.

---

## 2026-12-07 — Align all Optware reader contracts with shared classifier

- On exact SHA `8d464a8878076f9614c12e266d5647e53e9de46c`, USB-storage run #47763475949 passed Optware lifecycle step 18 and shared RWFS decoder step 32, but failed the full caller graph/source-contract step 58.
- The stale source contracts required literal EAGAIN (and RUNNING for USB) inside each result-reader function. The implementation centralizes EAGAIN/EWOULDBLOCK classification in `storage_optware_start_read_error_result()`; each reader calls this helper and handles UNKNOWN without clearing the worker channel. Updated the USB reader contract and both duplicated RWFS contracts to verify the shared helper instead.
- Exact 8d XY host checks passed, but Build/TRX/artifact were skipped because that commit contained only tests/docs. A subsequent firmware-source commit must trigger full XY-C1 L3 validation.

---

## 2026-12-07 — Align RWFS policy regression with UNKNOWN Optware result state

- Exact Actions for `44ad7529e05572aea11bb1cbca96eeaf20582a49` exposed a stale assertion in `trunk/user/rc/src/tests/storage_rwfs_mount_policy.c::test_worker_result_decoder()`: it still expected a negative byte count to decode as RUNNING. Both USB storage run #47763136846 (step 32) and XY-C1 run #47763137397 (step 19) stopped on that same assertion before completing their remaining checks.
- Corrected the shared RWFS policy regression to expect `STORAGE_OPTWARE_START_CHILD_UNKNOWN`, matching the new decoder semantics and the new dedicated EAGAIN/EWOULDBLOCK/EINTR/EIO/EBADF regression.
- The 44ad exact-head AI handoff #47763137537, storage workflow syntax #47763137084, and workflow file-size guard #47763136976 passed. The test correction is committed separately; re-run storage and XY-C1 on its exact SHA before claiming source validation.

---

## 2026-12-07 — Preserve USB and MTD Optware worker ownership on result-pipe errors

- Caller-backed review found both USB-storage and MTD/RWFS asynchronous Optware result readers converted non-`EAGAIN` pipe read errors (including bounded EINTR exhaustion) into `bytes_read = 0`, then closed the result descriptor; the RWFS reader also discarded the child PID. A later deferred pass could mistake an unknown live worker for a completed failure and lose the one-worker guard.
- Added an explicit UNKNOWN result state: EAGAIN/EWOULDBLOCK remains RUNNING, unexpected errors preserve errno and the same result channel, and RWFS keeps its child identity. Both callers defer and retry the existing channel before replacement startup. Terminal results still close and clear the channel normally.
- Added GNU89 policy cases for EAGAIN, EWOULDBLOCK, EINTR, EIO, EBADF and negative decode. Extended the exact-source storage-hotplug workflow contracts for both production readers and deferred caller gates.
- Parent main: `15a6f712ed323f3df3944c7ae897c02d3e285602` (documentation-only descendant of production SHA `cab29d67...`; the latter's exact XY-C1 Build/TRX/artifact run #47760686414 is PASS). Exact-head storage-hotplug, AI handoff and XY-C1 Actions must validate this source slice. No local compile or router result is claimed.

---

## 2026-12-07 — Pin Samba ACL reads to the selected removable volume

- Caller review found `get_permission()` was the remaining pathname-based ACL reader while the surrounding libdisk mutation path already pinned the mounted directory descriptor. A mountpoint replacement between path resolution and ACL open could therefore make a share decision from another volume's metadata.
- Production commit `c872e40cf9d90cdaee90327fd3add5a9633d939e` now opens the volume directory once and reads `.__<account>_var.txt` with `read_regular_file_nofollow_at()`; missing metadata remains no explicit grant, while other read failures fail closed. The GNU89 regression demonstrates the old pathname following a replacement symlink while the pinned descriptor reads the original ACL.
- `fc9891a9` corrected C regression escapes; `914f7d7` synchronized the reader-count source contract. Production commit `cab29d67a40b4da6798d97be7491cc92e0831bae` then added an exact shared protocol allowlist and validates `cifs`/`ftp`/`dms` before any mount or ACL lookup.
- Exact-head libdisk workflow #47760686229 passed the sanitizer regression, disk I/O reader regression and API/source cleanup contract. Exact-head AI handoff #47760686218 and the 802.1x, MiniUPnP, Process, NVRAM and HTTPD checks also passed on `cab29d6...`.
- Exact-head XY-C1 run #47760686414 remains pending at Build XY-C1 (step 44); detector step 43 passed, TRX verification and artifact upload are pending. No firmware L3 is claimed for this SHA. No local build or physical-router L4 is claimed.

---

## 2026-12-07 — Validate Samba permission protocol before ACL lookup

- A review of the new descriptor-pinned `get_permission()` path found that it only rejected a null protocol. Unsupported non-null selectors were not rejected at entry: when the account ACL file was absent, the function returned the normal "no explicit grant" result before inspecting the selector; when the file existed, it failed later in protocol-specific parsing. The same invalid API request therefore had different outcomes depending on removable-volume contents.
- Added one shared exact allowlist for `cifs`, `ftp` and `dms`, used by both `get_permission()` and `set_permission()`. Read requests now reject null, empty, differently-cased and unsupported selectors with `errno = EINVAL` before opening the mount directory or reading ACL data.
- Added GNU89 policy regression coverage for all accepted and rejected protocol values, and extended the libdisk source checker to enforce early validation, EINVAL and common read/write allowlist use. Existing `libdisk-share-stability.yml` path filters and sanitizer C test command already cover all modified source, header, test and checker files.
- Parent main: `914f7d7375b3a07c13da5e7132bb2609f4cc97b2`. Exact-head libdisk Actions must pass; no local compile or router result is claimed.

---

## 2026-12-07 — Treat absent optional WLAN bridge ports as detached

- Caller-backed review found an inconsistency in `net_wifi.c`: WDS startup cleanup unconditionally asks `br_add_del_if(..., is_add=0)` to detach WDS0–WDS3. The bridge helper returns `-ENODEV` when the requested netdevice no longer exists, but `wireless_bridge_membership_record()` treated every nonzero status as startup failure. These VIFs are optional; a vanished VIF cannot still be a member of the LAN bridge. The guest-isolation cleanup path already normalizes this exact `-ENODEV` case.
- Added `wireless_radio_bridge_membership_status()` at the shared wireless bridge-membership call site. It treats `-ENODEV` as success only for detach; attaching an absent interface and all other errors remain fail-closed. This prevents ordinary radio-off / non-WDS startup cleanup from failing solely because an optional WDS interface is absent.
- Added GNU89 regression coverage for successful detach, absent detach, absent attach, EIO and EACCES. Updated the wireless Actions inline source contract. No local compiler or router result is claimed.
- Parent main: `560ca49201476c0797db9362143d5c213ce69a94`. Exact-head `wireless-radio-state.yml` Actions must pass.

---

## 2026-12-07 — Verify the bounded MTD extraction checker correction

- Production source SHA `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` passed exact-head MTD storage workflow #47757528905. Its exact-parent USB storage workflow #47757528884 failed only because `check_storage_safe_remove.py` still asserted the old unbounded tar command; the shell/runtime MTD checks had passed before that stale assertion.
- Atomic checker correction commit `95b0e01dcd3b998134de303c83b947547e37002a` updated `scripts/check_storage_safe_remove.py` and this log in one tree. Exact-head USB storage workflow #47758041721 passed all 59 regression/check steps on `95b0e01...`.
- Exact-head XY-C1 workflow #47758041745 on `95b0e01...` completed successfully as a host-only validation; the firmware detector skipped Build/TRX/artifact because the commit changed only a source checker and documentation. This is not L3 firmware evidence.
- Exact production-SHA XY-C1 workflow #47757528877 on `99e0576...` remains pending at Build XY-C1 (step 44); firmware detector passed, TRX verification and artifact upload are pending. Require all three on this exact SHA for L3.
- Other exact-head #95b0 checks passed: 802.1x, MiniUPnP select/UDP/NFQUEUE, AI handoff documentation and HTTPD security. No local compile or physical-router L4 result is claimed.

---

## 2026-12-07 — Align the MTD extraction contract with bounded tar execution

- The production change on parent `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` correctly runs boot-time `tar xf` under the same 8 MiB `RLIMIT_FSIZE` as decompression and HTTP restore, closing the sparse/oversized archive-member gap.
- Exact-parent USB storage workflow #47757528884 passed the shell-level MTD load/fill regression but then failed in `scripts/check_storage_safe_remove.py:2066`: its static contract still required the old unbounded `if ! tar xf` command. This was a stale checker expectation, not a production regression.
- Updated the source contract to require the production `ulimit -f "$load_max_blocks" && tar xf ...` subshell and to verify that this bounded extraction precedes startup-script validation and publication. The runtime regression already asserts that tar inherits the 16,384-block limit and that an oversized member cannot replace the previous storage tree.
- This follow-up changes the host-side source checker only; parent main was `99e0576f3c0ab29d5ab9d00a08d4072d807d57df`. Exact-head USB storage and XY-C1 Actions must validate the correction. No local shell run or target-router result is claimed.

---

## 2026-12-07 — Bound individual files during MTD boot archive extraction

- A caller-backed comparison found an asymmetry in `mtd_storage.sh`: HTTP restore already ran `tar xf` under an 8 MiB `RLIMIT_FSIZE`, because a compact tar header can declare a sparse/oversized member even when the decompressed archive itself is small. MTD boot load limited `bzcat` output to 8 MiB but invoked `tar xf` without a per-file limit, so a small/corrupt flash archive could still cause a very large staged file to be created on the RAM-backed filesystem before the storage tree was validated and published.
- Wrapped MTD boot extraction in the same `ulimit -f "$load_max_blocks"` (16,384 512-byte blocks) used for decompression. Extraction failure cleans the private staging directory and leaves the previous live storage tree, hash checkpoint and save lock intact.
- Extended `mtd_storage_load_transaction.sh` with a fake tar member that creates a required `start_script.sh` plus an 8 MiB + 1 byte regular file. The test asserts tar inherits the 16,384-block limit and that oversized extraction fails without replacing the old storage tree. Updated `check_mtd_storage_save.py` to pin both source and regression contract. Existing MTD workflow path filters already include all four changed files.
- Parent main: `f5c6829a2aca991b01d21e4511682cf6aa85e98f`. Exact-head MTD workflow and XY-C1 firmware Actions must verify this slice; no local shell test or target-router result is claimed.

---

## 2026-12-07 — Preserve lifecycle notification errno after snapshot release

- A caller-backed review found that `service_lifecycle_notify()` returned failure results from its preflight/signal transaction, then released captured process snapshots without saving errno. The stop wrapper already preserved errno across the same release path, but the notification wrapper did not. A release callback or allocator cleanup could therefore replace the intended `EAGAIN` (new process identity) or validation errno before callers inspected it.
- Snapshot errno immediately after `service_lifecycle_notify_targets()`, release all targets, and restore errno for every non-`STOPPED` result. Added a fault-injected snapshot-release callback that deliberately sets `errno = EBUSY`; regressions require `EAGAIN` for a changed inventory and `EACCES` for an UNKNOWN identity validation to survive cleanup. Extended the Process integration checker to pin save/release/restore ordering.
- Parent main: `0564404361fe7be3f7bd892ff548c586164acbd4`. Exact-head Process lifecycle regression, integration contract and XY-C1 verification required. No local compiler or router test is claimed.

---

## 2026-12-07 — Reject unrelated directory symlinks during home-link restoration

- A caller-backed review found that `restore_home_dir()` first used stat-based `check_if_dir_exist_status()`. Because `stat()` follows symlinks, an unrelated `/home/admin` symlink whose target was a directory was treated as an ordinary existing directory; the later exact-`/home/root` managed-link check never ran, and cleanup incorrectly reported success.
- Replaced that preflight with a single `lstat()` classification: preserve a real directory or the exact managed symlink, reject an unrelated symlink/file without modifying it, and create the managed symlink only when `lstat()` confirms ENOENT. Removing the unlink-after-absence step also avoids deleting a new entry that races into the path after the inspection.
- Added C policy regressions for unrelated symlinks to directories, managed links, real directories, missing paths, readlink failures, non-directory nodes and symlink creation errors. Updated both the Python source checker and the workflow's inline source contract.
- Parent main SHA: `a96bbabf56dd0aeecce28eb82af2cd1906d16244`. Exact-head storage-hotplug and XY-C1 Actions must verify this atomic source/test/checker slice. No local compile, firmware result or physical-router L4 is claimed.

---

## 2026-12-07 — Restore the mandatory handoff checkpoint contract

- The exact-head AI handoff validator for source commit `4f859e7a7cac5e58f565052cbadfe0cc85337882` found one documentation contract omission: the handoff described checkpoint work but did not include the required explicit sentence, "The checkpoint is mandatory; a document edit is conditional." The source/test slice was not implicated.
- Added the exact rule to `SESSION_HANDOFF.md`. AliDDNS API transport regression #47751658241 passed on `4f859e7...`; Process inventory/lifecycle #47751658265 was still running its keeper regression, and XY-C1 #47751658180 was building at the last poll.
- This is a documentation-contract repair; no production source changes, local tests or hardware L4 are claimed.

---

## 2026-12-07 — Preserve trailing empty argv in AliDDNS keeper identity

- A source-backed edge case showed that converting procfs NUL separators to LF and storing the result in shell command substitution loses every trailing LF. A process with argv `sh, scriptfilepath, keep, ""` therefore collapsed to the same shell string as the valid keeper `sh, scriptfilepath, keep` and could be misidentified during status/stop.
- Map NUL to a non-whitespace SOH separator instead, reject literal SOH in raw argv so the delimiter remains unambiguous, require a non-empty cmdline to retain its final NUL, and match the exact final `scriptfilepath` + `keep` arguments. Empty cmdline remains a definite non-match because it is normal for kernel threads. Update the PID-reuse test shim for NUL→SOH and add regressions for trailing-empty argv and empty cmdline while preserving PID 101 as the sole keeper.
- Parent main: `0be704de7840081b42c9a8dee3015fa386282955`. Exact AliDDNS transport/lifecycle, Process and XY-C1 Actions will verify this slice. No local target-router result is claimed.

---

## Procfs cmdline read semantics

- Do not gate `/proc/PID/cmdline` on `test -s`: procfs reports zero stat size even when data is readable. All process identity code must classify from actual bytes.

## 2026-12-07 — Make lifecycle CHANGED and TIMEOUT errno deterministic

- Source review found three result paths in `service_lifecycle_policy.h` could return a failure status with errno unset or stale: a new PID during preflight, a new/replaced identity while waiting after TERM, and a stop wait that reached its deadline.
- Both changed-inventory exits now return `EAGAIN`; exhausted waits return `ETIMEDOUT`. The public `service_lifecycle_stop()` wrapper snapshots errno and restores it after releasing captured targets, so allocator cleanup cannot hide the intended failure cause.
- Added injected regressions for a PID appearing during preflight, start-time identity changing after TERM, and non-forced timeout; each seeds `EINTR` and asserts the deterministic errno. Process integration source contracts pin both internal errno assignments and wrapper cleanup ordering.
- Parent main: `0a56ebbf47b6eef7a6993e72fba455d8432a8708`. Exact-head Process/AI/XY-C1 checks pending. No local compile or hardware L4 is claimed.

---

## 2026-12-07 — Align service-stop checkers with first-errno aggregation and rotate the log

- Exact parent SHA: `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`. The aggregate service-stop errno change is present in `services.c`; its first-head CI exposed stale source-contract expectations in networkmap, detect_link, detect_internet, GPIO/SkipDBv2, ZeroTier, VPN server, AliyunDrive, optional-app DNS Forwarder, HTTPD, and storage-hotplug checkers. Their assertions now expect the additional `&stop_errno` argument and require that the first errno is restored before return. Failed checker steps did not report a production C compiler/runtime failure.
- The AI handoff workflow required rotating at 120 root entries. Archived the oldest 100 complete records in chronological order to `docs/dev-log/2026/12/part-064.md`; retained the newest 20 root records plus this checkpoint. The archive index records its exact Git blob SHA and byte count.
- Exact-head retesting is pending for the new source/documentation SHA. No local compile or physical-router L4 is claimed.

## 2026-12-07 — Preserve the first errno across service-stop aggregation

- Firmware preparation explicitly clears errno, calls `stop_services(0)`, then captures errno as the first service-stop failure. However, `record_service_stop_status()` only preserved the first status code: later stop calls and its own `logmessage()` could overwrite the original errno. Thus the firmware abort log could pair the first failure status with a later operation's errno.
- Added a first-errno accumulator to `record_service_stop_status()` and all `stop_services()` / `stop_services_lan_wan()` call sites. `stop_misc()` now snapshots errno from its initial grouped stop before running its optional SkipDBv2 stop. Missing errno on a failed stop is normalized to EIO. The Process workflow integration checker pins first-failure capture, subsequent log/stop restoration, and public return ordering.
- Parent main: `0d89221b6c1dbed5faa98bbb4c70bf8ad42dba01`. Exact-head Process/AI/XY-C1 checks pending; no local compiler or hardware L4 is claimed.

---

## 2026-12-07 — AliDDNS exact keeper argv and same-PID execve verification

- Re-read current main at `40a73d556c5dcc846d64587b10303583b353e063` and kept the protected backup branch unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Audited the AliDDNS keeper matcher and its regression/checker state: {"bytewise":false,"finalRead":false,"finalCompare":false,"trailingEmptyTest":false,"malformedTest":false,"execveTest":false,"checkerFinal":false,"checkerExecve":false}.
- Exact-head CI: XY-C1 Firmware Validation #47748397325: in_progress/pending; AI handoff documentation contract #47748397382: completed/success; Process lifecycle inventory - 40a73d556c5dcc846d64587b10303583b353e063 #47748397315: completed/success.
- Hardware L4 is not verified; no local shell/build or physical-router test is claimed.

---

## 2026-12-07 — Preserve primary errno through service-stop diagnostics

- A caller-backed review found that `kill_services()` retained the stop result but then performed a second procfs inventory scan for logging. That diagnostic scan and snapshot release could overwrite the errno from the actual stop transaction, so callers such as FTP stop could report the wrong cause. `kill_services_with_pidfiles()` likewise logged and freed target snapshots before returning without restoring the stop errno.
- Both wrappers now snapshot errno immediately after the lifecycle stop operation and restore it after all diagnostics and cleanup. Added the Process workflow source regression to pin call → errno snapshot → diagnostic/log/release → errno restore → return ordering. Exact-head Process/AI/XY-C1 checks pending for the production source SHA.
- Parent main: `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`. No local C build or physical-router L4 is claimed.

---

## 2026-12-07 — Fix process identity source-checker function boundary

- On exact SHA `676158f07f64c09472e335691104244f6ae8586e`, the GNU89/ASan/UBSan production scanner compiled and its full injected regression executable passed, including both new empty-cmdline/empty-argv UNKNOWN cases. The Process inventory workflow and AI handoff contract also passed.
- The broader Process lifecycle regression then failed in its Python source contract before later dependent checks: a newly added substring boundary searched for the two literal characters `\\n` instead of a newline, raising `ValueError: substring not found`. The production code and C runtime test were not the failure.
- Reuse the source-checker's existing brace/function-boundary approach to isolate `proc_read_identity`; keep both exact guard and test-name assertions. Parent main: `676158f07f64c09472e335691104244f6ae8586e`. Re-run the exact-head Process regression, Process inventory, AI contract and XY-C1. No local test or firmware result is claimed.

---

## 2026-12-07 — Keep incomplete shared process argv metadata UNKNOWN

- A source-backed review of `process_inventory.c` found that an empty `/proc/PID/cmdline` (including an empty first argv record) could still be classified RUNNING through an exact, short `comm` match. Empty cmdline is also exposed by kernel threads, and `comm` alone cannot establish a userspace service identity.
- Treat matching-comm empty cmdline and empty argv[0] as UNKNOWN/EPROTO before snapshot publication. Empty metadata with a nonmatching comm remains ABSENT. Add separate injected C regressions for both ambiguous cases and pin the production guards/test names in the Process workflow.
- Parent main: `a832177c57532bed2a44c047866f58573b944dbb`; production source/test/checker/docs are in THIS COMMIT. Exact-head Process/AI/XY-C1 checks are pending after push. No local compile, firmware build, artifact or hardware result is claimed.

---

## 2026-12-07 — Correct literal NUL escapes in Shadowsocks cmdline completeness guard

- Exact SHA `3c8c67b9b8a855c3268b2484f336a6ca39db0132` passed shell syntax and earlier lifecycle regressions, then failed the all-NUL test: the fixture used two-backslash text and the source `tr` command likewise contained doubled backslashes. The guard therefore did not observe actual NUL bytes.
- Replaced generated literals with single-backslash POSIX escapes: `tr '\000' '\n'` and `printf '\000\000'`. Extended `check_shadowsocks_lifecycle.py` to assert this exact conversion contract as well as nonempty cmdline/argv[0] and UNKNOWN regression markers.
- Parent main: `3c8c67b9b8a855c3268b2484f336a6ca39db0132`. Exact-head lifecycle, AI docs, inventory and XY-C1 checks are required; no local or hardware test is claimed.

---

## 2026-12-07 — Keep empty Shadowsocks procfs argv metadata UNKNOWN

- A process-lifecycle inventory review found `ss_cmdline_has_no_embedded_newline()` in `trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh` only checked file existence/readability and embedded LF. Its callers then convert NUL to LF and use command substitution. An empty cmdline or all-NUL cmdline therefore produces an empty parsed string and is returned as a definite non-match, even when `/proc/PID/exe` already matches the installed daemon. This can incorrectly turn an executable-backed candidate into ABSENT.
- Tightened the shared preflight for both monitor-script and named-role argv matching: cmdline must be non-empty, and the first argv record must contain at least one byte before NUL conversion. Empty and all-NUL fixtures are expected to remain UNKNOWN (2); normal exact/nonmatching argv semantics are unchanged. Added a source-checker assertion and two bounded regression cases.
- Parent main: `74331e5ae2cb4652ad4486fd48d739e2e0ac6a2d`. Exact-head Shadowsocks lifecycle/AI/inventory/XY-C1 checks are required. The preceding ZeroTier exact-head lifecycle, AI and process-inventory Actions pass; XY-C1 Build was still in progress at handoff update. No local/hardware test claimed.

---

## 2026-12-07 — Retarget ZeroTier execve race injection to exact-byte argv snapshots

- Exact SHA `71842acccd2dbe6c154c5968a026f76ee4b5151b` proved the new bytewise matcher rejects both embedded-newline spoofing and an extra trailing empty argv. The lifecycle suite then failed at the later post-snapshot execve race because its old fixture intercepted `sed()`/`tr()`; the production path no longer calls those text-parser commands, so no mutation was injected.
- Moved the host-only race injection into the test hexdump adapter at the fourth procfs cmdline file observation, after the second matcher’s first snapshot. This preserves three adversarial paths: argv+image replacement, argv-only replacement, and executable-only replacement with unchanged argv; the last must still reach the final executable inode check.
- Also retained the old UNKNOWN semantics for empty cmdline and added an all-NUL cmdline test. Empty data returns UNKNOWN before hexdump; an all-zero byte dump returns UNKNOWN instead of false ABSENT. Parent main: `71842ac...`; exact-head lifecycle/AI/inventory/XY retesting required.

---

## 2026-12-07 — Preserve every ZeroTier argv slot during process identity checks

- The existing ZeroTier matcher first counted literal newlines, then converted NUL separators to newlines and extracted argv[0]/argv[1] through command substitution. A third empty argument (`$PROG\0$config_path\0\0`) becomes a converted trailing blank line that command substitution strips, so the current matcher can accept an extra argument even though the daemon is launched with exactly two.
- Replaced the initial and final procfs command-line observations with exact bytewise hexdump comparisons using BusyBox `CONFIG_HEXDUMP=y`; this preserves embedded LF and trailing NUL slots and rejects any extra argument without relying on text splitting. Added a host hexdump adapter and a dedicated trailing-empty-argv regression. The existing PID/start_time and executable identity brackets remain intact.
- Parent main: `5e54be9c130747c9cc52e8e55f7a460e03eba595`. Exact-head ZeroTier lifecycle, AI docs, process inventory and XY-C1 verification are required; no local shell or hardware test is claimed.

---

## 2026-12-07 — Repair AdGuardHome argv test fixtures and preserve roadmap dashboard contract

- Exact SHA `3392a3e591ffe01ca667721b8949826d312b9b85` host jobs found two test fixture errors: a broad `od()` replacement had changed two `chmod()` test stubs to `chmhexdump()`, and the standalone identity fixture stored the full binary path in argv[0] although the production launcher executes the `AdGuardHome` basename. Restore the chmod stubs and use the real argv[0] value in all identity fixture resets.
- AI handoff validation also requires both the `## Whole-repository module status` dashboard and the `AUDITING` marker. Preserve that status marker in the AdGuardHome row rather than replacing it with a non-dashboard status label.
- Parent main SHA: `3392a3e...`. Exact-head config-security, process-identity, AI handoff and XY-C1 checks remain required. No local or hardware tests are claimed.

---

## 2026-12-07 — Use target-available hexdump for exact AdGuardHome argv identity

- Exact-head AdGuardHome checks on parent `407a55cec225193bfa74810bd4a13aefe8415220` exposed two defects in the NUL-boundary implementation: `CONFIG_OD` is disabled on the target board, and doubled `\\000` escapes made the expected argv contain literal backslash text instead of NUL bytes. Config-security #47743219607 and process identity #47743219509 failed because valid managed processes were rejected; AI docs #47743219603 failed its mandatory atomic-commit phrase check.
- Switched production encoding to the already-enabled BusyBox `hexdump -v -e '1/1 "%02x"'`, which emits every byte including NUL and embedded newlines without newline-based tokenization. Restored single-backslash `printf` octal escapes; corrected the newline-in-argv fixture; adapted host tests to emulate the target applet and assert `CONFIG_HEXDUMP=y` with `CONFIG_OD` disabled. The process-identity workflow now also watches the BusyBox board config.
- Exact-head config-security, process-identity, AI handoff and XY-C1 runs for this correction are required. XY-C1 #47743219586 on `407a55c` was still running when the repair was prepared. No local or hardware test is claimed.

---

## 2026-12-06 — Preserve exact NUL boundaries in AdGuardHome argv identity

- The existing procfs validator mapped NUL delimiters to newlines before parsing. A single argv value containing embedded newlines could therefore be interpreted as several separate flags/values, despite the new trailing-empty-argv sentinel.
- Replaced text splitting with hex encoding of the raw `/proc/PID/cmdline` bytes and exact comparison against the expected NUL-delimited `AdGuardHome -c CONFIG -w WORKDIR -v` tuple. Read errors still map to UNKNOWN; mismatch remains a confirmed identity rejection.
- Added a regression whose one argument embeds the entire apparent flag sequence with newlines; it must not be accepted. Updated the source checker to pin bytewise comparison.
- Parent main SHA: `3b41632fcbde7470b6108b18ed7549ea9884bd11`. Config/AI and source XY-C1 evidence for the previous hardening is recorded in SESSION_HANDOFF; this new byte-boundary slice requires exact-head CI. No local or hardware test was run.

---

## 2026-12-07 — Correct AdGuardHome source checker escaping and handoff contract

- After fixture cleanup on `cd2e3576bfaf2c1a098289b120570ff793c3be6c`, the full AdGuardHome shell regression passed. The Python source checker then failed because its new assertion expected two literal backslashes for the `tr` invocation although the production shell source correctly contains one.
- Simplified the assertion to pin the `adg_cmdline_args=$(tr ` prefix while retaining independent checks for the sentinel, captured status, error mapping and argv parser. AI docs also required the exact-case phrase `Before context exhaustion`; added it to SESSION_HANDOFF.md.
- Parent main SHA: `cd2e3576bfaf2c1a098289b120570ff793c3be6c`. Exact-head config/AI/XY-C1 reruns are required; Process inventory #47741648374 already passed. No local or hardware test was run.

---

## 2026-12-07 — Clean AdGuardHome procfs fixtures and restore roadmap size margin

- Exact SHA `56097e7a41c47b4c069c228f9c978e1153008773` passed shell syntax, the cmdline-read-error UNKNOWN case, trailing-empty-argv rejection, Process inventory and process identity. Config-security then failed at its later multi-PID assertion because three synthetic procfs PIDs remained visible after their isolated race/error tests.
- Added cleanup for PIDs 24700, 24701 and 24702 after each isolated assertion. AI docs found the roadmap at 131,196 bytes; condensed the AdGuardHome and PID-1 status rows while retaining current outcomes and reducing the file below its hard cap.
- Parent main SHA: `56097e7a41c47b4c069c228f9c978e1153008773`. Corrected config/AI exact-head reruns and same-source XY-C1 are required. No local or hardware test was run.

---

## 2026-12-07 — Preserve AdGuardHome cmdline read errors and empty argv

- The exact AdGuardHome host suite and process-identity suite passed after the previous fixture corrections; the same production source also completed XY-C1 Build/TRX/artifact on `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`.
- Tightened `adg_process_cmdline_matches()`: capture `tr` status instead of hiding it in a pipeline, keep a procfs read failure UNKNOWN while the PID directory exists, and preserve trailing empty argv records with a sentinel around command substitution. Added regressions for a failed `tr` read and an extra empty trailing argument; checker now pins both.
- Parent main SHA: `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`. Exact-head AdGuardHome config, Process inventory, AI and XY-C1 runs are required for this new slice; no local or hardware test was run.

---

## 2026-12-07 — Persist AdGuardHome argv-race fixture counter

- Config-security #47740511810 on `8c6323788326b60a6f797c612e47ad6996725f67` passed launcher syntax and all existing earlier regression groups, then failed because the new race shim incremented a shell variable inside the command substitution used by `stat`; the counter did not survive the subshell and the simulated argv replacement never happened.
- Replaced the counter with a temporary file updated by each stat invocation, and assert that exactly two executable samples occurred. The source logic was not changed by this correction.
- Parent main SHA: `9c7cfafa528734fea19d0727389bd2b6f04e6f1f`. Exact-head config-security and AI handoff Actions are triggered; the process-identity Actions on this parent were pending at last poll. No local or hardware test was run.

---

## 2026-12-07 — Import AdGuardHome argv validator into process identity harness

- Process-identity Actions #47740274636 on `1e6982530a17662bb8644cf871072a9a26216560` passed shell syntax but failed because the isolated test extracted `adg_process_identity()` without its new `adg_process_cmdline_matches()` dependency. The test now extracts that helper and statically asserts two invocations.
- Added a same-PID/same-start_time/same-executable-inode fixture that changes only procfs cmdline during the second executable stat; identity must reject the altered argv. This directly covers the race the production fix closes.
- Parent main SHA: `8c6323788326b60a6f797c612e47ad6996725f67`. Exact-head process-identity, config-security, AI handoff and XY-C1 validation is required; no local or hardware test was run.

---

## 2026-12-07 — Fix AdGuardHome argv-race fixture syntax

- Exact config-security run #47740274478 on `1e6982530a17662bb8644cf871072a9a26216560` passed shell syntax and the earlier config, DNS, firewall and lock regressions, then failed at test line 953 with `done` unexpected. The new execve fixture insertion had retained the existing process-case loop terminator and duplicated it.
- Removed the single stray `done` without changing production code. AI handoff #47740274547 and Process inventory #47740274479 passed on the same parent SHA; AdGuardHome process identity #47740274636 and XY-C1 #47740274452 were still pending at last poll.
- Parent main SHA: `1e6982530a17662bb8644cf871072a9a26216560`. Exact-head rerun of AdGuardHome config security is required; no local test or hardware test was run.

---

## 2026-12-07 — Revalidate AdGuardHome argv after same-inode execve

- AdGuardHome process identity already bracketed executable and argv inspection with PID start_time and rechecked the executable inode, but it did not re-read argv after that final executable observation. An `execve()` of the same executable can retain PID, start_time and inode while replacing the command-line tuple, allowing the first argv snapshot to become stale before a signal.
- Added `adg_process_cmdline_matches()` and require exact `-c/-w/-v` argv both before and after the final executable stat. Added a deterministic test that mutates only `/proc/PID/cmdline` during the second `stat -c '%N'` observation while retaining the same PID/start_time and executable target; the identity must then be rejected. The Python source checker pins both argv validations and their order.
- Also repaired the exact-source AI handoff validator failure from parent `39e156e11b775fb0d736b21f8351501f7527a382` by restoring the mandatory end-of-session checkpoint contract in `SESSION_HANDOFF.md`.
- Legacy PR #1 (17 commits, closed/unmerged) was audited: its CA staging and HMAC-stdin functionality are already represented by newer expanded current-main implementations; no stale commits were cherry-picked.
- Parent main SHA: `39e156e11b775fb0d736b21f8351501f7527a382`. No local shell test or hardware test was run; AdGuardHome, AI handoff and XY-C1 exact-head Actions are required.

---

## 2026-12-07 — Reject loopback addresses as ZeroTier Moon endpoints

- The Moon stable-endpoint validator already rejected unspecified `0/8`, multicast/reserved `224/4` and `240/4`, and host values with a zero final octet, but accepted the entire `127/8` loopback block. A Moon endpoint is published for remote peers; loopback addresses are not remotely routable and therefore cannot serve as a stable endpoint.
- Added an explicit first-octet `127` rejection and regressions for `127.0.0.1` and `127.255.255.254`, both chosen to avoid the existing final-octet-zero rejection. The Python source contract now requires the loopback guard and both test vectors.
- Parent main SHA: `859aeae2504589ecd872914542769cb08d8fd8fd`. Previous ZeroTier lifecycle run #47736900101 **PASS** on `74ba211b8511cbed766dd9cbcd87a70876182fb7`; the current change needs exact-head ZeroTier validation. No local shell test or physical-router test was run.
