## Latest checkpoint — 2026-12-24 — Preserve rotator advancement after verified source/test fixes

- Live main at checkpoint: `dd19167a7e799b87ca02fce5a1e5f892f9575612`; frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Since the prior checkpoint `e69eb356701f168a542cf3122049c1744919f316`, the autonomous rotator advanced main. This session did not overwrite those commits. Paths changed in the aggregate delta include: `SESSION_HANDOFF.md`, `dev_log.md`.
- The Shadowsocks status-aware late-start guard and its exact Process lifecycle regression remain in ancestry; exact Process run `51695070785` passed on `f2101ba8d8921be33ae905178e77dd1a5fcb1d96`.
- The AdGuardHome owner-race fixture now uses file-backed state for values mutated inside `$(stat ...)` command substitutions. Its latest verified exact-head checkpoint was `e69eb356701f168a542cf3122049c1744919f316`; all three relevant runs there passed (AdGuard config security `51695958037`, Process lifecycle inventory `51695958043`, XY-C1 firmware validation `51695958003`).
- Exact current-head Actions visible at checkpoint:
- MiniUPnP SSDP M-SEARCH header bounds regression: run `51696331025` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP NFQUEUE SSDP packet framing regression: run `51696331120` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP network and lease text input safety: run `51696331210` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- AI handoff documentation contract: run `51696331074` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP options parser whitespace and pointer safety: run `51696331152` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP UDP datagram receive framing regression: run `51696331188` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP select descriptor bounds regression: run `51696331132` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- 802.1x event-loop, descriptor and RADIUS safety: run `51696331050` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- Next active slice remains a bounded caller/lock audit of `start_stor_apps()`; details below. No physical-router L4 test is claimed.

# SESSION HANDOFF — 2026-12-24

## Current repository state

- Main at this checkpoint: `dd19167a7e799b87ca02fce5a1e5f892f9575612`. Re-fetch before every later write because the rotator may advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Startup protocol was restored once in this session. Do not repeat closed audits.
- The aggregate rotator delta since `e69eb356701f168a542cf3122049c1744919f316` was inspected via compare; no concurrent work was overwritten. The exact current-head Actions status is recorded above.

## Active task

- Shadowsocks duplicate-start defect is addressed: RC boot calls `start_ss_for_firmware_restore()`, then the detached network-ready `autostart.sh` formerly unconditionally called the same start command again. The late path now uses the launcher's 0/RUNNING, 3/ABSENT, 4/UNKNOWN status contract and starts only on confirmed ABSENT. Keep the fail-closed behavior.
- The AdGuardHome pre-signal owner-race test now persists state across command substitutions with files. Production identity logic was not modified by this regression repair; exact AdGuard config-security Actions on the current head pass.
- Current bounded engineering task: complete the `start_stor_apps()` call graph and global storage-operation-lock ownership audit in `trunk/user/rc/src/services_stor.c`. At the prior inspected head the call sites were inside physical-eject recovery, `storage_rollback_stor_apps_after_stop_failure()`, hotplug storage startup (while `storage_lock` is still held), and targeted safe removal. Trace every enclosing function and lock acquisition/release, including all early-return paths. If any caller can start a storage daemon without the shared operation lock, add a deterministic concurrency regression and the smallest source fix; do not assume a defect from the partial listing.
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

Current exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`:
- MiniUPnP SSDP M-SEARCH header bounds regression: run `51696331025` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP NFQUEUE SSDP packet framing regression: run `51696331120` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP network and lease text input safety: run `51696331210` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- AI handoff documentation contract: run `51696331074` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP options parser whitespace and pointer safety: run `51696331152` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP UDP datagram receive framing regression: run `51696331188` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP select descriptor bounds regression: run `51696331132` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- 802.1x event-loop, descriptor and RADIUS safety: run `51696331050` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).

The AdGuard owner-race fixture and Shadowsocks late-autostart change were separately verified on their exact SHAs as recorded in the Latest checkpoint section. Earlier PID-file fixture evidence remains exact to `d28187851c0ca7450047209b4a0fd201c9f548a0`: Process inventory/lifecycle `51690693768`, Process lifecycle inventory `51690693723`, HTTPD Authentication and Security `51690693724`, NVRAM transaction `51690693772`, and AP/router mode `51690694009` all completed SUCCESS.

Earlier firmware L3 evidence remains scoped to production SHA `1ca5eb21703d6b792aff22305c940c937180d303`: DBDC run `51686480174` passed JCG-Q10Pro and JCG-836PRO Build/TRX/artifact upload; XY-C1 run `51686479961` passed Build/TRX/artifact upload. Current exact-head firmware results above do not imply physical-router execution. Physical-router L4 remains NOT VERIFIED.

## Completed test failure diagnosis

- The original Shadowsocks guard commit `63cd78513cf3d15aa0013050ec3eb33762c01366` first failed its Process workflow because the static checker sliced the wrong block. Follow-up `f2101ba8d8921be33ae905178e77dd1a5fcb1d96` fixed the checker extraction boundaries; exact Process workflow `51695070785` then passed. No claim is made that the first failed run was green.
- AdGuardHome owner-race test attempts on `03db415a3da1fe6efd49fbb4adc82469043e0e5d` and `4bf6899d3ab142fb5aff65298a6e3c6f5a4f9599` failed because shell variable increments inside command substitutions did not persist; the test reported `uid_reads=0`. The file-backed counter/marker in `3560c790ee423789ca029817cfd86c09918c8a82` corrected that. A subsequent exact-head run exposed a changed diagnostic marker expected by the static checker; `e69eb356701f168a542cf3122049c1744919f316` restored the compatibility text. Current exact-head AdGuard config security run `51695958037` and Process lifecycle inventory run `51695958043` both completed SUCCESS.
- The PID-file fake-procfs failure and its fixture-only correction remain documented above; no production PID identity defect was inferred from that test-fixture failure.
- No local MIPS compile or physical-router L4 execution is claimed for the current test-only AdGuard regression commits.

## Exact first action for the next GPT

1. Re-fetch live `main` and the frozen backup; preserve any rotator advancement.
2. In `trunk/user/rc/src/services_stor.c`, trace every current `start_stor_apps()` call site and its full caller stack. In particular confirm the physical-eject recovery, `storage_rollback_stor_apps_after_stop_failure()`, hotplug startup, and targeted safe-removal paths all hold the global storage operation lock until integrated daemon start/restart completes. Audit every early return and lock release; do not treat a line-number match or a local lock variable as proof.
3. If a caller can race USB unmount/eject or another storage start without the shared lock, add a deterministic test reproducing the overlap, fix the lock scope, run the exact storage lifecycle workflow, and check the SHA. If all call paths are already serialized, close this review without a no-op commit and move to an independent source-backed issue.
4. While exact-SHA Actions are PENDING, continue other independent work; do not wait idly.

## Reviewed without a new confirmed defect

- Partial storage lifecycle review: `hotplug_stor.c` acquires the per-device lock and shared storage operation lock before mounting, while `services_stor.c` has several `start_stor_apps()` call sites that still require full caller-stack/early-return verification. No confirmed lock omission has been found yet.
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
