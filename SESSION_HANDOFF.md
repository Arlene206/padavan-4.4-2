## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main. Parent for the current NVRAM profile durability slice: 36dd2270def0044528223a2bf9c63b5b378bc323; fetch live refs before every subsequent write.
- Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable/read-only, never modify it.
- PR #1 remains closed and unmerged; CA trust-store/AliDDNS work is represented on main.
- QMI response arena hardening: 7d67423; generator duplicate-local correction: c6d166e; WMS odd-digit BCD correction: 066d7fd; WMS checker correction: ba732e5.
- QMI generator executable mode restored by 36dd2270def0044528223a2bf9c63b5b378bc323; keep trunk/user/uqmi/data/gen-code.pl at Git mode 100755.

## Active task

- NVRAM profile file publication previously synchronized the staging file but did not fsync the containing directory after rename(). This could return success even though a sudden power loss might lose the new directory entry.
- The profile writer now performs bounded-EINTR fsync on the renamed file's parent directory. A parent-sync failure is returned to the caller as uncertain durability; the complete renamed profile remains visible.
- The host regression now covers file+directory fsync, EINTR retry and injected directory-only EIO. A dedicated push/PR workflow compiles it with GNU89/Werror/ASan/UBSan.

## Exact-head Actions checkpoint

- Parent SHA 36dd2270def0044528223a2bf9c63b5b378bc323: XY-C1 #46165852326, USB #46165852351, Process inventory #46165852363 and AI handoff #46165852366 were all in_progress at the last check. Do not transfer their result to this slice.
- Current NVRAM profile durability commit: exact-head workflow and any other applicable checks must be checked by head_sha, not by branch name or parent status.
- This API-only session did not run local C binaries or a local firmware build.

## Verification boundary

- L1: source defect identified in nvram_profile_file.h: rename() followed by success without a containing-directory fsync.
- L2: regression added for directory-sync success, EINTR and directory-only EIO; exact-head Actions pending.
- L3: no matching-source XY-C1 Build/TRX/artifact result is claimed.
- L4: physical router/NVRAM flash behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head NVRAM profile file durability regression workflow; confirm GNU89/Werror/ASan/UBSan passes. Diagnose and fix any failure with an atomic follow-up.
2. Check any XY-C1, USB, Process and AI runs for the same exact SHA; do not transfer the parent SHA's in-progress outcomes.
3. On PASS, continue with the next independent P1/P2 userland stability/security defect; do not repeat the QMI/WMS or NVRAM profile-directory work.

## Mandatory handoff checkpoint

Before ending, inspect live refs, exact-head Actions, validation limits and the next first action. Leave the handoff untouched when it remains accurate; never create a no-op commit.

## Cross-session execution mandate

- One atomic main commit per logical task: create every blob, one complete Git tree, one commit, then update main with force:false and the expected parent SHA.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never claim tests, firmware artifacts or physical router/modem checks that were not actually run.
