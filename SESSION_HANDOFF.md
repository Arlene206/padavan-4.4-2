# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main at this checkpoint: d28187851c0ca7450047209b4a0fd201c9f548a0. Re-fetch before every later write because the rotator may advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Startup protocol was restored once in this session. Historical detail remains in `dev_log.md`, `docs/handoffs/`, and Git history; do not repeat closed audits.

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
2. Trace the server-side `/start_apply.htm` path for `Advanced_BasicFirewall_Content.asp` and determine whether changing `sshd_wopen`/`sshd_wport` always schedules a firewall rebuild independently of `restart_sshd_unlocked()`'s before/after process-state comparison. The client page posts to the generic apply endpoint and leaves `action_script` empty; the SSH daemon code refreshes firewall only when its state predicate says a refresh is needed. Prove the full server-side trigger before changing either side. Add a focused regression and source fix only if the apply path leaves stale SSH firewall rules.
3. While any exact-SHA Actions are PENDING, continue a separate independent source-backed task; do not wait idly or repeat the closed PID-file, K95, MiniUPnP, WDS/APCLI, or DHCP-route reviews.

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
