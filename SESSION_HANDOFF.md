# Current session handoff — 2026-12-10 UTC

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare exact-head Actions and leave the first next action accurate before ending.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Source/test checkpoint: `5b22a56b99c0382659cd22de320eb4ea41c46c27`. Documentation-only descendants carry this handoff and roadmap; the recorded source/test checkpoint is unchanged.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must remain untouched.
- Work stayed on `main`; each multi-file write used one complete Git tree/commit and a non-forced ref update with `expected_sha`. No development branch, PR or force push.
- Startup protocol/handoff recovery was completed once. Do not repeat the startup audit.

## Active task

- The source/test checkpoint on `5b22a56b99c0382659cd22de320eb4ea41c46c27` has passed NFS, process inventory, USB hotplug and NVRAM checks. XY-C1 cross-build `#48500012670` remained active at the last poll.
- Documentation-only commit `c8877c3ee3646da8d211df8c18734b22c7de9d77` triggered AI handoff contract run `#48500693351`, which was queued at the last poll. The previous documentation check `#48500496668` failed because this handoff omitted the newly mandatory checkpoint section; this update restores the required checkpoint language and headings.

## Completed source and regression work

### NFS kernel-module unload postconditions

- Concurrent main commit `5b22a56b99c0382659cd22de320eb4ea41c46c27` fixes the best-effort teardown ambiguity: `unload_nfsd()` discarded `module_smart_unload()` results even though that helper conflates busy and successful removal, and a missing refcnt may mean either absent or unreadable module state.
- Added an NFS-specific preflight/postflight around `is_module_loaded_status()`, `get_module_refcount()` and the existing unload request. Absent modules are skipped; busy or uninspectable modules are left loaded; unload is attempted only at zero references; final sysfs presence/refcount distinguishes removed, busy, failed and unknown outcomes.
- Dependency order and the existing `void` best-effort API are preserved; teardown remains non-blocking for storage removal and restores caller `errno`.
- GNU89 policy tests cover ABSENT/UNKNOWN/BUSY/ATTEMPT and REMOVED/UNKNOWN/BUSY/FAILED. Exact-head NFS workflow `#48500012762` passed on this SHA.

### Optware eject retry after /opt has already detached

- `opt-umount.sh` formerly returned success immediately when `/opt` was not mounted. If a prior unmount succeeded but restoring `/home/admin` or `/etc/localtime` failed, a second eject skipped the pending restore and could permit detach with a dangling managed link or outstanding localtime marker.
- `4f66ac188ff4958969ec4ca10a585be490e00553` added a locked no-mount recovery path. It only repairs `/home/admin` when its exact target is `/opt/home/admin`, chooses an unoccupied same-directory stage and publishes atomically with `mv -fT`, retries localtime recovery, preserves unrelated links/stage files and refuses detach on failure.
- Regression cases cover failed home-link publication followed by retry, localtime retry after unmount, occupied stage preservation and unrelated custom-link preservation. The final collision-safe staging loop is `b5b4aa91cb50f7eea53b183fb71e5d5d16ee0e87`; the source-check marker update is `b6ceffbb421bb6eb3f8cc9e4367fde43a7e581c8`.

### BusyBox readlink -f and lifecycle test contracts

- Packaged `trunk/user/aria2/aria.sh` calls `readlink -f`, but BusyBox readlink and its follow feature were disabled. `62be24d03d901c578ef2c8080fa9128ab81a8a35` enables `CONFIG_READLINK=y` and `CONFIG_FEATURE_READLINK_FOLLOW=y`, adds target-BusyBox/ash smoke coverage and makes the Aria2 checker assert both features.
- Updated stale downstream contracts that incorrectly required readlink to remain disabled (Adbyby, FRP, DNS forwarder, ZeroTier, AdGuardHome, SmartDNS, Wing and related Aria2/storage checks). Production identity probes that intentionally avoid readlink remain independent of it.
- The storage app-start regression runs under BusyBox ash, so its test-only `storage_test_realpath()` replaced host-specific `readlink -f` calls. `a804e15db206e1be136131d76e48db8ac4d81ee6` corrected the Transmission optional-binary preflight assertion; `78288aab8762459c3042517818156c9eb7d4e89a` corrected two later ash-resolver test-source expectations.

## Exact-head Actions state

All results below were queried for the stated exact commit SHA:

- On `b6ceffbb421bb6eb3f8cc9e4367fde43a7e581c8`: USB storage hotplug/Optware regression `#48498897188` PASS; HTTPD security `#48498897245` PASS.
- On `b84b3e8014a429774ec7ba510abd8fa07d4e0fcf`: ZeroTier lifecycle `#48498784244`, process inventory `#48498784185`, WAN route operation status `#48498784203`, and XY-C1 Firmware Validation `#48498784271` PASS.
- On `a804e15db206e1be136131d76e48db8ac4d81ee6`: LLTD `#48499396529` and HTTPD `#48499396968` PASS. Process inventory `#48499396506` failed at a stale checker expectation for host `readlink -f`; the ash-safe resolver was already in use and the checker was corrected in `78288aab8762459c3042517818156c9eb7d4e89a`.
- On `78288aab8762459c3042517818156c9eb7d4e89a`: LLTD `#48499807028` and HTTPD `#48499807059` PASS. Process inventory `#48499807168` remained in progress at the last observed poll and was superseded by the later main commit.
- On source/test SHA `5b22a56b99c0382659cd22de320eb4ea41c46c27`: NFS daemon start/reload `#48500012762`, process inventory `#48500012663` (job `148991822391`), USB hotplug `#48500012920`, NVRAM audit `#48500012804` and AI handoff contract `#48500012800` all PASS. XY-C1 `#48500012670` remained IN_PROGRESS at “Build XY-C1”; do not infer a product-build pass. The documentation-only commit `b7f9e402fdffcf41065e3943ff420495925bf42c` triggered AI handoff recheck `#48500496668`, which was IN_PROGRESS at last poll; this handoff status refresh will also trigger an exact-head docs check.
- Superseded-SHA failures in this slice were stale fixture/checker contracts corrected by later commits, not confirmed product failures. Source/test checks now pass; only the XY-C1 cross-build and final documentation-contract rerun remain pending at the last poll.

## Exact first action for the next GPT

1. Poll XY-C1 `#48500012670` against exact SHA `5b22a56b99c0382659cd22de320eb4ea41c27` and the final AI handoff contract run triggered by the latest documentation-only commit. If either fails, inspect the exact job log and fix the underlying issue.
2. Continue a distinct WAN DHCP route-transition review in `trunk/user/rc/src/net_wan.c`, centered on initial BOUND/static-route setup and teardown snapshot callbacks. The current callback table attempts both old-address and old-route rollback operations and aggregates route statuses; no new defect was established in the bounded pass. Do not repeat completed wireless restart, Aria2 identity, safe-remove, NFS export or Optware audits.
3. Re-fetch `main` and the immutable backup before the next write. Keep each source/test correction in one complete tree/commit with a non-forced `expected_sha` update.

## Verification boundary

- NFS module-unload policy, NFS lifecycle, Optware hotplug/ash regressions and the named lifecycle workflows passed only on the exact SHAs listed above.
- NFS, process inventory, USB hotplug, NVRAM and the first AI handoff contract run passed on source/test SHA `5b22a56b99c0382659cd22de320eb4ea41c46c27`. XY-C1 cross-build remained in progress. The follow-up AI docs check on documentation-only descendant `b7f9e402fdffcf41065e3943ff420495925bf42c` was still running at the last poll.
- CI/cross-build evidence does not establish physical-router operation. No physical-router test was performed; hardware L4 remains NOT VERIFIED.
- No complete firmware/kernel build result is claimed for this checkpoint.

# Cross-session execution mandate

- Continue the same engineering task across GPT conversations using GitHub as durable project state; recover once, then execute instead of repeating completed audits.
- Keep one logical slice in one atomic main commit: create all blobs, one complete tree and one commit, then update main non-forced with the expected parent SHA.
- Before context exhaustion, finish the safe current slice or leave an exact checkpoint with the next source-level action, main SHA, tests, exact-head Actions and remaining validation boundary.
- Do not ask the user what to do next; continue the current engineering objective and move to the next independent task when a relevant check is pending.

## Working constraints

- Only `main` is authorized for development, commits and Actions validation. No development branches or PR-based validation.
- For a multi-file logical slice, create every blob, one complete tree, one commit and one non-forced main update with `expected_sha` set to the parent. Re-fetch main before each write; if it moved, inspect and rebuild against the new head. Never force-push.
- A relevant failed exact-head push check must be triaged. A pending check does not block independent work; record its exact run/SHA and continue.
- Preserve GNU89/toolchain, ABI, protocol, security and configuration compatibility. Host ASan/UBSan does not establish target or hardware behavior.
- Update `dev_log.md`, `SESSION_HANDOFF.md` and `REFACTOR_ROADMAP.md` only for material facts that belong in each record. Preserve historical archives.
---

## 2026-12-09 autonomous maintenance handoff

### Verified repository state at handoff snapshot
- main parent before this handoff-note commit: `ff998b8bbceab7a118d1bc19176b69c919fe542f`
- Latest commit message: `fix(rtl8367c): report LUT enumeration failures`
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` was not modified during this session. Initial startup restoration checked main and the backup once; no second startup audit was performed.
- All source batches in this session used complete Git trees, one commit per logical task, and non-force `main` updates with `expected_sha`. No force push was used.

### Source fixes completed in this session
- `d4f04719ce73659d1d0bb604cc9b08d6ebfb86cc` — RTL8367C multi-PHY enable rollback: a failed per-PHY MDIO write triggers a whole-switch power-off retry; the original error is preserved and SGMII/RGMII callers now propagate failures.
- `32435b2a938c59f45c57d2e58514a11a098291ff` — switch initialization propagates core init, VLAN and all PVID programming failures; initialization is marked ready only after all hardware setup succeeds.
- `058d6315f5fd1bd02d09d89c16b058c8669ba6b7` — VLAN clear/PVID/member publication status is propagated from hardware callbacks through the switch ioctl.
- `2e0d680e13e9cd48a590027c9a7ef864cf067818` — GNU89 test initializer and source-contract checker fixes for the VLAN and PHY power regressions.
- `18c8e42fd21999ee9ddd4af8e5226fb0437f1887` — VLAN-mode reads/writes, VLAN tag updates and VLAN reset now fail fast and propagate SDK errors.
- `05623f521e1cbdf2d2f6bd74d70ab2601b494a51` — corrected VLAN tag and ioctl source-contract matching.
- `ba9ab9fe1f1352d8c50e8e511994d6cda0e76115` — VLAN dump stops before reading an uninitialized config after a failed hardware read.
- `7ccbb448da47a8c9052bf879f587bce2877af986` — PHY status read errors are returned instead of printing uninitialized link/speed/duplex values.
- `cf049db963b997604e722e07a57c7ffcc0ceb228` — corrected the VLAN/PHY ioctl regex guards in the regression checker.
- `17e713ae2f1b796ae9d843ceb2daac59a46d1192` — L2 table clear/add/delete and port-mirror ioctl operations return their SDK status.
- `d49347e87168a4c204d4032d170afe4956c6a936` — PHY register read/write and PHY test-mode ioctls propagate MDIO/API errors.
- `91f93ce1a598537d2b80b9a65da6b55cb29465c0` — QoS priority-map and queue-weight writes validate queue indexes and stop before using uninitialized getter output.
- `7b372ab2b4f584eff38ccf945eade0b2cb0fc102` — remaining RTL8367C QoS handlers return/check SDK statuses; ioctl dispatch now preserves these errors.
- `4524fbd47efdaee5aae0044406cd1f149ee51988` — IGMP snooping configuration and trunk setup use ordered fail-fast operations; added GNU89 regression tests for step ordering and exact first-error preservation.
- `801884d280fdc5452d79cfb85830b529f77a11ba` — per-port and summary MIB dumps stop on failed reads and do not clear counters after a partial dump.
- `d076ff799b15eed2b50b754c81781e8902f3415e` — corrected MIB C-string escapes and regex guards.
- `ff998b8bbceab7a118d1bc19176b69c919fe542f` — LUT enumeration treats only `RT_ERR_L2_ENTRY_NOTFOUND` as normal end-of-table and reports other read errors.
- A rate-limit/SMI register status-propagation patch was attempted after the LUT fix, but it is not present in the checked parent tree; do not assume it landed. Reassess before retrying.

### CI snapshot (exact commit SHA queries)
- `4524fbd47efdaee5aae0044406cd1f149ee51988`: XY-C1 Firmware Validation: in_progress (#48462122667); RTL8367C VLAN apply status regression: completed/success (#48462122961); RTL8367C PHY power failure recovery: completed/success (#48462122835); GitHub Actions Workflow File Size Guard: completed/success (#48462122960); AI handoff documentation contract: completed/success (#48462122858); RAETH TRGMII calibration timeout regression: completed/success (#48462122856); HTTPD Authentication and Security Regression: completed/success (#48462122983); NVRAM transaction boundary audit: completed/cancelled (#48462122731); Switch CLI ioctl failure-status regression: completed/success (#48462122789)
- `801884d280fdc5452d79cfb85830b529f77a11ba`: HTTPD Authentication and Security Regression: completed/cancelled (#48462292585); Switch CLI ioctl failure-status regression: completed/success (#48462292963); RAETH TRGMII calibration timeout regression: completed/success (#48462292384); NVRAM transaction boundary audit: completed/cancelled (#48462292369); RTL8367C VLAN apply status regression: completed/failure (#48462292301); RTL8367C PHY power failure recovery: completed/success (#48462292310); XY-C1 Firmware Validation: completed/failure (#48462292129)
- `d076ff799b15eed2b50b754c81781e8902f3415e`: HTTPD Authentication and Security Regression: completed/success (#48462382230); RTL8367C VLAN apply status regression: completed/failure (#48462382268); RTL8367C PHY power failure recovery: completed/success (#48462382316); NVRAM transaction boundary audit: completed/cancelled (#48462382186)
- `ff998b8bbceab7a118d1bc19176b69c919fe542f`: RTL8367C VLAN apply status regression: completed/failure (#48462507603); RAETH TRGMII calibration timeout regression: completed/success (#48462507019); XY-C1 Firmware Validation: in_progress (#48462507509); RTL8367C PHY power failure recovery: completed/success (#48462507061); HTTPD Authentication and Security Regression: completed/success (#48462507104); Switch CLI ioctl failure-status regression: completed/success (#48462507163); NVRAM transaction boundary audit: completed/success (#48462507183)
- The regression workflows compile C policy tests as GNU89 with `-Wall -Wextra -Werror` and ASan/UBSan, then run source-contract checks. Do not interpret those as a complete firmware/kernel build.
- During development, some exact-SHA runs failed on test fixture initializers or over-escaped Python regexes. Those checker/fixture defects were subsequently corrected in later commits above; retain the historical failures in mind when reviewing individual run records.
- The earlier experiment `db74a59e2f005973d2c017acf46374157ffa200a` changed monitor-resume behavior contrary to the handoff's fail-closed rule. It was immediately reverted by `8d945c8e792894db6e5926bca3e6cb6052196c69`; no such behavior change remains.

### Exact first task for the next session
1. Fetch current `main` and exact-SHA Actions for the parent commit above and the handoff-note commit immediately after it. Resolve any FAIL before expanding the driver audit; PENDING runs do not block independent review.
2. Continue auditing `rtk_hal.c` and `sw_ioctl()` for SDK calls whose status is ignored or whose output is read before a successful getter. Check the current tree first: another session may have landed the rate/SMI patch or other concurrent work.
3. Keep the frozen backup unchanged. Do not revisit the already completed WAN monitor, DBDC APCLI rollback, PVID-order, or switch-initialization audits unless a new regression demonstrates a defect.

### Validation limits
- No physical-router validation was performed in this session.
- No full target firmware/kernel cross-build was established by these source-regression workflows.
- The userland `/dev/rtl8367` control backend was not conclusively found/mapped during the bounded search; avoid claiming these kernel-side ioctl fixes cover an unverified alternate backend.

### Recent main history snapshot
- ff998b8bbceab7a118d1bc19176b69c919fe542f fix(rtl8367c): report LUT enumeration failures
- d076ff799b15eed2b50b754c81781e8902f3415e test(rtl8367c): correct MIB guard escapes
- 801884d280fdc5452d79cfb85830b529f77a11ba fix(rtl8367c): propagate MIB counter read failures
- 4524fbd47efdaee5aae0044406cd1f149ee51988 fix(rtl8367c): propagate IGMP and trunk failures
- 7b372ab2b4f584eff38ccf945eade0b2cb0fc102 fix(rtl8367c): propagate QoS ioctl failures
- 91f93ce1a598537d2b80b9a65da6b55cb29465c0 fix(rtl8367c): guard QoS queue updates
- d49347e87168a4c204d4032d170afe4956c6a936 fix(rtl8367c): propagate PHY register ioctl failures
- 17e713ae2f1b796ae9d843ceb2daac59a46d1192 fix(rtl8367c): propagate L2 and mirror ioctl failures
- cf049db963b997604e722e07a57c7ffcc0ceb228 test(rtl8367c): correct VLAN ioctl regex guards
- 7ccbb448da47a8c9052bf879f587bce2877af986 fix(rtl8367c): propagate PHY status read failures
- ba9ab9fe1f1352d8c50e8e511994d6cda0e76115 fix(rtl8367c): propagate VLAN dump read failures
- 05623f521e1cbdf2d2f6bd74d70ab2601b494a51 test(rtl8367c): align VLAN tag status contract
- 18c8e42fd21999ee9ddd4af8e5226fb0437f1887 fix(rtl8367c): propagate VLAN control ioctl failures
- 2e0d680e13e9cd48a590027c9a7ef864cf067818 test(rtl8367c): fix regression guards for GNU89
- 058d6315f5fd1bd02d09d89c16b058c8669ba6b7 fix(rtl8367c): propagate VLAN apply failures
