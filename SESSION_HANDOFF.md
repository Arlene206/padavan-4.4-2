# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; shared-account-lock product baseline 783371c62270bb90ea4db7706af0a596b83ec44b. Current main before this chpasswd status correction: 68bae472ff2ff59bd62ae54964d9e657cd44b0be.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Startup protocol, branch inventory and backup verification completed once; do not repeat broad recovery.
- Root dev_log.md has 38 records before this commit and 39 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Normalize chpasswd child wait status. Product review found change_passwd_unix() assigned system()'s raw waitpid status (for example 256 for child exit(1)) directly to status and errno. New policy passwd_temp_command_status() preserves errno only on system() == -1 and maps all nonzero child wait statuses to EIO; regression covers normal exit, signal exit, and execution failure.
2. Prior shared account publisher L2: exact run #47702114355 on source SHA 783371c62270bb90ea4db7706af0a596b83ec44b passed isolated cross-process file-lock/SysV and GNU89 ASan/UBSan passwd transaction tests plus the boot/Samba shared-lock contract.
3. Account publisher integration: Samba run #47702703801 on checker SHA ed94ff4 passed. Process run #47703144982 on checker SHA 7b021dafe3748dad37b1f8ac7a355a95d6897191 passed. HTTPD auth/security run #47703359379 on checker SHA 68bae472ff2ff59bd62ae54964d9e657cd44b0be passed; AI handoff docs run #47703359393 on the same SHA passed.
4. Prior firmware L3: XY-C1 run #47702114348 on exact product source SHA 783371c62270bb90ea4db7706af0a596b83ec44b completed SUCCESS with Build XY-C1, TRX verification and artifact upload all SUCCESS. This L3 evidence does not include the new chpasswd C-source correction.
5. Current commit changes shared C production source, policy header, regression and source checker. The shared-file-lock workflow watches these paths; XY-C1 also watches shutils.c, passwd_temp_file_policy.h and its regression, so exact-head Actions should start. Confirm the new exact-SHA shared host gate and XY-C1 Build/TRX/artifact before claiming L2/L3 for this correction.
6. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- No local checkout is available; local compilation and test execution were NOT RUN.
- The new pure policy regression is configured under GNU89, -Wall -Wextra -Werror and ASan/UBSan in shared-file-lock-regression.yml. Its success must come from exact-head Actions, not source inspection.
- Firmware L3 for this new C change requires Build XY-C1, TRX verification and artifact upload on its exact product-source SHA. Historical L3 on 783371c6 is prior baseline only.
- L2 host Actions, L3 firmware artifacts and L4 physical router validation remain separate evidence levels.

## Exact first action for the next GPT

Fetch live main and the exact-push Actions for this correction. Inspect the shared POSIX file-lock/passwd temporary-file regression and checker; fix the first causal failure if any. Confirm XY-C1 was triggered by the shutils.c/policy/test changes and require Build, TRX and artifact upload on the exact source SHA. Continue a separate source-backed task while unrelated runs are pending.

## Verification discipline

Report exact SHA/run evidence only. Never infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
