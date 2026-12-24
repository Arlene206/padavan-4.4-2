# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this checkpoint commit: 4c34e6748c7eb350779478f202643b5843316fb5; re-fetch before every later write because the rotator may advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84: fixed the proven direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303: moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope; its declarations are used outside the Samba/NMB guard.
- dec6304384c610dda37910a4be89a03ffae6ad60, eb45e1a35245c012c742da53cd99d239173c9808 and 8e6835b939c71860fc07b79f1104090a4fa22e08 preserve the K95 test-harness and storage workflow checker adaptations.
- 90522d1f4693370f60921d31828fa5c156dfa0fb, 2d28bbd8812293bbd3d7856a28cd9ea322aea94b and a058cedf427a20f8339bd51526e91cc9100494ef compacted the handoff and restored all validator-required headings/phrases.
- 65bb966105450bd67c1b7a0d4e13193ee43f1fa6, 101ff5fd2e3359d275d34d635084d0501866252c and 4c34e6748c7eb350779478f202643b5843316fb5 repaired Optware checker syntax, validation/open policy scope, and lock-mutation assertions.

## Exact Actions evidence

- DBDC matrix run 51686480174 on production SHA 1ca5eb21703d6b792aff22305c940c937180d303: COMPLETED SUCCESS. Both JCG-Q10Pro job 159774214823 and JCG-836PRO job 159774215215 passed cross-build, DBDC RC/TRX verification and artifact upload. Downloaded archives were checked: SHA-256 matches GitHub artifact digests and each contains exactly one board-named TRX (Q10Pro 18,515,804 bytes; 836PRO 21,651,637 bytes).
- XY-C1 run 51686479961 on the same production SHA: COMPLETED SUCCESS. Build, TRX verification and artifact upload all passed. Downloaded archive SHA-256 matches GitHub artifact digest and contains one XY-C1 TRX (13,065,363 bytes).
- These establish firmware build/TRX/artifact L3 for the 1ca5 production tree on both DBDC boards and XY-C1. No physical-router L4 test.
- Storage run 51686898706 on eb45e1a COMPLETED SUCCESS; all 62 checks passed, including eject inventory and caller graph. Syntax run 51686898670 SUCCESS.
- Handoff docs run 51688201828 on 4c34e67 COMPLETED SUCCESS.
- Process run 51688201813 on 4c34e67 FAILED in the Optware source checker after both K95 shell regressions printed PASS. Exact ValueError: checker searched for a direct closing-brace-to-function adjacency after _optware_lifecycle_lock_open(), but the real helper intentionally places the explanatory comment "# Managed Optware service hooks..." between the opener and inherited-lock verifier. This commit updates the extraction boundary to the actual comment anchor; no shell production code changes.
- Other exact-head workflows on 4c34e67 (HTTPD, 802.1x, MiniUPnP packet/parser/select suites and docs) completed SUCCESS. USB storage hotplug was still in progress at last poll.

## Exact first action for the next GPT

1. Poll Process run 51688201813 equivalent on the new exact head. If the checker advances and hits a new assertion, inspect the exact message and map it to the actual helper source; do not broaden unrelated checks.
2. Poll USB storage run 51688201818 on 4c34e67. Its firmware test step was building BusyBox 1.24.2 and running Optware tests under ash; inspect exact result and artifacts.
3. Continue a separate, source-backed defect while Actions are pending. K95 entrypoint and inherited-hook shell regressions already printed PASS; avoid repeating that audit.
4. Recheck main and frozen backup before any write. Keep handoff <64 KiB and preserve required exact headings/phrases.

## Current repository state

Main includes the Optware global/per-daemon serialization and MiniUPnP non-Samba header-scope fix. DBDC and XY-C1 firmware L3 are both PASS for production SHA 1ca5eb2, and the downloaded TRX archives were checked against their GitHub SHA-256 digests. Process source checker still needs a green exact-head run; 4c34 failed only because of one stale function-boundary delimiter in the checker.

## Active task

Finish the Optware source checker/Process workflow on the current main lineage, then continue a distinct source-backed issue.

## Verification boundary

Host regressions and source contracts are not physical hardware tests. Firmware L3 for SHA 1ca5eb2 is established by both DBDC boards and XY-C1, including TRX verification and downloaded artifact digest/content checks. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
