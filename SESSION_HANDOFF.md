# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this checkpoint commit: a058cedf427a20f8339bd51526e91cc9100494ef; re-fetch before every later write because the rotator can advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history. Keep this live handoff concise.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84: fixed a verified direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated global fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303: moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope because policy declarations are used outside the Samba/NMB feature guard. DBDC workflow now watches the changed production inputs.
- dec6304384c610dda37910a4be89a03ffae6ad60, eb45e1a35245c012c742da53cd99d239173c9808, and 8e6835b939c71860fc07b79f1104090a4fa22e08: preserved K95 dispatch fixture corrections and the storage workflow source-contract correction.
- 90522d1f4693370f60921d31828fa5c156dfa0fb, 2d28bbd8812293bbd3d7856a28cd9ea322aea94b, and a058cedf427a20f8339bd51526e91cc9100494ef: compact handoff and restore validator-required headings/contract language.

## Exact Actions evidence

- c75/1ca5 production: MiniUPnP daemon lifecycle run 51686480148 completed SUCCESS. DBDC matrix 51686480174 remained IN_PROGRESS (Q10Pro job 159774214823 SUCCESS; JCG-836PRO job 159774215215 still building). XY-C1 run 51686479961 remained IN_PROGRESS at Build XY-C1. No TRX/artifact completion or firmware L3 claim for this production fix.
- Storage workflow on eb45: run 51686898706 COMPLETED SUCCESS; all 62 test/check steps passed, including storage eject inventory and full caller graph. Storage syntax run 51686898670 SUCCESS.
- Process lifecycle run 51687036990 on 8e6835b: FAILED only after K95 dispatch shell regression printed PASS. Failure was Python SyntaxError in checker line 425 plus malformed shell-function boundary literals. First checker fix landed in 65bb966.
- Process lifecycle run 51687481023 on 65bb966: FAILED at the same focused Optware check, now reaching a stale source assertion: “Optware default lock must live in sticky /tmp”. The helper refactor moved default-path and ownership/mode validation from _optware_lifecycle_lock_open() into _optware_lifecycle_lock_validate(); old checker still searched open_policy. This commit moves those assertions to validation_policy while keeping fd-opening assertions on open_policy.
- AI handoff docs run 51687037061 on 8e6835b failed on the 68,544-byte limit. Run 51687248289 on 90522d1 then found a missing exact section heading; 51687481079 on 65bb966 found missing exact wording “one atomic main commit” / “Before context exhaustion”. These are addressed in the current compact handoff; run 51687605614 on a058ced was IN_PROGRESS at last poll.
- No local checkout, shell execution, firmware build, router execution, or physical-hardware validation was performed.

## Exact first action for the next GPT

1. Poll the new exact-head Process lifecycle run triggered by this checker adjustment. If it fails, inspect the first causal message and update the checker only where the current helper has actually moved a responsibility. The K95 entrypoint dispatch regression itself printed PASS on 8e6835b.
2. Poll AI handoff docs run 51687605614 for a058ced; confirm the 64 KiB and required-heading/contract checks pass.
3. Poll DBDC 51686480174 and XY-C1 51686479961. DBDC needs both board jobs, TRX verification, and artifact upload; XY-C1 needs Build, TRX, and artifact. Do not infer L3 from build progress alone.
4. Continue another independent source-backed defect while pending CI runs; do not wait idle or repeat the already proven K95 race audit.

## Current repository state

Main contains the Optware global/per-daemon lifecycle serialization and MiniUPnP non-Samba include-scope fix. K95 dispatch shell behavior passed its entrypoint regression on 8e6835b. The remaining Process failure was a stale Python source-check assertion, now aligned with the helper's split validation/open functions. Production DBDC/XY-C1 validation is still pending.

## Active task

Validate the Optware static checker on the newest SHA. Then close both DBDC board builds and XY-C1 firmware validation for the MiniUPnP include-scope correction.

## Verification boundary

Host shell/source checks do not prove firmware build success. Claim firmware L3 only after the relevant source SHA completes build, TRX verification and artifact upload; L4 requires physical-router execution, which has not been performed.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Record state changes from PENDING to PASS/FAIL. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement source-backed fixes, test, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
