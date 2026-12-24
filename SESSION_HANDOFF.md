# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this checkpoint commit: 101ff5fd2e3359d275d34d635084d0501866252c; re-fetch before every later write because the rotator may advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84: fixed the proven direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303: moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope; its declarations are used outside the Samba/NMB guard.
- dec6304384c610dda37910a4be89a03ffae6ad60, eb45e1a35245c012c742da53cd99d239173c9808 and 8e6835b939c71860fc07b79f1104090a4fa22e08 preserve the K95 test-harness and storage workflow checker adaptations.
- 90522d1f4693370f60921d31828fa5c156dfa0fb, 2d28bbd8812293bbd3d7856a28cd9ea322aea94b and a058cedf427a20f8339bd51526e91cc9100494ef compacted the handoff and restored all validator-required headings/phrases.
- 65bb966105450bd67c1b7a0d4e13193ee43f1fa6 and 101ff5fd2e3359d275d34d635084d0501866252c repaired checker syntax/function boundaries and aligned path/mode checks with the helper's separate validate/open functions.

## Exact Actions evidence

- DBDC matrix run 51686480174 on production SHA 1ca5eb21703d6b792aff22305c940c937180d303: COMPLETED SUCCESS. Both JCG-Q10Pro job 159774214823 and JCG-836PRO job 159774215215 passed cross-build, DBDC RC/TRX verification, and artifact upload. Artifacts 17808629619 (18,482,462 bytes; SHA-256 e9a2b109335a68e8d9ebc00a64489a9b06b388cdaa2ecf8c61612c79da230bf1) and 17810190457 (21,602,942 bytes; SHA-256 01340b3dc7a707ae4260c1a0adae4eff4f5f867a93d73d4d27fc1635731599de).
- XY-C1 run 51686479961 on the same production SHA: COMPLETED SUCCESS. Build XY-C1, TRX verification and artifact upload all passed. Artifact 17808469143, 13,018,695 bytes; SHA-256 863c4f9d7de15ffbbc6b4b21e13fd772e9bd8847c22351ece7dcc033e2df0139.
- These establish firmware build/TRX/artifact L3 for the 1ca5 production tree on both DBDC boards and XY-C1. No physical-router L4 test.
- Storage run 51686898706 on eb45e1a COMPLETED SUCCESS; all 62 checks passed, including eject inventory and caller graph. Syntax run 51686898670 SUCCESS.
- Handoff docs run 51687605614 on a058ced COMPLETED SUCCESS; compact handoff passed.
- Process run 51687772421 on 101ff5f FAILED at the Optware source-contract step after both K95 shell regressions printed PASS. Exact failure: "Optware caller must not create or chmod the shared lock". The checker moved the prohibition to the entire helper and rejected unrelated, legitimate umask 077 usage in atomic default-file and localtime staging helpers. This commit scopes the assertion to lock validation/open source and explicitly checks only mutations targeting $optware_lock_file.
- Earlier failures and corrections are in dev_log.md; do not reopen the proven K95 production race absent new evidence.

## Exact first action for the next GPT

1. Poll the new exact-head Process run triggered by this checker-only correction; step 52 should get beyond the current broad-umask false positive. If it finds another source-contract mismatch, inspect the exact assertion and scope it to the relevant implementation rather than weakening unrelated checks.
2. While that run continues, check a separate source-backed issue. Do not spend another cycle on already passing K95 shell behavior.
3. Recheck current main and frozen backup before any write; keep the backup read-only. Keep the handoff under 64 KiB and preserve the exact required section headings/phrases.
4. DBDC + XY-C1 firmware L3 for source SHA 1ca5eb2 is complete. Do not claim physical-router L4.

## Current repository state

Main contains the Optware global/per-daemon lifecycle serialization fix and MiniUPnP non-Samba header-scope correction. The K95 shell entrypoint and lock-hook regressions printed PASS in Process run 51687772421. The only failure in that run was an over-broad source-check assertion that treated unrelated umask 077 staging code as lock creation; narrowed in the next checker commit. DBDC and XY-C1 firmware L3 both passed on source SHA 1ca5eb2.

## Active task

Close the Optware static-checker/Process regression after the checker is scoped to the shared lock path; then continue a distinct source-backed issue.

## Verification boundary

Host regressions and source contracts are not hardware tests. Firmware L3 for SHA 1ca5eb2 is established by both DBDC builds, XY-C1 build, TRX checks and artifact uploads. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement source-backed fixes, test, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
