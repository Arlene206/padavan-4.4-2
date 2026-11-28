## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for this regression-fixture correction: `2cf0b5d2b9414a285d7e76bfd8bd22b335c9b7e6`; fetch live refs before every write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed and unmerged.
- QMI response arena: `7d67423`; generator-local correction: `c6d166e`; WMS odd-digit BCD: `066d7fd`; WMS checker: `ba732e5`; executable mode restoration: `36dd227`.

## Active source slice

- `nvram_profile_file.h` now fsyncs the containing directory after atomic rename, with bounded EINTR handling; an error is reported if the directory sync fails after the complete new file becomes visible.
- `nvram_profile_file.c` regression covers file and directory fsync, EINTR and injected directory-only EIO. The first exact run exposed a fixture bug: the global directory-fsync counter was not reset before the second successful save. This correction resets all injected state before that case.
- The first AI handoff run failed because the redundant new roadmap summary caused `REFACTOR_ROADMAP.md` to reach 131251 bytes, above the 131072 hard limit. The new summary was removed; detailed work history remains in `dev_log.md`.

## Exact-head Actions checkpoint

- On parent `2cf0b5d2b9414a285d7e76bfd8bd22b335c9b7e6`: NVRAM profile #46166058191 FAIL (stale test counter); HTTPD security #46166058223 FAIL at the same test; AI handoff #46166058167 FAIL (roadmap byte limit); Process inventory #46166058183 PASS.
- NVRAM transaction audit #46166058234 and XY-C1 #46166058296 were IN_PROGRESS at the last check; they are parent-SHA evidence only.
- The correction commit must be checked by exact `head_sha` for profile, HTTPD, AI, NVRAM audit, Process and XY-C1. This session did not run local C or firmware builds.

## Verification boundary

- L1: production directory-entry durability gap fixed in the preceding commit `2cf0b5d`.
- L2: profile test initially failed due to test-counter leakage; fixture reset corrected here. New exact-head CI pending.
- L3: no Build/TRX/artifact pass is claimed for this correction.
- L4: physical router and NVRAM flash behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Check exact-head Actions for this correction; fix any remaining failures rather than transferring parent results.
2. On PASS, continue the next independent userland stability/security issue. Do not revisit the QMI/WMS slices or NVRAM profile directory-fsync implementation unless a regression is found.
3. Keep `REFACTOR_ROADMAP.md` below 131072 bytes; detailed chronological records belong in `dev_log.md`.

## Execution contract

- Main only; backup branch is immutable.
- One complete Git tree and one commit per logical task; update main non-forced with expected parent SHA.
- PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work.
- Never claim unrun tests, firmware artifacts or physical-device checks.
