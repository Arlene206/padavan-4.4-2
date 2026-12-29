## 2026-12-29 continuation checkpoint — current

## Current repository state

- The latest completed main source commit before this slice is `ee69c98db776e07c7576438d7d630ed7c4afbeb4` (`fix(rc): preserve optional daemon restart errno`). The current slice adds watchdog CPU errno preservation and updates the watchdog workflow's embedded source regression.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat them.
- Recent main-only lifecycle/errno commits include Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN readiness `f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener authorization `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd startup `9aa22e9f36f29c1c6c98087c2c41194b95da0216`; ttyd restart `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`; legacy ss-tunnel `3493edd17bd6a62f386c98889ace6ac17649a0ae`; vlmcsd/iperf3 restart `ee69c98db776e07c7576438d7d630ed7c4afbeb4`. Earlier per-SHA validation outcomes are recorded in prior handoff entries; do not infer current validation from an older SHA.
- On exact parent SHA `ee69c98db776e07c7576438d7d630ed7c4afbeb4`, GitHub Actions returned 54 push workflows, all `queued` at the last full poll. Relevant run IDs: Process inventory/lifecycle #52468393206; XY-C1 Firmware Validation #52468392813; AI handoff documentation #52468392974; watchdog signal lifecycle #52468393104; Shadowsocks lifecycle #52468392964; LLTD #52468393124; Crond #52468393133; Logger #52468393142; Infosvr #52468392914. These were queued, not PASS, and do not validate the new watchdog source commit.
- The last recorded same-SHA XY-C1 L3 PASS remains #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Every later production SHA requires Build XY-C1, TRX verification and artifact upload to PASS on that identical SHA.
- Backup branch is frozen. Continue main-only with one complete tree and one atomic commit per logical task, followed by non-forced ref update using the expected parent SHA. Never force push or create work branches/PRs.

## Active task

Preserve CPU watchdog errno across public diagnostics.

- `start_watchdog_cpu()` and `restart_watchdog_cpu()` logged checked `watchdog_cpu` NVRAM read failures and returned without restoring errno.
- `restart_watchdog_cpu()` also logged a verified module enable/disable postcondition failure while errno could be stale; `rc_watchdog_cpu_restart_verified()` returns positive errno-style statuses but does not set errno.
- Restore `config_status` after both configuration diagnostics. For module restart failure, set errno to `status` before the branch-specific log and restore it after the log. The embedded Python source-contract step in `.github/workflows/watchdog-signal-stability.yml` now checks both config paths and the module-failure path.

## Verification boundary

- Parent SHA `ee69c98db776e07c7576438d7d630ed7c4afbeb4` had 54 exact-head push workflows queued at last poll; no PASS was recorded from that poll.
- This slice modifies production C and its workflow regression. Inspect the new exact-head watchdog workflow, Process inventory/lifecycle, AI handoff and XY-C1 after commit. L3 requires Build, TRX verification and artifact upload to PASS on one exact SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then poll exact-SHA watchdog signal stability, Process inventory/lifecycle, AI handoff and XY-C1 for this checkpoint's HEAD. Confirm the embedded errno source assertions run and inspect job logs for any failure. Verify Build XY-C1, TRX verification and artifact upload on that same SHA. While workflows remain queued, continue another concrete caller-backed lifecycle/status fix; do not repeat startup recovery or completed backup/storage/wireless/firewall/IPv6/PPP audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish the current safe slice, commit it atomically, and inspect exact-SHA Actions before context exhaustion. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
