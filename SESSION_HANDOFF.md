# Cross-session execution mandate

## Current repository state

- Live `main` immediately before this handoff checkpoint: `75035cb563ce43902b4f091b36691c5e851a310f`. This documentation update is a new atomic child of that SHA; read the live ref to obtain the resulting head.
- Latest firmware production-source commit: `027a9bb341fe06266a9753eca2a84c247ad41857` (`fix: restore VLMCSD after runtime firewall authorization`). Later commits `8bbe68d2cee1a34a802d8851049c26c23a5f48eb`, `757501cf9a0447558749a589b3ee4d9471d8cba2`, and `75035cb563ce43902b4f091b36691c5e851a310f` correct source-contract checkers and update `dev_log.md`; they do not change firmware C behavior.
- Related atomic commits in this session: `f9edefa3177ce87477b00ed315d58ba5ac31259b` aligns the Process lifecycle checker; `1ff028dc12668723c09c8bb08e00888b4c1e4a47` withdraws a false-positive firmware WINS refresh; `ba8b545206c19140c5b9cfb23066511c41313d8d` adds WINS/VLMCSD transition coverage; `027a9bb341fe06266a9753eca2a84c247ad41857` fixes runtime VLMCSD recovery.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical `work/*` refs remain untouched.
- Historical PR #1 remains closed/unmerged. No PR branch port is needed.
- No local full firmware checkout/toolchain or physical router is available. Remote Actions can establish host/build L3 only; physical-router L4 remains unverified.

## Completed source slice

### GPIO button daemon startup ownership and readiness

- Detached startup uses a private singleton lock, treats procfs inventory as a snapshot, fails closed on invalid inventory and retries only UNKNOWN/EAGAIN identity races within the four-attempt bound.
- Readiness is published only after successful netlink subscriber setup and `btn_ev` initialization.
- GPIO startup/timing regression `#53214616744` PASS on production SHA `80a5a07`; the duplicated umbrella assertion was corrected in `3186a4c` to check the actual policy helpers in `gpio_btn_daemon_policy.h`.

### WINS/NMBD DHCP option 44 transition audit

- Traced `start_wins()`, `stop_nmbd()`, `restart_nmbd()`, `restart_smbd()`, `run_samba()`, storage hotplug `start_stor_apps()`, standalone `stop_samba()`, `stop_ftpsamba()`, `stop_stor_apps()`, and PID 1 `RCN_RESTART_NMBD` / `RCN_RESTART_WINS` notification paths.
- WINS remains independent of storage-backed Samba shares. Selective `stop_samba_locked(0)` preserves nmbd while WINS is enabled and refuses a stop when the WINS selector cannot be read. Forced restart paths refresh DNSMasq after the attempted daemon transition. Storage hotplug compares live nmbd inventory before/after and queues a DNSMasq refresh for changed/unknown presence or a failed start that leaves nmbd absent.
- DNSMasq publishes local DHCP option 44 only when WINS is enabled and live nmbd inventory is confirmed RUNNING; unknown state fails closed. An explicit external `dhcp_wins_x` remains independent.
- Added the stable WINS-enabled → WINS-enabled Samba restart case in `samba_process_policy.c`: even when the selector is unchanged, restarting nmbd still requires DHCP refresh. The WINS checker also pins the ordering/status merge for PID 1 NMBD/WINS notifications.

### VLMCSD runtime firewall recovery

- Found a real gap in `services_refresh_protected_listeners_runtime_policy()`: runtime firewall/mode revocation stopped VLMCSD and refreshed DNSMasq, but a later verified grant restored remote VPN listeners only. When `vlmcsd_enable=1`, KMS remained stopped and `_VLMCS._tcp` stayed absent until a separate manual restart or boot.
- Commit `027a9bb` adds a pending latch on revocation. KMS is restored only after the new runtime mode is promoted and every protected/remote/UPnP containment group is confirmed. It then starts VLMCSD and rebuilds DNSMasq. The latch clears only when both start and DNS refresh succeed; failures preserve the primary errno and leave the recovery pending for a later refresh.
- Added policy unit tests for verified grant + containment gates and retry-latch behavior, plus integration assertions for revoke → containment → mode promotion → KMS start → DNS refresh → latch update.
- Checker-only follow-ups `8bbe68d` and `75035cb` correct compact-source whitespace assertions in the firewall integration script. `757501c` aligns the DNSMasq checker with the new pre-stop latch and later refresh gate.

### Stop-group and firmware-update restoration review

- Traced `stop_misc()`, `RECORD_SERVICE_STOP`, `kill_services()` and `firmware_update_restore_misc_services()`. Independent stop attempts preserve the first error; restore starts are identity-checked/idempotent and retain the primary firmware-preparation errno.
- Commit `46475b8` briefly added an unnecessary firmware-preparation WINS refresh based on the incorrect assumption that `stop_services_without_usb_printer(0)` stops nmbd. Inspection showed that it does not; nmbd is stopped by `stop_services_lan_wan()`. Commit `1ff028d` atomically reverted the false-positive change. Do not reintroduce it.
- The remaining firmware-update source contract still verifies the original VLMCSD-only KMS DNS refresh and rollback behavior.

## Verification boundary

### Exact-head Actions

- Process lifecycle checker alignment `f9edefa`: Process inventory/lifecycle regression `#53218644142` PASS.
- WINS/VLMCSD regression coverage `ba8b545`: Samba configuration stability `#53219599073`, Process inventory `#53219599027`, and XY-C1 build `#53219599018` all PASS.
- Revert commit `1ff028d`: Process inventory run `#53219199106` PASS.
- Runtime VLMCSD fix `027a9bb`: Process inventory `#53219940689` PASS and AI handoff documentation `#53219940922` PASS. The first Firewall Startup run `#53219940664` and DNSMasq run `#53219941083` failed in source-contract assertions, not firmware runtime tests:
  - Firewall checker initially searched a compacted string with whitespace; corrected across `8bbe68d` and `75035cb`.
  - DNSMasq checker selected the pre-stop pending-latch `if (!allow_listeners)` instead of the later DNS refresh block; corrected in `757501c`.
- Exact checker reruns: DNSMasq lifecycle `#53220255062` PASS on `757501c`; Firewall Startup Stability `#53220338158` PASS on `75035cb`; AI handoff contract `#53220338113` PASS on `75035cb`.
- XY-C1 firmware validation for production source `027a9bb`, run `#53219941010`, was still IN_PROGRESS at the last check: job `164807893391` was in `Build XY-C1` with 59 prior steps successful; TRX verification and artifact upload had not yet run. Recheck this exact run before claiming L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Finish exact-source verification and continue distinct WINS/VLMCSD lifecycle gaps

- First close the only outstanding production-source validation: exact XY-C1 run `#53219941010` on `027a9bb`. If it fails, inspect its first causal step and repair; if pending, continue independent review.
- Firewall startup policy and DNSMasq source-contract workflows now PASS on their respective checker commits. The new KMS recovery implementation itself has not changed since `027a9bb`.
- Continue only where a distinct runtime WINS/NMBD or VLMCSD transition defect is reproducible. Do not repeat the completed GPIO, WAN DHCP-overlap, PID-file authority, `stop_misc()`, Samba stop-policy, or false firmware-WINS-refresh investigations.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref once; confirm the documentation checkpoint commit is live and backup remains unchanged.
2. Inspect the AI handoff documentation validation run triggered by this checkpoint. Then inspect exact XY-C1 run `#53219941010` for production SHA `027a9bb341fe06266a9753eca2a84c247ad41857`. Do not wait on PENDING; continue independent work.
3. If XY-C1 fails, diagnose the first causal step from job logs and fix it in a new atomic commit. If it passes, record the build/TRX/artifact outcome accurately.
4. Continue from distinct WINS/NMBD or VLMCSD transitions only; keep DNSMasq local WINS and KMS discovery publication tied to live daemon inventory and preserve the first lifecycle errno.
5. For any new production change, add a focused regression/source contract, create one complete Git tree/commit, update `main` with `force:false` and the expected parent SHA, then inspect Actions for that exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Before context exhaustion, inspect current exact-head Actions and record material PASS/FAIL/PENDING transitions in this handoff; do not leave a stale first action or verification status.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
