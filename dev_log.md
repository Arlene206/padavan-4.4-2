## 2026-12-07 — Re-sync existing daemon settings before use

- Atomic create/publish can return EIO after the destination becomes visible but before the parent-directory sync is confirmed. A later service start previously saw only `exists` and could proceed without repairing that uncertain durability state.
- Aria2 now runs `storage_file ensure 7 aria2.conf 0600` for an existing config and for a verified EEXIST winner. Transmission similarly re-syncs existing `settings.json` and EEXIST winners with `ensure 5 settings.json 600` before reading or starting the daemon.
- Caller regressions require the ensure operation after existence validation, reject startup when that repair fails, and confirm the winning config bytes remain unchanged. `ensure` fsyncs the checked file and pinned parent, repairing a prior or concurrent publisher's unconfirmed directory sync.
- Exact parent `42231b78a953036faa85d74573c90d7a0b983252`: storage-file leaf/no-follow #47879682633, USB hotplug #47879682540, AI handoff #47879682586, NVRAM #47879682576, Process #47879682458, HTTPD #47879682411, AP/router #47879682647, 802.1x #47879682539 and MiniUPnP #47879682515/#47879682548/#47879682621 PASS. XY-C1 #47879682421 was still IN_PROGRESS at last observation.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Do not mask failed stage cleanup as EEXIST

- A second no-replace edge case remained: if another publisher creates the destination after the precheck, `linkat()` returns `EEXIST`. If removing this process's private stage then fails, preserving `EEXIST` lets Aria2/Transmission treat the operation as a verified concurrent-start race while silently leaking the stage file.
- The helper now returns the cleanup error instead of `EEXIST` when cleanup itself fails. The host regression injects the destination race as a symlink, forces staging unlink to return EIO, asserts EIO (not EEXIST), verifies the foreign symlink remains untouched and the single-link temporary file is the only leftover, then removes both test entries and checks the outside sentinel.
- Parent `d14b2c5485beca80de54477c6ba939e5d7cbdc6a`: storage-file leaf/no-follow #47878995832, AI handoff #47878995585, Process inventory #47878995706, HTTPD #47878995648, AP/router #47878995627, 802.1x #47878995521 and MiniUPnP #47878995466/#47878995621/#47878995696 PASS. USB hotplug #47878995732, NVRAM #47878995876 and XY-C1 #47878995592 were still running at last observation.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---
## 2026-12-07 — Exercise persistent no-replace staging unlink failures

- `storage_file_ops_stage()` publishes create-only leaves with `linkat()` and then removes the private staging hardlink. A persistent unlink error can occur after the destination is visible; the helper returns the original error, retries cleanup once, and may leave both names linked to the same inode.
- Documented this exceptional state and added deterministic EIO injection for both the post-link unlink and the cleanup retry. The host test requires failure status EIO, checks the destination is visible with the private `.storage-file-*.tmp` alias and `st_nlink == 2`, confirms checked access rejects the ambiguous inode with EMLINK, then removes the injected alias and proves the destination becomes safe again.
- The exact parent `8df82b7d4719bf1aed6fbd1f53611cc24d3568ca` has USB hotplug #47878201769, NVRAM #47878202103 and XY-C1 #47878201957 still running at last observation; AI handoff #47878202100 and Process inventory #47878202026 PASS. Do not infer the pending results.
- Aria2 default-config creation now tolerates only a verified EEXIST winner; Transmission settings creation/replacement uses the durable `storage_file` create/publish interface and preserves post-publication EIO. Their exact-head hotplug suite must be checked independently after this change.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct Transmission publish-failure test injection

- The exact-head USB hotplug job failed at `run_transmission_config_failure publish`: the test expected `STORAGE_TEST_MV_STATUS=9` to make the Transmission settings publisher fail, but the shared host CLI's injection adapter returned early for every leaf except `aria2.conf`.
- Updated the adapter allowlist to accept both `aria2.conf` and `settings.json`, keeping all injected failures scoped to those two settings files. The existing lifecycle regression now reaches the real Transmission failure-handling branch instead of accidentally running with an uninjected success path.
- Parent `778a6d745d5bc8392a64fe033b0d5792c09014ff`: storage-file #47877559761 PASS and AI handoff #47877560062 PASS; USB hotplug #47877559949 failed at the test-harness mismatch described above. The exact-head USB rerun must pass before treating this contract as verified.
- Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Make ensure and ensure-dir creations durable

- Audited direct callers: Aria2 uses `storage_file_ops ensure` for `incomplete.lst`, and Transmission uses `ensure-dir` for its private runtime directory. Both creation paths previously returned success without syncing the created inode/directory entry.
- `ensure` now fsyncs the validated regular file and pinned parent directory on both new and existing paths. Existing-path calls re-attempt parent sync after a prior unconfirmed result.
- `ensure-dir` now fsyncs the mode-hardened child directory and its parent; repeated calls re-sync both to make transient sync failures recoverable. Directory-only unsupported statuses use the explicit `EINVAL`/`EOPNOTSUPP`/`ENOSYS` CIFS/FUSE compatibility policy; file-data fsync remains strict.
- Added host fault injection for file and directory fsync EINTR retries, existing-path resync, file/parent EIO propagation and retry, and child/parent directory sync with EIO recovery.
- Parent `03bcf88fb499f45410e326a01b46a01fa6871175` Process inventory #47876729662 PASS; Aria2 path confinement #47876729409 and USB hotplug #47876729654 were in progress when observed; exact-head sanitizer and AI handoff Actions must be checked. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Preserve storage compatibility without directory fsync

- Kernel 4.4 inspection found CIFS directory operations have no `.fsync` callback; VFS `vfs_fsync_range()` returns `EINVAL` when the callback is absent. FUSE provides `fuse_dir_fsync()`, but a userspace server may report that directory sync is unsupported with `ENOSYS` or `EOPNOTSUPP`.
- Keep staged-file `fsync()` mandatory, and keep the bounded eight-`EINTR` parent sync. Only after publication, treat explicit unsupported-directory statuses (`EINVAL`, `EOPNOTSUPP`, `ENOSYS`) as best-effort compatibility success. Real errors such as `EIO` and exhausted `EINTR` still propagate because the destination is already visible and crash durability is uncertain.
- Added deterministic host cases: unsupported `EINVAL` after link, `ENOSYS` after rename, and `EOPNOTSUPP` after link are tolerated; `EIO` after rename remains a reported failure while the destination stays visible and the private temporary name is absent. Existing eight/nine-`EINTR` retry/exhaustion cases remain for both link and rename.
- Exact parent `786787b1e486617d8a13e3084b80bfd4fb8a63a5`: storage-file leaf/no-follow run #47875238776 PASS and AI handoff #47875238826 PASS. USB storage hotplug #47875238681, XY-C1 #47875238566, NVRAM #47875238651, HTTPD #47875238601 and Process #47875238774 were still in progress/pending at inspection; AP/router #47875238700, 802.1x #47875238617 and MiniUPnP #47875238920/#47875238677/#47875238564 PASS.
- This commit's exact-head storage-file sanitizer and AI handoff workflows remain to be checked. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Roll back all fixed child descriptors after exec failure

- Extended the transactional descriptor handoff from fd3-only `exec_leaf` to `storage_file_ops_exec()`: before opening managed files, it duplicates only the inherited slots the selected mode will replace or close (fd3/fd4 always; fd5 for an explicit log or non-TLS no-log mode).
- Each successful `dup2()` and the optional no-log fd5 close is tracked. If setup or `execvp()` returns, the helper restores prior descriptor identity and exact `FD_CLOEXEC` flags, or restores originally closed slots to EBADF. Backups are CLOEXEC, so successful exec does not leak them.
- Added fork-isolated tests for both a three-file handoff that replaces fd3/fd4/fd5 and a two-file no-log handoff that closes fd5; both inject execvp failure and verify all three original descriptors and flags survive, while the high-fd reuse probe remains open.
- Parent `be25afc1a1387cfb982581855c3a4073836fe61e`: storage-file ASan/UBSan #47874290010 PASS and AI archive-integrity #47874290550 PASS; Process #47874290033, HTTPD #47874290083, AP/router #47874290167, 802.1x #47874290018 and MiniUPnP #47874290139/#47874290013/#47874290712 PASS. USB #47874290210 and XY-C1 #47874290253 were in progress at last observation; NVRAM #47874290100 later completed PASS.
- Exact-head sanitizer, USB hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore fd3 after failed exec-leaf handoff

- `storage_file_ops_exec_leaf()` previously returned directly after a failed `execvp()`, leaving fd3 pointed at the managed log file and its close-on-exec bit cleared. Setup failure after `dup2()` could leave the same replacement behind.
- The helper now snapshots fd3 before opening the managed leaf, using a close-on-exec duplicate when fd3 originally existed. On any returned failure it restores the original fd3 inode and exact descriptor flags, or re-closes fd3 if the slot was originally absent. The backup stays close-on-exec so a successful child exec does not inherit an extra copy.
- Added fork-isolated tests for both pre-existing and initially closed fd3, forcing `execvp()` to fail with `ENOENT`; the tests assert original fd identity/`FD_CLOEXEC` or `EBADF`, and verify the exec test shim's reused high fd remains open.
- Parent `79bd8c6357819e65249cce1e8420b8f548dea004`: storage-file ASan/UBSan #47873458370 PASS, AI handoff #47873458472 PASS; Process #47873458141, HTTPD #47873458345, AP/router #47873458347, 802.1x #47873458211 and MiniUPnP #47873458231/#47873458342/#47873458474 PASS. USB #47873458545, NVRAM #47873458454 and XY-C1 #47873458196 were still in progress.
- Exact-head sanitizer, hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Sync storage publication directories

- The staged file itself was already `fsync()`ed before `renameat()` or `linkat()`, but the containing directory was not synced after changing its entries. A power loss could therefore lose a newly published name or resurrect the private temporary link even though the file data had been flushed.
- Added a bounded `storage_file_ops_fsync()` helper (eight consecutive `EINTR` retries) and use it for the staged file plus the parent directory after successful rename or link-and-temp-unlink. Non-`EINTR` sync errors are propagated.
- Once rename/link succeeds, the requested destination is already visible. If parent-directory fsync then fails, return its error and explicitly report durability as unknown; do not pretend the publication rolled back. The regression asserts that destination visibility is retained and the private temporary name is absent.
- Deterministic directory-only fsync injection covers eight interruptions then success and nine interruptions then bounded `EINTR`, separately for both replace/rename and no-replace link/unlink publication.
- Kernel 4.4 source inspection confirms directory fsync operations for JFFS2, UBIFS, ext2, FAT/VFAT and YAFFS2; FUSE implements `fuse_dir_fsync()` and forwards directory sync to its userspace server. An FUSE/network backend that reports a sync error remains an error (no silent downgrade); actual `/mnt/aria` mount/backend behavior still requires device-level verification.
- Parent main: `1fbb3d2993b1ae8819760002b33cabd0773ccc73`. Exact-head storage-file sanitizer and AI handoff Actions are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Verify EINTR retry budget resets after partial writes

- Extended the pipe-output regression so the first three-byte short write is preceded by eight injected `EINTR` results, then the next write is also preceded by a fresh eight-interruption burst.
- The adapter re-arms that second burst only after the first positive short write. The test asserts all sixteen interruptions were retried, the second burst does not exceed the reset budget, and the original pipe payload remains exact.
- Parent `39e04de8c270edada4e2f99b52945826bf238371` introduced the execvp descriptor-reuse test; exact-head storage-file, USB hotplug, AI handoff and sibling workflows were pending at observation.
- This commit's exact-head storage-file ASan/UBSan and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Avoid double-close after failed storage exec

- Review of the TLS-fd rollback change found that temporary high-numbered config/session/log descriptors were closed before `execvp()`, but their numeric values remained in `opened[]`. Because an `execvp()` failure now reaches common cleanup, that cleanup could close the stale numbers a second time after libc had reused one.
- The handoff loop now sets each `opened[]` slot to `-1` immediately after closing it. A test-only `execvp` shim deliberately allocates a fresh descriptor at the released high-numbered slot and returns `ENOENT`; the regression verifies that descriptor remains open while fd5/fd6 TLS flags are restored.
- Parent `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file, USB hotplug, AI handoff, NVRAM, Process, HTTPD, AP/router, 802.1x and MiniUPnP workflows PASS. XY-C1 firmware build remained IN_PROGRESS at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and AI handoff checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore TLS descriptor flags when storage exec fails

- Audited `storage_file_ops_exec(..., preserve_tls_fds=1)`: it cleared `FD_CLOEXEC` on inherited TLS certificate/key descriptors 5/6 before opening the managed config/session. If either open, permission change, descriptor installation, or the final execvp failed, the function returned with those original descriptors still inheritable. A caller that continued or launched another child could unintentionally disclose certificate/key handles.
- Snapshot both original descriptor flags before changing either descriptor, then restore every successfully modified flag through the common failure path. A restore failure takes precedence over the earlier operation error so the caller is not told only about the less serious initial failure.
- Added fork-isolated regressions for both a missing config (failure after TLS flags are temporarily cleared) and a missing executable (failure after all descriptor installation and execvp). Both assert that fd5/fd6 retain their original FD_CLOEXEC flags and the original ENOENT.
- Parent `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: the partial-output-write regression was added to the storage-file host suite. Its exact-head storage-file ASan/UBSan #47870553662, AI handoff #47870553610 and sibling Actions were in progress at checkpoint preparation; the preceding cleanup parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4` passed storage-file #47869971853, USB #47869971904 and AI #47869971876.
- This follow-up's exact-head storage-file, USB hotplug and AI handoff checks are pending. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Cover partial writes in storage-file pipe output

- Added a dedicated host-test adapter option that caps each helper output write to three bytes and counts actual short writes.
- Exercised `storage_file_ops_read()` against a pipe, drained the complete stream, and asserted that multiple short writes reproduce the original file byte-for-byte. This covers the descriptor-safe file-to-stdout path used by the storage CLI.
- Parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file #47869971853 PASS; USB hotplug #47869971904 PASS, including Aria2, Transmission, Optware and MTD checks; AI handoff #47869971876 PASS. XY-C1 and NVRAM were in progress at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Retry interrupted staged-file cleanup

- Added a bounded `unlinkat(EINTR)` helper for temporary-file removal after staged publication, rollback, and failed post-open validation. It retries eight consecutive interruptions and treats `ENOENT` as already-cleaned success.
- Added deterministic fault injection proving an exhausted source copy preserves an existing destination while temporary cleanup survives two interruptions, and that no-replace publication removes its temporary hardlink after transient unlink interruption.
- The change extends the shared storage-file transaction path without altering the existing `STORAGE_FILE_OPS_TEST_IO` isolation from the unrelated CLI test.
- Exact-head storage-file ASan/UBSan, USB hotplug, AI handoff and sibling Actions are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Scope storage-copy fault injection to its host test

- USB storage hotplug run #47868459507 on exact head `e620b55657101951748627bbf0b68449759f87d3` passed the corrected Aria2 pinned-directory source check, then failed linking `storage_file_ops_test_cli.c`: the generic `STORAGE_FILE_OPS_TEST` flag exposed read/write wrapper references in a second test translation unit that did not define them.
- Split test hook selection: existing before-open/before-publish hooks remain under `STORAGE_FILE_OPS_TEST`, while syscall fault injection uses the narrower `STORAGE_FILE_OPS_TEST_IO` flag enabled only by `storage_file_ops.c`. The CLI test keeps real libc `read/write` and no longer gains unresolved wrapper symbols.
- This follows the bounded read/write EINTR fix and preserves its four runtime injection cases. Exact-head USB storage, Aria2 path confinement and AI handoff Actions must be verified on this follow-up SHA.
- Parent main: `e620b55657101951748627bbf0b68449759f87d3`. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Align Aria2 storage symlink contract with pinned walker

- Exact-head USB storage hotplug run #47867876772 on `34b1fdd03a6e4e57baddff18ea2138fa3500d302` failed at its Aria2 static source contract after all preceding hotplug/storage probes passed. The test still required `openat(dirFd, ...)` and `mkdirat(dirFd, ...)`, but the current hardened helper advances `current` from `duplicateCloseOnExec(rootFd)` and performs both operations relative to that descriptor.
- Updated the contract to require the actual `current` calls and explicitly require initialization from the pinned root, preserving the descriptor-relative security check instead of weakening it.
- On the same exact head, the bounded storage-copy ASan/UBSan regression #47867876453 and AI archive/handoff check #47867876834 passed; Process, AP/router, 802.1x, and MiniUPnP siblings also passed. HTTPD, NVRAM inventory and XY-C1 firmware workflows were still in progress at observation time.
- Parent main: `34b1fdd03a6e4e57baddff18ea2138fa3500d302`. This follow-up's USB hotplug and relevant sibling Actions must be checked on its own exact SHA. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Bound storage file-copy EINTR retries

- `storage_file_ops_copy_fd()` feeds atomic config and secret publication through `storage_file_ops_stage()`. Both source reads and destination writes previously retried `EINTR` forever, so repeated signal interruption could pin a privileged startup/configuration worker indefinitely.
- Bound consecutive no-progress interruptions to eight independently for reads and writes; successful byte progress resets the relevant retry budget. Exhaustion returns the original `EINTR`, allowing the staging caller to abort and remove its unpublished temporary file.
- Added deterministic syscall adapters to the existing storage-file host test. It injects eight interruptions then proves success, and injects nine then proves fail-closed `EINTR`, for both read and write paths.
- Archive-index correction parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixes the record count for part-065. Its AI handoff run #47867160672 and five relevant sibling workflows all PASS; Aria2's independent mkdirat regression on parent `ce0dea19e8006744a8457e957558bd5f69f82acd` passed run #47866370326.
- Exact-head storage-file and AI handoff checks for this slice are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct the dated-record count for dev-log archive part 065

- Exact-head AI handoff run #47866370323 on `ce0dea19e8006744a8457e957558bd5f69f82acd` failed at archive integrity validation: the index said 101 records but the validator counted 100 date-stamped entries.
- Inspection found 100 records matching the archive's required `^## YYYY-MM-DD` heading contract, plus one undated `## Procfs cmdline read semantics` subheading nested in a dated process-identity record. The shard byte count and Git blob SHA were already correct; no archive content was lost.
- Corrected both count fields in `docs/dev-log/INDEX.md` to 100. Aria2 run #47866370326 was still in progress at the time of this correction; its independent exact-head result remains to be checked.
- Parent main: `ce0dea19e8006744a8457e957558bd5f69f82acd`. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Verify Aria2 mkdirat retry after EINTR

- Added a host C++ probe that interposes `mkdirat()`, injects exactly one `EINTR`, then calls the real syscall. It drives `pinnedpath::openFile(createParents=true)` under fd7 and requires the helper to retry once, create the missing directory, and return a regular singly-linked file descriptor.
- The probe verifies the retry count and the created file's type, link count and final size. This protects the generic walker behavior now shared by the downloader.
- Parent main: `29314362c9a26cad81caba57cca7789b18e7ad0c`. Exact-head Aria2 host and MIPS/uClibc link checks are pending; the corrected fd7/fd9 root-alias fix `472d02d` passed exact-head Aria2 run #47864256676. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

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

- The exact-head USB hotplug job failed at `run_transmission_config_failure publish`: the test expected `STORAGE_TEST_MV_STATUS=9` to make the Transmission settings publisher fail, but the shared host CLI's injection adapter returned early for every leaf except `aria2.conf`.
- Updated the adapter allowlist to accept both `aria2.conf` and `settings.json`, keeping all injected failures scoped to those two settings files. The existing lifecycle regression now reaches the real Transmission failure-handling branch instead of accidentally running with an uninjected success path.
- Parent `778a6d745d5bc8392a64fe033b0d5792c09014ff`: storage-file #47877559761 PASS and AI handoff #47877560062 PASS; USB hotplug #47877559949 failed at the test-harness mismatch described above. The exact-head USB rerun must pass before treating this contract as verified.
- Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Make ensure and ensure-dir creations durable

- Audited direct callers: Aria2 uses `storage_file_ops ensure` for `incomplete.lst`, and Transmission uses `ensure-dir` for its private runtime directory. Both creation paths previously returned success without syncing the created inode/directory entry.
- `ensure` now fsyncs the validated regular file and pinned parent directory on both new and existing paths. Existing-path calls re-attempt parent sync after a prior unconfirmed result.
- `ensure-dir` now fsyncs the mode-hardened child directory and its parent; repeated calls re-sync both to make transient sync failures recoverable. Directory-only unsupported statuses use the explicit `EINVAL`/`EOPNOTSUPP`/`ENOSYS` CIFS/FUSE compatibility policy; file-data fsync remains strict.
- Added host fault injection for file and directory fsync EINTR retries, existing-path resync, file/parent EIO propagation and retry, and child/parent directory sync with EIO recovery.
- Parent `03bcf88fb499f45410e326a01b46a01fa6871175` Process inventory #47876729662 PASS; Aria2 path confinement #47876729409 and USB hotplug #47876729654 were in progress when observed; exact-head sanitizer and AI handoff Actions must be checked. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Preserve storage compatibility without directory fsync

- Kernel 4.4 inspection found CIFS directory operations have no `.fsync` callback; VFS `vfs_fsync_range()` returns `EINVAL` when the callback is absent. FUSE provides `fuse_dir_fsync()`, but a userspace server may report that directory sync is unsupported with `ENOSYS` or `EOPNOTSUPP`.
- Keep staged-file `fsync()` mandatory, and keep the bounded eight-`EINTR` parent sync. Only after publication, treat explicit unsupported-directory statuses (`EINVAL`, `EOPNOTSUPP`, `ENOSYS`) as best-effort compatibility success. Real errors such as `EIO` and exhausted `EINTR` still propagate because the destination is already visible and crash durability is uncertain.
- Added deterministic host cases: unsupported `EINVAL` after link, `ENOSYS` after rename, and `EOPNOTSUPP` after link are tolerated; `EIO` after rename remains a reported failure while the destination stays visible and the private temporary name is absent. Existing eight/nine-`EINTR` retry/exhaustion cases remain for both link and rename.
- Exact parent `786787b1e486617d8a13e3084b80bfd4fb8a63a5`: storage-file leaf/no-follow run #47875238776 PASS and AI handoff #47875238826 PASS. USB storage hotplug #47875238681, XY-C1 #47875238566, NVRAM #47875238651, HTTPD #47875238601 and Process #47875238774 were still in progress/pending at inspection; AP/router #47875238700, 802.1x #47875238617 and MiniUPnP #47875238920/#47875238677/#47875238564 PASS.
- This commit's exact-head storage-file sanitizer and AI handoff workflows remain to be checked. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Roll back all fixed child descriptors after exec failure

- Extended the transactional descriptor handoff from fd3-only `exec_leaf` to `storage_file_ops_exec()`: before opening managed files, it duplicates only the inherited slots the selected mode will replace or close (fd3/fd4 always; fd5 for an explicit log or non-TLS no-log mode).
- Each successful `dup2()` and the optional no-log fd5 close is tracked. If setup or `execvp()` returns, the helper restores prior descriptor identity and exact `FD_CLOEXEC` flags, or restores originally closed slots to EBADF. Backups are CLOEXEC, so successful exec does not leak them.
- Added fork-isolated tests for both a three-file handoff that replaces fd3/fd4/fd5 and a two-file no-log handoff that closes fd5; both inject execvp failure and verify all three original descriptors and flags survive, while the high-fd reuse probe remains open.
- Parent `be25afc1a1387cfb982581855c3a4073836fe61e`: storage-file ASan/UBSan #47874290010 PASS and AI archive-integrity #47874290550 PASS; Process #47874290033, HTTPD #47874290083, AP/router #47874290167, 802.1x #47874290018 and MiniUPnP #47874290139/#47874290013/#47874290712 PASS. USB #47874290210 and XY-C1 #47874290253 were in progress at last observation; NVRAM #47874290100 later completed PASS.
- Exact-head sanitizer, USB hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore fd3 after failed exec-leaf handoff

- `storage_file_ops_exec_leaf()` previously returned directly after a failed `execvp()`, leaving fd3 pointed at the managed log file and its close-on-exec bit cleared. Setup failure after `dup2()` could leave the same replacement behind.
- The helper now snapshots fd3 before opening the managed leaf, using a close-on-exec duplicate when fd3 originally existed. On any returned failure it restores the original fd3 inode and exact descriptor flags, or re-closes fd3 if the slot was originally absent. The backup stays close-on-exec so a successful child exec does not inherit an extra copy.
- Added fork-isolated tests for both pre-existing and initially closed fd3, forcing `execvp()` to fail with `ENOENT`; the tests assert original fd identity/`FD_CLOEXEC` or `EBADF`, and verify the exec test shim's reused high fd remains open.
- Parent `79bd8c6357819e65249cce1e8420b8f548dea004`: storage-file ASan/UBSan #47873458370 PASS, AI handoff #47873458472 PASS; Process #47873458141, HTTPD #47873458345, AP/router #47873458347, 802.1x #47873458211 and MiniUPnP #47873458231/#47873458342/#47873458474 PASS. USB #47873458545, NVRAM #47873458454 and XY-C1 #47873458196 were still in progress.
- Exact-head sanitizer, hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Sync storage publication directories

- The staged file itself was already `fsync()`ed before `renameat()` or `linkat()`, but the containing directory was not synced after changing its entries. A power loss could therefore lose a newly published name or resurrect the private temporary link even though the file data had been flushed.
- Added a bounded `storage_file_ops_fsync()` helper (eight consecutive `EINTR` retries) and use it for the staged file plus the parent directory after successful rename or link-and-temp-unlink. Non-`EINTR` sync errors are propagated.
- Once rename/link succeeds, the requested destination is already visible. If parent-directory fsync then fails, return its error and explicitly report durability as unknown; do not pretend the publication rolled back. The regression asserts that destination visibility is retained and the private temporary name is absent.
- Deterministic directory-only fsync injection covers eight interruptions then success and nine interruptions then bounded `EINTR`, separately for both replace/rename and no-replace link/unlink publication.
- Kernel 4.4 source inspection confirms directory fsync operations for JFFS2, UBIFS, ext2, FAT/VFAT and YAFFS2; FUSE implements `fuse_dir_fsync()` and forwards directory sync to its userspace server. An FUSE/network backend that reports a sync error remains an error (no silent downgrade); actual `/mnt/aria` mount/backend behavior still requires device-level verification.
- Parent main: `1fbb3d2993b1ae8819760002b33cabd0773ccc73`. Exact-head storage-file sanitizer and AI handoff Actions are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Verify EINTR retry budget resets after partial writes

- Extended the pipe-output regression so the first three-byte short write is preceded by eight injected `EINTR` results, then the next write is also preceded by a fresh eight-interruption burst.
- The adapter re-arms that second burst only after the first positive short write. The test asserts all sixteen interruptions were retried, the second burst does not exceed the reset budget, and the original pipe payload remains exact.
- Parent `39e04de8c270edada4e2f99b52945826bf238371` introduced the execvp descriptor-reuse test; exact-head storage-file, USB hotplug, AI handoff and sibling workflows were pending at observation.
- This commit's exact-head storage-file ASan/UBSan and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Avoid double-close after failed storage exec

- Review of the TLS-fd rollback change found that temporary high-numbered config/session/log descriptors were closed before `execvp()`, but their numeric values remained in `opened[]`. Because an `execvp()` failure now reaches common cleanup, that cleanup could close the stale numbers a second time after libc had reused one.
- The handoff loop now sets each `opened[]` slot to `-1` immediately after closing it. A test-only `execvp` shim deliberately allocates a fresh descriptor at the released high-numbered slot and returns `ENOENT`; the regression verifies that descriptor remains open while fd5/fd6 TLS flags are restored.
- Parent `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file, USB hotplug, AI handoff, NVRAM, Process, HTTPD, AP/router, 802.1x and MiniUPnP workflows PASS. XY-C1 firmware build remained IN_PROGRESS at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and AI handoff checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore TLS descriptor flags when storage exec fails

- Audited `storage_file_ops_exec(..., preserve_tls_fds=1)`: it cleared `FD_CLOEXEC` on inherited TLS certificate/key descriptors 5/6 before opening the managed config/session. If either open, permission change, descriptor installation, or the final execvp failed, the function returned with those original descriptors still inheritable. A caller that continued or launched another child could unintentionally disclose certificate/key handles.
- Snapshot both original descriptor flags before changing either descriptor, then restore every successfully modified flag through the common failure path. A restore failure takes precedence over the earlier operation error so the caller is not told only about the less serious initial failure.
- Added fork-isolated regressions for both a missing config (failure after TLS flags are temporarily cleared) and a missing executable (failure after all descriptor installation and execvp). Both assert that fd5/fd6 retain their original FD_CLOEXEC flags and the original ENOENT.
- Parent `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: the partial-output-write regression was added to the storage-file host suite. Its exact-head storage-file ASan/UBSan #47870553662, AI handoff #47870553610 and sibling Actions were in progress at checkpoint preparation; the preceding cleanup parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4` passed storage-file #47869971853, USB #47869971904 and AI #47869971876.
- This follow-up's exact-head storage-file, USB hotplug and AI handoff checks are pending. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Cover partial writes in storage-file pipe output

- Added a dedicated host-test adapter option that caps each helper output write to three bytes and counts actual short writes.
- Exercised `storage_file_ops_read()` against a pipe, drained the complete stream, and asserted that multiple short writes reproduce the original file byte-for-byte. This covers the descriptor-safe file-to-stdout path used by the storage CLI.
- Parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file #47869971853 PASS; USB hotplug #47869971904 PASS, including Aria2, Transmission, Optware and MTD checks; AI handoff #47869971876 PASS. XY-C1 and NVRAM were in progress at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Retry interrupted staged-file cleanup

- Added a bounded `unlinkat(EINTR)` helper for temporary-file removal after staged publication, rollback, and failed post-open validation. It retries eight consecutive interruptions and treats `ENOENT` as already-cleaned success.
- Added deterministic fault injection proving an exhausted source copy preserves an existing destination while temporary cleanup survives two interruptions, and that no-replace publication removes its temporary hardlink after transient unlink interruption.
- The change extends the shared storage-file transaction path without altering the existing `STORAGE_FILE_OPS_TEST_IO` isolation from the unrelated CLI test.
- Exact-head storage-file ASan/UBSan, USB hotplug, AI handoff and sibling Actions are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Scope storage-copy fault injection to its host test

- USB storage hotplug run #47868459507 on exact head `e620b55657101951748627bbf0b68449759f87d3` passed the corrected Aria2 pinned-directory source check, then failed linking `storage_file_ops_test_cli.c`: the generic `STORAGE_FILE_OPS_TEST` flag exposed read/write wrapper references in a second test translation unit that did not define them.
- Split test hook selection: existing before-open/before-publish hooks remain under `STORAGE_FILE_OPS_TEST`, while syscall fault injection uses the narrower `STORAGE_FILE_OPS_TEST_IO` flag enabled only by `storage_file_ops.c`. The CLI test keeps real libc `read/write` and no longer gains unresolved wrapper symbols.
- This follows the bounded read/write EINTR fix and preserves its four runtime injection cases. Exact-head USB storage, Aria2 path confinement and AI handoff Actions must be verified on this follow-up SHA.
- Parent main: `e620b55657101951748627bbf0b68449759f87d3`. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Align Aria2 storage symlink contract with pinned walker

- Exact-head USB storage hotplug run #47867876772 on `34b1fdd03a6e4e57baddff18ea2138fa3500d302` failed at its Aria2 static source contract after all preceding hotplug/storage probes passed. The test still required `openat(dirFd, ...)` and `mkdirat(dirFd, ...)`, but the current hardened helper advances `current` from `duplicateCloseOnExec(rootFd)` and performs both operations relative to that descriptor.
- Updated the contract to require the actual `current` calls and explicitly require initialization from the pinned root, preserving the descriptor-relative security check instead of weakening it.
- On the same exact head, the bounded storage-copy ASan/UBSan regression #47867876453 and AI archive/handoff check #47867876834 passed; Process, AP/router, 802.1x, and MiniUPnP siblings also passed. HTTPD, NVRAM inventory and XY-C1 firmware workflows were still in progress at observation time.
- Parent main: `34b1fdd03a6e4e57baddff18ea2138fa3500d302`. This follow-up's USB hotplug and relevant sibling Actions must be checked on its own exact SHA. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Bound storage file-copy EINTR retries

- `storage_file_ops_copy_fd()` feeds atomic config and secret publication through `storage_file_ops_stage()`. Both source reads and destination writes previously retried `EINTR` forever, so repeated signal interruption could pin a privileged startup/configuration worker indefinitely.
- Bound consecutive no-progress interruptions to eight independently for reads and writes; successful byte progress resets the relevant retry budget. Exhaustion returns the original `EINTR`, allowing the staging caller to abort and remove its unpublished temporary file.
- Added deterministic syscall adapters to the existing storage-file host test. It injects eight interruptions then proves success, and injects nine then proves fail-closed `EINTR`, for both read and write paths.
- Archive-index correction parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixes the record count for part-065. Its AI handoff run #47867160672 and five relevant sibling workflows all PASS; Aria2's independent mkdirat regression on parent `ce0dea19e8006744a8457e957558bd5f69f82acd` passed run #47866370326.
- Exact-head storage-file and AI handoff checks for this slice are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct the dated-record count for dev-log archive part 065

- Exact-head AI handoff run #47866370323 on `ce0dea19e8006744a8457e957558bd5f69f82acd` failed at archive integrity validation: the index said 101 records but the validator counted 100 date-stamped entries.
- Inspection found 100 records matching the archive's required `^## YYYY-MM-DD` heading contract, plus one undated `## Procfs cmdline read semantics` subheading nested in a dated process-identity record. The shard byte count and Git blob SHA were already correct; no archive content was lost.
- Corrected both count fields in `docs/dev-log/INDEX.md` to 100. Aria2 run #47866370326 was still in progress at the time of this correction; its independent exact-head result remains to be checked.
- Parent main: `ce0dea19e8006744a8457e957558bd5f69f82acd`. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Verify Aria2 mkdirat retry after EINTR

- Added a host C++ probe that interposes `mkdirat()`, injects exactly one `EINTR`, then calls the real syscall. It drives `pinnedpath::openFile(createParents=true)` under fd7 and requires the helper to retry once, create the missing directory, and return a regular singly-linked file descriptor.
- The probe verifies the retry count and the created file's type, link count and final size. This protects the generic walker behavior now shared by the downloader.
- Parent main: `29314362c9a26cad81caba57cca7789b18e7ad0c`. Exact-head Aria2 host and MIPS/uClibc link checks are pending; the corrected fd7/fd9 root-alias fix `472d02d` passed exact-head Aria2 run #47864256676. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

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
## 2026-12-07 — Do not mask failed stage cleanup as EEXIST

- A second no-replace edge case remained: if another publisher creates the destination after the precheck, `linkat()` returns `EEXIST`. If removing this process's private stage then fails, preserving `EEXIST` lets Aria2/Transmission treat the operation as a verified concurrent-start race while silently leaking the stage file.
- The helper now returns the cleanup error instead of `EEXIST` when cleanup itself fails. The host regression injects the destination race as a symlink, forces staging unlink to return EIO, asserts EIO (not EEXIST), verifies the foreign symlink remains untouched and the single-link temporary file is the only leftover, then removes both test entries and checks the outside sentinel.
- Parent `d14b2c5485beca80de54477c6ba939e5d7cbdc6a`: storage-file leaf/no-follow #47878995832, AI handoff #47878995585, Process inventory #47878995706, HTTPD #47878995648, AP/router #47878995627, 802.1x #47878995521 and MiniUPnP #47878995466/#47878995621/#47878995696 PASS. USB hotplug #47878995732, NVRAM #47878995876 and XY-C1 #47878995592 were still running at last observation.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---
## 2026-12-07 — Exercise persistent no-replace staging unlink failures

- `storage_file_ops_stage()` publishes create-only leaves with `linkat()` and then removes the private staging hardlink. A persistent unlink error can occur after the destination is visible; the helper returns the original error, retries cleanup once, and may leave both names linked to the same inode.
- Documented this exceptional state and added deterministic EIO injection for both the post-link unlink and the cleanup retry. The host test requires failure status EIO, checks the destination is visible with the private `.storage-file-*.tmp` alias and `st_nlink == 2`, confirms checked access rejects the ambiguous inode with EMLINK, then removes the injected alias and proves the destination becomes safe again.
- The exact parent `8df82b7d4719bf1aed6fbd1f53611cc24d3568ca` has USB hotplug #47878201769, NVRAM #47878202103 and XY-C1 #47878201957 still running at last observation; AI handoff #47878202100 and Process inventory #47878202026 PASS. Do not infer the pending results.
- Aria2 default-config creation now tolerates only a verified EEXIST winner; Transmission settings creation/replacement uses the durable `storage_file` create/publish interface and preserves post-publication EIO. Their exact-head hotplug suite must be checked independently after this change.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct Transmission publish-failure test injection

- The exact-head USB hotplug job failed at `run_transmission_config_failure publish`: the test expected `STORAGE_TEST_MV_STATUS=9` to make the Transmission settings publisher fail, but the shared host CLI's injection adapter returned early for every leaf except `aria2.conf`.
- Updated the adapter allowlist to accept both `aria2.conf` and `settings.json`, keeping all injected failures scoped to those two settings files. The existing lifecycle regression now reaches the real Transmission failure-handling branch instead of accidentally running with an uninjected success path.
- Parent `778a6d745d5bc8392a64fe033b0d5792c09014ff`: storage-file #47877559761 PASS and AI handoff #47877560062 PASS; USB hotplug #47877559949 failed at the test-harness mismatch described above. The exact-head USB rerun must pass before treating this contract as verified.
- Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Make ensure and ensure-dir creations durable

- Audited direct callers: Aria2 uses `storage_file_ops ensure` for `incomplete.lst`, and Transmission uses `ensure-dir` for its private runtime directory. Both creation paths previously returned success without syncing the created inode/directory entry.
- `ensure` now fsyncs the validated regular file and pinned parent directory on both new and existing paths. Existing-path calls re-attempt parent sync after a prior unconfirmed result.
- `ensure-dir` now fsyncs the mode-hardened child directory and its parent; repeated calls re-sync both to make transient sync failures recoverable. Directory-only unsupported statuses use the explicit `EINVAL`/`EOPNOTSUPP`/`ENOSYS` CIFS/FUSE compatibility policy; file-data fsync remains strict.
- Added host fault injection for file and directory fsync EINTR retries, existing-path resync, file/parent EIO propagation and retry, and child/parent directory sync with EIO recovery.
- Parent `03bcf88fb499f45410e326a01b46a01fa6871175` Process inventory #47876729662 PASS; Aria2 path confinement #47876729409 and USB hotplug #47876729654 were in progress when observed; exact-head sanitizer and AI handoff Actions must be checked. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Preserve storage compatibility without directory fsync

- Kernel 4.4 inspection found CIFS directory operations have no `.fsync` callback; VFS `vfs_fsync_range()` returns `EINVAL` when the callback is absent. FUSE provides `fuse_dir_fsync()`, but a userspace server may report that directory sync is unsupported with `ENOSYS` or `EOPNOTSUPP`.
- Keep staged-file `fsync()` mandatory, and keep the bounded eight-`EINTR` parent sync. Only after publication, treat explicit unsupported-directory statuses (`EINVAL`, `EOPNOTSUPP`, `ENOSYS`) as best-effort compatibility success. Real errors such as `EIO` and exhausted `EINTR` still propagate because the destination is already visible and crash durability is uncertain.
- Added deterministic host cases: unsupported `EINVAL` after link, `ENOSYS` after rename, and `EOPNOTSUPP` after link are tolerated; `EIO` after rename remains a reported failure while the destination stays visible and the private temporary name is absent. Existing eight/nine-`EINTR` retry/exhaustion cases remain for both link and rename.
- Exact parent `786787b1e486617d8a13e3084b80bfd4fb8a63a5`: storage-file leaf/no-follow run #47875238776 PASS and AI handoff #47875238826 PASS. USB storage hotplug #47875238681, XY-C1 #47875238566, NVRAM #47875238651, HTTPD #47875238601 and Process #47875238774 were still in progress/pending at inspection; AP/router #47875238700, 802.1x #47875238617 and MiniUPnP #47875238920/#47875238677/#47875238564 PASS.
- This commit's exact-head storage-file sanitizer and AI handoff workflows remain to be checked. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Roll back all fixed child descriptors after exec failure

- Extended the transactional descriptor handoff from fd3-only `exec_leaf` to `storage_file_ops_exec()`: before opening managed files, it duplicates only the inherited slots the selected mode will replace or close (fd3/fd4 always; fd5 for an explicit log or non-TLS no-log mode).
- Each successful `dup2()` and the optional no-log fd5 close is tracked. If setup or `execvp()` returns, the helper restores prior descriptor identity and exact `FD_CLOEXEC` flags, or restores originally closed slots to EBADF. Backups are CLOEXEC, so successful exec does not leak them.
- Added fork-isolated tests for both a three-file handoff that replaces fd3/fd4/fd5 and a two-file no-log handoff that closes fd5; both inject execvp failure and verify all three original descriptors and flags survive, while the high-fd reuse probe remains open.
- Parent `be25afc1a1387cfb982581855c3a4073836fe61e`: storage-file ASan/UBSan #47874290010 PASS and AI archive-integrity #47874290550 PASS; Process #47874290033, HTTPD #47874290083, AP/router #47874290167, 802.1x #47874290018 and MiniUPnP #47874290139/#47874290013/#47874290712 PASS. USB #47874290210 and XY-C1 #47874290253 were in progress at last observation; NVRAM #47874290100 later completed PASS.
- Exact-head sanitizer, USB hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore fd3 after failed exec-leaf handoff

- `storage_file_ops_exec_leaf()` previously returned directly after a failed `execvp()`, leaving fd3 pointed at the managed log file and its close-on-exec bit cleared. Setup failure after `dup2()` could leave the same replacement behind.
- The helper now snapshots fd3 before opening the managed leaf, using a close-on-exec duplicate when fd3 originally existed. On any returned failure it restores the original fd3 inode and exact descriptor flags, or re-closes fd3 if the slot was originally absent. The backup stays close-on-exec so a successful child exec does not inherit an extra copy.
- Added fork-isolated tests for both pre-existing and initially closed fd3, forcing `execvp()` to fail with `ENOENT`; the tests assert original fd identity/`FD_CLOEXEC` or `EBADF`, and verify the exec test shim's reused high fd remains open.
- Parent `79bd8c6357819e65249cce1e8420b8f548dea004`: storage-file ASan/UBSan #47873458370 PASS, AI handoff #47873458472 PASS; Process #47873458141, HTTPD #47873458345, AP/router #47873458347, 802.1x #47873458211 and MiniUPnP #47873458231/#47873458342/#47873458474 PASS. USB #47873458545, NVRAM #47873458454 and XY-C1 #47873458196 were still in progress.
- Exact-head sanitizer, hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Sync storage publication directories

- The staged file itself was already `fsync()`ed before `renameat()` or `linkat()`, but the containing directory was not synced after changing its entries. A power loss could therefore lose a newly published name or resurrect the private temporary link even though the file data had been flushed.
- Added a bounded `storage_file_ops_fsync()` helper (eight consecutive `EINTR` retries) and use it for the staged file plus the parent directory after successful rename or link-and-temp-unlink. Non-`EINTR` sync errors are propagated.
- Once rename/link succeeds, the requested destination is already visible. If parent-directory fsync then fails, return its error and explicitly report durability as unknown; do not pretend the publication rolled back. The regression asserts that destination visibility is retained and the private temporary name is absent.
- Deterministic directory-only fsync injection covers eight interruptions then success and nine interruptions then bounded `EINTR`, separately for both replace/rename and no-replace link/unlink publication.
- Kernel 4.4 source inspection confirms directory fsync operations for JFFS2, UBIFS, ext2, FAT/VFAT and YAFFS2; FUSE implements `fuse_dir_fsync()` and forwards directory sync to its userspace server. An FUSE/network backend that reports a sync error remains an error (no silent downgrade); actual `/mnt/aria` mount/backend behavior still requires device-level verification.
- Parent main: `1fbb3d2993b1ae8819760002b33cabd0773ccc73`. Exact-head storage-file sanitizer and AI handoff Actions are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Verify EINTR retry budget resets after partial writes

- Extended the pipe-output regression so the first three-byte short write is preceded by eight injected `EINTR` results, then the next write is also preceded by a fresh eight-interruption burst.
- The adapter re-arms that second burst only after the first positive short write. The test asserts all sixteen interruptions were retried, the second burst does not exceed the reset budget, and the original pipe payload remains exact.
- Parent `39e04de8c270edada4e2f99b52945826bf238371` introduced the execvp descriptor-reuse test; exact-head storage-file, USB hotplug, AI handoff and sibling workflows were pending at observation.
- This commit's exact-head storage-file ASan/UBSan and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Avoid double-close after failed storage exec

- Review of the TLS-fd rollback change found that temporary high-numbered config/session/log descriptors were closed before `execvp()`, but their numeric values remained in `opened[]`. Because an `execvp()` failure now reaches common cleanup, that cleanup could close the stale numbers a second time after libc had reused one.
- The handoff loop now sets each `opened[]` slot to `-1` immediately after closing it. A test-only `execvp` shim deliberately allocates a fresh descriptor at the released high-numbered slot and returns `ENOENT`; the regression verifies that descriptor remains open while fd5/fd6 TLS flags are restored.
- Parent `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file, USB hotplug, AI handoff, NVRAM, Process, HTTPD, AP/router, 802.1x and MiniUPnP workflows PASS. XY-C1 firmware build remained IN_PROGRESS at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and AI handoff checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore TLS descriptor flags when storage exec fails

- Audited `storage_file_ops_exec(..., preserve_tls_fds=1)`: it cleared `FD_CLOEXEC` on inherited TLS certificate/key descriptors 5/6 before opening the managed config/session. If either open, permission change, descriptor installation, or the final execvp failed, the function returned with those original descriptors still inheritable. A caller that continued or launched another child could unintentionally disclose certificate/key handles.
- Snapshot both original descriptor flags before changing either descriptor, then restore every successfully modified flag through the common failure path. A restore failure takes precedence over the earlier operation error so the caller is not told only about the less serious initial failure.
- Added fork-isolated regressions for both a missing config (failure after TLS flags are temporarily cleared) and a missing executable (failure after all descriptor installation and execvp). Both assert that fd5/fd6 retain their original FD_CLOEXEC flags and the original ENOENT.
- Parent `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: the partial-output-write regression was added to the storage-file host suite. Its exact-head storage-file ASan/UBSan #47870553662, AI handoff #47870553610 and sibling Actions were in progress at checkpoint preparation; the preceding cleanup parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4` passed storage-file #47869971853, USB #47869971904 and AI #47869971876.
- This follow-up's exact-head storage-file, USB hotplug and AI handoff checks are pending. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Cover partial writes in storage-file pipe output

- Added a dedicated host-test adapter option that caps each helper output write to three bytes and counts actual short writes.
- Exercised `storage_file_ops_read()` against a pipe, drained the complete stream, and asserted that multiple short writes reproduce the original file byte-for-byte. This covers the descriptor-safe file-to-stdout path used by the storage CLI.
- Parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file #47869971853 PASS; USB hotplug #47869971904 PASS, including Aria2, Transmission, Optware and MTD checks; AI handoff #47869971876 PASS. XY-C1 and NVRAM were in progress at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Retry interrupted staged-file cleanup

- Added a bounded `unlinkat(EINTR)` helper for temporary-file removal after staged publication, rollback, and failed post-open validation. It retries eight consecutive interruptions and treats `ENOENT` as already-cleaned success.
- Added deterministic fault injection proving an exhausted source copy preserves an existing destination while temporary cleanup survives two interruptions, and that no-replace publication removes its temporary hardlink after transient unlink interruption.
- The change extends the shared storage-file transaction path without altering the existing `STORAGE_FILE_OPS_TEST_IO` isolation from the unrelated CLI test.
- Exact-head storage-file ASan/UBSan, USB hotplug, AI handoff and sibling Actions are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Scope storage-copy fault injection to its host test

- USB storage hotplug run #47868459507 on exact head `e620b55657101951748627bbf0b68449759f87d3` passed the corrected Aria2 pinned-directory source check, then failed linking `storage_file_ops_test_cli.c`: the generic `STORAGE_FILE_OPS_TEST` flag exposed read/write wrapper references in a second test translation unit that did not define them.
- Split test hook selection: existing before-open/before-publish hooks remain under `STORAGE_FILE_OPS_TEST`, while syscall fault injection uses the narrower `STORAGE_FILE_OPS_TEST_IO` flag enabled only by `storage_file_ops.c`. The CLI test keeps real libc `read/write` and no longer gains unresolved wrapper symbols.
- This follows the bounded read/write EINTR fix and preserves its four runtime injection cases. Exact-head USB storage, Aria2 path confinement and AI handoff Actions must be verified on this follow-up SHA.
- Parent main: `e620b55657101951748627bbf0b68449759f87d3`. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Align Aria2 storage symlink contract with pinned walker

- Exact-head USB storage hotplug run #47867876772 on `34b1fdd03a6e4e57baddff18ea2138fa3500d302` failed at its Aria2 static source contract after all preceding hotplug/storage probes passed. The test still required `openat(dirFd, ...)` and `mkdirat(dirFd, ...)`, but the current hardened helper advances `current` from `duplicateCloseOnExec(rootFd)` and performs both operations relative to that descriptor.
- Updated the contract to require the actual `current` calls and explicitly require initialization from the pinned root, preserving the descriptor-relative security check instead of weakening it.
- On the same exact head, the bounded storage-copy ASan/UBSan regression #47867876453 and AI archive/handoff check #47867876834 passed; Process, AP/router, 802.1x, and MiniUPnP siblings also passed. HTTPD, NVRAM inventory and XY-C1 firmware workflows were still in progress at observation time.
- Parent main: `34b1fdd03a6e4e57baddff18ea2138fa3500d302`. This follow-up's USB hotplug and relevant sibling Actions must be checked on its own exact SHA. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Bound storage file-copy EINTR retries

- `storage_file_ops_copy_fd()` feeds atomic config and secret publication through `storage_file_ops_stage()`. Both source reads and destination writes previously retried `EINTR` forever, so repeated signal interruption could pin a privileged startup/configuration worker indefinitely.
- Bound consecutive no-progress interruptions to eight independently for reads and writes; successful byte progress resets the relevant retry budget. Exhaustion returns the original `EINTR`, allowing the staging caller to abort and remove its unpublished temporary file.
- Added deterministic syscall adapters to the existing storage-file host test. It injects eight interruptions then proves success, and injects nine then proves fail-closed `EINTR`, for both read and write paths.
- Archive-index correction parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixes the record count for part-065. Its AI handoff run #47867160672 and five relevant sibling workflows all PASS; Aria2's independent mkdirat regression on parent `ce0dea19e8006744a8457e957558bd5f69f82acd` passed run #47866370326.
- Exact-head storage-file and AI handoff checks for this slice are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct the dated-record count for dev-log archive part 065

- Exact-head AI handoff run #47866370323 on `ce0dea19e8006744a8457e957558bd5f69f82acd` failed at archive integrity validation: the index said 101 records but the validator counted 100 date-stamped entries.
- Inspection found 100 records matching the archive's required `^## YYYY-MM-DD` heading contract, plus one undated `## Procfs cmdline read semantics` subheading nested in a dated process-identity record. The shard byte count and Git blob SHA were already correct; no archive content was lost.
- Corrected both count fields in `docs/dev-log/INDEX.md` to 100. Aria2 run #47866370326 was still in progress at the time of this correction; its independent exact-head result remains to be checked.
- Parent main: `ce0dea19e8006744a8457e957558bd5f69f82acd`. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Verify Aria2 mkdirat retry after EINTR

- Added a host C++ probe that interposes `mkdirat()`, injects exactly one `EINTR`, then calls the real syscall. It drives `pinnedpath::openFile(createParents=true)` under fd7 and requires the helper to retry once, create the missing directory, and return a regular singly-linked file descriptor.
- The probe verifies the retry count and the created file's type, link count and final size. This protects the generic walker behavior now shared by the downloader.
- Parent main: `29314362c9a26cad81caba57cca7789b18e7ad0c`. Exact-head Aria2 host and MIPS/uClibc link checks are pending; the corrected fd7/fd9 root-alias fix `472d02d` passed exact-head Aria2 run #47864256676. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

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

- The exact-head USB hotplug job failed at `run_transmission_config_failure publish`: the test expected `STORAGE_TEST_MV_STATUS=9` to make the Transmission settings publisher fail, but the shared host CLI's injection adapter returned early for every leaf except `aria2.conf`.
- Updated the adapter allowlist to accept both `aria2.conf` and `settings.json`, keeping all injected failures scoped to those two settings files. The existing lifecycle regression now reaches the real Transmission failure-handling branch instead of accidentally running with an uninjected success path.
- Parent `778a6d745d5bc8392a64fe033b0d5792c09014ff`: storage-file #47877559761 PASS and AI handoff #47877560062 PASS; USB hotplug #47877559949 failed at the test-harness mismatch described above. The exact-head USB rerun must pass before treating this contract as verified.
- Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Make ensure and ensure-dir creations durable

- Audited direct callers: Aria2 uses `storage_file_ops ensure` for `incomplete.lst`, and Transmission uses `ensure-dir` for its private runtime directory. Both creation paths previously returned success without syncing the created inode/directory entry.
- `ensure` now fsyncs the validated regular file and pinned parent directory on both new and existing paths. Existing-path calls re-attempt parent sync after a prior unconfirmed result.
- `ensure-dir` now fsyncs the mode-hardened child directory and its parent; repeated calls re-sync both to make transient sync failures recoverable. Directory-only unsupported statuses use the explicit `EINVAL`/`EOPNOTSUPP`/`ENOSYS` CIFS/FUSE compatibility policy; file-data fsync remains strict.
- Added host fault injection for file and directory fsync EINTR retries, existing-path resync, file/parent EIO propagation and retry, and child/parent directory sync with EIO recovery.
- Parent `03bcf88fb499f45410e326a01b46a01fa6871175` Process inventory #47876729662 PASS; Aria2 path confinement #47876729409 and USB hotplug #47876729654 were in progress when observed; exact-head sanitizer and AI handoff Actions must be checked. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Preserve storage compatibility without directory fsync

- Kernel 4.4 inspection found CIFS directory operations have no `.fsync` callback; VFS `vfs_fsync_range()` returns `EINVAL` when the callback is absent. FUSE provides `fuse_dir_fsync()`, but a userspace server may report that directory sync is unsupported with `ENOSYS` or `EOPNOTSUPP`.
- Keep staged-file `fsync()` mandatory, and keep the bounded eight-`EINTR` parent sync. Only after publication, treat explicit unsupported-directory statuses (`EINVAL`, `EOPNOTSUPP`, `ENOSYS`) as best-effort compatibility success. Real errors such as `EIO` and exhausted `EINTR` still propagate because the destination is already visible and crash durability is uncertain.
- Added deterministic host cases: unsupported `EINVAL` after link, `ENOSYS` after rename, and `EOPNOTSUPP` after link are tolerated; `EIO` after rename remains a reported failure while the destination stays visible and the private temporary name is absent. Existing eight/nine-`EINTR` retry/exhaustion cases remain for both link and rename.
- Exact parent `786787b1e486617d8a13e3084b80bfd4fb8a63a5`: storage-file leaf/no-follow run #47875238776 PASS and AI handoff #47875238826 PASS. USB storage hotplug #47875238681, XY-C1 #47875238566, NVRAM #47875238651, HTTPD #47875238601 and Process #47875238774 were still in progress/pending at inspection; AP/router #47875238700, 802.1x #47875238617 and MiniUPnP #47875238920/#47875238677/#47875238564 PASS.
- This commit's exact-head storage-file sanitizer and AI handoff workflows remain to be checked. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Roll back all fixed child descriptors after exec failure

- Extended the transactional descriptor handoff from fd3-only `exec_leaf` to `storage_file_ops_exec()`: before opening managed files, it duplicates only the inherited slots the selected mode will replace or close (fd3/fd4 always; fd5 for an explicit log or non-TLS no-log mode).
- Each successful `dup2()` and the optional no-log fd5 close is tracked. If setup or `execvp()` returns, the helper restores prior descriptor identity and exact `FD_CLOEXEC` flags, or restores originally closed slots to EBADF. Backups are CLOEXEC, so successful exec does not leak them.
- Added fork-isolated tests for both a three-file handoff that replaces fd3/fd4/fd5 and a two-file no-log handoff that closes fd5; both inject execvp failure and verify all three original descriptors and flags survive, while the high-fd reuse probe remains open.
- Parent `be25afc1a1387cfb982581855c3a4073836fe61e`: storage-file ASan/UBSan #47874290010 PASS and AI archive-integrity #47874290550 PASS; Process #47874290033, HTTPD #47874290083, AP/router #47874290167, 802.1x #47874290018 and MiniUPnP #47874290139/#47874290013/#47874290712 PASS. USB #47874290210 and XY-C1 #47874290253 were in progress at last observation; NVRAM #47874290100 later completed PASS.
- Exact-head sanitizer, USB hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore fd3 after failed exec-leaf handoff

- `storage_file_ops_exec_leaf()` previously returned directly after a failed `execvp()`, leaving fd3 pointed at the managed log file and its close-on-exec bit cleared. Setup failure after `dup2()` could leave the same replacement behind.
- The helper now snapshots fd3 before opening the managed leaf, using a close-on-exec duplicate when fd3 originally existed. On any returned failure it restores the original fd3 inode and exact descriptor flags, or re-closes fd3 if the slot was originally absent. The backup stays close-on-exec so a successful child exec does not inherit an extra copy.
- Added fork-isolated tests for both pre-existing and initially closed fd3, forcing `execvp()` to fail with `ENOENT`; the tests assert original fd identity/`FD_CLOEXEC` or `EBADF`, and verify the exec test shim's reused high fd remains open.
- Parent `79bd8c6357819e65249cce1e8420b8f548dea004`: storage-file ASan/UBSan #47873458370 PASS, AI handoff #47873458472 PASS; Process #47873458141, HTTPD #47873458345, AP/router #47873458347, 802.1x #47873458211 and MiniUPnP #47873458231/#47873458342/#47873458474 PASS. USB #47873458545, NVRAM #47873458454 and XY-C1 #47873458196 were still in progress.
- Exact-head sanitizer, hotplug and archive-integrity checks are pending; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Sync storage publication directories

- The staged file itself was already `fsync()`ed before `renameat()` or `linkat()`, but the containing directory was not synced after changing its entries. A power loss could therefore lose a newly published name or resurrect the private temporary link even though the file data had been flushed.
- Added a bounded `storage_file_ops_fsync()` helper (eight consecutive `EINTR` retries) and use it for the staged file plus the parent directory after successful rename or link-and-temp-unlink. Non-`EINTR` sync errors are propagated.
- Once rename/link succeeds, the requested destination is already visible. If parent-directory fsync then fails, return its error and explicitly report durability as unknown; do not pretend the publication rolled back. The regression asserts that destination visibility is retained and the private temporary name is absent.
- Deterministic directory-only fsync injection covers eight interruptions then success and nine interruptions then bounded `EINTR`, separately for both replace/rename and no-replace link/unlink publication.
- Kernel 4.4 source inspection confirms directory fsync operations for JFFS2, UBIFS, ext2, FAT/VFAT and YAFFS2; FUSE implements `fuse_dir_fsync()` and forwards directory sync to its userspace server. An FUSE/network backend that reports a sync error remains an error (no silent downgrade); actual `/mnt/aria` mount/backend behavior still requires device-level verification.
- Parent main: `1fbb3d2993b1ae8819760002b33cabd0773ccc73`. Exact-head storage-file sanitizer and AI handoff Actions are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Verify EINTR retry budget resets after partial writes

- Extended the pipe-output regression so the first three-byte short write is preceded by eight injected `EINTR` results, then the next write is also preceded by a fresh eight-interruption burst.
- The adapter re-arms that second burst only after the first positive short write. The test asserts all sixteen interruptions were retried, the second burst does not exceed the reset budget, and the original pipe payload remains exact.
- Parent `39e04de8c270edada4e2f99b52945826bf238371` introduced the execvp descriptor-reuse test; exact-head storage-file, USB hotplug, AI handoff and sibling workflows were pending at observation.
- This commit's exact-head storage-file ASan/UBSan and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Avoid double-close after failed storage exec

- Review of the TLS-fd rollback change found that temporary high-numbered config/session/log descriptors were closed before `execvp()`, but their numeric values remained in `opened[]`. Because an `execvp()` failure now reaches common cleanup, that cleanup could close the stale numbers a second time after libc had reused one.
- The handoff loop now sets each `opened[]` slot to `-1` immediately after closing it. A test-only `execvp` shim deliberately allocates a fresh descriptor at the released high-numbered slot and returns `ENOENT`; the regression verifies that descriptor remains open while fd5/fd6 TLS flags are restored.
- Parent `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file, USB hotplug, AI handoff, NVRAM, Process, HTTPD, AP/router, 802.1x and MiniUPnP workflows PASS. XY-C1 firmware build remained IN_PROGRESS at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and AI handoff checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore TLS descriptor flags when storage exec fails

- Audited `storage_file_ops_exec(..., preserve_tls_fds=1)`: it cleared `FD_CLOEXEC` on inherited TLS certificate/key descriptors 5/6 before opening the managed config/session. If either open, permission change, descriptor installation, or the final execvp failed, the function returned with those original descriptors still inheritable. A caller that continued or launched another child could unintentionally disclose certificate/key handles.
- Snapshot both original descriptor flags before changing either descriptor, then restore every successfully modified flag through the common failure path. A restore failure takes precedence over the earlier operation error so the caller is not told only about the less serious initial failure.
- Added fork-isolated regressions for both a missing config (failure after TLS flags are temporarily cleared) and a missing executable (failure after all descriptor installation and execvp). Both assert that fd5/fd6 retain their original FD_CLOEXEC flags and the original ENOENT.
- Parent `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: the partial-output-write regression was added to the storage-file host suite. Its exact-head storage-file ASan/UBSan #47870553662, AI handoff #47870553610 and sibling Actions were in progress at checkpoint preparation; the preceding cleanup parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4` passed storage-file #47869971853, USB #47869971904 and AI #47869971876.
- This follow-up's exact-head storage-file, USB hotplug and AI handoff checks are pending. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Cover partial writes in storage-file pipe output

- Added a dedicated host-test adapter option that caps each helper output write to three bytes and counts actual short writes.
- Exercised `storage_file_ops_read()` against a pipe, drained the complete stream, and asserted that multiple short writes reproduce the original file byte-for-byte. This covers the descriptor-safe file-to-stdout path used by the storage CLI.
- Parent `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file #47869971853 PASS; USB hotplug #47869971904 PASS, including Aria2, Transmission, Optware and MTD checks; AI handoff #47869971876 PASS. XY-C1 and NVRAM were in progress at observation time.
- Exact-head storage-file ASan/UBSan, USB hotplug and archive-integrity checks are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Retry interrupted staged-file cleanup

- Added a bounded `unlinkat(EINTR)` helper for temporary-file removal after staged publication, rollback, and failed post-open validation. It retries eight consecutive interruptions and treats `ENOENT` as already-cleaned success.
- Added deterministic fault injection proving an exhausted source copy preserves an existing destination while temporary cleanup survives two interruptions, and that no-replace publication removes its temporary hardlink after transient unlink interruption.
- The change extends the shared storage-file transaction path without altering the existing `STORAGE_FILE_OPS_TEST_IO` isolation from the unrelated CLI test.
- Exact-head storage-file ASan/UBSan, USB hotplug, AI handoff and sibling Actions are pending; full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Scope storage-copy fault injection to its host test

- USB storage hotplug run #47868459507 on exact head `e620b55657101951748627bbf0b68449759f87d3` passed the corrected Aria2 pinned-directory source check, then failed linking `storage_file_ops_test_cli.c`: the generic `STORAGE_FILE_OPS_TEST` flag exposed read/write wrapper references in a second test translation unit that did not define them.
- Split test hook selection: existing before-open/before-publish hooks remain under `STORAGE_FILE_OPS_TEST`, while syscall fault injection uses the narrower `STORAGE_FILE_OPS_TEST_IO` flag enabled only by `storage_file_ops.c`. The CLI test keeps real libc `read/write` and no longer gains unresolved wrapper symbols.
- This follows the bounded read/write EINTR fix and preserves its four runtime injection cases. Exact-head USB storage, Aria2 path confinement and AI handoff Actions must be verified on this follow-up SHA.
- Parent main: `e620b55657101951748627bbf0b68449759f87d3`. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Align Aria2 storage symlink contract with pinned walker

- Exact-head USB storage hotplug run #47867876772 on `34b1fdd03a6e4e57baddff18ea2138fa3500d302` failed at its Aria2 static source contract after all preceding hotplug/storage probes passed. The test still required `openat(dirFd, ...)` and `mkdirat(dirFd, ...)`, but the current hardened helper advances `current` from `duplicateCloseOnExec(rootFd)` and performs both operations relative to that descriptor.
- Updated the contract to require the actual `current` calls and explicitly require initialization from the pinned root, preserving the descriptor-relative security check instead of weakening it.
- On the same exact head, the bounded storage-copy ASan/UBSan regression #47867876453 and AI archive/handoff check #47867876834 passed; Process, AP/router, 802.1x, and MiniUPnP siblings also passed. HTTPD, NVRAM inventory and XY-C1 firmware workflows were still in progress at observation time.
- Parent main: `34b1fdd03a6e4e57baddff18ea2138fa3500d302`. This follow-up's USB hotplug and relevant sibling Actions must be checked on its own exact SHA. Full firmware/TRX and physical-router L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Bound storage file-copy EINTR retries

- `storage_file_ops_copy_fd()` feeds atomic config and secret publication through `storage_file_ops_stage()`. Both source reads and destination writes previously retried `EINTR` forever, so repeated signal interruption could pin a privileged startup/configuration worker indefinitely.
- Bound consecutive no-progress interruptions to eight independently for reads and writes; successful byte progress resets the relevant retry budget. Exhaustion returns the original `EINTR`, allowing the staging caller to abort and remove its unpublished temporary file.
- Added deterministic syscall adapters to the existing storage-file host test. It injects eight interruptions then proves success, and injects nine then proves fail-closed `EINTR`, for both read and write paths.
- Archive-index correction parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixes the record count for part-065. Its AI handoff run #47867160672 and five relevant sibling workflows all PASS; Aria2's independent mkdirat regression on parent `ce0dea19e8006744a8457e957558bd5f69f82acd` passed run #47866370326.
- Exact-head storage-file and AI handoff checks for this slice are pending. Full firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct the dated-record count for dev-log archive part 065

- Exact-head AI handoff run #47866370323 on `ce0dea19e8006744a8457e957558bd5f69f82acd` failed at archive integrity validation: the index said 101 records but the validator counted 100 date-stamped entries.
- Inspection found 100 records matching the archive's required `^## YYYY-MM-DD` heading contract, plus one undated `## Procfs cmdline read semantics` subheading nested in a dated process-identity record. The shard byte count and Git blob SHA were already correct; no archive content was lost.
- Corrected both count fields in `docs/dev-log/INDEX.md` to 100. Aria2 run #47866370326 was still in progress at the time of this correction; its independent exact-head result remains to be checked.
- Parent main: `ce0dea19e8006744a8457e957558bd5f69f82acd`. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Verify Aria2 mkdirat retry after EINTR

- Added a host C++ probe that interposes `mkdirat()`, injects exactly one `EINTR`, then calls the real syscall. It drives `pinnedpath::openFile(createParents=true)` under fd7 and requires the helper to retry once, create the missing directory, and return a regular singly-linked file descriptor.
- The probe verifies the retry count and the created file's type, link count and final size. This protects the generic walker behavior now shared by the downloader.
- Parent main: `29314362c9a26cad81caba57cca7789b18e7ad0c`. Exact-head Aria2 host and MIPS/uClibc link checks are pending; the corrected fd7/fd9 root-alias fix `472d02d` passed exact-head Aria2 run #47864256676. Full firmware/TRX and physical-router validation remain NOT VERIFIED.

---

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
