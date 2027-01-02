# Cross-session execution mandate

## Current repository state

- Current live `main` before this handoff update: `097e1091112fe460fc89c2a5e224c5d478c9075b`. This update is a new atomic child; retrieve the live ref for its resulting SHA. The roadmap is 129,479 UTF-8 bytes, below the 131,072-byte AI handoff cap.
- Latest production-source commits: `b621cb748583c026d0ef3505060b10f1af31a9f3` adds boot-time VLMCSD recovery; `b0f36811b7a8052a301e289f684d21d582728153` fixes storage-hotplug WINS selector transition refresh. Later commits `618970e7d81424da2bcea7a0e1f2aba246bdb0f5`, `fa68ca36ab2e76814f2723063160be8864954bd3`, `b95c71495eaeb9c0d7414f408823429e8ec5db6a`, and `916237348db60fa8fa5e9b7393d2e5a5069dd8c2` are checker/workflow/dev-log corrections only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical `work/*` refs remain untouched. Historical PR #1 remains closed/unmerged.
- No local full firmware checkout/toolchain or physical router is available. Remote Actions can establish host/build L3 only; physical-router L4 remains unverified.

## Completed source slice

### GPIO button daemon startup ownership and readiness

- Detached startup uses a private singleton lock, treats procfs inventory as a snapshot, fails closed on invalid inventory and retries only UNKNOWN/EAGAIN identity races within the four-attempt bound.
- Readiness is published only after successful netlink subscriber setup and `btn_ev` initialization.
- GPIO startup/timing regression `#53214616744` PASS on production SHA `80a5a07`; the duplicated umbrella assertion was corrected in `3186a4c` to check the actual policy helpers in `gpio_btn_daemon_policy.h`.

### WINS/NMBD DHCP option 44 lifecycle

- Audited `start_wins()`, `stop_nmbd()`, `restart_nmbd()`, `restart_smbd()`, `run_samba()`, `start_stor_apps()`, `stop_samba()`, `stop_ftpsamba()`, `stop_stor_apps()`, and PID 1 `RCN_RESTART_NMBD`/`RCN_RESTART_WINS`.
- Selective `stop_samba_locked(0)` preserves nmbd when WINS is enabled and refuses a stop when the selector is unreadable. DNSMasq only publishes local DHCP option 44 when WINS is enabled and live nmbd inventory is confirmed RUNNING; UNKNOWN fails closed. External `dhcp_wins_x` is independent.
- `restart_smbd()` covers stable WINS-enabled restarts; policy tests include enabled→enabled, enabled→disabled, disabled→enabled, disabled→disabled and unknown endpoints.
- Found a storage-hotplug gap: `start_stor_apps()` gated DHCP reconciliation on only the post-`run_samba()` WINS selector. A 1→0 transition could retain stale option 44. Commit `b0f3681` snapshots checked WINS selector state before and after `run_samba()`, then uses `samba_wins_dhcp_refresh_required_for_restart()` to conservatively queue DNSMasq refresh when either endpoint is enabled or unknown.
- Checker follow-ups `618970e`, `fa68ca3`, `b95c714`, and `9162373` fixed workflow/source-checker assumptions around wrapped C calls, the new selector snapshots, and the split-line `start_stor_apps()` definition. Exact Samba workflow now passes on `9162373`.

### VLMCSD runtime and boot-time firewall recovery

- Runtime firewall/mode revocation stopped VLMCSD, but a later verified grant restored VPN listeners only, leaving configured KMS stopped and `_VLMCS._tcp` absent. Commit `027a9bb` added a pending latch and restores VLMCSD only after mode promotion and full listener-group containment; it then rebuilds DNSMasq, retaining the latch until both actions succeed.
- Follow-up audit found boot preflight could stop VLMCSD before `start_services_once()` without setting that latch. Commit `b621cb7` applies the same pending-latch policy before both boot and runtime containment; it preserves recovery across unverified boot mode and later canonical grants.
- Unit tests cover denial, containment, canonical grant and retry-latch semantics. Firewall and DNSMasq workflow runs on the boot recovery series passed.

### Stop-group and firmware-update restoration

- `stop_misc()`, `RECORD_SERVICE_STOP`, `kill_services()` and `firmware_update_restore_misc_services()` were traced; independent stop attempts preserve first error and restore starts remain identity-checked/idempotent.
- Commit `46475b8` briefly added an unnecessary firmware-preparation WINS refresh based on the incorrect assumption that `stop_services_without_usb_printer(0)` stops nmbd. Inspection proved it does not; `stop_services_lan_wan()` stops nmbd. Commit `1ff028d` reverted the false positive. Do not reintroduce it.

## Verification boundary

### Exact-head Actions

- Boot-time VLMCSD source commit `b621cb7`: Firewall Startup Stability `#53221130827` PASS (38 steps); DNSMasq lifecycle `#53221130862` PASS (26); Process lifecycle `#53221131277` PASS; AI handoff `#53221130858` PASS. XY-C1 build `#53221131473` PASS (66 steps, including TRX verification/artifact stage).
- Storage-hotplug WINS source commit `b0f3681`: Process lifecycle `#53221904953` PASS (162 steps); DBDC `#53221904931` PASS for both JCG-836PRO and JCG-Q10Pro; XY-C1 `#53221904849` remains IN_PROGRESS in `Build XY-C1` (62 successful steps, no failed steps; build job still running).
- USB storage hotplug run `#53221904894` failed in its inline caller-graph checker because it expected the removed post-state-only WINS selector call. Workflow assertion was updated in `b95c714`; exact rerun `#53222458221` PASS (70 steps).
- Samba source-checker sequence: run `#53221904887` failed on a stale old helper assertion; `#53222349106` then exposed a wrapped-argument substring assumption. Workflow assertions corrected in `618970e` and `fa68ca3`; standalone checker split-line function marker fixed in `9162373`. Final Samba run `#53222522651` PASS (22 steps).
- AI handoff validation on `9162373`, run `#53222522667`, PASS (7 steps); current roadmap-cap correction `097e109` also passes AI handoff run `#53223088314` (9 steps). The prior roadmap docs run `#53222841703` correctly failed the 131,072-byte size guard; commit `097e109` compacted completed history and brought the file to 129,479 UTF-8 bytes.
- Workflow syntax validation for the storage-hotplug workflow on `b95c714`, run `#53222458101`, PASS (5 steps).
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Finish the latest XY-C1 target build

- The only active production-source verification item is XY-C1 run `#53221904849` for storage-hotplug WINS commit `b0f3681`; DBDC and USB hotplug validations now PASS. Recheck the exact job and inspect the first causal step if it fails.
- Roadmap size contract now passes on `097e109`; AI handoff run `#53223088314` PASS. Continue distinct source work while XY-C1 is running; do not wait on PENDING.
- Avoid repeating completed GPIO, WAN DHCP-overlap, PID identity, `stop_misc()`, Samba selective-stop and false firmware-WINS-refresh investigations.

## Exact first action for the next GPT

1. Read live `main` and confirm the frozen backup still equals `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact XY-C1 run `#53221904849` for source commit `b0f3681`; DBDC `#53221904931` and USB hotplug `#53222458221` are already PASS.
3. If XY-C1 fails, inspect its first causal step and log, then fix in a separate atomic source/test commit. If still running, continue an independent source task.
4. After XY-C1 closes, continue on a distinct confirmed lifecycle issue; keep live WINS/KMS publication tied to verified daemon state and preserve the first errno.
5. For each slice, update one complete Git tree/commit and move `main` with `force:false` plus the expected parent SHA; verify Actions for that exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Before context exhaustion, inspect current exact-head Actions and record material PASS/FAIL/PENDING transitions in this handoff; do not leave a stale first action or verification status.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
