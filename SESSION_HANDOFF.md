# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this checkpoint commit: 99f627e9d4f7faa4cf5112b7595d7a17be71a5fa; re-fetch before every later write because the rotator may advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84: fixed the direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303: moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope; its declarations are used outside the Samba/NMB guard.
- Test/checker follow-ups dec6304384c610dda37910a4be89a03ffae6ad60, eb45e1a35245c012c742da53cd99d239173c9808, 8e6835b939c71860fc07b79f1104090a4fa22e08, 65bb966105450bd67c1b7a0d4e13193ee43f1fa6, 101ff5fd2e3359d275d34d635084d0501866252c, 4c34e6748c7eb350779478f202643b5843316fb5 and 99f627e9d4f7faa4cf5112b7595d7a17be71a5fa are preserved.

## Exact Actions evidence

- DBDC matrix run 51686480174 on production SHA 1ca5eb21703d6b792aff22305c940c937180d303: COMPLETED SUCCESS. Both JCG-Q10Pro and JCG-836PRO passed cross-build, DBDC RC/TRX verification and artifact upload. Downloaded archives match GitHub SHA-256 digests and contain exactly their board TRX files.
- XY-C1 run 51686479961 on the same production SHA: COMPLETED SUCCESS. Build, TRX verification and artifact upload all passed. Downloaded archive matches GitHub SHA-256 digest and contains one XY-C1 TRX. This establishes firmware L3 for 1ca5 production tree, not physical-router L4.
- Storage run 51686898706 on eb45e1a COMPLETED SUCCESS; all 62 checks passed. Storage run 51688201818 on 4c34e67 COMPLETED SUCCESS. Handoff docs run 51688521753 on 99f627e COMPLETED SUCCESS.
- Process run 51688521807 on 99f627e FAILED in the Optware Python source checker after both K95 shell regressions printed PASS. Exact ValueError: inherited function extraction searched for _optware_lifecycle_lock_acquire(), but the actual public function is optware_lifecycle_lock_acquire() (no leading underscore). The opener boundary is already corrected; this commit fixes the remaining symbol spelling only.
- No production shell code changed in the recent checker commits. The K95 functional test itself prints PASS; static checker still needs one green exact-head run.
- USB storage run 51688521840 on 99f627e was IN_PROGRESS at last poll in the firmware BusyBox ash Optware regression step.

## Exact first action for the next GPT

1. Poll the new exact-head Process workflow. Confirm checker and step-52 Optware lifecycle tests pass; if a later assertion fails, use its exact log evidence.
2. Poll USB storage run 51688521840 for its BusyBox 1.24.2 ash regression and any final caller/source contract checks.
3. Continue a separate source-backed defect while Actions remain pending; do not repeat the K95 production audit.
4. Recheck main/backup before each write. Keep this handoff <64 KiB and preserve the validator's exact headings and phrases.

## Current repository state

Main contains Optware global/per-daemon serialization and the MiniUPnP non-Samba include-scope fix. DBDC plus XY-C1 firmware L3 passed on production SHA 1ca5eb2 with the downloaded TRX archives hash/content checked. Process source checker is still pending a green run: 99f627e exposed one more function-name typo in the checker extraction boundary, now corrected. Physical-router L4 is not verified.

## Active task

Close the Optware static-checker/Process workflow, then continue a distinct source-backed defect.

## Verification boundary

Host regressions/source contracts do not imply physical router validation. Firmware L3 for 1ca5eb2 is established by both DBDC boards and XY-C1, including TRX verification and downloaded artifact digest/content checks. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
