## Latest checkpoint — 2026-12-24 — Close SSH WAN firewall event-path investigation

- Main parent: `279a9426b59c2d56eb666feb4eddefd8e79fbb49`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Traced `Advanced_BasicFirewall_Content.asp` through the HTTPD apply/update path and variable event table. `sshd_wopen` and `sshd_wport` are independently mapped to `EVM_RESTART_FIREWALL`; `sshd_enable` maps through the SSH daemon restart event with a firewall follow-up. Therefore changing WAN SSH access/port schedules a firewall rebuild directly and does not depend on `restart_sshd_unlocked()` detecting an sshd running-state transition.
- No production defect was found in this path; do not add a redundant unconditional firewall restart to the sshd lifecycle handler. No source change was made for this investigation.
- The latest PID-file batch publication-race fixture correction is on `d28187851c0ca7450047209b4a0fd201c9f548a0`. Exact-SHA push runs currently visible for that commit: AP/router mode checked-consumer regression#51690694009:completed/success; Process lifecycle inventory - d28187851c0ca7450047209b4a0fd201c9f548a0#51690693723:completed/success; HTTPD Authentication and Security Regression#51690693724:completed/success; NVRAM transaction boundary audit#51690693772:completed/success; Process inventory and lifecycle fail-closed regression#51690693768:completed/success. Treat unresolved conclusions as unverified/PENDING; do not infer PASS from workflow creation.
- Next: verify the exact `d281878` Process/Inventory/Storage Actions, then continue a separate source-backed issue. Keep the frozen backup read-only.

# SESSION HANDOFF — 2026-12-24

## Current repository state

- Main at this checkpoint: d28187851c0ca7450047209b4a0fd201c9f548a0. Re-fetch before every later write because the rotator may advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Startup protocol was restored once in this session. Historical detail remains in `dev_log.md`, `docs/handoffs/`, and Git history; do not repeat closed audits.

## Active task

- The PID-file publication race production fix is `43da8d7e8726442a46dfa78f0bc71180347a07c5`; its complete fake-procfs regression fixture follow-up is `d28187851c0ca7450047209b4a0fd201c9f548a0`. Exact-head host Actions passed on `d281878`; later commits through `5ff894a` are documentation-only.
- The previously queued SSH firewall apply-path investigation is closed without a source change: `variables_FirewallConfig[]` assigns `sshd_wopen`, `sshd_wbfp`, and `sshd_wport` to `EVM_RESTART_FIREWALL`; `ej_notify_services()` dispatches that event through `events_desc[]` to `RCN_RESTART_FIREWALL`. The generic `/start_apply.htm` path therefore rebuilds firewall rules on those setting changes independently of the daemon restart predicate.
- Current engineering task: continue a bounded AliyunDrive WebDAV lifecycle review in `trunk/user/aliyundrive-webdav/aliyundrive-webdav.sh`, its regression `tests/aliyundrive_webdav_lifecycle.sh`, and `scripts/check_aliyundrive_webdav_lifecycle.py`. Focus on full procfs inventory completeness, PID/start-time/executable identity publication, and revalidation immediately before TERM/KILL. Existing code performs multiple generation/UID/executable checks; do not weaken those checks or invent a defect. First identify a concrete uncovered race and add a failing regression before modifying production code.
- AdGuardHome process/lifecycle review is partial only; its code appears fail-closed in the inspected slices, but no complete audit is claimed.

## Source work preserved

- `c75dadab95ea489c99c9ce12d1574fab810fea84` fixed the direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached `/opt` actions fail closed.
- `1ca5eb21703d6b792aff22305c940c937180d303` moved `miniupnpd_lan_interface_policy.h` into unconditional `services_ex.c` include scope; its declarations are used outside the Samba/NMB guard.
- `43da8d7e8726442a46dfa78f0bc71180347a07c5` fixed the PID-file batch publication race: read all valid PID-file authorities before taking the single shared procfs snapshot, then revalidate the paths before returning identities.
- `d28187851c0ca7450047209b4a0fd201c9f548a0` corrected the deterministic race-test fake procfs. When the target daemon is hidden, the fixture now exposes a separate numeric task whose stat read is ENOENT, matching a real nonempty procfs inventory. The production implementation was not changed in this test-only follow-up.

## Exact Actions evidence on current source/test checkpoint

All runs below are attached to exact head SHA `d28187851c0ca7450047209b4a0fd201c9f548a0` and completed SUCCESS:

- Process inventory and lifecycle fail-closed regression: run `51690693768` (including the PID-file publication race regression).
- Process lifecycle inventory: run `51690693723`.
- HTTPD Authentication and Security Regression: run `51690693724`.
- NVRAM transaction boundary audit: run `51690693772`.
- AP/router mode checked-consumer regression: run `51690694009`.

The earlier firmware L3 evidence remains scoped to production SHA `1ca5eb21703d6b792aff22305c940c937180d303`: DBDC run `51686480174` passed JCG-Q10Pro and JCG-836PRO Build/TRX/artifact upload; XY-C1 run `51686479961` passed Build/TRX/artifact upload. Those results do not apply to the later test-only commit `d28187851c0ca7450047209b4a0fd201c9f548a0`. No physical-router L4 test was performed.

## Completed test failure diagnosis

- The first exact-head Process run on `285ca765e3ff45d0cee98a6b77832ffeccb8ab26` failed in `test_process_pidfile_set_publication_after_snapshot`: the fake procfs had zero numeric task entries while the target was hidden. The shared inventory correctly treats an empty procfs enumeration as incomplete/EIO, so the race-specific EAGAIN assertion was never reached.
- This was a test-fixture defect, not a production PID identity defect. The fixture now returns an unrelated numeric PID for the hidden-target case; its stat reader returns ENOENT, allowing a complete no-match scan. The directory-close callback still publishes the PID file after the batch authority read and before snapshot finalization.
- On `d28187851c0ca7450047209b4a0fd201c9f548a0`, the exact Process regression and the four other Actions above all completed SUCCESS. No local compile, MIPS build, firmware artifact, or hardware test is claimed for this test-only commit.

## Exact first action for the next GPT

1. Re-fetch live `main` and the frozen backup; preserve any rotator advancement.
2. Continue the AliyunDrive WebDAV process inventory/signal-authority review from `ald_scan_proc_executable_pids()`, `ald_process_state()`, `ald_signal_validated_processes()`, and `ald_kill_unlocked()`. Compare the tests with the complete production sequence, especially disappearing/reused PIDs during the full scan, newly appearing matching processes between TERM and KILL, and incomplete procfs directory enumeration. Add a deterministic regression for any demonstrated uncovered race, then make the smallest source fix and run the exact workflow.
3. While exact-SHA Actions are PENDING, continue independent source-backed work; do not wait idly or repeat the now-closed PID-file, K95, MiniUPnP, SSH firewall apply, WDS/APCLI, or DHCP-route reviews.

## Reviewed without a new confirmed defect

- The NFS kernel-module unload path intentionally treats busy/unknown optional module removal as best-effort; `storage_nfs_module_unload_policy.h` and its tests distinguish ABSENT, BUSY, UNKNOWN, REMOVED and FAILED. Do not convert this into a safe-eject failure without new evidence.
- Inspected the current `init_router()` → `init_bridge()` → `start_lan()` / `start_wan()` readiness flow and portions of the SSH daemon restart/rollback path. No additional reproducible defect was established in those slices; continue from the exact next action above rather than re-auditing them broadly.

## Verification boundary

Host regressions and source contracts do not imply physical-router execution. Firmware L3 evidence is only established for the exact production SHA and board matrix listed above. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

For every logical source or handoff slice, use one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with `force=false` and `expected_sha`. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live repository state and relevant exact-head Actions with this handoff before ending. Verify the engineering/source baseline, active task and progress, validation boundary, unresolved blockers, and the exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit; otherwise update only the materially stale facts in one consolidated atomic main commit.

Before context exhaustion, finish the current safe slice and leave this checkpoint accurate. Keep this file under 64 KiB and retain the required exact heading and phrases. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
