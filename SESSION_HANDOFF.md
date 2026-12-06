# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; account-lock product-source baseline 783371c62270bb90ea4db7706af0a596b83ec44b; latest main before this HTTPD checker follow-up: ed94ff4a7f879c1a95a460fb86c63205d392f047.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Startup protocol and branch/backup recovery completed once; do not repeat the broad audit.
- Root dev_log.md has 36 records, below the 120-record rotation threshold.

## Active task

1. P0 — Validate all lock-migration caller contracts. Product SHA 783371c62270bb90ea4db7706af0a596b83ec44b adds the shared file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG) around boot account publishing and Samba's four-file transaction. Samba calls recreate_passwd_unix_snapshot_locked() while holding the outer lock to avoid same-process re-entry.
2. Shared lock L2: PASS. Exact push #47702114355 on product SHA 783371c6 passed cross-process file-lock/SysV tests, GNU89 ASan/UBSan passwd temp-file tests, and the account publisher source contract. AI docs #47702114177 on that SHA passed.
3. Samba workflow follow-up. Run #47702346514 on parent b5b8180 passed inline checks and the C config regression, then exposed the stale recreate_passwd_unix_snapshot() marker in scripts/check_samba_transaction_durability.py. This was aligned in commit ed94ff4; its exact Samba rerun #47702703801 was IN_PROGRESS at the last check.
4. Process workflow follow-up. Account-extraction assertions were aligned in 4cff919. Process run #47702508756 on that exact SHA was still IN_PROGRESS at the last check. The existing Process source checker also contains a known stale IGMP assertion requiring raw unlink(temporary_path); production uses config_file_unlink_staged(path) and tests transient EINTR/persistent EACCES with retained-stage verification. Inspect the run's first failure and fix that checker if reached.
5. HTTPD contract. Run #47702508707 on 4cff919 failed at the Samba trust-boundary static contract because it expected the former public snapshot call. THIS COMMIT aligns it with the locked helper and verifies account-lock acquisition before Samba lock/journal work and reverse-order release. Its new exact-head HTTPD run must be checked.
6. Firmware L3. XY-C1 #47702114348 on product SHA 783371c6 was still in progress at last observation (Build running; TRX/artifact pending). Require all three exact-source stages to pass before marking L3. Historical XUPnPD L3 evidence applies only to separate source SHA adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef.
7. Physical router/hardware L4 remains NOT VERIFIED.

## Verification boundary

- No local checkout is available; local compilation was NOT RUN.
- This follow-up changes only the HTTPD workflow's Samba source contract plus continuity records; no firmware C source changes.
- Exact-head Actions are required for the Samba, Process and HTTPD checker corrections. Do not transfer results from parent SHAs.
- Keep host Actions (L2), firmware Build/TRX/artifact (L3), and physical hardware (L4) distinct.

## Exact first action for the next GPT

Fetch live main and inspect the exact-push HTTPD run for this checker correction, Samba run #47702703801, and Process run #47702508756. Fix the first causal failure in each, not speculative later failures. Check XY-C1 #47702114348 for Build, TRX and artifact on exact product SHA 783371c62270bb90ea4db7706af0a596b83ec44b. Continue independent source-backed work while pending workflows run.

## Verification discipline

Report exact SHA/run evidence only. Do not infer L3 from host tests or L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
