## Latest checkpoint — 2026-12-24 — Close storage lock audit and guard lanauth redirects

- Main code checkpoint before this handoff update: `ae948bbe195d7500c88e0c344332d9197bd8eb07`; the handoff commit will be a direct child of this SHA. Re-fetch live main before every later write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Main advanced from `dd19167a7e799b87ca02fce5a1e5f892f9575612` through the rotator's docs/auth work; this session compared and preserved that work before publishing `ae948bbe195d7500c88e0c344332d9197bd8eb07`.
- Closed the complete `start_stor_apps()` caller/lock audit in `trunk/user/rc/src/services_stor.c`: physical eject uses `umount_ejected()`'s shared lock; targeted remove and eject-all acquire the lock themselves; `try_start_stor_apps()` acquires it and releases on every inspected early exit; rollback is called only from already-locked paths. Nested NFS startup uses `run_nfsd_locked()`, avoiding public-wrapper recursive locking. No unsynchronized start or lock leak was found; no speculative source change was made.
- `lanauth` is an outbound WAN client, not a bridge-bound listener: it defaults to `nobind=1`, binds a local address only when `-b` is supplied, and RC starts it with `-s`/`-f` but no `-b`. Its normal WAN-up call occurs after route setup; no extra `br0` gate was justified.
- `ae948bbe195d7500c88e0c344332d9197bd8eb07` fixes a confirmed remote-input failure in `lanauth.c`: an invalid gateway redirect previously replaced `gateip`, then caused `opensock()` to call `fatal()` and exit the daemon. A new atomic redirect policy rejects invalid, embedded-NUL, or oversized input without changing the current gateway; the client closes the connection, pauses, and reconnects instead of exiting. Added GNU89 ASan/UBSan regression and source-order workflow. The local host regression passed before publication.
- Exact Actions on code SHA `ae948bbe195d7500c88e0c344332d9197bd8eb07` at this checkpoint:
  - LAN authentication remote redirect regression: run `51699623330` — in_progress.
  - Process inventory and lifecycle fail-closed regression: run `51699623346` — in_progress.
  - XY-C1 Firmware Validation: run `51699623319` — in_progress.
  - NVRAM transaction boundary audit: run `51699623460` — in_progress.
  - HTTPD Authentication and Security Regression: run `51699623310` — in_progress.
  - Process lifecycle inventory: run `51699623361` — completed/success.
  - GitHub Actions Workflow File Size Guard: run `51699623365` — completed/success.
  - AI handoff documentation contract: run `51699623474` — completed/success.
- On parent SHA `fd404cc8038a58d23876a9ddc7820e4600992afb`, LAN authentication gateway validation run `51699168241` completed/success; its other relevant source/security regressions also completed/success. XY-C1 run `51699168356` was still in_progress at last check.
- No physical-router L4 test is claimed.

# SESSION HANDOFF — 2026-12-24

## Current repository state

- Main code checkpoint: `ae948bbe195d7500c88e0c344332d9197bd8eb07`. This checkpoint update is a single documentation commit parented directly to it; re-fetch live main after publication.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Startup protocol was restored once in this session. Do not repeat closed audits.
- The rotator's advancement through `dd19167a7e799b87ca02fce5a1e5f892f9575612`, `11b425f45b1690df8a48a4d048e53e38029b1774`, and `fd404cc8038a58d23876a9ddc7820e4600992afb` was compared before the source commit. `ae948bbe195d7500c88e0c344332d9197bd8eb07` is one atomic child of the live head `fd404cc...`; no concurrent code was overwritten.
- Current exact-SHA Actions status is recorded in the Latest checkpoint section. PENDING/in_progress does not block other independent work.

## Active task

- The complete `start_stor_apps()` caller/lock audit is closed with no confirmed defect. The exact call paths and lock ownership are summarized in the Latest checkpoint section; do not repeat this audit.
- The `lanauth` redirect hardening is committed at `ae948bbe195d7500c88e0c344332d9197bd8eb07`. Its exact regression is run `51699623330`; inspect the final result and logs before treating it as PASS.
- Next independent source investigation: verify whether `auth_kabinet_read_value()` reading `wan_auth_host` and `wan_auth_pass` through two separate `nvram_get_checked()` calls can observe different configuration generations during a concurrent UI/config write. Inspect `nvram_transaction` begin/get/end semantics and the actual write path first. Do not change code unless a multi-key inconsistency is demonstrated or a focused deterministic test can reproduce it.
- Do not re-audit the closed PID-file, K95/Optware, MiniUPnP, SSH firewall apply, WDS/APCLI, DHCP-route, or Shadowsocks duplication investigations.

## Source work preserved

- `c75dadab95ea489c99c9ce12d1574fab810fea84` fixed the direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached `/opt` actions fail closed.
- `1ca5eb21703d6b792aff22305c940c937180d303` moved `miniupnpd_lan_interface_policy.h` into unconditional `services_ex.c` include scope; its declarations are used outside the Samba/NMB guard.
- `43da8d7e8726442a46dfa78f0bc71180347a07c5` fixed the PID-file batch publication race: read all valid PID-file authorities before taking the single shared procfs snapshot, then revalidate the paths before returning identities.
- `d28187851c0ca7450047209b4a0fd201c9f548a0` corrected the deterministic race-test fake procfs.
- `63cd78513cf3d15aa0013050ec3eb33762c01366` added status-aware Shadowsocks delayed autostart: already-RUNNING service is skipped; confirmed ABSENT is eligible for startup; UNKNOWN and unexpected probe failures fail closed.
- `f2101ba8d8921be33ae905178e77dd1a5fcb1d96` repaired the Shadowsocks static checker boundaries; the exact Process lifecycle run `51695070785` passed on that SHA.
- `3560c790ee423789ca029817cfd86c09918c8a82` changed the AdGuardHome owner-race test to file-backed UID read count and owner-change marker so state survives `stat` command substitutions. `e69eb356701f168a542cf3122049c1744919f316` retains the exact checker-compatible diagnostic marker. This is test-only; no AdGuard production source changed in the repair. When the target daemon is hidden, the fixture now exposes a separate numeric task whose stat read is ENOENT, matching a real nonempty procfs inventory. The production implementation was not changed in this test-only follow-up.

## Exact Actions evidence on current source/test checkpoint

Code checkpoint `ae948bbe195d7500c88e0c344332d9197bd8eb07`:
- LAN authentication remote redirect regression: run `51699623330` — in_progress.
- Process inventory and lifecycle fail-closed regression: run `51699623346` — in_progress.
- XY-C1 Firmware Validation: run `51699623319` — in_progress.
- NVRAM transaction boundary audit: run `51699623460` — in_progress.
- HTTPD Authentication and Security Regression: run `51699623310` — in_progress.
- Process lifecycle inventory: run `51699623361` — completed/success.
- GitHub Actions Workflow File Size Guard: run `51699623365` — completed/success.
- AI handoff documentation contract: run `51699623474` — completed/success.

Parent code checkpoint `fd404cc8038a58d23876a9ddc7820e4600992afb`:
- LAN authentication gateway validation: run `51699168241` — completed/success.
- Process lifecycle inventory: run `51699168287` — completed/success.
- Process inventory and lifecycle fail-closed regression: run `51699168298` — completed/success.
- HTTPD Authentication and Security Regression: run `51699168284` — completed/success.
- NVRAM transaction boundary audit: run `51699168260` — completed/success.
- GitHub Actions Workflow File Size Guard: run `51699168359` — completed/success.
- AI handoff documentation contract: run `51699168239` — completed/success.
- EAPoL configuration confidentiality and credential escaping: run `51699168272` — completed/success.
- AP/router mode checked-consumer regression: run `51699168336` — completed/success.
- XY-C1 Firmware Validation: run `51699168356` — in_progress at last check.

Earlier verified Actions for `dd19167a7e799b87ca02fce5a1e5f892f9575612`, `e69eb356701f168a542cf3122049c1744919f316`, `f2101ba8d8921be33ae905178e77dd1a5fcb1d96`, and `d28187851c0ca7450047209b4a0fd201c9f548a0` remain historical exact-SHA evidence as listed in the preceding handoff entries. They must not be restated as evidence for the current SHA.

## Completed test failure diagnosis

- The original Shadowsocks guard commit `63cd78513cf3d15aa0013050ec3eb33762c01366` first failed its Process workflow because the static checker sliced the wrong block. Follow-up `f2101ba8d8921be33ae905178e77dd1a5fcb1d96` fixed the checker extraction boundaries; exact Process workflow `51695070785` then passed. No claim is made that the first failed run was green.
- AdGuardHome owner-race test attempts on `03db415a3da1fe6efd49fbb4adc82469043e0e5d` and `4bf6899d3ab142fb5aff65298a6e3c6f5a4f9599` failed because shell variable increments inside command substitutions did not persist; the test reported `uid_reads=0`. The file-backed counter/marker in `3560c790ee423789ca029817cfd86c09918c8a82` corrected that. A subsequent exact-head run exposed a changed diagnostic marker expected by the static checker; `e69eb356701f168a542cf3122049c1744919f316` restored the compatibility text. Current exact-head AdGuard config security run `51695958037` and Process lifecycle inventory run `51695958043` both completed SUCCESS.
- The PID-file fake-procfs failure and its fixture-only correction remain documented above; no production PID identity defect was inferred from that test-fixture failure.
- No local MIPS compile or physical-router L4 execution is claimed for the current test-only AdGuard regression commits.

## Exact first action for the next GPT

1. Re-fetch live `main` and the frozen backup; preserve any rotator advancement and confirm this handoff commit is the expected child of `ae948bbe195d7500c88e0c344332d9197bd8eb07`.
2. Inspect exact-SHA Actions for `ae948bbe195d7500c88e0c344332d9197bd8eb07`, beginning with LAN authentication remote redirect run `51699623330`. Fetch failed job logs and fix any regression; do not claim a queued/in-progress run as PASS. Also reconcile the five in-progress runs listed above.
3. After CI reconciliation, investigate the two-key NVRAM snapshot consistency of `auth_kabinet_read_value()` using the existing transaction APIs and the real config write path. If the race is demonstrable, add a deterministic regression and the smallest source fix; if not, close the investigation with evidence and move on.
4. While exact-SHA Actions are pending, continue independent source work rather than waiting idly.

## Reviewed without a new confirmed defect

- Partial storage lifecycle review: `hotplug_stor.c` acq## Reviewed without a new confirmed defect

- `start_stor_apps()` call graph and all enclosing storage-operation-lock lifetimes were fully traced in `services_stor.c`; every inspected start/rollback call is under the global lock, every early return releases it, and no recursive public NFS wrapper is used. No source change was warranted.
- The `lanauth` client defaults to `nobind=1`; the RC launcher does not pass `-b`. It uses the system route to reach the configured gateway rather than binding to `br0`; the WAN-up path starts it after route setup. Do not add a LAN-bridge readiness gate based only on its name.
- The NFS kernel-module unload path intentionally treats busy/unknown optional module removal as best-effort; `storage_nfs_module_unload_policy.h` and its tests distinguish ABSENT, BUSY, UNKNOWN, REMOVED and FAILED. Do not convert this into a safe-eject failure without new evidence.
- Inspected the current `init_router()` → `init_bridge()` → `start_lan()` / `start_wan()` readiness flow and portions of the SSH daemon restart/rollback path. No additional reproducible defect was established; do not re-audit them broadly.

## Verification boundary

Host regressions and source contracts do not imply physical-router execution. Firmware L3 evidence is only established for the exact production SHA and board matrix listed above. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

For every logical source or handoff slice, use one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with `force=false` and `expected_sha`. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live repository state and relevant exact-head Actions with this handoff before ending. Verify the engineering/source baseline, active task and progress, validation boundary, unresolved blockers, and the exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit; otherwise update only the materially stale facts in one consolidated atomic main commit.

Before context exhaustion, finish the current safe slice and leave this checkpoint accurate. Keep this file under 64 KiB and retain the required exact heading and phrases. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
