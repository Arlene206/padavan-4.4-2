## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory were completed once; do not repeat recovery/audit already completed milestones.
- QMI status-file bounded-I/O regression, MTD private-lock owner regression, automount/spindown owner+hardlink regressions all have source-level changes and test coverage. QMI exact-head USB workflow and MTD/automount storage-hotplug checks passed on their recorded SHAs.
- Latest complete commit before the active LPRng slice was `b87958d757427812800dd161a3092db3f61efaff`: storage-hotplug #46234725998 PASS, AI handoff #46234725989 PASS, Process inventory #46234726050 PASS. The mountpoint fixture now extracts the new shared validator, resolving the prior fixture-only failure.
- XY-C1 firmware validation #46234532228 still targeted product source `1e935140c682455126a6f8a7d93263e0a182bd8b` and was in progress at last inspection. It includes the automount/spindown production changes; no L3 result is claimed until Build, TRX and artifact stages all complete.

## Active task

- LPRng `MDFile()` silently treated a negative `read()` as successful EOF, finalized a digest over only the bytes read so far, and returned it to both MD5 authentication paths.
- The new change makes `MDFile()` fail closed, bounds consecutive EINTR retries to eight (reset on progress), and updates both `md5_send()` and `md5_receive()` to abort rather than use an incomplete digest.
- A new GNU89 sanitizer regression exercises the isolated production read policy, and a dedicated workflow validates both the regression and production call-site contracts. The new production header is wired into XY-C1 path filters for target build coverage.

## Verification boundary

- LPRng source and regression changes in this slice have not yet run on an exact commit SHA. Local compilation was not possible because the GitHub clone endpoint was unavailable; the dedicated CI workflow is the authoritative host check.
- XY-C1 last known pending run #46234532228 belongs to older product-source SHA `1e935140`; do not attribute its eventual outcome to this LPRng modification unless a new exact-head target run includes the new header path.
- Existing storage-hotplug, AI docs and Process PASS results belong to exact SHA `b87958d`; they validate the prior lock-hardening fixture, not this new LPRng source change. No router hardware/L4 result is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect latest main SHA and exact-head LPRng-auth, XY-C1, AI-docs and Process Actions. Incorporate material PASS/FAIL/PENDING changes into the next action. If facts and first action remain accurate, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue stability/security fixes across userland and kernel code. Prefer bounded production fixes and regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup. Pending CI never blocks independent work.

## Exact first action for the next GPT

1. Inspect the exact-head LPRng MD5 file-read workflow and XY-C1 run triggered by the new production header; fix any real failure from the first causal log.
2. Check AI handoff and Process exact-head results for the same commit; if host regression/source contract passes, move to another independent userland or kernel stability/security defect rather than waiting on firmware.
3. Keep the older XY-C1 run #46234532228 tied to product SHA `1e935140`; do not overstate firmware or hardware verification.

Do not fabricate commits, tests, firmware artifacts or hardware checks. Update this checkpoint only when active facts or the next task materially change.
