# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` before this documentation commit: `b9f57bb6c597f03280ec571703bdea39f9b97c10`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains unchanged and must not be modified.
- Production fixes in this work segment: `8310f8d797b9e37bab647e35269fa6c033a1d34f` (Aria2 strict lifecycle identity integration) and `16379181ef500f99a082c816cd0ede71bfdaa1be` (remove a duplicate C declaration exposed during integration).
- Follow-up commits are checker/workflow-only: `8f3d64a5cf6fe9a4fcfa8b1e5648a06b7476c885`, `f5e3a439c8cb4bb50e389cb327ff576b304cee2e`, concurrent contract update `ab47cdd73246c942cb20e3791d6c66c54e690c01`, `387b561e418a77e1e076a5fd6e1a6729bce51742`, `4bfa149fd79f24eb17b3412e74c92fb7c309fba1` and `b9f57bb6c597f03280ec571703bdea39f9b97c10`.
- Every multi-file source change used one complete Git tree and one commit, then a non-force expected-SHA update to `main`. No force push was used.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending every session, inspect live `main` and the immutable backup reference, compare the production/checker baseline and the active task with the live tree, and verify relevant Actions against their exact `head_sha`. Record completed, failed, cancelled and still-pending checks accurately, along with the validation boundary and the next source-level action. A pending check does not block independent work. When all checkpoint facts and the first action remain accurate, explicitly conclude the checkpoint without a file change or no-op commit.

## Active task

Aria2 process ownership is now consistent from shell lifecycle control through the C storage manager.

- `aria.sh status` exposes a tri-state contract: 0 = the exact managed instance is running; 1 = no managed instance exists; 2 = procfs or ownership cannot be verified. An empty complete procfs scan can prove absence before the managed config directory is published; a live candidate still must validate the pinned fd-7 config identity.
- `is_aria_run()` maps that status to the storage process-presence enum. `stop_aria_locked()` delegates to `aria.sh stop`, so the C manager no longer uses name-wide `kill_services("aria2c")` against unrelated same-name processes.
- The Aria2 executable-support preflight intentionally precedes the script status call; when the optional package is not installed, C skips it without trying to execute a missing script binary.
- Added shell regressions for absent/running/foreign-config/UNKNOWN states and for the C-facing status contract. A duplicate `static int` declaration in `services_stor.c` was removed and guarded.
- The exact Aria2 regression passed. The storage hotplug workflow exposed an outdated checker that still expected Aria2 to use name-wide stop; its two duplicated contract blocks were updated in `b9f57bb6c597f03280ec571703bdea39f9b97c10`. Its exact-head rerun is in progress.
- The P1 review of `restart_wifi_wl()`, `restart_wifi_rt()`, DBDC rollback, guest-isolation restoration and APCLI WAN reconciliation found no additional confirmed defect. No speculative wireless source changes were made.

## Exact validation state

All listed run IDs were matched to their source/checker `head_sha`.

- Aria2 process identity lifecycle regression `#48484157735`: PASS on `387b561e418a77e1e076a5fd6e1a6729bce51742`. It exercised status tri-state, absence before storage publication, foreign config, unreadable fd, cmdline failure, procfs failure, PID reuse/revalidation, executable identity and stop/reload cases.
- Aria2 package build `#48483369809`: PASS on `8310f8d797b9e37bab647e35269fa6c033a1d34f`; patched package configure/build, MIPS/uClibc link and path-confinement checks completed.
- Storage stop errno regression `#48483607961`: PASS on `f5e3a439c8cb4bb50e389cb327ff576b304cee2e`. Storage checked-enable snapshot regression `#48483691827`: PASS on the corresponding checker lineage.
- Broad process inventory/lifecycle regression `#48484608241`: PASS on `4bfa149fd79f24eb17b3412e74c92fb7c309fba1`; the previous run `#48484157740` had failed only because a source checker assumed the generic daemon preflight order. The Aria-specific order was corrected and the exact rerun passed.
- Exact current main `b9f57bb6c597f03280ec571703bdea39f9b97c10`: workflow-size guard `#48484964290`, storage-hotplug workflow syntax `#48484964321`, AI handoff documentation contract `#48484964430`, and HTTPD security `#48484964301`: PASS. USB storage hotplug stability `#48484964259`: IN_PROGRESS at the BusyBox/Optware ash regression stage; its final caller-graph checks have not yet run. The parent run `#48483979734` on `16379181...` had failed at the stale Aria name-wide-stop checker; this was the explicit reason for the current workflow-only correction.
- XY-C1 firmware validation `#48483979899` on production-source SHA `16379181ef500f99a082c816cd0ede71bfdaa1be`: still IN_PROGRESS at `Build XY-C1`; TRX verification and artifact upload are pending. Do not claim L3 until Build, TRX verification and artifact upload all pass on the same production-input SHA.
- No physical-router validation was performed. L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Poll USB storage hotplug run `#48484964259` on `b9f57bb6c597f03280ec571703bdea39f9b97c10` and XY-C1 run `#48483979899` on `16379181ef500f99a082c816cd0ede71bfdaa1be`. Inspect exact job steps and logs; repair any confirmed failure without weakening assertions.
2. While either run remains pending, continue the P1 network review at the callers of `restart_wifi_wl()` / `restart_wifi_rt()` in `trunk/user/rc/src/rc.c` and related boot/service dispatch. Check whether restart errors and partial rollback outcomes are propagated to the caller; do not repeat the completed function-body review.
3. Then take the next concrete P2 storage/config issue only when the caller path establishes a reproducible defect. Keep changes atomic, GNU89/toolchain-compatible, regression-tested and committed through a non-forced expected-SHA update.

## Verification boundary

- Aria shell process lifecycle and source contracts: PASS; C source was separately covered by GNU89 compilation/source-contract workflows and the broad process-lifecycle inventory regression.
- Aria package MIPS/uClibc link and path-confinement validation: PASS.
- XY-C1 for the Aria C integration source SHA `16379181...`: pending Build/TRX/artifact at last poll; no L3 claim.
- No physical router test: L4 NOT VERIFIED.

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
