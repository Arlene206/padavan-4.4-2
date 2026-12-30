# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development and validation target: `main`.
- Parent before this checker correction: `5e4c51598958786cc0ee8a88893ff14845615a64`.
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, rename, delete, reset, or use it for development.
- PR #1 is closed and unmerged; it is not a development or validation target.
- Multi-file logical changes use all blobs, one complete Git tree and one atomic commit. Advance `main` only with non-forced compare-and-swap using the exact parent SHA.
- Preserve GNU89, uClibc/MIPS, ABI, device compatibility and runtime ordering. Source-contract checks supplement meaningful regressions.
- No local checkout, MIPS cross-build, firmware image or physical-router test was available in this work segment.

## Active task

### Align LLTD and AliyunDrive launcher status contracts

- Commit `5e4c51598958786cc0ee8a88893ff14845615a64` fixed `services.c::start_aldriver()`: clear errno, capture `eval("/usr/bin/aliyundrive-webdav.sh","start")`, and return `rc_service_eval_failure_errno()`. This prevents the firmware-update caller from treating positive child wait status 17 as errno 17. The existing `tests/service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive eval exits → EIO and captured ENOENT.
- Exact-head AliyunDrive run #52674980835 failed only at `scripts/check_aliyundrive_webdav_lifecycle.py` because its source contract still required raw `return eval(...,"start")`. The production function already uses errno reset → captured eval → `rc_service_eval_failure_errno()`; this commit aligns the contract. Its earlier shell syntax, QEMU binary CLI, lifecycle shell regression and dev_init boot-gate steps passed.
- Exact-head Process inventory/fail-closed run #52674980785 was `in_progress` at last inspection (job `163015007808`); the separate Process inventory run #52674980734 was `queued`. An older exact SHA #52674480278 failed at a stale LLTD matcher: `start_lltd_unlocked()` is a configuration wrapper, while the eval and normalization are inside `start_lltd_enabled_unlocked()`. This commit corrects the checker to inspect the actual launch function.
- Recent production slices already normalized caller-proven raw eval/system child statuses in LAN route cleanup, WAN route-cache cleanup, WAN optional up/down hooks, detect_wan/ZCIP wrappers, detached IPTV/XUPnP/IGMP/PPPoE launchers, and AliyunDrive WebDAV. Do not repeat completed caller audits.
- This correction changes only test contracts plus this handoff/log. No new C behavior is claimed.

## Verification boundary

- On SHA `5e4c51598958786cc0ee8a88893ff14845615a64`, AliyunDrive lifecycle #52674980835 failed at the final source/RC contract check for the stale raw-eval expectation. Prior steps in that run passed.
- At last inspection, Process inventory/fail-closed #52674980785 was `in_progress`, and Process inventory #52674980734 was `queued`; neither is PASS. Exact-SHA Actions for this checker correction remain required.
- Never count older-SHA results as validation of a later head. PENDING is not PASS.
- No local GNU89 binary, firmware build, ROMFS artifact, router test or L4 validation was produced. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact push-triggered Actions for the checker-correction SHA. Confirm AliyunDrive lifecycle, Process inventory/fail-closed and Process inventory. For any failure, read the first failed job step and its log before deciding whether it is another stale source contract or a real defect.
2. Continue caller-backed review only for optional-service launchers where a positive `eval()`/`system()` wait status is demonstrably converted by the caller into errno. Do not normalize fire-and-forget or status-domain-safe calls.
3. Continue source → targeted regression → one atomic commit → exact-SHA Actions. Pending workflows do not block independent work.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, recheck relevant exact-head Actions, and verify this file still identifies the active task, validation boundary and exact first action.

If a next-session-critical fact is missing, stale or changed, update this file and commit the correction. Record Actions that move from PENDING to PASS/FAIL. If all checkpoint facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Do not manufacture documentation-only commits.

## Mandatory execution rules

- Recover once per handoff, then implement; do not repeat completed audits.
- Work in this order: source change → meaningful regression → atomic commit → exact-SHA Actions inspection.
- One logical task, one complete Git tree and one atomic main commit. Never create per-file half-commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
