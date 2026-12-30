# Session Handoff

## Repository and branch state

- Repository: `Arlene206/padavan-4.4-2`.
- Main at this checkpoint: `ede7b5ae6e7ee6ec03e114d2873cc8ac1a95e78c` (`test(bridge): align marker errno source contracts`). This handoff commit, if successful, will be a direct child of this source SHA; always fetch live `main` before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update it.
- Startup protocol, handoff/relay records, and branch recovery were completed once in this development stream. Do not repeat the broad startup audit.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Use GNU89-compatible regression tests; preserve MIPS/uClibc ABI, board compatibility, startup order, fail-closed process identity and rollback semantics.

## Completed source work in this pass

- `f4e1ffd2ba56404cb7b5aa8bf7627614d13d2481`: fixed `net_lan.c::init_bridge()` so the final `reload_svc_wl` and `reload_svc_rt` NVRAM writes use `RC_BRIDGE_CAPTURE_STATUS`. Previously their raw `-1` return could be recorded instead of the underlying positive errno.
- The same commit strengthened `bridge_init_policy.c` with first-error coverage: `-1/ENOSPC` remains the first status after a later `-1/EIO`.
- Exact-SHA run #52741648954 on the parent `f4e1ffd2...` failed only because `scripts/check_lan_dhcp_deconfig.py` still expected the old raw NVRAM assignments; the preceding bridge regression binary and related callback checks passed.
- `ede7b5ae6e7ee6ec03e114d2873cc8ac1a95e78c` corrects that checker to require both capture macros and reject the raw assignments. It also makes the test's second simulated failure set and pass `errno = EIO` through the same normalization helper.
- Earlier closed work: IPv6 restart first-status/errno preservation (`6a6a90a4907d241837a9244e63e0290804fa51d6` and contract follow-ups); InfoSVR stop-errno capture and fail-closed restart (`2736f74ccca330b063dd0090d3f8a10fc7411515`). The latter had 46/46 exact-SHA push workflows PASS, including XY-C1 and both Wireless DBDC board build/TRX/artifact jobs.

## Exact-SHA verification snapshot

For `ede7b5ae6e7ee6ec03e114d2873cc8ac1a95e78c`, the last connector snapshot contained 18 push runs: 18 success, 0 failure, 0 in progress, 0 queued, 0 waiting. Re-poll this exact SHA before drawing a final conclusion.
- #52742195292 Process lifecycle inventory - ede7b5ae6e7ee6ec03e114d2873cc8ac1a95e78c: completed / success.
- #52742195519 WAN DHCP callback state stability regression: completed / success.
- #52742195314 LAN bridge and wireless settle wait regression: completed / success.
- #52742195441 XY-C1 Firmware Validation: completed / success.
- #52742195320 Process inventory and lifecycle fail-closed regression: completed / success.
- The immutable parent failure #52741648954 is not evidence that this corrected child failed. Diagnose any new failure only from the matching exact-SHA job and log.
- No local firmware build or physical router test was run in this connector-only pass. Target MIPS/uClibc runtime and physical L4 remain NOT VERIFIED.

## Next task — first action

Continue the P1 RC/PID 1 startup-result and configuration-reset path without repeating the completed broad process audit. A focused inspection was started around `init_router()`'s `reset_router_runtime_nvram_state()` call and its `router_runtime_nvram_reset_apply()` callback:
1. Locate the actual reset policy/header and test; trace whether multiple NVRAM writes preserve the first failing operation's errno when a later independent write also fails.
2. If the policy already records per-operation errno correctly, close that lead and trace the next caller-backed boot-status path. Do not infer a defect from one batch-level errno snapshot alone.
3. For any proven issue, add a GNU89 regression that reproduces first-failure preservation, fix production code, update source-contract checks, then create one complete tree/commit and update `main` with `force=false` and `expected_sha`.
4. Check Actions for the exact resulting SHA. If a run is pending, continue another independent investigation; if it fails, inspect the exact failed step/log before changing code.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository and branch state, re-poll Actions for the latest source SHA, and reconcile any relevant PENDING-to-PASS/FAIL transitions. Confirm that the handoff's current main SHA, verification boundary, and first next task are accurate. If all checkpoint facts and the first action already remain accurate, explicitly conclude the check with no file change and no no-op commit; otherwise update this handoff and `dev_log.md` with the verified facts.

## Execution rules and context handoff

- One logical source/test task per atomic commit. For multi-file changes, create every blob, one complete tree, one commit, then a non-forced expected-SHA main update.
- Never manufacture PASS claims. Record exact commit SHAs, test names, Action run IDs and pending/failing status.
- Update this file and `dev_log.md` before context exhaustion, after finishing the current safe slice. Do not add documentation-only churn unless facts or next action materially changed.
- Keep `dev_log.md` below its existing 120-record / 384-KiB rotation guard; do not rotate archives without reaching the guard.
