## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the shell-comment parser correction: `56a081a8869d2b0aeaa6077bd73c79deb0065992`; fetch live refs before subsequent writes.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed/unmerged. QMI/WMS work and NVRAM profile directory-fsync are complete; NVRAM profile workflow passed on `146f5c8`.
- SmartDNS redirect reconciliation: `b13ebe5`; checker comment scanner: `f989bde`; newline fix: `56a081a`; shell-comment parser correction is THIS COMMIT.

## Active task

- SmartDNS restart now reconciles saved old firewall rules before it stops the old daemon or overwrites saved resolver state. All firewall shell regressions passed on `b13ebe5`, `f989bde` and `56a081a`.
- Checker failures were not source regressions: first an apostrophe in a shell comment; next an over-escaped newline search; then C comment parsing misclassified a valid shell glob `*/*`. This commit restricts comment skipping to actual unquoted shell `#` comments, which is the syntax of the files consumed by this parser.
- Exact AI check #46167519851 PASS on `56a081a`; the latest parser correction requires fresh DNSMasq/AI validation.

## Exact-head Actions checkpoint

- Parent `56a081a8869d2b0aeaa6077bd73c79deb0065992`:
  - DNSMasq lifecycle #46167519858: completed / failure. Every shell test passed; source checker stopped at `smartdns_config_publish_deduplicated` because it mistook `*/*` for a C block comment.
  - AI handoff #46167519851: completed / success.
  - Parent `b13ebe5`: USB storage and Process inventory/lifecycle PASS; XY-C1 run #46167232588 was still in progress at last check.
- This correction must be checked by exact `head_sha`; local tests were NOT run.

## Verification boundary

- L1: SmartDNS stale redirect ownership defect fixed in `b13ebe5`.
- L2: all SmartDNS shell regressions passed on the three prior source/checker SHAs; exact-head checker validation is pending for THIS COMMIT.
- L3: no current-source XY-C1 Build/TRX/artifact PASS claimed.
- L4: physical router DNS ownership and real client traffic NOT VERIFIED.

## Exact first action for the next GPT

1. Check exact-head DNSMasq lifecycle and AI handoff runs for this shell-only comment-parser correction. Inspect any failure logs and fix the cause atomically.
2. Check XY-C1 Build/TRX/artifact on a SHA containing the final production SmartDNS source before claiming L3; do not transfer unrelated-source results.
3. After PASS, continue the next independent P1/P2 userland stability/security defect without repeating the completed QMI/WMS or NVRAM profile fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live refs, current main, exact-head Actions, verification limits and the first action before ending. If facts remain accurate, explicitly conclude with no file change and no no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA and leave the next GPT an accurate first action.

- one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and the expected parent SHA. Preserve existing executable file modes.
- PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work without waiting.
- Never fabricate tests, commits, builds, firmware artifacts or physical-device checks. L4 stays NOT VERIFIED without hardware evidence.
