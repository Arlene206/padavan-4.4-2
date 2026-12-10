# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Source/test checkpoint parent for this handoff update: `6a10a35f5d094123ba56eeccf4a06998174c70c5`; this documentation commit will advance `main` by one fast-forward commit.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must not be modified.
- Recent verified code/documentation commits: `ed34f8b67aa0befa98d5baec641c3142ef885e83` (Aria2 checker contract), `40f2846009783eab56606ecaf5029d35267044f6` (roadmap size compaction), `87858b3392f9395c0f7426a433b4afd9318d7465` (storage-app/Aria2 source contract), `0fc6d2832eb07078010843e873670134358f6a1b` (checker regex correction), concurrent main update `ca2627ce6673e1a537488ac52a5590004d4cad02` (Aria2 startup-order assertion), `947fb98032f3a9dbd96c42ba8dbccbcdfefd7fad` (NFS selector validation and unit cases), and `6a10a35f5d094123ba56eeccf4a06998174c70c5` (correct C empty-string literal).
- Aria2 strict shell/C identity integration and the earlier wireless, storage-removal and NFS export-generation work remain in the parent history. Do not repeat those audits without a new caller-backed defect.
- Every multi-file change used one complete Git tree and one commit followed by a non-forced `main` update with `expected_sha`. No force push, development branch or PR was used.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending every session, inspect live `main` and the immutable backup reference, compare the active task with the live tree, and verify relevant Actions against their exact `head_sha`. Record completed, failed, cancelled and pending checks accurately, along with the validation boundary and the next source-level action. A pending check does not block independent work. When all checkpoint facts and the first action remain accurate, explicitly conclude the check without a file change or no-op commit.

## Active task

NFS daemon enable configuration now distinguishes an explicit disabled value from a corrupt selector.

- `storage_nfs_enabled_status()` keeps legacy defaults: missing and empty values, and exact `"0"`, mean disabled; exact `"1"` means enabled.
- A present non-empty value outside `"0"` / `"1"` now returns `EINVAL` without modifying the output snapshot. This prevents a corrupt NVRAM value such as `"2"`, `"true"`, whitespace or `"01"` from silently being interpreted as a request to stop the current NFS service.
- GNU89 policy regression cases cover valid, missing, empty and invalid selectors and verify that invalid input leaves the caller's value unchanged.
- Commit `947fb98032f3a9dbd96c42ba8dbccbcdfefd7fad` initially encoded the NUL character literal with an extra backslash. Its NFS action failed at compile time with `-Werror=multichar`; this was corrected in `6a10a35f5d094123ba56eeccf4a06998174c70c5` to the proper C `'\\0'` literal. The exact-head NFS regression then passed. Do not present the first run as a product/source regression; it was an introduced test-build error and was corrected.
- The previous Aria2 checker failures were also triaged: the checker was aligned with the C `switch` mapping and optional-binary-before-shell-status ordering. Current USB validation on that lineage passed; no production Aria2 changes were needed in this slice.

## Exact validation state

All listed results were checked against their exact `head_sha`.

- On `ca2627ce6673e1a537488ac52a5590004d4cad02`: HTTPD `#48486995163`, XY-C1 Firmware Validation `#48486995212`, and USB storage hotplug stability `#48486995413`: PASS.
- AI handoff documentation contract `#48486646544`: PASS on `40f2846009783eab56606ecaf5029d35267044f6`; the roadmap was reduced below the 128 KiB limit.
- On current source/test SHA `6a10a35f5d094123ba56eeccf4a06998174c70c5`: NFS daemon start/reload `#48487907207`, AP/router mode checked-consumer `#48487907407`, HTTPD security `#48487907269`, and process lifecycle inventory `#48487907365`: PASS.
- Still pending at last poll on that same SHA: NVRAM transaction boundary audit `#48487907469`, XY-C1 Firmware Validation `#48487907549`, and USB storage hotplug stability `#48487907338`. Poll their exact job steps/logs; a pending run is not a reason to stop independent work.
- The superseded NFS run `#48487862764` on `947fb98032f3a9dbd96c42ba8dbccbcdfefd7fad` failed at the C policy compile due to the extra backslash; the exact-head rerun `#48487907207` on `6a10a35f5d094123ba56eeccf4a06998174c70c5` passed.
- Firmware validation is CI/cross-build evidence only. No physical router validation was performed; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Poll NVRAM `#48487907469`, XY-C1 `#48487907549`, and USB hotplug `#48487907338` against exact SHA `6a10a35f5d094123ba56eeccf4a06998174c70c5`. Triage any failure from the job logs; do not weaken source assertions.
2. While pending, inspect the NFS module cleanup contract: `unload_nfsd()` is currently void and calls `module_smart_unload()`, whose implementation distinguishes busy, absent and failed-rmmod states imperfectly. Compare it with `is_module_loaded_status()` and callers before deciding whether an observable unload failure is a real defect. Do not change best-effort cleanup semantics without proving the service postcondition and adding a GNU89 regression.
3. After that, continue a distinct P2 storage/config caller review only where it establishes a reproducible failure or unsafe side effect. Do not repeat the completed Aria2, wireless restart, safe-remove, NFS export-generation or start-stop-daemon reviews.

## Verification boundary

- NFS selector policy and GNU89 regression: PASS on the corrected current source/test SHA `6a10a35f5d094123ba56eeccf4a06998174c70c5`.
- NFS shell lifecycle, AP/router mode, HTTPD and broad process lifecycle checks: PASS on that same SHA.
- NVRAM boundary, XY-C1 and USB hotplug exact-head checks: pending at last poll.
- Earlier XY-C1/USB/HTTPD triad on `ca2627ce6673e1a537488ac52a5590004d4cad02`: PASS.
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
