# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and the recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development and validation target `main`.
- Main immediately before the current route-cache source slice: `2585c7ad00ec250ce78dfea643163b689166e565`.
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, rename, delete, reset, or use it for development or validation.
- PR #1 is closed and unmerged. It is not a development or validation target.
- Multi-file logical changes use all blobs, one complete Git tree and one commit; update `main` only non-forced with `expected_sha` equal to the exact parent SHA.
- Preserve GNU89, uClibc/MIPS, existing ABI, device compatibility, and runtime ordering. Source-contract checks supplement runtime regressions.
- No local checkout or firmware cross-build was available in this work segment. No new firmware artifact or physical-router validation is claimed.

## Active task

### Global IPv4 route-cache flush eval status normalization

- Earlier production fix `ed36bc14d0229329c82194efab99a76e088c6e4e` normalized the per-interface `clear_if_route4()` eval result. Its stale source matchers were corrected in `d13b426aa4f16df9762c799e54d3a6e13fcfe83f`; the follow-up `2585c7ad00ec250ce78dfea643163b689166e565` repaired the HTTPD heredoc indentation.
- Exact SHA `2585c7ad00ec250ce78dfea643163b689166e565` push Actions observed PASS: HTTPD #52671674093, AI handoff #52671674157, 802.1x #52671674078, workflow file-size guard #52671674228, and the six MiniUPnP parser/network/SSDP/UDP/select regression workflows #52671674027/#52671674104/#52671674113/#52671674098/#52671674125/#52671674128. All ten runs returned `completed/success`.
- On `d13b426aa4f16df9762c799e54d3a6e13fcfe83f`, WAN route status #52671580817, USB modem #52671580874, firewall startup #52671580919, AI handoff #52671580894, WAN DHCP callback #52671580908, and the listed MiniUPnP/802.1x/workflow-size checks passed. Process lifecycle #52671580841 and XY-C1 #52671580883 were still `in_progress` at the last query. HTTPD #52671578163 failed because of an indentation defect in the inline YAML Python block; the corrected descendant's HTTPD run #52671674093 passed. The five earlier source-SHA failures on `ed36bc1` were stale raw-`eval()` matcher assertions, not failures in the relevant C runtime regression steps.
- The caller audit found a second real defect in `trunk/user/rc/src/net.c::flush_route_caches()`: it returned raw `eval("ip", "route", "flush", "cache")`. All 36 `*.c` translation units under `trunk/user/rc/src` were checked; the only consumer is the `flush_cache` callback passed by `net_wan.c::full_restart_wan_with_start_status()` into `rc_wan_route_flush_and_cache_apply()`.
- Failure propagation is caller-backed: the route policy preserves the first callback status; `full_restart_wan_with_start_status()` forwards a failed flush through `wan_start_abort_with_error_state()`; that helper calls `rc_service_start_status_errno(failure_status, errno)`, which treats a positive callback result as an errno. A normal positive `eval()` child exit (for example 17) can therefore be misreported as errno 17 instead of EIO. The new change must clear errno, capture the eval result, and use `rc_service_eval_failure_errno()`, matching `clear_if_route4()`.
- The shared C regression `tests/service_start_status.c::test_eval_child_exit_status_is_not_errno` already covers positive child exit codes and captured syscall errno. The route-policy C regression is extended to ensure a normalized cache callback error is propagated, still attempts cache cleanup after interface failures, and preserves the first error. `scripts/check_modem_wan_start_status.py` enforces the production call order.
- Exact SHA `dd14268766e15a5134d2d0ab7c00959395faed24` triggered 25 push workflows. WAN route #52672196702 failed only at the inline source-contract assertion for the old raw `return eval("ip", "route", "flush", "cache")` shape; the new captured-eval normalization changed the source correctly, so this workflow matcher is now being updated. All other exact-head runs were queued/in-progress at the latest bulk query; recheck them after the checker correction. No hardware test is claimed.

## Verification boundary

- The ten exact-head Actions on `2585c7ad00ec250ce78dfea643163b689166e565` were all `completed/success`; this verifies the corrected checker/handoff follow-up, not the new route-cache change.
- No local GNU89 test binary, firmware build, image artifact, or physical-router validation was produced in this environment. Hardware L4 remains NOT VERIFIED.
- Pending results from older SHA `d13b426` must not be counted as validation of later commits; recheck only against the exact current `main` SHA.

## Exact first action for the next GPT

1. Fetch live `main` once and inspect every push-triggered Action for the exact SHA after aligning the WAN route-cache workflow matcher. Confirm the stale assertion is gone, then inspect any new failures by first failed step and log; distinguish PENDING from PASS.
2. Continue the bounded caller-backed audit of other `eval()` cleanup callbacks in `net.c`, `net_lan.c`, and `net_wan.c`. Trace the status consumer before modifying any return path.
3. Continue source → targeted regression → atomic commit → exact-SHA Actions. Pending checks do not block independent work.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, compare the source baseline with this file, and recheck relevant exact-head Actions. Verify the active task, validation boundary, blockers, and exact first action for the next GPT.

If a next-session-critical fact is missing, stale, or changed, update this file and commit the correction. Record relevant Actions that move from PENDING to PASS/FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not manufacture a documentation-only commit.

## Mandatory execution rules

- Recover once per handoff, then implement; do not repeat completed audits or replace source fixes with documentation.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection.
- One logical task, one complete Git tree and one atomic main commit. Never create per-file half-commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
