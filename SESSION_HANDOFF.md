# Cross-session execution mandate

Continue autonomous main-branch development with source-backed fixes, focused regression tests, complete-tree atomic commits and expected-SHA non-force ref updates. Startup recovery is complete; do not repeat completed audits. Keep the frozen backup immutable.

## Current state — 2026-12-05 UTC

- Main parent for this follow-up: `e56a9de6b9787aeb708a93387b00447104683dff`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Country-default partial-write defect: `nvram_transaction_set()` applies individual SET ioctls under a lock, so a later WL write failure could leave an earlier RT default applied. Compensating rollback restores attempted keys in reverse order and distinguishes absent from empty; unsuccessful rollback is separately logged while the primary status is preserved.
- First attempt #47472781354 on `55ea53b6f82f0e97c2eb92efecdcc0850c69c201` failed GNU89 policy compilation: helper declaration order and missing test `<string.h>`. Corrected in `e56a9de6b9787aeb708a93387b00447104683dff`; exact EEPROM MTD #47472849156 PASS, including MTD/NAND sanitizer, GNU89 policy, atomic publication and production checker.
- XY-C1 path-filter review found `eeprom_mtd_read_policy.h` is included by production `common_ex.c` but missing from both firmware trigger lists. This follow-up adds the header path to push and pull-request filters and clarifies rollback diagnostics. Exact EEPROM MTD and XY-C1 results for this follow-up are pending.
- Older exact-source XY-C1 #47471572915 (AliDNS product source d688) and #47471870874 (factory setter source 21a) have since completed successfully. They do not replace the new country-default rollback firmware build.
- Physical wireless/router L4 has not been performed and remains NOT VERIFIED.

## Active task

1. Poll the exact main commit's EEPROM MTD regression and inspect the job if it fails.
2. Poll the new exact-source XY-C1 run; require detector, Build XY-C1, TRX verification and artifact upload to pass. A host-only detector skip is not L3.
3. Once the rollback slice is fully validated, continue the next highest-priority independent stability item from the roadmap. Do not repeat the completed Ralink snapshot, EEPROM setter normalization, country rollback, or AliDNS encoding reviews.

## Exact next actions

- Fetch live `main` before each write; create complete Git trees and one commit per logical task, then update `main` with expected-SHA non-force semantics.
- Keep the frozen backup read-only. Hardware/router L4 stays NOT VERIFIED.

## Historical note


