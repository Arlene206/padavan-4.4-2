## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the checker newline fix: `f989bde7bae783e11aa9f54e3155121b784da6a1`; fetch live refs before any subsequent write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed/unmerged. QMI/WMS fixes and NVRAM directory-fsync fix are complete; exact NVRAM profile pass on `146f5c8`.
- SmartDNS redirect reconciliation: `b13ebe5`; comment-aware checker: `f989bde`; newline-literal fix is this commit.

## Active task

- SmartDNS restart now reconciles old saved redirect rules before stopping its daemon or overwriting resolver state. Host regressions on `b13ebe5` and `f989bde` all passed, including mode-2 port replacement, mode2→mode1, mode1→mode2, and failed-delete retention.
- The checker first misread a shell comment apostrophe; `f989bde` added comment skipping but over-escaped the newline search, causing it to skip to EOF. THIS COMMIT corrects both comment scanners to search for real newline characters.
- Exact AI run #46167387655 passed on `f989bde`; the checker correction requires exact-head DNSMasq and AI validation.

## Exact-head Actions checkpoint

- Parent `f989bde7bae783e11aa9f54e3155121b784da6a1`:
  - DNSMasq lifecycle #46167387634: completed / failure. All shell tests PASS; Python checker failed at line 60 because the line-comment scanner searched for literal backslash+n and skipped to EOF.
  - AI handoff #46167387655: completed / success.
  - USB storage, Process inventory/lifecycle and XY-C1 on parent `b13ebe5`: USB and both Process workflows PASS; XY-C1 was pending at last check.
- The newline-scan correction must be checked by exact `head_sha`. Local test commands were NOT run.

## Verification boundary

- L1: SmartDNS stale firewall rule ownership fixed in `b13ebe5`.
- L2: all shell regressions passed twice (on `b13ebe5` and `f989bde`); Python source checker still needs exact-head PASS after the newline fix.
- L3: no current-source XY-C1 Build/TRX/artifact PASS claimed.
- L4: physical router DNS ownership and real client traffic NOT VERIFIED.

## Exact first action for the next GPT

1. Check exact-head DNSMasq lifecycle and AI handoff runs for this newline-scanner fix. Inspect logs and repair any remaining failure atomically.
2. Check XY-C1 Build/TRX/artifact only on the same production source SHA before making L3 claims; do not transfer status from parent revisions.
3. After PASS, continue an independent userland stability/security defect. Do not repeat completed QMI/WMS or NVRAM profile-directory fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live refs, current main, exact-head Actions, verification limits and the first action before ending. If facts remain accurate, explicitly conclude with no file change and no no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA and leave the next GPT an accurate first action.

- one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and the expected parent SHA. Preserve existing executable file modes.
- PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work without waiting.
- Never fabricate tests, commits, build results, firmware artifacts or physical-device checks. L4 remains explicit without hardware verification.
