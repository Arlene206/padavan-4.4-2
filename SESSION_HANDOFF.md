# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only.
- This checkpoint starts from main `1fbb3d2993b1ae8819760002b33cabd0773ccc73`, after the execvp stale-descriptor close fix and partial-write EINTR budget-reset regression. This slice closes the storage-publication durability gap by syncing the containing directory after rename/link and bounding directory-fsync EINTR retries.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, force-update, or delete it.
- PR #1 is historical, closed and unmerged. Do not resume it.
- For every logical multi-file change: create all blobs, create one complete tree, create one parented commit, then update `main` only with `force:false` and the exact expected SHA. Never create partial file commits or force-push.
- The Aria2 CI downloads the repository's published `mipsel-linux-uclibc` toolchain and link-checks the pinned helper. This is not a full firmware/TRX build or router execution; physical hardware and mounted-filesystem validation remain unavailable.

## Active task

### Aria2 descriptor-rooted storage I/O

The firmware package builds upstream Aria2 1.37.0 with `trunk/user/aria2/storage-path-confinement.patch`. Service descriptors fd7 and fd9 anchor config/session state and the download root.

Implemented and covered in the host workflow:

- Download paths: parent components are walked from fd9 with `openat(O_DIRECTORY|O_NOFOLLOW)`; missing parents are created with `mkdirat` (retrying `EINTR`); final leaves must be regular files and are opened without following symlinks. Absolute and traversal outputs are rejected. The `AbstractDiskWriter` download wrapper now delegates to the shared `PinnedPath::openFile()` walker, avoiding a second weaker traversal implementation. Its definition and both call sites are restricted to Linux, matching the platform guard on the shared helper namespace; non-Linux builds retain the upstream opener. The shared decoder also canonicalizes descriptor-root aliases such as `/proc/self/fd/7/.` and `/proc/self/fd/9/.` to an empty relative path for root metadata queries.
- Special files: managed opens are nonblocking before the regular-file check, so FIFOs are rejected without stalling the daemon.
- Sidecars and sessions: plain `.aria2` progress files, legacy session input, gzip session output, and gzip input lists use the descriptor-rooted fd7/fd9 open path. Stale `__temp` entries are removed via descriptor-relative unlink before atomic publication.
- DHT: managed cache paths skip path-based `File::mkdirs()`; the pinned stream opener creates missing parents beneath fd7. Unmanaged DHT paths retain their ordinary directory-creation behavior.
- Rename/removal: managed paths use `renameat`/`unlinkat` relative to pinned parent descriptors; cross-root managed rename fails closed.
- Managed File::utime opens the leaf through the fd7/fd9 descriptor walker, validates a regular singly-linked inode, and updates that same opened inode with futimens(fd). It no longer re-resolves the leaf pathname between validation and mutation. A deterministic host probe replaces the checked pathname with an external hardlink at the futimens boundary and verifies only the original opened inode receives the timestamp.
- On non-Android Linux, managed File metadata routes through File::fillStat to pinnedpath::statFile, which uses descriptor-rooted fstatat(AT_SYMLINK_NOFOLLOW). This covers exists(), exists(err), isFile(), isDir(), size(), mode() and getModifiedTime(); final symlink leaves are reported as symlinks, symlinked parent components fail closed, and multiply-linked regular leaves are rejected with EPERM. Android retains upstream stat64 metadata behavior because its a2_struct_stat is struct stat64; the helper accepts struct stat and is intentionally excluded there. The host probe pins method routing, symlink behavior and hardlink rejection under both fd7 and fd9. Descriptor-root aliases ending in `/.` are normalized to the pinned root for metadata queries; writable parent walks reject the root itself with EISDIR.
- Managed fd7/fd9 opens reject pre-existing multiply-linked regular-file leaves for read-only and writable access, and managed timestamp updates reject hardlinks. Writable truncation remains deferred until after descriptor-backed regular-file and st_nlink == 1 checks. Host regressions cover read/write/utime rejection, valid single-link writes, and fd9 download overwrite against an external hardlink sentinel.
- Transient helper descriptors use atomic `O_CLOEXEC` on `openat()` and `F_DUPFD_CLOEXEC` when duplicating fd7/fd9; the original service roots remain inherited intentionally. This closes the fork/exec window created by post-open `fcntl(F_SETFD)`. The host probe verifies `FD_CLOEXEC` on both returned file and parent-directory descriptors.

### Shared privileged storage-file publication

- `storage_file_ops_copy_fd()` now allows at most eight consecutive no-progress `EINTR` retries per read/write operation; successful progress resets that operation's retry budget, and exhaustion returns `EINTR` so atomic staging aborts safely.
- The storage-file host regression injects eight/nine read and write interruptions to prove both retry success and bounded failure. The exact-head `.github/workflows/storage-file-ops.yml` passes on `34b1fdd03a6e4e57baddff18ea2138fa3500d302`.
- Fault-injection syscall adapters are isolated behind `STORAGE_FILE_OPS_TEST_IO`, defined only by `storage_file_ops.c`; the generic CLI test retains ordinary libc I/O and does not link test-only wrapper symbols.
- Temporary-file rollback and no-replace publication cleanup now retry transient `unlinkat(EINTR)` with an eight-interruption bound; the host regression preserves an existing destination after source-copy exhaustion and verifies the temporary hardlink is removed before publication returns success.
- `storage_file_ops_read()` now has a deterministic partial-output-write regression: the test adapter caps pipe writes at three bytes and verifies the complete file arrives intact across multiple short writes. This covers the actual helper-to-pipe CLI path, not only writes to regular files. The test now injects eight `EINTR` results before the first write and re-arms another eight after the first successful short write, proving a positive partial write resets the retry budget.
- `storage_file_ops_stage()` now fsyncs the parent directory after successful atomic rename or no-replace link plus temporary-name unlink. Directory sync is retried up to eight consecutive `EINTR`s; any other error, or a ninth interruption, is returned because the destination is already visible and crash durability is unconfirmed. The host test covers retry success and bounded failure on both publication paths.
- Linux 4.4 JFFS2, UBIFS, ext2, FAT/VFAT, YAFFS2 and FUSE expose directory fsync operations; FUSE delegates the request to its userspace server. Backend/device behavior under real `/mnt/aria` mounts remains unverified.

- `storage_file_ops_exec_leaf()` now treats fd3 as a transactional child-only handoff: it snapshots any original fd3 with its descriptor flags, installs the managed log fd only for the attempted exec, and restores the original fd3 (or closed state) if setup or `execvp()` fails. Fork-isolated regressions cover both pre-opened and originally closed fd3, including preservation of `FD_CLOEXEC`, `ENOENT`, and a separately reused high descriptor.
- `storage_file_ops_exec(..., preserve_tls_fds=1)` snapshots fd5/fd6 flags and restores them on every returned failure, including failed `execvp()`. Host regressions cover missing config and missing executable after flag clearing; both require exact original descriptor flags and `ENOENT`. The same failure path now clears temporary fd-table entries after closing the copies passed to fd3/fd4, preventing a failed `execvp()` from double-closing a descriptor number reused in the meantime; a test shim deliberately reuses that number before returning `ENOENT`.

## Exact verification history

- `79b0f5830f4592c22039e4f5671af62c72485a02`: parent-directory walker and nested output host regression PASS (Aria2 run #47829475481).
- `adaf4dde9a4e71da6a778dc24109a6ae43905923`: fixed global `::close(fd)` call; Aria2 build and progress/session metadata symlink tests PASS (run #47835397466).
- `177aee26dbd03ae220fd1afbf1f3964b133ed406`: plain/gzip sessions, legacy resume, progress metadata and BitTorrent-triggered DHT confinement PASS (run #47839891882, job #146700449151).
- `24afc226cc975ee9fda6c2d2d3cbde7082270268`: nonblocking FIFO leaf regression and build PASS (run #47840405646).
- `a585f77959d9b3635026adfa2fc3acbacc56fc4d`: merged DHT patch section and unmanaged-cache compatibility PASS (run #47841486854). The earlier `c92b9c3c24ac21c0b1b9d15ad70e15c6e6fd4910` failed at patch application due a duplicate DHT hunk; this was corrected in `a585...`.
- Parent `6d7beca8e517a82af08c8788f0e5df0d47ddc989`: added a compressed input-list symlink regression; Aria2 run #47842008526 was still running at checkpoint creation (process lifecycle workflow #47842008497 passed).
- Source baseline for the writable-hardlink slice: ba1e1c00d3604765d8b113ed46a68eabf3c67f01. Its exact-head Aria2, handoff-contract, process inventory and related project Actions all passed. This extension rejects hardlinks on read-only as well as writable managed opens and adds a read-only regression; check its own exact-head Actions.
- `e4389a192985e9eb7952ca9c5b6ede922dbbc91c`: Aria2 patch application and upstream 1.37.0 compilation passed; the host suite then failed only at the fd9 metadata fixture (run #47858965867, job #146767543739). The deterministic futimens-boundary hardlink-replacement probe runs before that later metadata case and passed.
- `f11287f428b64f14f7ba209ab8b62ed1ece325c7`: corrected fd9 metadata arguments by inserting the missing separator after `/proc/self/fd/9/.`. Exact-head Aria2 run #47859314769 (job #146768788623) passed patch application, compilation and the complete host suite. All six sibling exact-head workflows passed: #47859315058, #47859315236, #47859315087, #47859315253, #47859315182, #47859315172.
- `0853834e22b2049d3ac444aee0dbaa2ea735320a`: added Android stat64 guards and source-contract assertions. Exact-head Aria2 host run #47859844692 passed; all six sibling workflows passed: #47859844675, #47859845306, #47859844813, #47859844795, #47859845068, #47859844838. This was Linux host CI/source-contract validation, not an Android SDK or MIPS target build.
- Toolchain audit: the checked-in `toolchain/samples/mipsel-linux-uclibc/crosstool.config` selects uClibc-ng 1.0.51, MIPS32r2 little-endian and Linux 4.4 headers. uClibc-ng 1.0.51 implements `futimens()` through `utimensat(fd, NULL, times, 0)`; the MIPS 4.4 syscall header defines `__NR_utimensat`. Aria2's `AC_USE_SYSTEM_EXTENSIONS` enables the X/Open 2008 declaration. The new cross-link job checks these symbols against the published toolchain artifact.
- The earlier run #47857990916 on `0c857087164a2b1b7f85a44fb6da238658ab0d99` had the same missing fd9 separator and is superseded by the passing `f11287f` exact-head run.
- Exact head `f17ec0fd9050fa4652e53eea69e7f43037ac8ab5`: Aria2 run #47862450164 PASS (patch application, upstream 1.37.0 compile, full host download/path-confinement suite, and the published MIPS/uClibc helper link); Process inventory #47862450078 and AI handoff #47862450158 PASS, as did the MiniUPnP and 802.1x siblings.
- Exact head `f2207cbc85f7d367b1454e35603e7b66e34983cd`: root-alias normalization; Aria2 run #47863606899 FAILED in the fd7/fd9 managed metadata probe with exit 22. The exact `/proc/self/fd/9/.` spelling did not match the slash-terminated descendant prefix; the explicit fd9 root-alias case was added in `944a7a6`.
- Exact head `944a7a693d92382ba752db046a1c153598b250d0`: Aria2 run #47863798915 FAILED at compile because `PinnedPath.h` contained 421 added lines but the new-file hunk declared 419; corrected by `472d02d5a00f5eec934605faba2d9da38aa0a935`.
- Exact head `472d02d5a00f5eec934605faba2d9da38aa0a935`: corrected the hunk count; Aria2 run #47864256676 PASS (patch application, upstream 1.37.0 compile, full host confinement suite and published MIPS/uClibc helper link). All six sibling workflows passed (#47864256511, #47864257022, #47864256655, #47864256533, #47864256567, #47864256670).
- Exact head `745f811a11d5076435b74bd9c0d9d4469caa3a56`: atomic `O_CLOEXEC` / `F_DUPFD_CLOEXEC` conversion; Aria2 run #47864871945 remained IN_PROGRESS during the following regression extension. All six sibling workflows passed (#47864872158, #47864872074, #47864872007, #47864872176, #47864872075, #47864872036).
- Exact head `29314362c9a26cad81caba57cca7789b18e7ad0c`: extended the CLOEXEC regression to check the directory fd returned by `openParent()`; Aria2 run #47865243077 remained IN_PROGRESS at this checkpoint. All six sibling workflows passed (#47865243358, #47865243241, #47865243142, #47865242937, #47865243323, #47865243029). This commit adds the independent `mkdirat(EINTR)` retry regression.
- Exact head `ce0dea19e8006744a8457e957558bd5f69f82acd`: added a deterministic one-shot `mkdirat(EINTR)` injection and asserted retry/creation under fd7. AI handoff run #47866370323 FAILED on the part-065 archive count; correction commit `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixed the count and its AI run #47867160672 PASSed. Aria2 run #47866370326 completed PASS on the exact ce0dea SHA.
- Exact parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` also passed MiniUPnP select/UDP/NFQUEUE and 802.1x siblings (#47867160628, #47867160777, #47867160674, #47867160724). It repaired only the incorrect part-065 record count; the indexed byte count and Git blob SHA were already correct.
- L3 MIPS/uClibc firmware build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.

- Exact head `34b1fdd03a6e4e57baddff18ea2138fa3500d302`: bounded storage-file copy EINTR regression #47867876453 PASSed under C99/`-Werror`/ASan/UBSan, and AI handoff #47867876834 PASSed. USB storage hotplug run #47867876772 FAILED only at an Aria2 static source check that still expected the old `dirFd` local name; the actual descriptor-relative `current` walker remained intact. Process inventory, AP/router mode, 802.1x and MiniUPnP siblings passed; HTTPD, NVRAM and XY-C1 runs were in progress when inspected.
- Exact head `e620b55657101951748627bbf0b68449759f87d3`: the USB hotplug Aria2 pinned-directory source regression passed after correcting the stale `dirFd` expectation, but the next Transmission/Aria launcher lifecycle step's CLI-test link failed because the new fault-injection wrappers were visible to the unrelated `storage_file_ops_test_cli.c` translation unit. `STORAGE_FILE_OPS_TEST_IO` now isolates that seam. AI handoff #47868459391, Process #47868459307, 802.1x #47868459396 and MiniUPnP siblings #47868459433/#47868459475/#47868459386 passed; Aria2 path run #47868459296 was still in progress at observation time.

- Exact head `983e5db80d0fab0f71a5405da5bd579433e3ff15`: storage-file leaf regression #47869032834 PASS; AI handoff #47869032804 PASS; USB storage hotplug #47869032699 PASS; NVRAM transaction audit #47869032755 PASS; Process inventory #47869032946 PASS; HTTPD #47869032926 PASS; AP/router mode #47869032896 PASS; 802.1x #47869032849 PASS; MiniUPnP runs #47869032792/#47869032985/#47869032803 PASS. XY-C1 run #47869032992 was IN_PROGRESS when last checked; do not infer its final state.

- Exact head `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file leaf no-follow regression #47869971853 PASS; USB storage hotplug #47869971904 PASS including all 61 test/build steps (Aria2, Transmission, Optware, MTD rollback and storage caller audits); AI handoff #47869971876 PASS; Process inventory #47869971793 PASS; HTTPD #47869971770 PASS; AP/router #47869971821 PASS; 802.1x #47869972018 PASS; MiniUPnP #47869971846/#47869971710/#47869971954 PASS. XY-C1 #47869971749 and NVRAM #47869971816 were IN_PROGRESS when checked; their final results are not inferred.
- Exact head `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: added partial-output-write coverage to the storage-file host suite. Storage-file ASan/UBSan #47870553662, AI handoff #47870553610, Process #47870553531 and sibling workflows were still IN_PROGRESS at observation time; the full USB hotplug workflow did not appear in this exact-head run list.

- Exact head `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file regression #47870955018 PASS; USB hotplug #47870954821 PASS; AI handoff #47870954932 PASS; Process inventory #47870954908 PASS; NVRAM audit #47870954902 PASS; HTTPD #47870955024 PASS; AP/router #47870954850 PASS; 802.1x #47870955014 PASS; MiniUPnP #47870954927/#47870954913/#47870954982 PASS. XY-C1 firmware build #47870955009 was still IN_PROGRESS at last check.

- Exact head `39e04de8c270edada4e2f99b52945826bf238371`: adds a test-only execvp shim and asserts that a descriptor allocated into a closed temporary slot remains open after failed exec cleanup. At handoff, exact-head storage-file #47872263704, USB hotplug #47872263512, AI handoff #47872263426 and sibling jobs were IN_PROGRESS; no result is carried forward from the parent SHA.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Verify exact-head storage-file ASan/UBSan and AI handoff for the new exec-leaf fd3 rollback regression, while preserving both fd3-original-open/closed state and descriptor flags on failed exec.
2. Inspect exact-head USB hotplug and sibling CI; pending jobs do not block independent development.
3. Continue caller-level review of no-replace link publication cleanup/error semantics and visible-but-unsynced crash recovery. Do not claim `/mnt/aria` backend durability without device-level verification.
4. Preserve the frozen backup and use one atomic non-forced compare-and-swap commit per logical slice. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
