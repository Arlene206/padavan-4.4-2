## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current main before this slice: `3f9ea1187734f40ddab6c3ac8d83df4470e51f99` (`fix(rc): repair errno propagation regressions`). The malformed `storage_load_time()` / LED guard edits from the preceding commit have been repaired in `3f9ea1187734f40ddab6c3ac8d83df4470e51f99`; its exact-head timezone, RC LED, MTD, Process, watchdog, AI and XY-C1 Actions were queued at last observation.
- This slice repairs two boot-critical WLAN NVRAM error paths: `rc_nvram_wlan_read_checked()` and `rc_nvram_wlan_read_int_checked()` captured a backend or integer-parse errno, logged it, then returned without restoring errno. Both now assign normalized status before logging and restore it after the diagnostic.
- `scripts/check_router_mode_update.py` now enforces assignment → diagnostic → restoration → return for both paths. Its existing workflow triggers for `rc.c` and executes the checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- The last historical same-SHA XY-C1 Build/TRX/artifact PASS is #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. No current L3/L4 claim; physical-router L4 is NOT VERIFIED.

## Active task

Validate the WLAN checked-read errno repair on its exact main SHA, while polling the corrective RC errno slice.

- Production: `rc_nvram_wlan_read_checked()` and `rc_nvram_wlan_read_int_checked()` in `trunk/user/rc/src/rc.c`.
- Regression: `scripts/check_router_mode_update.py`, executed by `.github/workflows/router-mode-update.yml`.
- Concurrent exact-head checks to inspect: timezone #52470941770, RC LED #52470941898, MTD #52470942177, XY-C1 #52470941831, Process inventory #52470941857, Process fail-closed #52470940684, watchdog #52470940666, AI handoff #52470941889, and router runtime NVRAM #52470940652. Their observed state at last poll was queued.

## Verification boundary

- Host source-contract and policy jobs must PASS on the new exact source SHA.
- L3 requires same-SHA XY-C1 Build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then poll exact-head router-mode update and AP-mode checked-consumer runs alongside timezone, RC LED and MTD. Inspect the older #524709... runs and replace them with new-head status where superseded. Diagnose job failures from logs. Continue another caller-backed lifecycle/status defect while checks remain queued; do not repeat startup recovery or touch the backup branch. Do not claim L3/L4 without their required verification.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically, and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
