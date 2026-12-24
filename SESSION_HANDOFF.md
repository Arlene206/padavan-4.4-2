# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this checkpoint commit: 43da8d7e8726442a46dfa78f0bc71180347a07c5; re-fetch before every later write because the rotator may advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84 fixed the direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303 moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope; its declarations are used outside the Samba/NMB guard.
- Checker/test follow-ups are preserved in Git history, including the K95 dispatch, storage source-contract and Optware static-checker corrections through cc5b63c1c75ff6419ea19d586894d50128163e27.

## Exact Actions evidence

- Process lifecycle regression 51688759249 on cc5b63c: COMPLETED SUCCESS.
- AI handoff documentation 51688759351 on cc5b63c: COMPLETED SUCCESS.
- USB storage hotplug 51688759254 on cc5b63c: COMPLETED SUCCESS.
- DBDC matrix 51686480174 on production SHA 1ca5eb21703d6b792aff22305c940c937180d303: COMPLETED SUCCESS. Both JCG-Q10Pro and JCG-836PRO builds, TRX verification and artifact upload passed; downloaded archives matched GitHub SHA-256 and contained the expected board TRX.
- XY-C1 51686479961 on the same production SHA: COMPLETED SUCCESS. Build, TRX verification and artifact upload passed; downloaded archive matched GitHub SHA-256 and contained one XY-C1 TRX.
- Firmware build/TRX/artifact L3 is established for the 1ca5 production tree on DBDC and XY-C1. No physical-router L4 test.

## New source fix on main

- Commit 43da8d7e8726442a46dfa78f0bc71180347a07c5 fixed a race in process_pidfile_read_identity_set_internal(): the batch reader took its one procfs snapshot before reading PID-file authorities. A daemon could start and publish a PID file after the snapshot returned ABSENT but before the read; the newly published identity could then be compared to an older empty snapshot and incorrectly classified ABSENT.
- The batch reader now captures every valid PID-file record first, then takes one shared procfs snapshot and evaluates each saved record against it. Existing missing/replaced-path revalidation is retained.
- Added deterministic fake-proc regression that creates the PID file in the directory-close callback, after an empty snapshot but before evaluation; expected result is UNKNOWN/EAGAIN, not ABSENT.
- Updated the process workflow source contract to require read-before-scan ordering. No local compiler/test was available in this connector-only session; the exact-SHA Actions are the validation gate.

## Exact first action for the next GPT

1. Poll exact-SHA Process lifecycle regression for the PID-file batch publication race test. Confirm strict compile and the new regression, then inspect exact logs if it fails.
2. Poll Process inventory and AI handoff docs Actions triggered by the latest main SHA. The previous SHA's Process, Storage and docs runs all completed SUCCESS.
3. While CI is pending, continue a separate source-backed issue. Do not repeat completed K95, MiniUPnP, storage or PID-file ordering audits.
4. Recheck main and frozen backup before every write. Keep this file under 64 KiB and preserve required exact headings/phrases.

## Current repository state

Main includes the Optware global/per-daemon serialization and MiniUPnP non-Samba header-scope fixes. DBDC + XY-C1 firmware L3 passed on source SHA 1ca5eb2. Process PID-file batch reading now captures authority records before its single inventory scan; exact-SHA Actions for that race regression were in progress at the last poll.

## Active task

Close PID-file batch publication race regression on the latest main SHA, then continue a distinct source-backed defect.

## Verification boundary

Host regressions/source contracts do not imply physical-router execution. Firmware L3 for SHA 1ca5eb2 is established by both DBDC boards and XY-C1, including TRX checks and downloaded artifact digest/content checks. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
