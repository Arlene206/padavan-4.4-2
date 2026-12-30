# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main at the start of this checkpoint: `ca2b834bffac84fcfd732d721170a26040de9073`, a documentation-only child of production/source commit `dd07563fb85546e0b6980fc74aa4f07e8add1f91`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed behavior and rollback semantics.
- No local firmware build, target MIPS/uClibc runtime test or physical-router test was performed. XY-C1 CI is not physical-router L4 evidence.

## Active task

### Networkmap correctness work completed

- `40111328395381b41c074a4dfc058d8bf9c36c42` prevents unlocked snapshot writes after a failed `file_lock("networkmap")`.
- `cd34ab6c8564f6e2d1a28adddb0c33fcc6e684b4` propagates failed ARP sends rather than advancing a full scan.
- `7db759f8eea858acb279e7da6fd35261348ba32e` retains failed snapshot publication as pending and retries it.
- `6dcad100cd9535ee3032779c43e957a966039590` extracts and tests retry-pending and receive-timeout policies.
- `dd07563fb85546e0b6980fc74aa4f07e8add1f91` makes large-subnet `/proc/net/arp` inventory fail closed on open, header, read or close errors. Snapshot reset/publication follows only a successful inventory read. It adds the pure result policy, C regressions and source checker.
- Checker-only follow-ups `b2e84059918eb6c8a338590f73a25ce9d60f0c44`, `acc181b4d07caa7cee086d6a18ef87d38bab16c6`, `da7dd20025f4f21481b6c87f28dc2c1ba4c39c7b` and `35cd213a708ac752a38270215e6b41dbd9f660e6` align assertions with the restored complete source. Do not use intermediate truncated-source commit `7c7d6e6cf3a570079f0cdc1580a96ec4fe77f458` as a checkpoint.

### NFS stop-status audit closed — no source change warranted

- Traced `stop_nfsd_locked()` through public `stop_nfsd()`, `restart_nfsd()`, storage-removal group aggregation and callers.
- The raw nonzero `eval()` child status is intentionally preserved as the operation result; the errno side channel is retained for diagnostics. Public stop/restart and group callers gate on nonzero before starting replacements or continuing persistence/removal. PID 1 normalizes action results at its dispatch boundary.
- No status-polarity or false-success defect was found. No speculative source change or test-only commit was made. Do not repeat this audit unless its callers change.

### Deferred Optware retry-alarm audit closed — current production tree L3 verified

- `common_ex.c` keeps a five-second fallback result poll armed for RUNNING/UNKNOWN worker state, retry backoff, failed worker-group retirement, protected-listener denial, and every relaunch outcome. `rwfs_optware_schedule_result_poll()` uses `init_schedule_alarm_earliest(5U)`; the worker SIGALRM is only a fast-path hint. Exponential delay applies to relaunch attempts, not result polling.
- Existing `storage_optware_start_policy.h`, its GNU89 regression, revoke-policy regression and `scripts/check_rwfs_mount_integration.py` cover the ownership, result-channel and scheduling contracts. The reviewed code did not reveal a further defect; no extra source change was justified.
- The recent fixes are in history: `8796efbbf8d3e7dcb45d1eacef8deb39732c645e` (rearm deferred polling), `725939e76d4c9a3b05830e59b3367a8aea516281` (precise PID 1 scheduler), and `d8046e6713b62c9db1f0b157f04f7308cc55fa09` (restore SIGCHLD mask after teardown). Latest production SHA `dd07563...` passed XY-C1 Build/TRX/artifact.

### Watchdog startup-wait errno contract verified

- `watchdog_start_probe_wait()` saves the checked `service_wait_seconds()` failure before diagnostics and restores it after logging; both initial and retry readiness paths preserve the primary cause.
- Watchdog startup-probe regression #52470137658 and XY-C1 #52470137792 passed on source SHA `dea6c0f1272a99676c6b68e40be3cbb30ca38e27`. Checker correction commit `0a0c5ee703a0f26211a6048a208b7e736d2f56ca` passed watchdog workflow #52748244072. The later current product tree `dd07563...` passed XY-C1 Build/TRX/artifact.

### Next source investigation: SSH daemon lifecycle rollback

- The dashboard still marks SSH daemon RC lifecycle serialization as fixed but not yet fully revalidated on the latest source tree.
- Start with `trunk/user/rc/src/services.c`: `start_sshd_with_mode()`, `sshd_start_failure_recover()`, `restart_sshd_unlocked()`, `stop_sshd_unlocked()` and the public lifecycle-lock wrappers.
- Cross-check `trunk/user/rc/src/sshd_daemon_policy.h`, `sshd_lifecycle_lock.h`, both C regression files, `scripts/check_sshd_start_rollback.py`, `trunk/user/openssh/sshd.sh` and `.github/workflows/sshd-start-rollback.yml`. Trace the complete Dropbear/OpenSSH mode-switch, detached startup grace rollback, final process postcondition, errno and firewall refresh paths. Change code only for a demonstrated defect; retain the existing GNU89/sanitizer tests and add focused regression coverage in the same atomic slice.

## Verification boundary

- Exact production/source SHA `dd07563fb85546e0b6980fc74aa4f07e8add1f91`: all five push runs completed successfully:
  - Networkmap signal lifecycle #52773192035: PASS.
  - Process lifecycle inventory #52773192066: PASS.
  - HTTPD authentication/security #52773192051: PASS.
  - NVRAM transaction boundary #52773192045: PASS.
  - XY-C1 firmware validation #52773192122: PASS; Build XY-C1, TRX verification and artifact upload all succeeded.
  - Artifact #18251251004: `XY-C1-firmware-dd07563fb85546e0b6980fc74aa4f07e8add1f91`, 13,072,319 bytes, not expired at last check.
- Documentation checkpoint `ca2b834bffac84fcfd732d721170a26040de9073`: AI handoff documentation contract #52773621744 PASS; all eight push workflows on this documentation SHA completed successfully.
- Exact Networkmap follow-up SHA `35cd213a708ac752a38270215e6b41dbd9f660e6`: Networkmap #52771711570 and HTTPD #52771711467 PASS.
- Exact production SHA `6dcad100cd9535ee3032779c43e957a966039590`: XY-C1 #52771079982 Build/TRX/artifact PASS; artifact #18250067495, 13,072,415 bytes. Networkmap checker failures on that SHA were corrected in later checker-only follow-ups and the exact `35cd213...` Networkmap run passed.
- Historical WAN6/SIT checker-only alignment commits `e6be289...`, `cabee788...` and `e7c753a...` changed assertions, not WAN6 production behavior.
- Physical-router L4, hardware WAN/LAN rollback and on-device runtime remain NOT VERIFIED. Do not infer them from host tests or firmware artifacts.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup once; do not repeat startup recovery. Compare the new main head with this checkpoint commit's parent `ca2b834bffac84fcfd732d721170a26040de9073` and leave the backup untouched.
2. Continue the SSH lifecycle/rollback source trace listed above. Read the full functions and current exact-head workflow status before changing source; do not treat the dashboard's historical status as current verification.
3. If a concrete defect is found: modify source and focused regression together, run the GNU89/sanitizer suite and source checker, create one complete Git tree/commit, update main with `force:false` and `expected_sha`, then inspect Actions for that exact commit SHA. Keep independent tasks moving while Actions are pending.
4. Do not repeat the completed Networkmap, NFS stop-status, Optware retry-alarm, watchdog startup-wait or startup-recovery work.

## Mandatory handoff checkpoint

Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile PENDING-to-PASS/FAIL transitions and keep the first action accurate. A document edit is conditional: if the state and next task are already accurate, explicitly conclude with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
