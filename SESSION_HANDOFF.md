# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and the recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development and validation target `main`.
- Main immediately before the current WAN-down eval status slice: `d21f4499900331c451306df900aaec0e9a7f916a` (the route-cache source fix and its workflow matcher correction are both present).
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, rename, delete, reset, or use it for development or validation.
- PR #1 is closed and unmerged. It is not a development or validation target.
- Multi-file logical changes use all blobs, one complete Git tree and one commit; update `main` only non-forced with `expected_sha` equal to the exact parent SHA.
- Preserve GNU89, uClibc/MIPS, existing ABI, device compatibility, and runtime ordering. Source-contract checks supplement runtime regressions.
- No local checkout or firmware cross-build was available in this work segment. No new firmware artifact or physical-router validation is claimed.

## Active task

### Normalize AliyunDrive WebDAV launch eval status

- Earlier production fix `ed36bc14d0229329c82194efab99a76e088c6e4e` normalized the per-interface `clear_if_route4()` eval result. Its stale source matchers were corrected in `d13b426aa4f16df9762c799e54d3a6e13fcfe83f`; the follow-up `2585c7ad00ec250ce78dfea643163b689166e565` repaired the HTTPD heredoc indentation.
- Exact SHA `2585c7ad00ec250ce78dfea643163b689166e565` push Actions observed PASS: HTTPD #52671674093, AI handoff #52671674157, 802.1x #52671674078, workflow file-size guard #52671674228, and the six MiniUPnP parser/network/SSDP/UDP/select regression workflows #52671674027/#52671674104/#52671674113/#52671674098/#52671674125/#52671674128. All ten runs returned `completed/success`.
- On `d13b426aa4f16df9762c799e54d3a6e13fcfe83f`, WAN route status #52671580817, USB modem #52671580874, firewall startup #52671580919, AI handoff #52671580894, WAN DHCP callback #52671580908, and the listed MiniUPnP/802.1x/workflow-size checks passed. Process lifecycle #52671580841 and XY-C1 #52671580883 were still `in_progress` at the last query. HTTPD #52671578163 failed because of an indentation defect in the inline YAML Python block; the corrected descendant's HTTPD run #52671674093 passed. The five earlier source-SHA failures on `ed36bc1` were stale raw-`eval()` matcher assertions, not failures in the relevant C runtime regression steps.
- Commit `dd14268766e15a5134d2d0ab7c00959395faed24` normalized `flush_route_caches()` with errno clear → captured eval → `rc_service_eval_failure_errno()`, added a route-policy regression, and extended the Python source contract.
- Its exact-SHA WAN route Action #52672196702 failed at embedded Python line 371 because `.github/workflows/wan-route-status.yml` still required the obsolete raw `return eval("ip", "route", "flush", "cache")` expression. The matcher was corrected in `d21f4499900331c451306df900aaec0e9a7f916a`; WAN Action #52672564172 was QUEUED at the last query, while the other 11 workflows were IN_PROGRESS. Recheck rather than assume success.
- Commit `550955f0aec6fd1d4c466b349388ba7ebf50d1cc` fixed the teardown half of this status-domain bug: optional post-down and PPPoE-MWAN down hooks in `wan_down_internal()` now clear errno and normalize `eval()` results before aggregation. Previously, `stop_wan_locked()` passed positive wait status through `wan_teardown_first_error_errno()`, incorrectly treating child exit 17 as errno 17 (EEXIST) instead of EIO.
- Commit `550955f0aec6fd1d4c466b349388ba7ebf50d1cc` normalized the optional post-down and PPPoE-MWAN down hooks in `wan_down_internal()`; commit `6f85d0036c99d3467c1026d83066133a929a9f84` normalized the corresponding post-up and PPPoE-MWAN up hooks in `wan_up_internal_with_route_status()`. Both now clear errno, call eval, and normalize with `rc_service_eval_failure_errno()` before aggregation.
- Commit `99fa0be5000cb87707c7cb98efd21464242c88b9` normalized the three remaining WAN launch boundaries: `start_detect_wan_with_readiness()`, `start_zcip_wan()`, and `start_zcip_viptv()`. Positive eval child wait statuses now map to EIO; captured syscall errno remains authoritative. The shared `tests/service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive exits and captured syscall errno, and the modem/WAN checker enforces the ZCIP and detect_wan normalization sequence.
- Exact-SHA WAN route run #52673442852 failed only at `scripts/check_wan_detect_wan_status.py`: its assertion still demanded the old inline `launch_errno > 0 ? launch_errno : EIO` expression after the production source had correctly switched to `rc_service_eval_failure_errno()`. The stale assertion was corrected in `8249eecbbf90d4c0f2203452909e4f0d96002846`. Process lifecycle #52673443108 and AI handoff #52673442926 passed; XY-C1 #52673442826 was in progress when last checked. The 8249 checker-only SHA triggered nine selected Actions; WAN route #52673901811 and AI handoff #52673901798 were in progress, the others queued/in progress. Treat all as pending until completed.
- Commit `3705372561034da3193b75244f2f54299ea5edc2` normalized eval/system wait results at the msd_lite/udpxy, XUPnP, IGMP proxy, and PPPoE relay launch boundaries. `check_process_lifecycle_integration.py` enforces normalize-before-confirm ordering; the shared `service_start_status.c` suite covers eval positive exits 1/17/127/255 → EIO, captured ENOENT, and system child wait statuses → EIO.
- Exact SHA `3705372561034da3193b75244f2f54299ea5edc2` observed WAN route #52674132676 PASS, AI handoff #52674132705 PASS, and WAN teardown #52674132785 PASS. WAN DHCP callback #52674132662 failed at its old assertion requiring raw `return eval()` from the two ZCIP wrappers, after commit `99fa0be5000cb87707c7cb98efd21464242c88b9` had correctly normalized those wrappers. This update changes the workflow contract to assert errno clear → captured eval → `rc_service_eval_failure_errno()`.
- The same SHA's Process inventory/fail-closed workflow #52674132644 was in progress at the last query. The process checker also contained a stale tuple: it searched for eval in `start_rstats_unlocked()`, which is a wrapper; the actual launcher is `start_rstats_enabled_unlocked()` and has the correct eval-status normalizer. The checker signature is corrected here.
- Commit `4fd4a27435fbb92864d94d50523f16cea97a2d02` corrected stale source contracts: WAN DHCP callback now checks both ZCIP normalization orders, and Process lifecycle checker now targets `start_rstats_enabled_unlocked()` rather than its wrapper.
- Exact SHA 4fd WAN DHCP callback #52674480234, MiniUPnP NFQUEUE #52674480248, and 802.1x #52674480264 passed. Process inventory/fail-closed #52674480278 was still IN_PROGRESS at the last query.
- The current production defect is in `services.c::start_aldriver()`: `firmware_update_start_aldriver()` maps a nonzero return to errno when the callee did not set errno. The old raw eval child-exit status 17 could therefore become errno 17 (EEXIST). This slice resets errno, captures eval, and returns `rc_service_eval_failure_errno()`; the source checker verifies this order. Existing `service_start_status.c` tests positive child exits → EIO and captured ENOENT.
- The prior down-hook regression in `tests/wan_teardown_policy.c` verifies exit 17 → EIO, captured ENOENT, and first-error precedence. No local test binary, firmware build, or hardware validation is claimed.
- The preceding WAN-route source-contract correction SHA `d21f4499900331c451306df900aaec0e9a7f916a` passed WAN route #52672564172 and all 10 other completed workflow checks except XY-C1, which remained in progress. The earlier route-cache SHA `dd14268766e15a5134d2d0ab7c00959395faed24` also exposed Process lifecycle #52672196957 failing at `scripts/check_process_lifecycle_integration.py:5132`: its telnetd launcher contract expected `rc_service_start_failure_errno()` although production correctly used `rc_service_eval_failure_errno()` for the eval result. That stale matcher is corrected in this commit; exact current-head Process workflow validation is still required.

## Verification boundary

- The ten exact-head Actions on `2585c7ad00ec250ce78dfea643163b689166e565` were all `completed/success`; this verifies the corrected checker/handoff follow-up, not the new route-cache change.
- No local GNU89 test binary, firmware build, image artifact, or physical-router validation was produced in this environment. Hardware L4 remains NOT VERIFIED.
- Pending results from older SHA `d13b426` must not be counted as validation of later commits; recheck only against the exact current `main` SHA.

## Exact first action for the next GPT

1. Inspect exact-SHA Actions for the AliyunDrive WebDAV launch normalization commit, especially Process inventory/fail-closed and AliyunDrive lifecycle checks. Resolve any exact-head failure from its first causal job log; then audit remaining optional-service eval launchers whose callers convert positive statuses to errno.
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
