## 2026-12-08 06:49 CST (UTC+8) — Preserve the original host localtime across Optware lifecycle

- The host timezone path was atomically replaced with `/opt/etc/localtime`, but failed-setup rollback and normal teardown removed `/etc/localtime` instead of restoring its pre-mount file or symlink. When the Optware source was an Entware-managed symlink (which startup deliberately leaves alone), teardown still unconditionally deleted the untouched host path.
- Add a stable same-directory `.optware-backup` for an existing regular file/symlink and an exclusive `.optware-absent` marker for an originally missing path. Recover interrupted prior transactions before a new mount, restore the original entry on failed setup and only after confirmed unmount, and leave unmanaged localtime entries untouched when no Optware state exists. Backup paths remain in tmpfs `/etc` for the lifetime of the mount and are shared across separate mount/teardown processes.
- Add regressions for symlink-object preservation, initially absent paths, failed mount rollback, normal teardown, failed restore retry, and unmanaged localtime preservation. Static contracts pin the save/restore helpers and both caller paths.
- Parent main: `6e0624e17d19059f86cca2f3a462a7df1606f538`. Exact-head Storage hotplug #47937285239 had all Optware host and firmware BusyBox 1.24.2 ash steps PASS; its deferred child-result step was pending. Process inventory/lifecycle #47937285150 had its Optware shell/checker step PASS and RWFS checks pending. No local tests were run; exact-head CI is required for this transaction. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:44 CST (UTC+8) — Keep Optware rollback test doubles active

- Exact-head Storage #47936823281 and Process #47936823235 failed in `optware_lifecycle_startup.sh` after the prior home-link regression was added. The test re-sourced the production helper immediately before the new injected-rename case, overwriting its `optware_lifecycle_umount_opt()` stub; the test then invoked real `umount /opt` and failed because the fixture has no mounted `/opt`.
- Move the helper reload after the injected rollback case so the test retains its mocked swap/unmount/lock functions; reload still occurs before subsequent updater assertions. This corrects the regression harness, not production behavior.
- Exact SHA `752f0baa714a71aee38cc23138d249450c7dd448` has Process and Storage runs in progress, with XY-C1 at firmware Build when last checked. The `ln -sT` staging-race correction and this mock-order repair require fresh exact-head validation. No local test was run; L4 remains NOT VERIFIED.

---

## 2026-12-08 06:43 CST (UTC+8) — Reject directory races at the Optware host-link staging path

- The shared host-link publisher used plain `ln -s` for its predictable PID-scoped sibling stage. A directory created after the absence check could be treated as a destination container; the subsequent rename could publish that directory instead of the intended symlink.
- Switch stage creation to BusyBox-supported `ln -sT`, matching the existing service-hook publisher. Add a deterministic injected staging-directory race and pin the target-only invocation and regression marker in the static contract.
- Parent main: `d8fbae275b164683f21d368fb789102ef7cf58c9`. Its exact-head Process, Storage and XY-C1 runs had been dispatched but were queued/in progress at last inspection; no results are carried forward here. This GitHub-only session did not execute local tests. Exact-head regression and firmware validation are required; hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:40 CST (UTC+8) — Publish Optware home link without destructive unlink

- `opt-mount.sh` removed `/home/admin` before creating its replacement and then used `ln -sf` without target-only semantics. A failed link operation could discard the previous host entry; a destination directory appearing between unlink and link could make BusyBox create the link inside that directory and falsely report success.
- Generalize the existing same-directory staged publisher as `optware_lifecycle_publish_host_link()`. Use it for initial `/home/admin -> /opt/home/admin` publication and for rollback to `/home/root`; set the changed flag only after successful publication. A failed rollback rename now preserves the existing link and reports rollback failure instead of unlinking it.
- Add startup regression coverage for directory-valued home targets and injected rollback rename failure; extend the semantic source contract to require atomic caller use and forbid remove-first replacement. Exact-head parent evidence: Storage hotplug #47936105880 PASS, including the firmware BusyBox 1.24.2 ash Optware startup/teardown regressions; Process lifecycle Optware step #47936106503 PASS (the broader Process workflow was still running). AI handoff #47936106114 PASS. XY-C1 #47936105929 is still IN_PROGRESS before Build, so no L3 claim.
- Parent main: `c1c9793974c1fd3a7813a958d5a0b10d78b6aaaa` (the intervening RWFS/UBI erase-safety commit is retained unchanged). This GitHub-only session did not execute local tests. Exact-head Process, Storage and XY-C1 Actions for this commit must be checked; L4 remains NOT VERIFIED.

---

## 2026-12-08 06:34 CST (UTC+8) — Scope Optware host localtime staging by process

- `optware_lifecycle_publish_localtime_link()` used the same literal `.optware-link.$` staging path for every invocation. A stale path or concurrent caller could block a later mount's timezone publication. Scope the sibling stage to the shell PID (`.$$`) to match the existing Optware host-link publisher convention.
- Extend the startup regression with a stale legacy-name sentinel, and verify rename-failure and raced-directory cleanup against the PID-scoped staging path. The static source contract pins the process-scoped name and regression marker.
- Parent main: `24ba334e73a76d191cf81d7b0d85d86c76e2380b`. No local checkout/test execution is available through this GitHub-only session. Exact-head Process lifecycle, Storage hotplug and XY-C1 push Actions must validate this commit; prior XY-C1 #47934652422 is still IN_PROGRESS at Build on the parent SHA and does not validate this correction. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Publish Optware host localtime link with atomic rename

- `opt-mount.sh` called `ln -sf /opt/etc/localtime /etc/localtime` directly. BusyBox `ln` can interpret an existing/raced destination directory as a container when `-T` is absent, and `-f` unlinks the previous destination before the symlink syscall succeeds. This leaves the host timezone path with weaker destination semantics than the already-hardened Optware service-link and teardown publishers.
- Added `optware_lifecycle_publish_localtime_link()`: create the symlink beside the destination, then publish using BusyBox `mv -fT`; a failed rename removes only its private stage and leaves the previous host timezone file intact. The mount caller now uses this helper only for a regular or legacy-missing Optware source; managed symlinks remain untouched.
- Added regression cases for successful replacement, injected rename failure preserving the last-good file, and a directory created at the destination between staging and rename. The static checker pins same-directory staging, `mv -fT` and production-caller use. Exact-head Process/Storage/XY CI for this commit remains pending; no L3 claim. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Make Optware checker helper slicing delimiter-independent

- Review of the checker-only commit `4e6bb05aa56e88aa635702615dda05fa628b62e9` caught that its Python string searched for a double-escaped newline delimiter; the next exact-head run was still in progress, so no result was assumed. Replaced that search with the stable following helper comment, preserving bounded extraction without newline-escape ambiguity.
- The previous exact-head 653 process job #47933380827 had all Optware shell regressions PASS, including the tri-state Entware timezone symlink cases, and failed only at the checker NameError from the undefined `function_body`. Exact-head Process run #47933931693 for the first checker repair is in progress at last poll; this commit triggers a fresh run that must be checked.
- XY-C1 #47933380884 for production SHA `65354b51161aea03c7a923e9f7760bc39ca76cef` remains IN_PROGRESS at Build stage; TRX/artifact pending. No L3 claim. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Repair Optware localtime source-contract checker

- Exact main `65354b51161aea03c7a923e9f7760bc39ca76cef`: Process lifecycle #47933380827 ran the Optware startup/teardown shell regressions successfully, including the Entware-managed symlink, external symlink, directory, regular-file and missing-file cases. It failed only after those tests because `scripts/check_optware_lifecycle_lock.py` called undefined `function_body` at line 119.
- Replaced that nonexistent extractor with a bounded slice around the named helper and retained assertions for its symlink status and delegated path validation. This follow-up changes only the checker and handoff/log records; a new exact-head run must still verify the repair.
- Exact 653 Storage hotplug #47933380763, AI handoff #47933380933, process inventory #47933380847, HTTPD #47933380919, 802.1x #47933380792 and MiniUPnP select/NFQUEUE/UDP #47933380910/#47933380744/#47933381092 PASS. XY-C1 #47933380884 remains IN_PROGRESS after host validation/input detection; Build, TRX and artifact upload pending. No L3 claim; backup branch unchanged and hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Preserve valid Entware localtime symlinks safely

- Review of the strict localtime guard in `f33f640` found a compatibility problem before claiming CI: Entware's generic installer intentionally creates `/opt/etc/localtime -> /etc/localtime`, and its timezone guide also documents links into `/opt/share/zoneinfo`. The firmware BusyBox config disables the `readlink` applet, so the shell cannot safely resolve arbitrary links.
- Replaced the all-symlink rejection with `optware_lifecycle_localtime_source_state()`: state 0 permits a regular or legacy-missing leaf to use the existing host-link behavior; state 2 preserves any Optware-managed symlink without changing host `/etc/localtime`; state 1 rejects invalid non-symlink leaves/parents. This avoids a host-to-Optware symlink loop and prevents an arbitrary removable-media link from becoming a host path.
- Added source-state regressions for the standard host back-reference, an external symlink, a directory leaf, a regular file and missing-file compatibility. Updated the caller contract to require host-link publication only for state 0. Exact-head Process lifecycle, Storage hotplug, AI handoff and XY-C1 runs for this correction are pending; no new CI/L3 result is claimed.
- The first Optware localtime-guard commit is `f33f6407d12add582dee5b6038b0aa1cfce6e658`; this follow-up supersedes its overly strict source guard. Keep the backup branch unchanged; hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Validate Optware localtime before exposing host link

- `opt-mount.sh` linked `/etc/localtime` directly to `/opt/etc/localtime` even when the removable-media leaf was a symlink. That could redirect host timezone readers outside the mounted tree. Validate the source as a regular file before publishing the host link; the existing helper rejects symlinks, directories and other non-regular leaves. Missing leaf remains allowed for compatibility with legacy layouts.
- Extended the helper regression with an external sentinel and directory leaf, and pinned check-before-link ordering in `check_optware_lifecycle_lock.py`. Exact-head Process lifecycle/Optware Actions are pending; no CI result is claimed in this record.
- FRP exact host checks #47931520050 and AI handoff #47931519876 on main `670b2a9b168c50450b9c482577e0a8ff9b9bce43` PASS. XY-C1 #47931159829 on unchanged FRP product-source SHA `d8457e6eee1298a6b1fc78628214395c4cee7c44` remains IN_PROGRESS after firmware-input detection/host validation; Build, TRX and artifact upload pending. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Synchronize FRP static contract with target-only rename

- Exact main `d8457e6eee1298a6b1fc78628214395c4cee7c44`: FRP #47931159905 passed the paired config destination-directory race regression and every shell/caller test, then failed only because `scripts/check_frp_lifecycle.py` still required `mv -f` while production correctly uses BusyBox `mv -fT`. Corrected that stale assertion; the new exact-head FRP run must confirm the checker and complete workflow.
- AI handoff #47931159738 PASS. XY-C1 #47931159829 remains IN_PROGRESS on the unchanged FRP product-source tree; L3 remains pending until Build, TRX verification and artifact upload finish successfully. Other exact-head host siblings (HTTPD, Process inventory, MiniUPnP and 802.1x) have passed or are recorded separately.
- This is a checker/handoff follow-up only; it does not alter firmware production sources. Backup branch remains frozen and hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Reject FRP config publication into raced directories

- `frp_publish_staged_config()` and `frp_rollback_config_pair()` used plain `mv -f` after validating a configuration leaf. A directory created between validation and rename could be treated as a destination container; publication/rollback could falsely succeed with the config nested inside it and discard the last-good backup.
- Changed staged publication and both client/server backup restores to BusyBox-supported `mv -fT`. Extended `frp_config.sh` with a production-caller paired-publication race: inject a directory at the second target after preflight, require failure, restore the first target, preserve the second recovery backup, then complete recovery. The FRP source checker pins these guards.
- Parent main SHA: `77da88d68f314e2ec83ba56d17474e5645492eb1`. Its AI handoff workflow #47929844511 failed because the parent removed the required `## Current repository state` section; this checkpoint restores the heading and updates the exact ZeroTier firmware result. FRP lifecycle, AI handoff and XY-C1 checks for the commit containing this entry must be inspected on that exact HEAD. No L3 claim for the changed FRP source until XY-C1 Build, TRX and artifact upload all pass.

---

## 2026-12-07 — Verify procfs identity fixes, WAN teardown L3 and current XY-C1 boundary

- AdGuardHome's invalid `-s /proc/PID/cmdline` gate is removed; exact host checks passed after the live zero-size procfs fixture and checker synchronization. Exact production SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d` XY-C1 #47927196555 completed Build, TRX verification and artifact upload; artifact #16108761373 (12,964,448 bytes). L3 applies to e591.
- ZeroTier's equivalent `[ ! -s "$zt_match_cmdline" ]` gate is removed with a live procfs zero-size regression. Exact main `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`: lifecycle #47928330947 and Process inventory #47928331331 PASS; WAN route #47928330927, AI handoff #47928330931, 802.1x #47928330832, MiniUPnP select/UDP/NFQUEUE #47928331120/#47928331086/#47928331067 and HTTPD #47928331091 also PASS. XY-C1 #47928331409 remains IN_PROGRESS at Build XY-C1; TRX/artifact pending, so current-main L3 is not yet verified.
- WAN teardown's empty legacy management-name fix is no longer awaiting CI: exact WAN teardown #47686180522 PASS and exact-source XY-C1 #47686180396 passed Build, TRX and artifact upload on `822a448a0ee89b2614fefbae368eb6f7138180e0`. L3 for that source SHA; hardware L4 remains NOT VERIFIED.
- Main at this checkpoint: `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-07 — Remove ZeroTier procfs cmdline st_size gate

- `zerotier_process_matches()` incorrectly required `[ ! -s "$zt_match_cmdline" ]` to be false before reading argv. Linux procfs reports zero `st_size` for readable `/proc/<pid>/cmdline`, so the guard classified a real ZeroTier daemon as UNKNOWN.
- Removed only the size predicate; file/readability checks, exact NUL-delimited hexdump equality, empty/all-NUL handling, executable inode checks and pre/post start-time observations remain intact.
- Added a live procfs regression: obtain the test shell PID through the built-in `read` of `/proc/self/stat`, symlink the fixture cmdline to `/proc/<pid>/cmdline`, assert `st_size=0` and `-s` false, then require the production matcher to accept the expected argv via the test hexdump adapter. Updated the static checker to enforce absence of the invalid size gate and presence of the regression.
- Parent main: `296e8531ecc49a7049fbf93e40f5e74c5788d6e6`. Exact-head ZeroTier and XY-C1 validation is pending; no local full-suite or router result is claimed.

---

## 2026-12-07 — Align AdGuardHome config checker with actual DNS regression label

- Exact SHA `89e28900` passed the AdGuardHome process-identity workflow, including the corrected procfs zero-size fixture. The config-security workflow then failed in the source checker because its expected DNS regression marker omitted the `AdGuardHome` prefix and did not match the output emitted by the existing test.
- Updated only the static checker's expected marker to the actual test output. No production source or test behavior changed; exact-head config-security rerun required.

---

## 2026-12-07 — Correct AdGuardHome procfs regression fixture and align source checker

- Exact SHA `e591cf8d` revealed the new zero-size procfs test symlink target had lost one dollar sign during generated-text insertion, yielding `/proc/$/cmdline`; the test now gets its own PID using the shell builtin reading `/proc/self/stat`.
- The AdGuardHome config checker also retained an obsolete assumption that start-time parsing lived directly in `adg_read_process_start_time()`. It now checks that function's snapshot delegation and validates field 20 plus the procfs stat path in `adg_read_process_snapshot()`, while asserting that the invalid cmdline `-s` predicate remains absent.
- Exact e591 Actions: process identity #47927196405 failed at the malformed fixture; config-security #47927196524 failed at that stale source-contract assertion. The other sibling regressions passed. This correction has no product-source delta; exact-head Actions are required to close it.

---

## 2026-12-07 — Remove invalid procfs cmdline size check from AdGuardHome identity

- Linux `/proc/<pid>/cmdline` can be readable while its pseudo-file `st_size` remains zero. The production identity helper incorrectly required `[ -s ]` before running its existing exact NUL-delimited hexdump comparison, causing real AdGuardHome instances to be classified as UNKNOWN.
- Removed only the size test; readability, file-type, procfs disappearance handling and full argv comparison remain. Added a test fixture symlinked to live `/proc/$$/cmdline`, verifies `stat -L -c %s` is zero, and proves the identity helper accepts the expected byte stream without the invalid size gate.
- Parent main: `44d791baf029f32f99c66f45b8c55ff8cf54294c`. The test runs in the repository's AdGuardHome identity workflow; no local test result is claimed pending exact-SHA Actions.

---

## 2026-12-07 — Repair HTTPD FTP banner source-contract locator

- Exact SHA c2a6877a passed the Samba share-policy, FTP share-mode and passdb regressions, then HTTPD #47924704649 failed because the workflow searched for a standalone safety-predicate if statement.
- The production writer uses a combined NVRAM-status, unsafe-text and empty-value guard before emitting the banner. The workflow checker now validates that exact guard ordering and the final write within the existing FTP function slice.
- Workflow/checker-only change; production source is unchanged. Exact-head HTTPD validation required; no local or firmware result is claimed.

---

## 2026-12-07 — Normalize zerocd return assertions after tight() compaction

- On exact SHA `d181a880`, the shared checker advanced past the normalized usage-prefix assertion but USB modem, Firewall and Process runs then failed at `return EINVAL;`. The checker’s `tight()` helper removes all whitespace, including whitespace between tokens.
- Correct the source contract to require `returnEINVAL;` and reject `return0;`. The production C source is unchanged; earlier regression steps passed.
- Exact parent main: `f57d0a1c4cff9dd0e49ab70fd296c0c04a962da6`. Exact-SHA CI is required; no local test or firmware result is claimed.

---

## 2026-12-07 — Synchronize vsftpd transaction source contract in HTTPD workflow

- Exact SHA `b7709a70` exposed a stale assertion in `.github/workflows/httpd-security.yml`: the checker expected the older per-key `storage_read_integer_status()` call, while `write_vsftpd_conf()` already reads configuration from one NVRAM transaction via `storage_read_transaction_integer_status()`.
- Updated the workflow source contract to require the transaction-backed mode read and explicit transaction begin/end. The production source is unchanged; this is a checker-only repair.
- Exact-head HTTPD validation is required; no local run or firmware result is claimed.

---

## 2026-12-07 — Correct zerocd usage assertion after whitespace compaction

- The checker-only correction at `b7709a70` replaced the newline-sensitive C string assertion with a prefix containing spaces, but `tight()` removes all whitespace; the exact-SHA USB modem, Firewall and Process runs therefore still failed at the same checker line.
- Assert the normalized C usage token `Usage:%s[vid][pid]`, retaining the independent invalid-argc, `EINVAL`, no-success-return and SIGTERM handler checks. Product source is unchanged.
- Exact parent main: `b7709a70d1684e765313c5c9fe257dcc2cf07ff8`. Exact-SHA validation is required; no local test or firmware/TRX result is claimed.

---

## 2026-12-07 — Fix over-escaped zerocd usage assertion in shared source checker

- Exact-SHA failures on `827a7be` and its documentation-only child all stopped at the same `check_modem_wan_start_status.py:2098` assertion. The checker tried to compare the C usage diagnostic including its escaped newline; after source compaction that fragile expectation did not match. Firewall and Process regressions also execute this shared checker, so one assertion caused several workflows (including the XY-C1 host stage) to fail before their later checks.
- Replace the newline-sensitive token with the stable usage prefix while retaining explicit checks for the invalid-argument guard, `return EINVAL;` and no successful `return 0;`. No production source change is made in this checker-only repair.
- Exact parent main: `926fb886dd48ff906e5f0095224fbee729f2dfd9`. The new exact-SHA USB/Firewall/HTTPD/Process and XY-C1 runs must verify the correction; no local test or L3 result is claimed.

---

## 2026-12-07 — Return EINVAL for invalid zerocd arguments

- `zerocd_main()` printed its usage when called with an argument count other than three but returned zero, so the RC applet dispatcher reported success for a rejected invocation.
- Return `EINVAL` from the argument guard and extend the existing modem WAN startup source checker to assert the guard contains the usage diagnostic and nonzero error return.
- Parent main: `238b7a97ce8217950d1828c1243f15e63943c1fc`. Exact-head CI pending; no local compile or test is claimed.

---

## 2026-12-07 — Use async-signal-safe termination in zerocd SIGTERM handler

- `catch_sig_zerocd()` called `exit(0)` from a SIGTERM handler. The stdio flush and `atexit` execution performed by `exit()` are not async-signal-safe and can deadlock if the signal interrupts libc while one of those locks is held.
- Replace the handler's `exit(0)` with `_exit(0)`; `usb_modem.c` already includes `<unistd.h>`. This retains immediate successful termination without invoking unsafe userspace cleanup.
- Extend `check_modem_wan_start_status.py` to require the complete handler body to be exactly the SIGTERM guard and `_exit(0)`. The existing USB modem identity workflow path-filters and executes this checker.
- Parent main: `5925d1647993b2fb354781f0b396e1d5646345fa`. No local test or compile was run; exact-SHA USB modem/Process and XY-C1 checks remain pending.

---

## 2026-12-07 — Align service-lifecycle source checker with errno mapping

- Exact SHA `1ab45df8ba7b984d37093664ee2a600563ebe056` completed all Process lifecycle regression steps before failing in the final `check_process_lifecycle_integration.py` source boundary. The traceback was `ValueError: substring not found` at line 3811 because the checker still looked for `saved_errno=errno;` in `kill_services()`.
- The wrapper correctly computes `saved_errno=service_lifecycle_result_errno(result, errno)` after the stop transaction, then preserves that normalized errno across diagnostic process scans and snapshot release. The PID-file stop wrapper follows the same contract.
- Updated the integration checker to require errno reset before the operation, mapped errno capture before diagnostics, and restoration after release. C policy/source unchanged in this checker-only repair. Exact-head Process rerun required; no local test or L3/L4 result is claimed.

---

## 2026-12-07 — Correct Python syntax in service-lifecycle errno source checker

- Review of the new exact-head source checker found that the inserted wrapper assertions had accidentally used JavaScript `const` declarations inside a Python script. The lifecycle C helper and regression are unchanged; replace those declarations with valid Python assignments before the checker can run.
- Parent main: `4baa4bb4874d200d5d3d0e51cc6756fb577f2840`. The exact-parent Process lifecycle run #47916580920 and XY-C1 #47916581247 were in progress at last poll; no test or L3 result is inferred from that state.
- This is a checker-only follow-up. Exact SHA Actions must pass before the service-lifecycle errno slice is marked complete.

---

## 2026-12-07 — Normalize errno across service lifecycle stop/notify wrappers

- The service lifecycle policy returns explicit STOPPED/FAILED/UNKNOWN/TIMEOUT/CHANGED results, but public wrappers did not share one errno mapping. In particular, `kill_services_with_pidfiles()` left errno unchanged for invalid pointers, invalid empty pidfile paths and size overflows, so a caller inspecting both return status and errno could receive an unrelated stale error. Stop and notify wrappers also handled missing errno inconsistently.
- Add `service_lifecycle_result_errno()`: STOPPED clears errno; existing syscall errors are preserved; otherwise FAILED maps to EINVAL, UNKNOWN to EIO, CHANGED to EAGAIN and TIMEOUT to ETIMEDOUT. PID-file stop/notify wrappers now set explicit EINVAL/EOVERFLOW/ENOMEM on validation, size and allocation failures.
- Add GNU89-compatible policy regression coverage for the complete mapping and source integration assertions for the public wrappers. Parent main: `3097c6a4a5bd6bd5fe116bbc18ba59690ce6f6b7`. Exact-head Process/WAN/XY-C1 validation pending; no local test or L3/L4 result is claimed.

---

## 2026-12-07 — Synchronize USB modem NDIS identity source contracts

- Exact SHA `360892ad090810bacca953381d7f42f128bcba3a` exposed two stale source contracts after the NDIS UNKNOWN-versus-ABSENT fix. USB modem #47915440585 failed because `check_modem_module_reload.py` still required the old `modem_wan_start_status(node_selection_status, identity_status)` return expression. Firewall Startup #47915440604 failed because `check_modem_wan_start_status.py` applies `compact()` and its new branch tokens did not preserve the normalized single spaces.
- Update both checkers to verify the new order: discovery status is classified; UNKNOWN marks the WAN unit erroneous and returns the discovery error without clearing `ifname_t`; only confirmed `ENOENT` reaches the identity-clear statement.
- The USB workflow's earlier GNU89 modem identity and checked-node regressions passed. XY-C1 #47915440494 failed before firmware-input detection/build due to the upstream static checker. No local test, firmware L3 or router L4 result is claimed.

---

## 2026-12-07 — Preserve USB modem WAN identity when NDIS discovery is UNKNOWN

- `get_modem_ndis_ifname()` preserves non-ENOENT failures while probing `wwan*` and `weth*` metadata. `stop_wan_usbnet()` already treats such failures as UNKNOWN and refuses to pretend the interface is absent.
- `launch_wan_usbnet()` cleared the published WAN `ifname_t` before branching on the saved discovery status. A transient metadata/read error could therefore erase the last known interface identity even though the device might still be active, preventing later teardown from locating it.
- Added `modem_wan_ndis_node_identity_clear_allowed()`: only explicit `ENOENT` authorizes clearing. UNKNOWN now preserves the existing `ifname_t`, marks the WAN unit erroneous, logs the discovery status and returns the primary error. Confirmed absence retains the legacy identity-clear behavior.
- Added a truth-table regression for ENOENT/EACCES/EIO/EBUSY/success and source-contract checks enforcing the branch order and retention behavior. Exact-head USB modem workflow, siblings and XY-C1 Build/TRX/artifact are pending. No local test, firmware L3 or router L4 result is claimed.
- Parent main: `45d8efe0eee0376b18f86a7ba95e2b58756f3ae5`.

---

## 2026-12-07 — Make the WAN6 teardown policy header self-contained

- `wan6_teardown_policy.h` calls `strcmp()` but relied on `net_wan6.c` and the host fixture to include `<string.h>` first. The policy header now declares its own dependency; the fixture includes the header before other standard headers so its compile verifies header self-containment.
- The existing IPv6 service-type workflow already triggers on both changed paths in push and pull_request and compiles/runs the teardown policy regression with GNU89, `-Werror`, ASan and UBSan. The production/checker and XY-C1 exact-head Actions are required; no local tests ran.
- Parent main: `eb77f951724449b2ca1e88964e14b2757061e3ab`. L3 for the new source SHA and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Propagate ZeroTier identity staging cleanup failures

- `zerotier_prepare_identity()` installed an EXIT trap whose cleanup helper correctly changed its returned status to failure if removal of the private identity staging directory failed, but the trap action did not explicitly exit with that result. An earlier successful `exit 0` could therefore mask cleanup failure.
- The EXIT trap now captures the original shell status, disables itself to prevent recursion, invokes `zerotier_identity_cleanup`, captures its status and explicitly exits with it. Existing rollback/error statuses remain preserved; a successful publication with failed private-stage cleanup now returns failure.
- Added a regression that injects `rm -rf` failure for the identity stage after publication, verifies nonzero status and the intact published key pair, and checks that the recovery directory is retained. Updated the ZeroTier lifecycle source-contract checker to require the new trap and regression.
- Exact parent: `d2203fea0ef5a5fe614e01f3e3d187978de9c02e`. Exact-head ZeroTier lifecycle and XY-C1 firmware Actions are pending. No local shell test, firmware L3 or physical-router L4 result is claimed.

---

## 2026-12-07 — Match DHCP checker boundary to compacted C comments

- Exact SHA `2a10e1b57353d6c6f303b02d32e20f2190f06978` confirmed WAN route #47911551199 PASS and WAN DHCP callback #47911550879 PASS. USB modem #47911550881 and Firewall Startup #47911550929 failed in the shared checker; Process fail-closed #47911551160 reached the same failure.
- Root cause: `check_modem_wan_start_status.py` applies `compact()`, which collapses whitespace runs to one space, while the previous repair incorrectly expected a whitespace-free comment. Match the actual compacted comment text instead. This updates only the checker; production C is unchanged.
- XY-C1 #47911551007 was IN_PROGRESS at last poll. The earlier `3a2725` XY-C1 run stopped in host checks before Build/TRX/artifact, so no L3 claim is made.

---
## 2026-12-07 — Synchronize DHCP gateway callback checker boundaries

- Exact SHA `3a27250414ea84f6831a030272e36b2dd4857c37` passed WAN DHCP callback #47910711697, but three independent source-contract jobs and XY-C1 stopped at a stale boundary: after `udhcpc_bound()` stopped re-reading `wan_gw = nvram_safe_get(...)`, the shared modem-start checker and WAN route workflow still used that removed line as the end of the MTU-failure slice.
- Updated `scripts/check_modem_wan_start_status.py` and `.github/workflows/wan-route-status.yml` to delimit the same MTU section at the stable comment immediately preceding the log of the validated `gateway_buf`. The production source is unchanged in this follow-up.
- Exact-head failures being repaired: USB modem #47910711382, Firewall Startup #47910711470, Process fail-closed #47910711829 and WAN route #47910712053; XY-C1 #47910711722 failed at the shared host checker before Build/TRX/artifact. WAN DHCP callback #47910711697 and the other listed source regressions passed. No local test, firmware L3 or router L4 result is claimed.

---
## 2026-12-07 — Keep DHCP bound diagnostics on the validated gateway snapshot

- `udhcpc_bound()` selects and validates its effective gateway into `gateway_buf` through `dhcp_lease_gateway_option_select()`, then publishes that value in the same DHCP lease transaction.
- The success log previously re-read `wanN_gateway` through `nvram_safe_get()` after publication. That unchecked read was redundant and could print an empty/stale gateway after a transient NVRAM read failure or a concurrent lease writer, obscuring the actual accepted lease tuple.
- Remove the second read and log the already-validated `gateway_buf`. The WAN DHCP callback workflow now asserts that the callback logs this snapshot and does not reintroduce the unchecked post-commit lookup. Production source/checker change; exact-head Actions required. No local test or L3/L4 result is claimed.

---
## 2026-12-07 — Model the surviving caller in every ZeroTier successful-stop fixture

- Exact SHA `248a71a9f467673bd2389f01eb3a31abaa94a722` ZeroTier lifecycle #47909142851 passed shell syntax and early process-identity regressions, then failed at a later successful graceful-stop case. The mock removed the only synthetic non-init task, so the post-stop inventory correctly returned UNKNOWN; unlike the fixture, the real caller shell remains visible in `/proc`.
- Generalize the successful `kill()` mock branch: after it removes the managed PID for TERM or SIGKILL, add a single unrelated process (PID 4399) unless it already exists. This models the caller task across all successful stop cases and avoids repeated one-off fixture patches. Explicit PID-1-only and unavailable-root tests remain untouched.
- Test-only change; production ZeroTier code is unchanged. On `248a71a9`, AI handoff #47909142678, Process inventory #47909142760, WAN route #47909142772, 802.1x #47909142683, MiniUPnP select #47909142730, UDP #47909142588 and NFQUEUE #47909142798 PASS; XY-C1 #47909142795 was IN_PROGRESS. No local test, firmware L3 or router L4 result is claimed.

---
## 2026-12-07 — Keep ZeroTier absent-route fixture procfs-complete

- Static review of all `test_proc_reset` call sites found a later already-absent-route idempotence test that reset the fake procfs root but did not model the still-running caller shell or another task. Its subsequent `stop_zero()` would therefore receive UNKNOWN from the intentional non-init PID guard rather than reach route cleanup.
- Add an unrelated visible task to that fixture. This is test-only, preserves the explicit empty/PID-1 incomplete-inventory regressions, and does not modify production ZeroTier code.
- Exact SHA `31ee43696f9d8ffb21650843e2ce2202ce694fe2`: ZeroTier #47908799347, Process inventory #47908799209, WAN route #47908799521, AI docs #47908799397, 802.1x #47908799381, MiniUPnP UDP #47908799598, NFQUEUE #47908799743, select #47908799318 and XY-C1 #47908799415 were all IN_PROGRESS at latest poll. No exact-head result, local test, L3 or L4 result is claimed.

---
## 2026-12-07 — Keep ZeroTier launcher-status fixture procfs-complete

- Exact-head ZeroTier lifecycle #47908444731 on `e4bcd6451772c8243f953dedec9253ec1a037e20` passed the graceful TERM and TERM-resistant/SIGKILL cases after the prior fixture repair, then failed at the later configured-launcher status assertion. The preceding unavailable-proc-root regression reset the fake procfs root to an empty directory; the next test attempted `start_zero()` without restoring an unrelated caller task, so the new completeness guard correctly returned UNKNOWN rather than reaching `start_instance()`.
- Add an unrelated visible proc entry to the configured-launcher fixture after the unavailable-root reset. This models the caller shell remaining in a real process table; no production ZeroTier source changes.
- Exact SHA siblings: Process inventory #47908444713, WAN route #47908444579, AI handoff #47908444959, MiniUPnP NFQUEUE #47908444494, UDP #47908444528, select #47908444631 and 802.1x #47908445290 PASS. XY-C1 #47908444479 was IN_PROGRESS. No local test, firmware L3 or router L4 result is claimed.

---
## 2026-12-07 — Keep ZeroTier successful-stop fixtures procfs-complete

- Exact-head ZeroTier lifecycle #47907932328 on `31e59cbd459c70e1ec1db917bbe0271a9b33d6e0` passed shell syntax and the new PID-1-only fail-closed regressions, then failed at graceful TERM stop. The mock removed its only non-init process, leaving no visible caller task for the post-stop inventory; that is an incomplete synthetic `/proc` view, unlike the live process table where the invoking shell remains visible.
- Added an unrelated executable task to the graceful TERM and TERM-resistant/SIGKILL fixtures. The follow-up scan can now prove the managed daemon is absent while the explicit PID-1-only fixture continues to require UNKNOWN.
- Test-fixture-only correction; production code is unchanged. Exact-head ZeroTier rerun required. Process inventory #47907932423, WAN route #47907932314 and AI handoff #47907932432 PASS; XY-C1 #47907932528 was IN_PROGRESS. No local test, firmware L3 or router L4 result is claimed.

---
## 2026-12-07 — Require a non-init PID before ZeroTier can report ABSENT

- After the `f3c01055` basename fix passed exact-SHA ZeroTier #47906976653 and Process inventory #47906976678, a second procfs completeness edge remained: a readable root exposing only PID 1 (or no numeric task directories) produced an empty successful inventory, which callers interpret as ABSENT.
- `zerotier_process_pids()` now requires at least one non-init numeric process directory before returning success. If the process view is empty/partial, it returns UNKNOWN (2), preventing duplicate start and false successful stop.
- The test's ordinary ABSENT case now uses a complete fixture containing an unrelated executable, while a PID-1-only fixture must block both stop and start without signals. Static checker requires the count/guard and both runtime markers.
- No local tests ran. New exact-SHA ZeroTier CI is required; XY-C1 #47906976572 for the previous SHA was still IN_PROGRESS at last poll. L3/L4 are NOT VERIFIED.

---

## 2026-12-07 — Remove ZeroTier procfs PID scan dependency on sed

- `zerotier_process_pids()` derived procfs directory basenames using an unchecked `printf | sed` pipeline. A failed BusyBox sed invocation could leave `zt_scan_pid` empty, skip a live managed daemon and let the inventory return success with no PIDs; callers could mistake this for confirmed ABSENT.
- Switched to shell parameter expansion `${zt_proc_dir##*/}`, retaining numeric checks and the existing UNKNOWN path for incomplete procfs metadata.
- Added a runtime regression with one valid managed proc entry and a `sed` function that records calls and fails. The inventory must still return the PID and must not invoke sed. Static contract rejects the old external basename pipeline.
- No local shell test ran. Exact-head ZeroTier lifecycle and Process inventory checks must validate the change; firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Restore AliDDNS shared path state after PID-reuse fixture

- Exact SHA `c177cd08e28d3677cad81310e1fa13d60a6d05da` corrected the missing helper problem but its AliDDNS lifecycle rerun #47906153439 exposed a second fixture-isolation issue: the new case changed the shared `scriptfilepath` to a nonmatching fake executable and did not restore it. The later cooperative-stop case consequently could not match/remove its fake keeper and failed at `TERM did not remove the cooperative keeper fixture`.
- Restore `scriptfilepath="$TEST_DIR/aliddns.sh"` after the PID-reuse test and make the Python checker require it. The PID-reuse assertion itself remained PASS; no production process stop logic failure was demonstrated by this run.
- Process inventory #47906153453 on `c177cd08` was still in progress at last poll. The sibling inventory job completed SUCCESS. Exact SHA reruns must establish the repaired lifecycle fixture.
- No local shell tests ran. L3 firmware/TRX and L4 physical-router/filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Restore AliDDNS lifecycle functions after PID-reuse fixture

- Exact SHA `3881a8f96913ec534a31f53deff667ab6e93b6f1` ran AliDDNS #47905478309 and Process inventory #47905478510. Both failed only after the new PID-reuse assertions printed PASS: the fixture's `unset -f aliddns_keeper_pid_matches ...` removed the sourced production helper, and the next case failed at line 957 with `aliddns_keeper_pid_matches: not found`.
- The fixture now re-sources the production function file after clearing mocks, so later cases execute with the original process-identity implementation. The static source contract requires the restore step as well as the no-signal assertion.
- On exact SHA `3881a8f`, AI handoff, MiniUPnP select/NFQUEUE/UDP, 802.1x, Process inventory sibling, and HTTPD workflows succeeded; XY-C1 remained in progress at last poll. AliDDNS/Process failures have the same test-fixture root cause, not two separate source defects.
- No local tests ran; exact-head reruns are required. L3 firmware/TRX and L4 physical-router/filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Refuse AliDDNS startup cleanup signals for an unverified reused PID

- Found a caller-backed process-safety gap in `aliddns_start_keeper()`: after a newly launched session helper failed exact keeper identity or procfs group validation, cleanup fell back to `kill -0 $!` and raw numeric-PID TERM/KILL. The PID can already have exited and been reused; a positive `kill -0` does not prove it still identifies the launched keeper.
- Removed PID-only fallback signalling. Startup cleanup now requires both `aliddns_keeper_group_isolated()` and `aliddns_keeper_pid_matches()` before TERM, and repeats both checks before KILL. Unclassifiable candidates remain untouched and produce a diagnostic.
- Added a regression with an exited helper and a simulated reused numeric PID: `kill -0` reports occupied, exact process and group checks reject the occupant, and the test requires zero signals. The Python contract checker rejects raw-PID TERM/KILL fallbacks and requires the runtime test.
- No local shell test ran. Exact-head AliDDNS Actions must validate this slice. L3 firmware/TRX and L4 physical-router checks remain NOT VERIFIED.

---

## 2026-12-07 — Reconcile ZeroTier exact-SHA CI and de-duplicate path contract

- The delayed exact-source ZeroTier run #47903306579 for `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` completed SUCCESS: shell syntax, lifecycle regression, source/RC contracts and WAN-up propagation passed. AI handoff #47903306641 and WAN route #47903306559 also passed; XY-C1 #47903306595 was still in progress at the last poll. This evidence predates the later `mv -fT`/`ln -fT` publisher expansion and identity-secret race tests.
- Exact-head queries for descendants `69e6859d`, `345c6455`, `823c39a0` and `1986b6c7` returned no ZeroTier runs; none is marked PASS.
- Removed a redundant second `coreutils/ln.c` entry from the checker’s expected workflow path inventory. The workflow itself lists `mv.c` and `ln.c` once each in both push and pull-request filters; the target BusyBox config confirms `CONFIG_MV=y` and `CONFIG_LN=y`.
- No local shell run or MIPS firmware/TRX result is claimed. L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Tie ZeroTier leaf-only moves to enabled BusyBox applets and workflow filters

- The direct-destination flags are only useful if the target BusyBox actually builds both applets. Extended `check_zerotier_lifecycle.py` to require `CONFIG_MV=y` and `CONFIG_LN=y` while checking their pinned source implementations.
- Added `coreutils/mv.c` alongside `coreutils/ln.c` to the checker’s expected path inventory and both push/pull_request workflow path filters. Added the `ln -T` hard-link race marker to the checker’s required regression tokens.
- Concurrent main update `823c39a0` also added private identity-secret publish/rollback symlink races; this follow-up preserves those tests and adds no source behavior changes.
- Exact parent `823c39a010fc13715f71b335e689604d5ab35f68` had no Actions run in the exact-head query. Local clone was blocked by DNS resolution; no local shell tests or target builds are claimed.
- L3 firmware/TRX and L4 router/mounted-filesystem remain NOT VERIFIED.

---
## 2026-12-07 — Exercise ZeroTier identity-secret publication and rollback races

- The ZeroTier identity transaction already used BusyBox `mv -fT` for both identity leaves and both rollback restores, but the functional directory-symlink race fixtures exercised only `identity.public`. Added separate races at secret publication (second move) and secret restore (third move after forced NVRAM commit failure).
- The new cases require direct-leaf replacement, an empty external referent, exact restoration of the previous secret/public pair, no leaked staging directory, and restoration of the empty NVRAM value. The source checker now requires both secret-race fixtures.
- Exact parent `345c645596d317e3a5443c1436b4da2223b5b39e` had no ZeroTier workflow run in its exact-head query. Exact parents `69e6859` and `f8e4b237` also had no run when queried. These are NOT RUN, not PASS.
- No local shell suite was executed in this connector-only session. Exact new-SHA ZeroTier and AI handoff Actions must be inspected. Full MIPS/uClibc firmware/TRX L3 and physical-router/mounted-filesystem L4 remain NOT VERIFIED.

---

## 2026-12-07 — Correct ZeroTier hard-link fixture formatting and CI path inventory

- Corrected the added `ln -fT` regression’s `printf` format from two literal backslashes before `n` to the intended single newline escape; the source test fixture now contains the same shell format convention used by the rest of the suite.
- Added the pinned BusyBox `coreutils/ln.c` file to the Python checker’s expected push/PR path inventory, matching the workflow’s path filters and ensuring changes to the `-T` implementation are covered.
- Exact parent `69e6859d738ceecc81512c8d960c4c773328dbfd` had no Actions run at the last exact-head query. No local test or CI pass is claimed.
- L3 firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---
## 2026-12-07 — Confine all remaining ZeroTier file publication and rollback destinations

- Extended the identity-only leaf-rename hardening to the remaining ZeroTier staged file writers: NVRAM/uploaded planet data, firewall state, all three static-route state rewrites, and Moon signature/JSON publication now use BusyBox-supported `mv -fT`.
- Converted planet and Moon hard-link rollback restores to `ln -fT`, whose pinned BusyBox implementation rejects directory destinations rather than resolving them as destination directories. The checker now reads and verifies the actual BusyBox `ln.c` parser/guard and the workflow path filters include that implementation file.
- Added a deterministic symlink-to-directory race to the NVRAM planet publisher and a hard-link target safety regression. The existing identity publish/rollback race tests remain in the suite.
- Parent `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` had no exact-head Actions runs when queried; no test execution is claimed. L3 firmware/TRX and L4 router/filesystem behavior remain NOT VERIFIED.

---
## 2026-12-07 — Harden ZeroTier identity publication against raced directory symlinks

- `zerotier_prepare_identity()` used plain `mv -f` for both secret/public publication and their rollback restores. A directory symlink raced into a validated destination could redirect the root-owned identity key into the symlink target directory.
- The repository's pinned BusyBox 1.24 `mv` explicitly supports `-T` through `getopt32(argv, "finvT")`; the four identity leaf moves now use `mv -fT` so rename replaces the destination entry rather than treating it as a target directory.
- Added deterministic host fault injection at the public-key publish and rollback moves. The regressions require the destination symlink to be replaced, the external directory to stay empty, the previous key pair to survive rollback, and staging to be cleaned. Extended the source checker to assert all four direct-leaf commands and target BusyBox `-T` support.
- Parent `48623cdb` AI handoff #47900945145 remained QUEUED; parent `c3f987f` MiniUPnP select #47900915834 and XY-C1 #47900912557 remained QUEUED. Parent `9dc01a1` HTTPD #47900749595, 802.1x #47900917185 and AI handoff #47900917205 ended `startup_failure` with empty job lists. These are not test results for this slice.
- L3 firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Repair handoff checkpoint heading and main SHA

- Corrected a duplicated `## Exact verification` heading introduced during the prior checkpoint update; the file now has one canonical `## Exact verification history` section.
- Updated the repository-state line to the actual main SHA `c3f987f877b29d285706ecac49be04ee01d23747`. The AdGuardHome lifecycle lock fixture correction is committed there; its exact-head process-identity workflow had not appeared in the Actions query at the last check.
- No source/test behavior changed in this documentation repair; L3 firmware/TRX and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-07 — Correct AdGuardHome lifecycle lock test path fixture

- The process-identity regression over-escaped its mocked `adg_lifecycle_lock_path()` formatter with two literal backslashes before `n`. Command substitution therefore returned a path ending in literal `\\n`, so the smoke test opened a different pathname from `ADG_TEST_LOCK`.
- Changed the fixture to emit one newline and added an exact returned-path assertion so this fixture error cannot silently recur.
- Parent `9dc01a1492840da9d458a20029585d7d39e1ad4b` had no exact-head Actions runs returned at inspection; its WAN6 checker repair still requires exact-SHA validation. This test-file change triggers AdGuardHome process-identity workflow.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Repair WAN6 SIT checker imports and C scanner escapes

- Exact parent `e2355cbda73644039a1bc932dd746da6d0158699` still had two independent runtime defects in `check_wan6_sit_identity_rollback.py`: the new test-registration guard called `re.findall` without importing `re`; and the C function-body scanner compared newline against the two-character string `\\n`, while its C string/character escape branches compared a character against a two-backslash string. Consequently it could remain stuck in line-comment state or terminate on an escaped quote and miscount braces.
- Add the missing standard-library import; compare against actual Python newline and single-backslash literals; add an in-script scanner regression containing braces inside a string, escaped quotes, a character literal and braces inside line/block comments, with a second function after the target to detect premature termination.
- Exact parent `e2355cb` had MiniUPnP select #47900299081 conclude `startup_failure`; no WAN6 sixrd/SIT workflow run was returned despite the checker path being in its push filter. That is not a test PASS or source FAIL. Verify the new exact SHA and inspect the WAN6 workflow dispatch/result independently.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Correct SIT test-registration checker regex escaping

- Review caught that the newly added Python raw regex patterns used doubled backslashes, which would match literal backslashes instead of whitespace and could not find the newline in `int\\nmain(void)`. Corrected the patterns to single-backslash escapes before claiming the guard verified.
- Exact parent `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e` had AI handoff #47900226989 and NVRAM transaction audit #47900226930 queued; no WAN6 workflow run was returned. This commit still requires exact-SHA workflow validation.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Guard WAN6 SIT regression test registration

- The SIT identity test runner invoked `test_sit_route4_cleanup_rejects_malformed_record_without_mutation()` twice. Removed the duplicate call and extended `check_wan6_sit_identity_rollback.py` to require every `test_*` definition to be invoked exactly once from `main()`, catching both duplicates and omissions.
- Exact parent `3c592a76a5029e886604c675043c3513cc81874a` AdGuardHome config #47899916845 and MiniUPnP NFQUEUE #47899914906 reported `startup_failure` with no jobs, so no test conclusion was produced. Parent `5f989580` config #47899793002, AI handoff #47899793065, MiniUPnP select #47899793115 and XY-C1 #47899793042 were still queued.
- Restored the complete verification-boundary paragraph in `SESSION_HANDOFF.md` and replaced stale first-action text with exact-SHA CI follow-up. No local MIPS/uClibc build or hardware validation is claimed.

---

## 2026-12-07 — Align AdGuardHome resolver checker order with leaf-only moves

- Exact parent `5f9895800d8d3028040bc6e3d1c0fc0239e462cb` correctly changes resolver publication and rollback to `mv -fT`, with injected directory-symlink races at both rename points. Review found the static checker updated its containment assertions to `mv -fT` but left its two order-index lookups using plain `mv -f`; the missing substring would raise `ValueError` before the contract could pass. Update both ordered lookups to the exact new commands.
- Exact parent `0091b055` Actions reported `startup_failure` and had empty job lists for AdGuardHome config #47899594199, AI handoff #47899595531 and MiniUPnP UDP/select/NFQUEUE. These are runner-startup failures, not source/test FAIL or PASS. 802.1x #47899474995 passed; HTTPD #47899474727 was queued at inspection.
- Verify both AdGuardHome workflows and all actual triggered siblings against the next exact SHA. L3 firmware/TRX and L4 hardware/filesystem validation remain NOT VERIFIED.

---

## 2026-12-07 — Make AdGuardHome DNS resolver replacement symlink-safe

- The resolver transaction `adg_update_dns_config()` checked that its existing dnsmasq leaf was a regular file, staged new/previous copies privately, then used plain `mv -f` for both publication and rollback. A directory symlink swapped into the checked destination between validation and either rename could redirect a root-owned configuration into the symlink target directory.
- Use BusyBox-supported `mv -fT` for both operations so the destination is treated as a leaf even when concurrently replaced by a directory symlink.
- Extend the host transaction regression with deterministic `mv` interposition for both the initial publish and rollback: replace the target with a symlink-to-directory immediately before rename, then assert the symlink itself is replaced, expected config bytes occupy the intended leaf, and no staged `new` or `previous` file appears in either external target. Update the source-contract checker accordingly.
- Parent `0091b055` corrected the PID-prefix parser assertion in the AdGuardHome static checker; the exact config-security run for that SHA was not present in the initial run listing. Verify all relevant workflows on the new SHA. L3/L4 remain NOT VERIFIED.

---

## 2026-12-07 — Fix AdGuardHome PID-prefix parser contract

- Exact parent `c55cffd8a1e857bba5d28a3bdf1930175e94180c`: all AdGuardHome config shell regressions passed, but config security #47899147251 failed in the Python static checker. The checker moved the field-20 assertion into `adg_read_process_snapshot()`, but its added PID-prefix assertion searched for `expected_pid "("`; production uses `index($0, expected_pid " (") != 1`, including the separating space. Correct the checker to assert the exact source expression; no production code change is needed.
- On that SHA, AI handoff #47899146950, 802.1x #47899147127, MiniUPnP UDP #47899147469, NFQUEUE #47899147095 and select #47899147327 PASS. HTTPD #47899147416 was IN_PROGRESS at the last inspection. Process identity was not triggered by this checker-only commit. Recheck Actions on the next exact SHA.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

---

## 2026-12-07 — Correct AdGuardHome stat-contract extraction

- Exact parent `dad75ae00294172909b6333b8e692e7871f501e5`: AdGuardHome process identity #47898595733 PASS, including the optional-command-free procfs inventory after correcting the foreign-UID newline. Config shell regression also PASS, but config workflow #47898595761 failed in the static checker because its strict `/proc/PID/stat` field-20 assertion searched the caller `adg_process_scan_once()` rather than the actual parser `adg_read_process_snapshot()`. The parser validates PID prefix, process state, flags and start time; bind this assertion to the parser body rather than the caller.
- Parent Process inventory #47898596093, MiniUPnP #47898596017/#47898596025/#47898596168, AI handoff #47898595879, 802.1x #47898596027 and XY-C1 #47898595867 PASS. HTTPD #47898596040 remained IN_PROGRESS at the last inspection. This is a static-checker-only correction; re-run config security on its exact SHA.
- No L3 full firmware/TRX or L4 physical-router claim.

---

## 2026-12-07 — Correct AdGuardHome procfs scan contract and foreign-UID fixture

- Exact parent `13457f10d3e2213205289fc496d66421e0d1a2e1`: config shell regression PASSed, but static checker #47898008406 failed because it still required `comm != "AdGuardHome"`. Production intentionally does not filter by mutable `comm`; it inventories every same-UID userspace process and identifies the daemon only by executable + exact argv. Update the static contract to require this behavior and the kernel/zombie no-userspace classification instead of the stale comm filter.
- Process identity #47898008823 still failed at the synthetic scan even after the test stat adapter stopped using the deliberately disabled `command` builtin. Inspection found the foreign-UID fixture prints `65534\\n` (two backslashes), so the shell emits a literal backslash-n and the production numeric UID validator correctly returns UNKNOWN. Reduce it to one newline escape and surface scan status/PID diagnostics if it fails again.
- Exact parent Process inventory #47898008765, MiniUPnP #47898008643/#47898008576/#47898008882, and AI handoff #47898008505 PASS. HTTPD #47898008318, 802.1x #47898008704 and XY-C1 #47898009081 were IN_PROGRESS at last inspection. Verify all on the new exact SHA; no L3 firmware/TRX or L4 router claim.

---

## 2026-12-08 — Align AdGuardHome tests with no-replace publication and absent command builtin

- Exact parent `37c6da1fd609943875ec1fd0556efc0910941339`: config security #47897434141 passed every shell regression, including empty-config fail-closed handling, concurrent regular-file preservation, raced symlink-to-directory rejection, and the repaired redirect-ordering unit cases. It then failed the Python source-contract checker because the checker still required the old `mv -f` implementation. Updated the contract to require `mv -nT`, the retained-stage concurrent-winner test, successful-publication state, and empty-config rejection.
- Process identity #47897434212 passed the repaired mismatched-PID fixture and its early identity checks, then failed the “optional command builtin” inventory test. The production process scan contains no `command` builtin invocation; the test's `stat()` adapter itself fell through to `command stat`, while the test deliberately shadows `command()` as unavailable. The adapter now invokes the host test runner's absolute `/usr/bin/stat`, keeping the no-command-builtin probe meaningful.
- No firmware production source changed. Re-run both exact-head workflows and the related triggered siblings on the new commit; do not carry statuses from `37c6da1fd609943875ec1fd0556efc0910941339`. L3/L4 remain NOT VERIFIED.

---

## 2026-12-08 — Correct AdGuardHome process-state regression fixtures

- Exact parent `5677e04e31d8be5e9b3a127147fc85ad7baf68ee`: AdGuardHome config security #47896339144 failed after the new config publication cases had passed; the failure was an older `start_adg()` ordering unit test that stubbed only `pidof()`. Production now uses the complete `adg_process_state()` procfs inventory, so the old mock no longer guaranteed the intended ABSENT precondition. Replaced that stub with a direct `adg_process_state() { return 1; }` in the three focused redirect/firewall/resolver-ordering subshells; independent procfs inventory coverage remains later in the same test.
- AdGuardHome process identity #47896339186 failed because its mismatched-PID stat fixture wrote to `$ADG_PROC_ROOT/124/stat` before creating the fake PID directory. Added the missing directory creation. Also corrected the fixture's printf format from a literal double-backslash sequence to a real newline escape, so the case tests the PID/name mismatch rather than malformed record termination.
- The exact-parent config log confirmed the new empty-config, concurrent regular-file winner and raced symlink-to-directory publication regressions all PASS; the failing assertion happened later in the redirect-mode ordering fixture. The process identity failure was likewise isolated to test fixture setup, not production code.
- These are test-only corrections. All next CI claims must come from the new commit's exact SHA. Full MIPS/uClibc firmware/TRX L3 and physical-router/mounted-filesystem L4 remain NOT VERIFIED.

---

## 2026-12-08 — Make AdGuardHome default-config publication no-replace

- Exact parent `d55777f2389d5bc97d561b47f5f8113124caca58`: `getconfig()` generated a private same-directory stage but used plain `mv -f` after observing an absent/empty destination. A regular operator config created after preflight could be overwritten; a symlink-to-directory created in the same window could redirect the generated config into its target. The subsequent path-based `chmod 600` added another symlink-following operation.
- Empty existing config files now fail closed with an explicit recovery message instead of being silently replaced. For an initially absent destination, publish with BusyBox's verified atomic `mv -nT` (RENAME_NOREPLACE plus direct-leaf semantics). When the move command reports success but the private stage still exists, a concurrent destination won; remove only our stage and abort startup without changing the winner.
- The staged YAML is already mode 0600 before rename, so the new-file path no longer re-resolves the destination with a post-publication chmod. Existing validated non-empty configs retain their existing permission-repair behavior.
- Added host regressions for empty-file preservation, a concurrently-created regular operator config, and a raced symlink-to-directory. Each asserts fail-closed behavior, preserved winner bytes/mode, no redirected config and no leaked private stage. Exact workflow `.github/workflows/adguardhome-config-security.yml` runs syntax, shell regressions and the integration checker on this commit.

---

## 2026-12-08 — Install the AP stock-script migration helper as executable

- Exact parent `24adf61466d705ff69805dd953010524dce2dd9e`: Process lifecycle #47894673806 and HTTPD Authentication/Security #47894673983 both failed at the `ap_script_migration.sh` regression step. The test's first guard, `[ -x "$helper" ]`, failed before exercising migration. Git tree inspection confirmed `trunk/user/scripts/files/usr/bin/ap_script_migrate.sh` was mode `100644`, while `autostart.sh` explicitly checks `[ -x /usr/bin/ap_script_migrate.sh ]` and invokes it directly.
- Change only the tracked file mode to `100755`; the source already has a POSIX shebang and the direct-execution call site requires an executable helper. This closes both a test blocker and a real packaging/runtime condition that otherwise silently skipped legacy stock-script migration.
- On parent `24adf61466d705ff69805dd953010524dce2dd9e`, Process inventory #47894673965, MiniUPnP UDP/NFQUEUE/select #47894674800/#47894673961/#47894673844, 802.1x #47894674078 and AI handoff #47894673848 passed. XY-C1 #47894673819 remained IN_PROGRESS. The two failures above are recorded as caused by the missing executable bit; this commit requires fresh exact-SHA Actions. No L3/L4 claim.

---

## 2026-12-08 — Make AP stock-script migration replace the destination leaf

- Exact parent `a22c14fcc9acc0c07466245230376b51e89a52a9`: after verifying the persistent AP script is executable, non-symlinked and byte-identical to the legacy ROM fixture, `ap_script_migrate.sh` staged the replacement beside it but used plain `mv -f`. A destination swapped to a symlink-to-directory between preflight and rename could therefore receive the staged script inside the external directory.
- Switch the final replacement to `mv -fT`. The repository's BusyBox 1.24.x implementation supports `-T` under the enabled `CONFIG_FEATURE_MV_LONG_OPTIONS`; this makes rename target the destination leaf itself.
- Add a deterministic migration regression that interposes `mv`, swaps the checked destination to a symlink to an external directory, and requires the symlink to be replaced, the ROM script to occupy the intended leaf with mode 0700, no external `ap_script.sh` to appear, and no staging directory to remain.
- Parent exact-head Process lifecycle #47894307323 and XY-C1 #47894307229 were IN_PROGRESS at last inspection. The new migration and regression require their own exact-SHA Actions; no MIPS/uClibc firmware/TRX or router L3/L4 claim.

---

## 2026-12-08 — Reject autostart seed traversal and raced symlink-directory replacement

- Exact parent `828290d92260068bf03a5b0449bcc023f9d73fac`: `autostart_seed_storage_script()` checked only the textual `/etc/storage/*` prefix. Although current call sites publish root-level scripts, the helper also accepted nested paths and dot-segment aliases; constrain its contract to one non-empty leaf directly below the storage root.
- The more important race was in repair of an existing non-executable script: after the no-follow preflight, a concurrent writer could replace the destination with a symlink to a directory. Plain `mv -f` then treats that symlink as a target directory and places the staged privileged script inside the external directory. Repository BusyBox 1.24.x `mv` confirms `-T` selects direct target rename, and `CONFIG_FEATURE_MV_LONG_OPTIONS=y` is enabled; switch to `mv -fT`.
- Extend `autostart_optional_start_status.sh` with traversal/nested-path rejection and a fault-injected destination swap to a symlinked external directory immediately before `mv`. Require the symlink itself to be replaced and assert no file appears in the external directory.
- Parent exact-head Process lifecycle #47893446228 PASSed, including `Verify optional add-on boot startup status propagation`; XY-C1 #47893445969 remained IN_PROGRESS at last inspection. Those parent results do not validate this new source SHA. No MIPS/uClibc firmware, TRX or router L3/L4 claim.

---

## 2026-12-08 — Reject dot segments in storage subdirectory creation

- Exact parent `567a1f84f64ac75fb67756de194d8400bbfbfa1b`: the adjacent `ensure_storage_subdir()` helper checked that the textual parent equaled `/etc/storage`, then passed the full path to a helper that follows an existing directory. Thus `/etc/storage/..` was accepted as a “child” because it resolves to the existing `/etc` parent, and `/etc/storage/.` was accepted as the storage root itself. Current call sites are static literals, but the helper's contract was weaker than its privileged caller interface.
- Require a non-empty direct-child component other than `.` or `..` before calling the directory validator. Add regressions for both paths and assert they fail without changing or creating either directory.
- The exact-head process lifecycle workflow covers this source and test. Its previous-head #47892434241 PASS proved the prior default-file traversal slice; verify the corresponding run for THIS commit before treating this helper's additional gate as green.

---

## 2026-12-08 — Reject traversal in privileged default-file destinations

- Exact parent `a9c5f9562f4d8ddc63e0ec9a0769cbfadd89d22b`: the boot-time `seed_storage_file()` checked only the textual `/etc/storage/*` prefix. A destination such as `/etc/storage/../tmp/escaped.sh` passed that check; shell path resolution then placed its private stage and published leaf outside `/etc/storage`. Existing tests rejected fully external absolute paths but did not exercise dot-segment aliases.
- Added strict path-shape validation: a destination must be a non-empty leaf under `/etc/storage`, with its parent equal to the root or one direct child; empty, `.`, `..`, repeated separators and deeper parent paths are rejected before filesystem access. Existing packaged paths are root-level or one directory deep.
- Added host regressions for a sibling-directory escape and an in-root dot-segment alias. Both require a failure status and verify that no destination is created. The existing `process-lifecycle-regression.yml` workflow already triggers on both modified paths and runs `copyscripts_ca_status.sh`; verify that workflow against THIS COMMIT's exact SHA.
- This is a privileged shell path-containment correction. No firmware build or router/mounted-filesystem L3/L4 claim is made.

---

## 2026-12-08 — Return success from Aria2 RPC secret read fixture

- Exact parent `9d33ad2c1b0f649f36e9f927bc52543073299399`: USB hotplug #47888793444 failed the secret-recovery regression after the diagnostic confirmed the file was structurally valid (33 bytes, 32 lowercase-hex bytes, trailing LF) and the operation trace reached `read`. The bug was in the test mock: after `cat "$ARIA_SECRET_TEST_FILE"`, its case arm fell through to the script's terminal `exit 90`, so the production parser correctly treated the mock's nonzero read status as an I/O failure.
- Added explicit `exit 0` after successful fixture reads. A local POSIX `dash` reproduction of the production read/parse function with the corrected stub passed; it preserved fail-closed status behavior and validated a 32-byte lowercase-hex token with exactly one LF.
- Parent exact-head AI handoff #47888793231, Process inventory #47888793719, MiniUPnP UDP/NFQUEUE/select and 802.1x passed; USB hotplug #47888793444 failed only because of the mock exit status. Aria2 build/path #47888793551 remained IN_PROGRESS at last check. The corrected full regression is covered by THIS COMMIT's exact-head Actions; no L3/L4 claim.

---

## 2026-12-08 — Inspect Aria2 RPC secret fixture byte shape on read failure

- Exact parent `982dc137ebbd76cc5729ea82cd432c32f100518c`: USB hotplug #47888434908 passed the prior heredoc expansion defect but next-start recovery still returned status 1 after `exists → ensure → read`. The production parser therefore rejected the mock secret bytes after the helper read; this is beyond the original quoting defect.
- Added non-secret diagnostics to that regression failure: total file bytes, count of lowercase-hex bytes, and final byte value. It never prints the secret itself and does not alter the fail-closed assertion. Use the next exact-head failure output to distinguish malformed fixture data from a production parser issue.
- Parent Aria2 build/path #47888435114 was still IN_PROGRESS at last check; USB hotplug #47888434908 FAILED at recovery; AI handoff #47888435044, Process inventory #47888435109, MiniUPnP UDP/NFQUEUE/select and 802.1x passed on exact parent SHA. No L3/L4 claim.

---

## 2026-12-08 — Add Aria2 RPC secret recovery failure diagnostics

- Exact parent `286976d96bbb9c488fa86bb872a649e1ebc306f7`: after fixing the quoted-heredoc expansion, exact-head USB hotplug #47887839259 progressed further but still failed at “visible RPC secret was not recovered on the next startup”; the dedicated Aria2 workflow #47887839331 was still running at observation.
- Expanded that assertion to report the exact return status and the operation trace from the storage-file stub. This isolates whether the failing gate is exists, ensure, or read without weakening the fail-closed assertion; use the new exact-head workflow log to choose the production or fixture correction.
- Parent exact-head AI handoff #47887839471, Process inventory #47887839427, MiniUPnP UDP/NFQUEUE/select and 802.1x passed; the new Aria2/USB exact-head validations remain pending after this diagnostic commit. L3/L4 remain NOT VERIFIED.

---

## 2026-12-08 — Repair Aria2 RPC secret regression fixture expansion

- Exact parent main `f38be6fa43f85149f500c22298ddb002003a46c3`: USB storage hotplug run #47886721865 failed in the Aria2 path regression, not in production code. The quoted `STUB` heredoc contained literal backslashes before three `ARIA_SECRET_*` parameter expansions; the generated helper then attempted `exit ${ARIA_SECRET_CREATE_STATUS:-0}` and failed with “Illegal number”, so the post-publication EIO fixture never created its visible leaf.
- Removed the three unnecessary backslashes. The quoted heredoc delimiter already prevents expansion by the outer test shell; the generated POSIX helper now expands the exported controls when it runs. An isolated POSIX-shell fixture check for create-EIO visibility and ensure-EIO propagation passed.
- Parent exact-head Aria2 build/path run #47886721760 PASS and AI handoff #47886721679 PASS; USB hotplug #47886721865 FAIL at this test fixture; XY-C1 #47886721685 remained IN_PROGRESS at last observation. The corrected regression is covered by THIS COMMIT's exact-head Actions; no L3/L4 claim.
- This is a test-only correction; no firmware production source changed.

---

## 2026-12-07 — Re-sync Aria2 RPC secrets after uncertain publication

- The Aria2 RPC secret is also published with `storage_file create`, but `aria_load_or_create_rpc_secret()` previously read an already-visible secret immediately after `exists`, including a file left visible by an earlier create that returned EIO after publication or by a concurrent creator that won with EEXIST. The config-file caller had been repaired, but this separate secret leaf had not.
- Added `aria_ensure_rpc_secret_durable()`; both the pre-existing-secret path and the verified EEXIST-winner path now run `storage_file ensure 7 aria2.rpc-secret 0600` before reading. Ensure errors propagate and block accepting the secret.
- Added regressions for post-publication create EIO followed by next-start recovery, EEXIST winner ensure EIO, successful EEXIST recovery, and pre-existing secret ensure EIO. The test asserts exact operation order and that no read occurs before successful durability repair.
- Parent main: `6af3f813e15eedaa2c2ae5bd54c0f35e9f9425f1`. New Actions are triggered by this source/test slice; firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Pin Transmission NVRAM fixture operations to expected descriptors and leaves

- Exact parent `0dbae2b5d05cdaa20d70c34d0a59f3caca585c6f`: the new NVRAM integration regression and `nvram_read_fail_closed.sh` storage-file mock are in place. AI handoff #47884538072 and process inventory #47884538007 PASS; Process lifecycle #47884537810 was still running, already through Transmission storage/NVRAM cases and compiling the checked WLAN NVRAM publication test. MiniUPnP UDP/NFQUEUE/select and 802.1x also passed.
- Tightened every storage-file operation stub in the Transmission NVRAM fixture to require the exact pinned descriptor and permitted leaf (`fd5/settings.json`, `fd5/{resume,torrents,blocklists}`, `fd8/transmission.log`). This prevents the fixture from silently accepting a wrong descriptor or arbitrary leaf while testing startup fail-closed behavior.
- No production behavior changes in this slice. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---
## 2026-12-07 — Cover Transmission existing-settings durability failure at startup

- Exact parent \`897365701077f21c1b88e0b30cee36aca0cbdf08\` added the missing \`create\`/\`publish\`/\`ensure\` operations to \`nvram_read_fail_closed.sh\`; AI handoff, process inventory, MiniUPnP UDP/NFQUEUE/select and 802.1x passed. The broad Process lifecycle job #47883787886 was still running through the iperf3 lifecycle group when last checked.
- Extended the NVRAM fixture's \`ensure\` stub with deterministic status injection and added an integration case with a pre-existing \`settings.json\`: an injected EIO (status 5) must propagate, preserve the original file bytes, avoid the default generator, and prevent daemon launch. The fixture also uses a PID-unique, noclobber staging path for its publish mock.
- This closes a coverage gap at the production call site: the path-level fixture checks the helper and static order, while this startup case proves func_start actually fails closed when a previously published settings leaf cannot be re-synced.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Update Transmission NVRAM fixture for storage-file publication

- Exact parent `db02cdcd61b6b8a693bdf8005056889c95b64488`: USB storage hotplug #47882909108 PASS after the one-write Transmission ensure trace fix; AI handoff #47882909008 PASS; MiniUPnP UDP #47882909303, NFQUEUE #47882909372, select #47882909269 and 802.1x #47882909051 PASS. Process inventory snapshot #47882909180 PASS, but the broader Process lifecycle regression #47882909174 failed at the Transmission checked-NVRAM test's successful-start case with status 90.
- Root cause: `transmission_publish_settings_file()` now uses descriptor-relative `storage_file create` and existing-config recovery uses `ensure`, but `nvram_read_fail_closed.sh`'s storage-file mock only implemented `exists`, `ensure-dir` and `exec-leaf`. Extend the test-only mock to cover `create`, `publish` and `ensure`, preserving no-clobber EEXIST and safe regular-file checks. The four injected NVRAM failure assertions remain unchanged.
- The fixture update has not yet been validated on its own commit SHA. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-07 — Log Transmission ensure calls once in the test stub

- Exact parent `b7deabd8e0041c752b0950e4cd950a60425dae03` failed both USB hotplug #47881861166 and Process lifecycle #47881860974 at the same Transmission EEXIST assertion. The fixture logged every helper invocation at the top of the stub and then logged `ensure` a second time inside its case arm, so the runtime behavior was correct but the expected call trace was duplicated.
- Removed the nested `ensure` log write; each stub operation is now recorded exactly once. No production behavior changed. Exact-head regression results are pending.
- Parent main `565ace90cdb01416abb3f26ccf8e8939a05c6599`: AI handoff #47882715968 PASS after the 100-record rolling-window archive rotation. MiniUPnP select #47882716086, UDP #47882715841, NFQUEUE #47882715930 and 802.1x #47882715976 were IN_PROGRESS at observation.
- Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---
## 2026-12-07 — Rotate the root development log

- The exact parent `b7deabd8e0041c752b0950e4cd950a60425dae03` reached 143 dated root-log records after the current settings durability work. Preserved the oldest 100 complete records byte-for-byte in chronological order in `docs/dev-log/2026/12/part-066.md`; the newest 43 existing records remain active. Source root blob: `7703a621c2269a9b244a06dee0f14509e72bae45`.
- Exact parent CI: storage-file #47881861150 PASS; Transmission process identity #47881861422 PASS; USB hotplug #47881861166 and Process lifecycle #47881860974 both FAIL at the Transmission settings EEXIST test because its stub logged `ensure` twice; AI handoff #47881861453 FAIL because the root log exceeded the 120-record rotation gate. 802.1x #47881861161, MiniUPnP NFQUEUE #47881861046, UDP #47881861102, select #47881861221 and Aria2 process identity #47881861194 PASS. Aria2 path build #47881860917 and XY-C1 #47881861098 were still IN_PROGRESS at observation.
- This is a documentation-integrity rotation only. Firmware/TRX L3 and physical-router L4 remain NOT VERIFIED.

---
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

