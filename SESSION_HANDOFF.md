## 2026-12-29 continuation checkpoint — CI repair

## Current repository state

- Production commit `a5a1481b923a222265fd33bd75d41432bfb7491e` adds errno capture/normalization/restoration and first-error aggregation around PID 1 `init_router()`'s `start_lan()` call in `trunk/user/rc/src/rc.c`. It also added source-contract assertions, `rc.c` path filters, and a dev-log/handoff update.
- Exact-SHA LAN bridge run #52474664483 FAILED only at the final Python source checker: its four newly added checks called undefined `require()` (`NameError` line 732). All four GNU89/ASan/UBSan policy runs and `check_lan_restart_dhcp_stop_recovery.py` passed. The current follow-up changes these four calls to the checker's existing `assert` convention.
- Exact-SHA AI handoff documentation run #52474665117 FAILED because `REFACTOR_ROADMAP.md` was 131,283 UTF-8 bytes, 211 bytes over the 131,072-byte hard limit. Do not relax the limit; next shrink redundant prose while retaining all policy meaning, then verify the complete docs checker.
- Exact-SHA workflow-size guard #52474664746 PASS; Process lifecycle inventory #52474664486 PASS; WAN route operation status #52474664539 PASS. Several independent workflows completed PASS; others were still pending/queued at the last poll. No firmware L3 or physical-router L4 claim.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify/delete it; do not develop on auxiliary `work/*` refs.

## Active task

Validate this source-checker repair on its exact SHA. Then repair the AI handoff documentation size failure by reducing `REFACTOR_ROADMAP.md` below 128 KiB without weakening `scripts/check_ai_handoff_docs.py` limits or losing handoff/roadmap policy. Poll the other exact-SHA Actions and investigate any new FAILs; continue independent caller-backed P1 source work while checks are pending.

## Verification boundary

- The PID 1 production source change is in `a5a1481`; its dedicated LAN regression still requires the corrected checker to PASS on a later SHA. The runtime sanitizer fixtures already passed on `a5a1481`.
- L3 requires same-SHA XY-C1 Build, TRX verification and artifact upload PASS. Historical L3 evidence does not transfer. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-SHA LAN bridge plus AI handoff Actions after the checker-repair commit. Then trim redundant roadmap wording (not the checker threshold), run/inspect the AI handoff contract on its exact SHA, and poll remaining Process inventory, NVRAM, watchdog, AP/router mode, wireless and XY-C1 checks. Continue a separately verified production defect without waiting for pending CI. Startup recovery has already been completed once; do not redo it or touch the frozen backup branch.

## Mandatory handoff checkpoint

Inspect live repository state before every handoff. Update this file only when baseline, active task, validation boundary or exact next action materially changes; avoid documentation-only commits solely to record routine CI completion.

# Cross-session execution mandate

Finish each safe source/test slice, commit atomically, and inspect exact-SHA Actions. Use one complete Git tree and one commit per logical task; update `main` non-forced with expected parent SHA. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
