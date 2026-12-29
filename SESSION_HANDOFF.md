## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current `main` baseline before this slice: `5b298c1294cd244654fcab914fc87aedd0644a9c`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup-branch audit were completed earlier; do not repeat.
- The LAN DHCP retry-marker test correction and source-contract update are in recent main commits; exact-head Actions for those commits should be checked alongside the new slice.
- Main-only workflow: one complete Git tree and one atomic main commit per logical task, followed by a non-forced expected-SHA update. Re-fetch live main immediately before that update. Never force push or create a work branch/PR.

## Active task

Fix the Internet monitor's mixed-generation probe configuration.

- Before this slice, `detect_internet.c:di_load_settings()` read six `di_addrN/di_portN` endpoint pairs and `di_poll_mode` under one NVRAM transaction, then separately called `get_ap_mode_status()` to read `wan_route_x`. A concurrent Router/AP switch could combine endpoint settings from one generation with behavior from another.
- The source change moves `wan_route_x` into the existing transaction and decodes it with shared `rc_ap_mode_read_status()`. A mode-read error discards the entire candidate; a missing key preserves the legacy router-mode default. Host regressions cover coherent AP-mode publication, failed mode-read cleanup and missing-key fallback.
- Source, tests, checker, workflow and handoff are prepared for one atomic main commit. Replace this baseline SHA with the resulting commit after the write succeeds.

## Verification boundary

- GNU89/Werror/ASan/UBSan host tests and source contracts are wired into `.github/workflows/detect-internet-signal-stability.yml`; inspect the exact committed SHA's Actions before closing the slice.
- Host-only validation. Do not claim L3 firmware verification unless the same production SHA completes XY-C1 Build, TRX verification and artifact upload. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Inspect exact-head detect-internet signal stability and all other triggered Actions. If the C compile, sanitizer or source-contract step fails, inspect the relevant job log and repair the causal issue. After exact-head CI passes, continue a distinct caller-backed reliability defect. Do not repeat startup recovery or closed USB-storage/wireless/firewall/IPv6/PPP reviews.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If all facts and first task remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Use one atomic main commit per logical source/test task. This requires one complete Git tree and one atomic main commit, followed by a non-forced expected-SHA update; never expose a partial multi-file state. Before context exhaustion, finish the safe slice, commit and check exact-SHA Actions, then leave a factual first task for the next GPT. Continue across conversations; recover once, then execute. Do not ask the user what to do next.
