## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory were completed once. Do not repeat completed audits.
- QMI bounded status-file I/O, MTD private-lock owner validation, and automount/spindown owner+hardlink lock slices have regression coverage. Storage-hotplug/AI docs/Process checks passed on exact SHA `b87958d757427812800dd161a3092db3f61efaff`.
- Current LPRng stream starts at `b2c39ce930524e74c2bcf0a587e64488a36c8b98`: `MDFile()` rejects incomplete reads, bounds EINTR retries and checks both callers. Exact-head LPRng auth #46235094123, LPRng SIGCHLD #46235094061 and AI/Process/NVRAM checks were queued/running at the last poll; inspect those results.
- This follow-up addresses a separate LPRng key-buffer issue: `md5_receive()` previously supplied a 16-byte size for a 256-byte key buffer, so fully filled data was not NUL-terminated before string parsing.

## Active task

- LPRng `MDFile()` must reach actual EOF; read errors and exhausted EINTR now fail rather than finalizing a digest over partial content. Both MD5 send/receive paths abort on the error.
- `md5key()` now always reserves a terminator, rejects values that do not fit, and validates the destination. `md5_receive()` now passes `sizeof(keybuffer)`, matching the send path and allowing complete key parsing.
- The standalone GNU89 sanitizer regression now covers EINTR, I/O errors, overlong callback results and key-copy exact-fit/overflow/empty/invalid arguments. Dedicated host workflow verifies source integration; both production headers are in XY-C1 path filters.

## Verification boundary

- LPRng MD5 read regression #46235094123 on `b2c39ce` was still in progress at last poll; the new key-policy change has not yet run on an exact SHA.
- XY-C1 must be checked for a SHA including both new LPRng headers. Older XY run #46234532228 only covers product source `1e935140`; do not transfer that result to LPRng source.
- Local build was not performed because GitHub clone/DNS access was unavailable in the container. No firmware result or physical router/L4 result is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect exact-head LPRng auth, XY-C1, AI-docs and Process Actions for the current SHA. Incorporate material PASS/FAIL/PENDING changes into the next task. If facts and first action remain accurate, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue stability/security work across userland and kernel code. Prefer bounded production fixes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Inspect exact-head LPRng authentication file-I/O, AI handoff, Process/NVRAM and XY-C1 runs for the latest SHA. Debug any actual failed step from its first causal log.
2. Verify key parsing is NUL-terminated and rejects overflow after the new policy tests pass. Then continue with another independent userland/kernel stability/security defect rather than waiting for target firmware.
3. Keep exact-SHA boundaries: older XY-C1 #46234532228 verifies product source `1e935140` only; do not claim firmware or hardware validation for LPRng.

Do not fabricate commits, tests, firmware artifacts or hardware checks. Update this checkpoint only when active facts or next action materially change.
