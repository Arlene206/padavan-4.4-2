## 2026-12-29 continuation checkpoint — process contract whitespace repair

## Current repository state

- `a5a1481b923a222265fd33bd75d41432bfb7491e`: PID 1 captures, normalizes and restores the `start_lan()` errno before first-error boot aggregation.
- `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b`: watchdog NTP refresh preserves each abort errno and `ntpd` launch errno across diagnostics; exact watchdog signal/lifecycle Actions #52476802407 PASS.
- `65364afbb103b91cbb57d007c3def9a24bbf76c7`: eight wireless AP startup preflight errors restore errno after logging; the corrected Wireless radio state run #52477874665 PASS.
- `8272ca206995dc591e3319eb2b550a023accbb43`, `e7faa7ff5c30d560a4215e27bf3577a1690a14b1`, and `f3907fe806ced60a2698852c76495f4d95e685b9` repair the LAN checker assertion style, roadmap size and mandatory handoff checkpoint contract respectively.
- `453ca4b96ea7b907200ca3531cde3c87df741924` fixed the wireless checker normalization and updated Process lifecycle's stale PID 1 caller contract. Its exact Process run #52477874606 still FAILED at the next line: a strict empty-slice assertion ignored the one space inserted by `" ".join(init_body.split())`. This commit changes only the assertion to strip that normalization separator while preserving the immediate-before-call check.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Active task

Verify this corrected Process lifecycle regression on its exact SHA, then continue the independent MTD Optware worker-stop errno defect in `common_ex.c` with policy and source-order regressions.

## Verification boundary

- The Process lifecycle run on `453ca4b` is FAIL, not PASS; its LAN source-order contract itself passed before the whitespace assertion failed. The corrected workflow must pass on its own new SHA.
- Wireless radio state #52477874665 on `453ca4b` PASS. NTP watchdog exact-SHA PASS on d092. No same-SHA firmware L3 or physical-router L4 evidence is claimed.

## Exact first action for the next GPT

Poll the exact-head Process lifecycle run for this assertion-only repair and inspect any further traceback. Then implement the independently identified `stop_rwfs_optware()` errno restoration with policy tests and storage workflow path filters. Do not repeat startup recovery or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
