# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; latest parent before timezone mapping repair: 7218b8d067dcb46db5af78ee0b3c842990f898d1.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Startup protocol and branch recovery were completed once; do not repeat broad audit.
- Root dev_log.md has 39 records before this commit and 40 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Close the pre-validation timezone alias mapping hole. The old shared time_zone_x_mapping() used nvram_safe_get("time_zone"), silently swallowed backend errors, truncated at 31 bytes, ignored nvram_set("time_zone_x") and /etc/TZ write failures, then returned void before RC and PID 1 checked-read gates. This slice uses checked NVRAM and a bounded pure mapping policy, preserving legacy aliases, dot/underscore normalization and missing-key empty default while rejecting backend, length, setter and file errors.
2. RC startup aborts timezone environment/kernel publication when mapping fails. PID 1's recovery shell clears TZ and skips its subsequent time_zone_x read when mapping fails.
3. New GNU89 ASan/UBSan test covers legacy aliases, normalization, missing/error/invalid read states, unchanged destination on failure and overlong/small-buffer rejection. Timezone workflow compiles it and checks both callers plus shared policy/source.
4. Previous shared account lock/source baseline:
   - Product SHA 783371c62270bb90ea4db7706af0a596b83ec44b exact shared-lock L2 #47702114355 PASS; exact firmware XY-C1 #47702114348 Build/TRX/artifact PASS on that older source only; physical router L4 NOT VERIFIED.
   - Account integration Samba #47702703801 PASS; Process #47703144982 PASS; HTTPD #47703359379 PASS; AI docs #47703359393 PASS.
5. Immediately preceding chpasswd fix is product commit 7218b8d067dcb46db5af78ee0b3c842990f898d1. Exact shared POSIX/passwd regression #47704038096 PASS; Process lifecycle #47704038071 PASS (141/141); NVRAM boundary audit #47704038162 PASS (25/25); AI docs #47704038098 PASS; HTTPD security #47704038155 PASS.
6. XY-C1 run #47704038119 on 7218b8d was IN_PROGRESS at Build XY-C1 at last poll. This timezone slice changes shared firmware source again and should trigger fresh exact-head XY-C1. Do not transfer previous L3 result; require Build, TRX and artifact on the new source SHA.
7. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- No local checkout is available; local compile/test was NOT RUN.
- This slice changes shared firmware source, RC/init integration, pure policy/test, source checker and workflow path filters.
- Exact-head Actions are required for timezone policy/contract, shared POSIX regression and XY-C1 Build/TRX/artifact. Checker-only descendants do not establish firmware L3.
- Host Actions L2, exact-source firmware L3 and physical router L4 remain separate evidence.

## Exact first action for the next GPT

Fetch live main and list exact-push Actions for this commit. First inspect timezone-env regression: confirm GNU89 ASan/UBSan mapping test and Python source contract pass; repair the first causal failure only. Confirm shared POSIX/passwd regression remains green. Finish exact-head XY-C1 Build XY-C1, Verify TRX output and artifact upload all SUCCESS before marking L3. Continue another independent source-backed task while runs are pending.

## Verification discipline

Report exact SHA/run evidence only. Do not infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
