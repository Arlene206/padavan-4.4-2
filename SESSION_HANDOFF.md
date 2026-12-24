# SESSION HANDOFF — 2026-12-24

## Live branch state

- Main before this commit: cc5b63c1c75ff6419ea19d586894d50128163e27; re-fetch before every later write because the rotator may advance it.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged and read-only.
- Historical detail remains in dev_log.md, docs/handoffs/, and Git history.

## Source work preserved

- c75dadab95ea489c99c9ce12d1574fab810fea84 fixed the direct-K95 versus Optware unmount race. Managed Aria2/Transmission hooks reuse inode-validated fd 9 or acquire it nonblocking for direct calls, then take per-daemon fd 8. Ordinary hooks do not inherit fd 9; detached /opt actions fail closed.
- 1ca5eb21703d6b792aff22305c940c937180d303 moved miniupnpd_lan_interface_policy.h into unconditional services_ex.c include scope; its declarations are used outside the Samba/NMB guard.
- Test/checker follow-ups dec6304384c610dda37910a4be89a03ffae6ad60, eb45e1a35245c012c742da53cd99d239173c9808, 8e6835b939c71860fc07b79f1104090a4fa22e08, 65bb966105450bd67c1b7a0d4e13193ee43f1fa6, 101ff5fd2e3359d275d34d635084d0501866252c, 4c34e6748c7eb350779478f202643b5843316fb5, 99f627e9d4f7faa4cf5112b7595d7a17be71a5fa and cc5b63c1c75ff6419ea19d586894d50128163e27 are preserved.

## Exact Actions evidence

- Process lifecycle regression run 51688759249 on cc5b63c: COMPLETED SUCCESS.
- AI handoff documentation run 51688759351 on cc5b63c: COMPLETED SUCCESS.
- USB storage hotplug run 51688759254 on cc5b63c: COMPLETED SUCCESS.
- DBDC matrix run 51686480174 on production SHA 1ca5eb21703d6b792aff22305c940c937180d303: COMPLETED SUCCESS. Both JCG-Q10Pro and JCG-836PRO builds, TRX verification and artifact upload passed. Downloaded archives matched GitHub SHA-256 digests and each contained exactly its board TRX.
- XY-C1 run 51686479961 on the same production SHA: COMPLETED SUCCESS. Build, TRX verification and artifact upload passed; downloaded archive matched GitHub SHA-256 digest and contained one XY-C1 TRX.
- These establish firmware build/TRX/artifact L3 for the 1ca5 production tree on both DBDC boards and XY-C1. No physical-router L4 test.

## New fix in this commit

- Found a race in process_pidfile_read_identity_set_internal(): it scanned procfs before reading each PID-file authority. A daemon could start and publish its PID file after the scan returned ABSENT but before the first PID-file read. The new file was then compared against an older empty snapshot and confirm_absent() could return ABSENT even though the new authority had appeared.
- Changed the batch reader to capture all PID-file records first, then take its single shared procfs snapshot, preserving the one-scan optimization and the existing snapshot revalidation for missing/replaced files.
- Added deterministic fake-proc regression: publish the PID file from the directory-close callback, after an ABSENT inventory snapshot but before evaluation. The expected result is retryable UNKNOWN/EAGAIN, never a false ABSENT.
- Updated the process lifecycle source contract to enforce PID-file-read-before-scan ordering and require the regression.
- This commit has not yet been tested by Actions; exact-SHA Process/Storage workflows are pending.

## Exact first action for the next GPT

1. Poll exact-SHA Process lifecycle regression for this commit. Confirm the new publication-after-snapshot race test passes under strict compiler settings and the source contract sees read-before-scan order.
2. Poll exact-SHA USB storage hotplug and process inventory Actions; run the failure log if either fails and fix the demonstrated cause only.
3. Continue a separate source-backed issue while unrelated workflows are pending. Do not repeat the already passing K95 or MiniUPnP audits.
4. Recheck main/backup before every write. Keep this file under 64 KiB and preserve required exact headings/phrases.

## Current repository state

Main contains the Optware global/per-daemon serialization and MiniUPnP non-Samba include-scope fixes. Their K95 regressions and firmware L3 checks are complete. The PID-file batch identity reader now captures authority files before its shared procfs snapshot to prevent a false-ABSENT startup race; exact-SHA Actions are the validation gate.

## Active task

Verify the new PID-file batch publication race fix, then continue another concrete source-backed defect.

## Verification boundary

Host regressions/source contracts do not imply physical-router execution. Firmware L3 for SHA 1ca5eb2 is established by both DBDC boards and XY-C1, including TRX verification and downloaded artifact digest/content checks. Physical-router L4 remains NOT VERIFIED.

## Commit discipline

Before context exhaustion, finish each logical slice as one atomic main commit: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with force=false and expected_sha. Never force-push, publish partial file commits, or modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, frozen backup and relevant exact-head Actions before context exhaustion. Do not create a no-op commit.

# Cross-session execution mandate

Continue as the same developer across conversations. Recover once, preserve rotator work, implement and test source-backed fixes, commit atomically, and use exact-SHA Actions. PENDING does not block independent work.
