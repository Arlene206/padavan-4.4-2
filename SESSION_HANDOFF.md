## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current main before this repair: `0920c832c247662964ebd270b3a3847be1cd4206` (`fix(rc): restore captured errno after helper logs`). Its attempted RC errno follow-up contained malformed edits in `storage_load_time()` and `rc_led_nvram_read_enabled()`, plus a source checker block that treated declarations as diagnostic markers. This repair restores compilable control flow and replaces the invalid contract assertions.
- `storage_load_time()` now has valid declarations and the restored `rc_io_retry_progress()` statement. Its `LONG_MAX - 5L` overflow branch restores `EOVERFLOW` after logging. `rc_led_nvram_read_enabled()` again has a braced input-validation guard and restores the checked NVRAM status after its failure diagnostic.
- Regression coverage: `scripts/check_timezone_env.py` now checks the persisted-time overflow log/errno order; `.github/workflows/rc-led-nvram.yml` checks the LED reader's errno restoration. Both workflows already trigger on `rc.c`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- Before this repair, Actions on `0920c832c247662964ebd270b3a3847be1cd4206` included MTD storage #52470614623, RC LED #52470614569, XY-C1 #52470614667, AI handoff #52470614728, watchdog #52470614853, timezone #52470614456 and Process lifecycle #52470614829; they were all queued at last poll. These do not validate the repair.
- Last historical same-SHA XY-C1 Build/TRX/artifact PASS remains #52462359324 on older source SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. No current L3/L4 claim; physical-router L4 is NOT VERIFIED.

## Active task

Verify this corrective RC errno slice on its exact main SHA, then continue independent caller-backed lifecycle/status defects.

- Production: `trunk/user/rc/src/rc.c`.
- Source contract: `scripts/check_timezone_env.py` (persisted-time overflow), plus the inline contract in `.github/workflows/rc-led-nvram.yml` (LED read failure errno).
- Inspect exact-head timezone, RC LED, MTD storage, Process, watchdog, AI handoff and XY-C1 workflows. Repair any remaining failure before proceeding.

## Verification boundary

- Parent `0920c832c247662964ebd270b3a3847be1cd4206` had queued runs listed above; none establishes PASS for this repair.
- Same-SHA XY-C1 Build, TRX verification and artifact upload are required for L3. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-SHA timezone, RC LED and MTD storage jobs to confirm both new errno assertions execute and the repaired C compiles. Poll Process/watchdog/AI/XY-C1 as well. Diagnose failures from logs and fix on main. Continue an independent caller-backed RC/PID 1 or service-lifecycle task while queued checks run. Do not repeat startup recovery; do not claim L3/L4 without their respective verification.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit it atomically, and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
