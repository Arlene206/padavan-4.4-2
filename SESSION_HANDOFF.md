## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current main before this slice: `98599439ec58b4d2a9b4ec365ceeb7cb79c645d9` (`fix(rc): preserve WLAN NVRAM read errno`). WLAN checked string/integer readers now restore normalized errno after diagnostics; `scripts/check_router_mode_update.py` covers both functions.
- This slice fixes five factory EEPROM initialization exits in `get_eeprom_params()`: country-code NVRAM publication, regulatory/WPS publication, iNIC EEPROM file publication, firmware-identity NVRAM publication and TXBF NVRAM publication. Each already captured/assigned its failure status before logging but returned without restoring errno after syslog. All five now restore the same status between the diagnostic and return.
- `scripts/check_eeprom_mtd_read_policy.py` asserts assignment-before-log and restoration-before-return for all five exits. The existing EEPROM MTD workflow runs the checker and already filters `common_ex.c` in both push and pull_request triggers.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- Parent `98599439ec58b4d2a9b4ec365ceeb7cb79c645d9` exact-head Actions were queued at last poll, including AP/router mode #52471329769, RC LED #52471329792, EEPROM MTD #52471329701, MTD storage #52471329275, XY-C1 #52471329324, Process inventory #52471329762, Process fail-closed #52471329627, watchdog #52471329642, timezone #52471329184, AI handoff #52471329805 and router runtime NVRAM #52471329784. These do not validate this new EEPROM errno fix.
- Last historical same-SHA XY-C1 Build/TRX/artifact PASS is #52462359324 on older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 remain unverified; physical-router L4 is NOT VERIFIED.

## Active task

Validate the factory EEPROM errno repair on its exact main SHA and poll the queued RC errno fixes.

- Production: `get_eeprom_params()` in `trunk/user/rc/src/common_ex.c`.
- Regression: `scripts/check_eeprom_mtd_read_policy.py`, executed by `.github/workflows/eeprom-mtd-read-policy.yml`.
- The five source assertions cover country, regulatory/WPS, iNIC, firmware identity and TXBF failure exits.

## Verification boundary

- Parent `98599439ec58b4d2a9b4ec365ceeb7cb79c645d9` Actions above were queued; they do not establish PASS for this slice.
- L3 requires same-SHA XY-C1 firmware build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-head EEPROM MTD, router-mode update, timezone, RC LED, MTD storage, Process, watchdog, AI handoff and XY-C1 jobs. Confirm the five new EEPROM errno assertions execute and review job logs. Continue an independent caller-backed P1 lifecycle/status defect while checks are pending. Never repeat startup recovery or modify the frozen backup branch; do not claim L3/L4 without their respective verification.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically, and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
