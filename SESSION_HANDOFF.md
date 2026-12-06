# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; product-source baseline for this account-lock slice is 783371c62270bb90ea4db7706af0a596b83ec44b; current main before this Process-checker follow-up: c0e1bfb1efecd313323441af4cd85767bfec249a.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Startup protocol, branch inventory and backup verification were completed once; do not repeat broad recovery.
- Root dev_log.md will contain 37 records after this commit, below the 120-record rotation threshold.

## Active task

1. P0 — Validate account-publisher shared lock and affected caller contracts. Product SHA 783371c62270bb90ea4db7706af0a596b83ec44b adds file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG) around boot account publishing and Samba's four-file transaction. Samba calls recreate_passwd_unix_snapshot_locked() while holding the outer lock to prevent same-process lock re-entry.
2. Shared-lock L2 PASS: exact push #47702114355 on product SHA 783371c6 passed cross-process file-lock/SysV tests, GNU89 ASan/UBSan passwd temp-file tests, and the account-publisher source contract.
3. Samba contract L2 PASS: exact Samba run #47702703801 on checker descendant ed94ff4 passed after the transaction-durability checker was aligned with the locked snapshot helper. It exercised the product source from SHA 783371c6.
4. HTTPD trust-boundary contract: run #47702508707 on 4cff919 failed at an outdated assertion expecting the public snapshot helper. The HTTPD workflow was updated in c0e1bfb to assert the locked helper and account/Samba lock order. Its exact-head rerun #47702915994 was QUEUED at the last check; fetch its final result.
5. Process contract: run #47702508756 on 4cff919 passed the account-publisher extraction/caller checks, then failed at scripts/check_process_lifecycle_integration.py:808 because it expected raw unlink(temporary_path). Production now uses config_file_unlink_staged(path); this commit aligns the check and verifies the existing transient-EINTR and persistent-EACCES retained-stage regression. Inspect the new exact-head Process run.
6. Firmware L3: XY-C1 run #47702114348 is on the product-source SHA 783371c6. At last check Build was IN_PROGRESS; TRX validation and artifact upload were pending. Require all three to pass before marking L3.
7. Physical router L4 remains NOT VERIFIED. Historical XUPnPD L3 evidence belongs only to separate source SHA adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef.

## Verification boundary

- No local checkout is available; local compilation was NOT RUN.
- This commit changes the Process lifecycle static contract plus continuity records; it does not change firmware C source or regression-test implementation.
- Exact-head CI runs are required for Process and HTTPD; Samba run #47702703801 passed on its exact head. Do not transfer the former parent's failure/pass to the new SHA.
- Keep host Actions (L2), firmware Build/TRX/artifact (L3), and physical hardware (L4) distinct.

## Exact first action for the next GPT

Fetch live main and inspect its exact-push Process and HTTPD runs. Confirm the Process integration checker now accepts config_file_unlink_staged(path) and the retained-stage regression; inspect any first subsequent failure rather than speculate. Check HTTPD run #47702915994. Finish XY-C1 run #47702114348 on exact product SHA 783371c62270bb90ea4db7706af0a596b83ec44b, requiring Build, TRX and artifact. Continue an independent code slice while pending workflows run.

## Verification discipline

Report exact SHA/run evidence only. Do not infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
