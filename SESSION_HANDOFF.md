## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `e65daefedfea7b7bd00525fe81cafc628e080266` (`fix(watchdog): preserve CPU module errno after logs`). This commit restores timezone helper errno after eight syslog diagnostics and extends the timezone source-contract checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat them.
- Recent errno/lifecycle commits include Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN readiness `f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener authorization `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd startup `9aa22e9f36f29c1c6c98087c2c41194b95da0216`; ttyd restart `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`; legacy ss-tunnel `3493edd17bd6a62f386c98889ace6ac17649a0ae`; vlmcsd/iperf3 restart `ee69c98db776e07c7576438d7d630ed7c4afbeb4`; watchdog CPU errno `e65daefedfea7b7bd00525fe81cafc628e080266`.
- Exact parent SHA `e65daefedfea7b7bd00525fe81cafc628e080266`: 54 push Actions were queued at the last poll; watchdog #52468817808, Process #52468817756, XY-C1 #52468817908 and AI handoff #52468817498 were queued. None was a completed PASS at that time.
- Last recorded same-SHA XY-C1 L3 PASS remains #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Every later firmware SHA needs Build, TRX verification and artifact upload PASS on that identical SHA.
- Backup stays untouched. Main-only work uses complete Git trees, one atomic commit per logical task and non-forced expected-parent ref updates. Never force push or create work branches/PRs.

## Active task

Preserve timezone helper errno after diagnostics.

- `setenv_tz()` and `setkernel_tz()` set deterministic status values in errno, call `logmessage()`, then return without restoring the primary cause.
- Restore errno after both checked environment/config diagnostics and all six kernel time conversion/syscall diagnostics. The timezone source-contract checker now verifies assignment-before-log and restore-before-return for each diagnostic.
- Startup/PID1 and watchdog callers remain gated on successful checked environment setup; no timezone fallback or kernel cache policy changed.

## Verification boundary

- Exact parent SHA `e65daefedfea7b7bd00525fe81cafc628e080266` had 54 push Actions queued at the last poll. These are not evidence for this newer timezone slice.
- This is production C plus source-regression change. The new exact-head timezone workflow and same-SHA XY-C1 Build, TRX verification and artifact upload must be inspected. L3 requires all three firmware stages PASS on one SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and poll exact-SHA timezone environment, watchdog signal, Process inventory/lifecycle, AI handoff and XY-C1 Actions. Verify all eight timezone errno-order assertions execute. Inspect same-SHA Build XY-C1, TRX verification and artifact upload; diagnose failures from job logs. While workflows are queued, continue another concrete caller-backed lifecycle/status defect. Do not repeat startup recovery or completed backup/storage/wireless/firewall/IPv6/PPP audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish the current safe slice, commit it atomically, and inspect exact-SHA Actions before context exhaustion. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
