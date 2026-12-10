# Current session handoff — 2026-12-10 UTC

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare exact-head Actions and leave the first next action accurate before ending.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Source/test checkpoint: `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d`. This handoff update is documentation-only and advances `main` as a normal fast-forward descendant.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must remain untouched.
- All development stayed on `main`. Multi-file writes use one complete Git tree and one commit, then update with `force=false` and `expected_sha`. No force push, development branch or PR.
- Startup protocol and handoff recovery were completed once. Do not repeat the startup audit.

## Active task

- On source/test SHA `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d`, WAN DHCP callback stability `#48501365443`, process inventory `#48501365464`, AP/router-mode checked-consumer `#48501365518` and HTTPD security `#48501365340` passed. XY-C1 cross-build `#48501365523` and NVRAM transaction audit `#48501365379` were in progress at the last poll.
- Concurrent source/test commit `32185b3e518cc9fb1cea4d45948c03774cb87ab4` fixes FRP cross-role signalling preflight. Exact FRP lifecycle `#48501123861`, process inventory `#48501123718`, HTTPD `#48501123781` and AI handoff contract `#48501123880` passed; XY-C1 `#48501123843` remained in progress at the last poll.
- This final handoff write triggers a fresh AI handoff documentation contract run. Poll the exact run for the new documentation commit; do not infer success from `#48501123880`.

## Completed source and regression work

### DHCP WAN route-transition rollback coverage

- Commit `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d` adds four direct unit regressions to `dhcp_wan_route_transition_policy.c`.
- Coverage verifies: all requested route deletions are attempted before rollback; both the prior address and old routes are restored after a deletion error; `ESRCH` for already-absent routes is idempotent success; snapshot abort preserves its primary error while attempting both restores; invalid requests cause no mutation; a successful snapshot/no-op does not roll back.
- Exact WAN DHCP callback stability workflow `#48501365443` and process inventory `#48501365464` passed on this SHA. The bounded source review found no additional confirmed defect in `net_wan.c`; next inspect the initial BOUND/static-route setup and teardown snapshot callbacks rather than assuming the tests prove all production paths.

### FRP paired-role signal preflight

- Concurrent commit `32185b3e518cc9fb1cea4d45948c03774cb87ab4` fixes a partial-stop hazard: `frp_signal_all()` previously could signal FRPC before discovering an UNKNOWN FRPS procfs inventory.
- It now snapshots both roles, validates the complete cross-role inventory and rechecks PID generations before signalling; it retains the immediate per-PID identity check just before each signal. Name-based signalling remains forbidden; Linux 4.4 has no pidfd guarantee.
- A two-role regression verifies an unreadable FRPS identity blocks the batch before either role is signalled. Exact FRP workflow `#48501123861` and process inventory `#48501123718` passed on that commit.

### NFS kernel-module unload postconditions

- Commit `5b22a56b99c0382659cd22de320eb4ea41c46c27` added NFS-specific preflight/postflight around `is_module_loaded_status()`, `get_module_refcount()` and the existing unload request. Absent modules are skipped; busy/uninspectable modules are not unloaded; removal is attempted only at zero references; postflight distinguishes removed, busy, failed and unknown.
- Dependency order and the `void` best-effort teardown API are preserved; cleanup stays non-blocking and restores caller `errno`. GNU89 policy tests cover absent/unknown/busy/attempt and removed/unknown/busy/failed outcomes.
- Exact NFS daemon start/reload workflow `#48500012762` passed on this SHA.

### Optware eject retry after /opt has already detached

- `opt-umount.sh` formerly returned success immediately when `/opt` was not mounted. If a prior unmount succeeded but restoring `/home/admin` or `/etc/localtime` failed, a later eject skipped the pending restore and could permit detach with dangling managed links or outstanding localtime state.
- `4f66ac188ff4958969ec4ca10a585be490e00553` added a locked no-mount recovery path. It only repairs `/home/admin` when its exact target is `/opt/home/admin`, selects an unoccupied same-directory stage, publishes atomically with `mv -fT`, retries localtime restoration, preserves unrelated links/stage files and refuses detach on failure.
- Regressions cover retry after home-link publication failure, localtime retry after unmount, occupied-stage preservation and custom-link preservation. The final collision-safe staging loop is `b5b4aa91cb50f7eea53b183fb71e5d5d16ee0e87`; source checker update is `b6ceffbb421bb6eb3f8cc9e4367fde43a7e581c8`. Exact USB hotplug/Optware workflow `#48498897188` passed on that descendant SHA.

### BusyBox readlink -f compatibility

- Packaged `trunk/user/aria2/aria.sh` calls `readlink -f`, but BusyBox readlink and its follow feature were disabled. `62be24d03d901c578ef2c8080fa9128ab81a8a35` enables `CONFIG_READLINK=y` and `CONFIG_FEATURE_READLINK_FOLLOW=y`, adds target-BusyBox/ash smoke coverage and makes the Aria2 checker assert both features.
- Updated stale downstream contracts that incorrectly required readlink to remain disabled (Adbyby, FRP, DNS forwarder, ZeroTier, AdGuardHome, SmartDNS, Wing and related Aria2/storage checks). Production identity probes that intentionally avoid readlink remain independent of it.
- Storage test-only `storage_test_realpath()` replaces host-specific `readlink -f` calls in BusyBox ash tests. Process checker follow-ups cover Transmission optional-binary preflight and the ash-safe path resolver.

## Exact-head Actions state

All results below were queried for the stated exact commit SHA:

- On `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d`: WAN DHCP callback stability `#48501365443`, process inventory `#48501365464`, AP/router-mode checked-consumer `#48501365518` and HTTPD security `#48501365340` PASS. XY-C1 `#48501365523` and NVRAM audit `#48501365379` were IN_PROGRESS at the last poll.
- On `32185b3e518cc9fb1cea4d45948c03774cb87ab4`: FRP asynchronous startup lifecycle `#48501123861`, process inventory `#48501123718`, HTTPD security `#48501123781`, AI handoff contract `#48501123880`, MiniUPnP UDP/NFQUEUE/parser/descriptor regressions `#48501123728`, `#48501123881`, `#48501123693`, `#48501123847`, `#48501123738`, and 802.1x `#48501123845` PASS. XY-C1 `#48501123843` was IN_PROGRESS.
- On `5b22a56b99c0382659cd22de320eb4ea41c46c27`: NFS `#48500012762`, process inventory `#48500012663`, USB hotplug `#48500012920`, NVRAM audit `#48500012804` and AI handoff `#48500012800` passed. XY-C1 `#48500012670` was still in progress at the last poll; it is superseded by later source/test checks and should not be used to infer the current cross-build result.
- On `b6ceffbb421bb6eb3f8cc9e4367fde43a7e581c8`: USB storage hotplug/Optware `#48498897188` and HTTPD `#48498897245` PASS.
- On `b84b3e8014a429774ec7ba510abd8fa07d4e0fcf`: ZeroTier lifecycle `#48498784244`, process inventory `#48498784185`, WAN route operation status `#48498784203` and XY-C1 `#48498784271` PASS.

## Exact first action for the next GPT

1. Poll XY-C1 `#48501365523` and NVRAM audit `#48501365379` for exact source/test SHA `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d`; also poll the final AI handoff contract run triggered by this documentation descendant. If a run fails, inspect its exact job log before changing code.
2. Continue the focused WAN DHCP review at `trunk/user/rc/src/net_wan.c`: follow the initial BOUND/static-route transaction through snapshot, deletion, address replacement and rollback callbacks. The unit policy tests above now cover helper ordering; look for an actual production caller defect before changing source.
3. Re-fetch current `main` and the frozen backup before any new write. Use one complete tree/commit and non-forced `expected_sha` update; do not repeat completed Optware, NFS unload, FRP cross-role or BusyBox applet audits.

## Verification boundary

- The named policy/lifecycle Actions above are exact-SHA results; no complete firmware/kernel build result is claimed for source/test SHA `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d` while XY-C1 is active.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED.
- The prior historical maintenance archive is retained below.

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
