# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this checkpoint: `6b1263809da68e6d0442d43501e205956aa7b0bb`, a documentation-only child of `ca2b834bffac84fcfd732d721170a26040de9073`; both are documentation descendants of production/source commit `dd07563fb85546e0b6980fc74aa4f07e8add1f91`.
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

### SSH daemon lifecycle rollback closed — source paths and exact CI evidence

- Traced start_sshd_with_mode(), sshd_start_failure_recover(), restart_sshd_unlocked(), stop_sshd_unlocked() and the public lifecycle-lock wrappers in trunk/user/rc/src/services.c; cross-checked sshd_daemon_policy.h, sshd_lifecycle_lock.h, detached-daemon rollback policy/tests, SSH daemon tests, scripts/check_sshd_start_rollback.py, trunk/user/openssh/sshd.sh and the dedicated workflow.
- The inspected path serializes lifecycle transitions, uses tri-state inventory and process identity, preserves the primary startup errno, and applies bounded three-interval grace rollback after failed detached startup. UNKNOWN never becomes ABSENT. No concrete source defect was found; no speculative edit or no-op commit was made.
- Exact SSH source SHA 687373d1775fe1118c4bf7ac96063a279fc9f4f0: SSH detached daemon startup rollback #52746977041 PASS; Process lifecycle inventory #52746976892 PASS; XY-C1 #52746976581 PASS (Build, TRX and artifact). The current services.c blob is still f7ac924f2dec00e8b2b97a385551657286c80fdc, unchanged since that SSH-tested source.
- DNSMasq workflow #52746977159 on the same SHA initially failed only because a compact-source checker expected the local declaration with spaces removed. Checker-only fix 811a11b5c09e01ce505a32a7bf25e5c0c6c9a168 corrected the assertion; DNSMasq workflow #52747037292 then PASSed. HTTPD run #52746977119 on the SSH SHA was CANCELLED, not a pass; the later production SHA dd07563fb85546e0b6980fc74aa4f07e8add1f91 has HTTPD #52773192051 PASS.

### RC/PID 1 and WAN remote-listener readiness — investigation in progress

- Reviewed rc.c:init_router(), PID 1 wait/reap and console paths in init.c, services.c:start_services_once(), and WAN start/callback paths in net_wan.c. No new confirmed defect has been established in those broader paths.
- A specific contract question remains: DHCP IPoE starts udhcpc using -d (without waiting for a lease), and udhcpc_start_and_verify() verifies the live PID identity but not an address/route. The dynamic WAN fallback used for VPN/UPnP boot authorization is based on aggregate startup status plus configured interface, whereas static IPoE has an explicit pre-route/configuration gate. This may be intentional for deferred DHCP readiness; do not change it until the callback and subsequent listener-restart path are traced.
- The current net_wan.c implementation starts the DHCP client in start_wan_internal(), then wan_up_internal_with_route_status() handles route/resolver setup and queues firewall work after lease callbacks. Determine whether the generated /tmp/udhcpc.script bind/deconfig callbacks restart VPN/UPnP listeners or whether startup can leave them absent/prematurely exposed.

### Next source investigation: DHCP bind callback and remote listener readiness

- Locate the producer of SCRIPT_UDHCPC_WAN (/tmp/udhcpc.script) and trace its deconfig/bound/renew/leasefail event dispatch through wan_up(), queue_wan_firewall_restart(), firewall/UPnP reconciliation and VPN server lifecycle.
- Decide from those call paths whether a verified DHCP-client PID is intended to authorize remote-facing listeners before lease/route readiness, and whether a later successful lease actually reconciles those listeners. Compare the dynamic fallback with the static IPoE remote-service gate.
- Only if the trace proves a security or availability defect, add a focused pure policy and GNU89 regression with the production caller change in one atomic source/test slice. Do not blindly add a lease wait or change remote-service authorization; preserve deferred DHCP behavior, startup order and listener recovery semantics.
## Verification boundary

- Exact production/source SHA `dd07563fb85546e0b6980fc74aa4f07e8add1f91`: all five push runs completed successfully:
  - Networkmap signal lifecycle #52773192035: PASS.
  - Process lifecycle inventory #52773192066: PASS.
  - HTTPD authentication/security #52773192051: PASS.
  - NVRAM transaction boundary #52773192045: PASS.
  - XY-C1 firmware validation #52773192122: PASS; Build XY-C1, TRX verification and artifact upload all succeeded.
  - Artifact #18251251004: `XY-C1-firmware-dd07563fb85546e0b6980fc74aa4f07e8add1f91`, 13,072,319 bytes, not expired at last check.
- Documentation checkpoint ca2b834bffac84fcfd732d721170a26040de9073: AI handoff documentation contract #52773621744 PASS; all eight push workflows on that SHA completed successfully.
- SSH lifecycle source SHA 687373d1775fe1118c4bf7ac96063a279fc9f4f0: SSH detached daemon rollback #52746977041 PASS, Process lifecycle #52746976892 PASS and XY-C1 #52746976581 PASS including Build/TRX/artifact. DNSMasq #52746977159 initially failed only on a whitespace-sensitive checker; checker-only fix 811a11b5c09e01ce505a32a7bf25e5c0c6c9a168 was verified by DNSMasq #52747037292 PASS. HTTPD #52746977119 on the SSH SHA was CANCELLED; later HTTPD #52773192051 on exact production SHA dd07563... PASS.
- Handoff/documentation SHA 6b1263809da68e6d0442d43501e205956aa7b0bb: AI handoff documentation contract #52776816317 FAIL because the handoff omitted its mandatory end-of-session checkpoint sentence. This checkpoint adds the exact contract sentence and refreshes the next action; inspect the new commit's exact-head documentation run.
- Exact Networkmap follow-up SHA `35cd213a708ac752a38270215e6b41dbd9f660e6`: Networkmap #52771711570 and HTTPD #52771711467 PASS.
- Exact production SHA `6dcad100cd9535ee3032779c43e957a966039590`: XY-C1 #52771079982 Build/TRX/artifact PASS; artifact #18250067495, 13,072,415 bytes. Networkmap checker failures on that SHA were corrected in later checker-only follow-ups and the exact `35cd213...` Networkmap run passed.
- Historical WAN6/SIT checker-only alignment commits `e6be289...`, `cabee788...` and `e7c753a...` changed assertions, not WAN6 production behavior.
- Physical-router L4, hardware WAN/LAN rollback and on-device runtime remain NOT VERIFIED. Do not infer them from host tests or firmware artifacts.

## Exact first action for the next GPT

1. Read this handoff and fetch live `main`; startup recovery and the frozen-backup check have already been completed. Do not repeat the broad startup audit or update the backup.
2. The dynamic DHCP remote-listener readiness defect is CLOSED by source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e`. Do not repeat the callback trace or modify that gate without new evidence.
3. Continue P1 RC/PID 1 startup-result propagation through a distinct caller-backed path. The current pass rechecked PID 1 session/signal/reaper behavior and shared PID-file inventory; the inspected policies and fail-closed revalidation were coherent, with no new source defect proven. Start from `rc.c:init_router()` / `services.c:start_services_once()` and inspect one remaining status/rollback consumer end-to-end; do not re-audit already covered PID 1 or PID-file mechanisms.
4. For a proven defect, add a focused GNU89 regression, run the relevant host sanitizer/source checks, build all blobs into one complete tree and one commit, then update `main` using `force:false` and `expected_sha`. Inspect Actions for that exact SHA and continue independent work while builds are pending.
5. Product SHA `3e6074e...`: WAN DHCP callback, WAN route status, USB modem source checker, firewall startup, VPN server lifecycle, WAN IPv4, HTTPD, process-lifecycle inventory, process inventory fail-closed, and network-daemon startup-wait workflows have all passed. XY-C1 firmware validation and Wireless DBDC cross-builds were still in progress at the last poll; verify exact-SHA Build/TRX/artifact and both DBDC board jobs before claiming L3/L4.
6. Do not repeat completed Networkmap, NFS stop-status, Optware retry-alarm, watchdog startup-wait or SSH lifecycle audits without new evidence. The frozen backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
