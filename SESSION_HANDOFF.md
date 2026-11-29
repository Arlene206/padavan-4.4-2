## 2026-11-29 — Shared flash MTD read status contract

- Product-source base before this slice: `0fad5254dcc713316fdb278f9cd5b52ef6a4b5cb`. That commit made EEPROM consumers require status==0, but shared `flash_mtd_read()` still returned positive 3 on seek failure and positive 1 on short read. This follow-up fixes the API itself so all `<0` / `>=0` callers receive a consistent contract.
- `flash_mtd_read()` now exposes negative named statuses for invalid args, open, range, I/O, seek and incomplete reads; exact full-length read is the only success result. Added GNU89 policy tests and extended the dedicated EEPROM MTD workflow/checker with ASan/UBSan coverage and shared-source path filters.
- EEPROM MTD exact-read Action #46265011672 passed on `0fad5254dcc713316fdb278f9cd5b52ef6a4b5cb`. This additional shared API change requires fresh exact-head EEPROM MTD, Process and XY-C1 validation. L4 remains NOT VERIFIED.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Main before this checkpoint: `0fad5254dcc713316fdb278f9cd5b52ef6a4b5cb`; it contains the factory EEPROM exact-read fix in `common_ex.c`. This commit extends the product-source baseline with the shared MTD read contract.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- Startup protocol and branch inventory were completed once in this session. Do not repeat completed bootstrap, branch comparisons, or finished audits without new evidence.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- XY-C1 run #46262878673 PASS on exact product SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: Build XY-C1 PASS; TRX verification PASS; artifact upload PASS. L3 VERIFIED for this product source.
- Process lifecycle umbrella #46263661376 PASS on exact main SHA `172210dedcc34df28e250574547fc381d241b4d1`. The persisted system-time regression and shared-library/RC integration boundary checks both completed successfully.
- AI handoff docs #46263661379 PASS and MiniUPnP descriptor bounds #46263661413 PASS on exact main SHA `172210dedcc34df28e250574547fc381d241b4d1`.
- HTTPD auth/security #46263253354 and AliyunDrive WebDAV #46263253358 PASS on preceding checker SHA `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- L4 physical-router/hardware runtime remains NOT VERIFIED.

## Active task

Continue the P1 whole-repository stability queue in `REFACTOR_ROADMAP.md`, prioritizing concrete security or severe runtime defects. Do not repeat completed DHCP self-pipe, WSDD2, USB hotplug, Process inventory, MiniUPnP bounds, storage-time parser, SCUT crontab, WAN first-error, factory EEPROM exact-read, or shared MTD read-status slices. The current shared MTD API change needs exact-head EEPROM/MTD, Process and XY-C1 validation. Avoid speculative interface changes to LED/button setup calls.

## Exact first action for the next GPT

Fetch live `main` and inspect the exact-head EEPROM MTD policy run first; verify the shared negative-only MTD status regression and existing factory EEPROM source contract. Then inspect Process lifecycle and XY-C1 Actions triggered by the same product SHA. Require Build, TRX verification and artifact upload to pass on that exact SHA before claiming L3. While checks are pending, continue another independent P1 stability defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
