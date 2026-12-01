# Current handoff — 2026-12-01

## Current repository state

- Repository: Arlene206/padavan-4.4-2; main before this shared waitfor descriptor-safety slice was 1239a5cc80113980272316f3f222b296083976de.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only and untouched.
- Startup recovery and handoff contract recovery are complete. Continue on main with atomic commits; no branches, PRs or force pushes.
- The NVRAM migration-plan preflight regression passed the full NVRAM transaction boundary audit #46566227029 on c0fbaee6e00ae6717c7bedd5c926035feee8f21a.
- The VSFTPD pinned-regular-file security change plus its whitespace-normalized checker passed VSFTPD run #46566453258 and AI handoff run #46566453181 on 1239a5cc80113980272316f3f222b296083976de.

## Active task

- **Bound waitfor() descriptors before FD_SET:** trunk/user/shared/src/shutils.c::waitfor() previously called FD_SET(fd, &rfds) and select(fd + 1, ...) without checking the descriptor. A negative descriptor or one at/above FD_SETSIZE makes FD_SET access outside its fd_set bit array, invoking undefined behavior and potentially corrupting adjacent stack memory.
- Added shutils_waitfor_fd_is_valid() in shutils_waitfor_fd_policy.h; it accepts only 0 <= fd < FD_SETSIZE, sets EINVAL for invalid input and preserves errno for valid descriptors. waitfor() now returns -1 before FD_ZERO/FD_SET/select when validation fails.
- Added GNU89 regression coverage for descriptor 0, FD_SETSIZE - 1, -1, FD_SETSIZE and INT_MAX. Wired the compile/run and source-order contract into the Process lifecycle workflow; added the production policy header to the XY-C1 path filter.
- The new exact-head Process, AI handoff and XY-C1 checks are pending at commit creation.

## Verification boundary

- NVRAM transaction boundary audit #46566227029: PASS on exact SHA c0fbaee6e00ae6717c7bedd5c926035feee8f21a, including full legacy migration preflight coverage.
- VSFTPD stability run #46566453258 and AI handoff docs run #46566453181: PASS on exact SHA 1239a5cc80113980272316f3f222b296083976de. The predecessor VSFTPD contract-only run #46566227003 failed on formatting sensitivity and was superseded by the passing normalized-checker run.
- XY-C1 run #46566226998 on c0fbaee6e00ae6717c7bedd5c926035feee8f21a was still in_progress at the last poll. This source run contains production-input changes; require Build XY-C1, TRX verification and artifact upload before claiming L3.
- The current waitfor() descriptor-safety slice needs exact-head Process lifecycle and XY-C1 validation; require the AI handoff contract to pass as well. No physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh live main and inspect exact-head Process lifecycle regression, AI handoff documentation and XY-C1 Actions for the descriptor-bounds commit.
2. If a job fails, inspect that exact job log and repair the concrete failure. Confirm the test accepts FD_SETSIZE - 1, rejects -1/FD_SETSIZE/INT_MAX with EINVAL, and checks that the guard precedes FD_SET.
3. Require XY-C1 Build, TRX verification and artifact upload on the exact production SHA before recording L3. If Actions remain pending, continue another independent source-level fix rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed main; update with force:false and expected_sha.
- Multi-file changes must share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
