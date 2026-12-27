# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the resulting commit SHA, exact-SHA test evidence, and the next concrete task. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checker correction: `ac9a0c941f1d5962822958fd9a2b9a37294858f6`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged.
- No complete local checkout is available; do not claim local build/ASan, MIPS/uClibc, TRX, firmware or hardware verification.

## Active task

The latest Wireless radio state run exposed a checker-only whitespace mismatch:

- Production APCLI auto-connect command handling was updated in `44932cc38d5a738b4f978ee201cfa2a82553a6ba` to clear errno, capture it immediately after `doSystem()`, normalize wait/system errors, and propagate the normalized status into startup rollback.
- The following checker adjustment `ac9a0c941f1d5962822958fd9a2b9a37294858f6` compared a whitespace-stripped function body against a token that still contained one space after the comma.
- Exact Wireless radio state run #52139722198 on ac9a failed only at `scripts/check_guest_lan_isolation_status.py:744`, after the radio/interface, EEPROM/LED, SKU publication, region, bridge membership and guest-isolation regressions passed. This commit corrects the compact expected token; production source is unchanged.
- On parent ac9a, Process inventory #52139722132 was IN_PROGRESS and HTTPD Authentication/Security #52139722169 was SUCCESS. Do not treat pending as pass.

## Recent milestones

- `6dadda1e727ca5b9023918450d9cab0a9113b320`: DBDC peer-band restoration retry fix.
- `44932cc38d5a738b4f978ee201cfa2a82553a6ba`: APCLI command errno normalization in startup rollback.
- `ac9a0c941f1d5962822958fd9a2b9a37294858f6`: APCLI source checker adjusted; failed only its whitespace assertion.
- `eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276`: Process inventory logger stop checker corrected; exact Process inventory PASS.
- PID 1 notification #52136381304 and AI docs #52136381220 passed on `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`.
- Logger #52134666163 passed on `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`; Crond #52135355028 passed on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`.

## Exact first action for the next GPT

1. Query push Actions for the exact main SHA created by THIS COMMIT; verify Wireless radio state first. If it fails, inspect the precise failed step and fix the next real contract issue without weakening production assertions.
2. Poll Process inventory and HTTPD Authentication/Security runs triggered by parent ac9a; check whether their pending states changed.
3. Resume the boot firewall/WAN listener containment task: move protected wildcard, VPN/WireGuard and UPnP stop checks to a pre-service startup phase, capture errno for each independent group, and abort PID 1 initialization if any denied listener group cannot be confirmed stopped. Include AP-mode UPnP cleanup. Add policy tests and source-checker coverage.
4. Continue source/test → one atomic commit → exact-SHA Actions. Use complete Git tree/commit creation and non-forced expected-SHA CAS. Pending means continue independent work.

## Verification boundary

- This checker correction makes no production C change. No local test/build result is claimed.
- Production firmware L3 is NOT VERIFIED; physical-router L4 is NOT VERIFIED.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the current task, commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
