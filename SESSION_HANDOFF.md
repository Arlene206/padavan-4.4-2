# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live development target is `main`.
- Parent before this handoff checkpoint refresh: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never modify, rename or delete.
- PR #1 remains closed and unmerged; it is not a development or validation target.
- Multi-file changes use one complete Git tree and one atomic commit; advance main non-forced with expected-SHA compare-and-swap.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility and runtime ordering. No local full checkout, full MIPS firmware build or physical-router validation is available in this segment.

## Active task

### Caller-backed launch wait-status audit

Recent implementation work corrected three concrete cases where positive `eval()` child wait status leaked into errno-style status callers:

- `trunk/user/rc/src/services_usb.c`: p910nd launch normalization and first printer-start failure errno retention. Commits `a06872570c2cfb02ebd6fce115df4d96ba0ccebe`, `f1899e9cabb087450f52e8bf92adc0ea4da35a4c`, `526ff36f5ac00f39235c88875b592a158cc91555`, `de77e992561872cd3e1aed5b56a9599cd87d7590`, `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`. The shared `rc_service_start_record_first_failure()` helper lives in `service_start_status.h`, with GNU89 unit coverage for errno preservation.
- `trunk/user/rc/src/vpn_client.c`: pppd wait status is normalized and failed launch returns `-1`, not a positive skip sentinel. Commit `205d0417b8de4e6e78c23c97494dca89b67aa3bf`; VPN source-contract matcher fixes in `c871c629ef09b1490f55c2c898119691881dc6fd` and `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- `trunk/user/rc/src/inicd.c`: `start_inicd_unlocked()` now clears/captures errno around `eval("/sbin/inicd")` and maps wait status through `rc_service_eval_failure_errno()`. Commit `3351295e1b996eabfc27478383a9c8421afa9564`.
- `trunk/user/rc/src/auth.c`: LAN-auth callback normalizes `eval("/usr/sbin/lanauth")` wait status and restores the launch errno after best-effort credential-file cleanup. Commit `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

Also completed:
- PID 1 AliyunDrive/LLTD source-contract alignment; active source fix `5e4c51598958786cc0ee8a88893ff14845615a64`, checkers through `fdaaf5c4e0c6810bb575c2355307767fa5e8fcb7`.
- Development log catch-up rotation: `docs/dev-log/2026/12/part-095.md` preserves the oldest 144 records verbatim; root `dev_log.md` retains the newest 20 plus the rotation entry. Archive index was updated in `106eea1c30c79cc907c5b3de1ce64c80cc37a2e4`.
- The exact caller-backed review of `eval()`/`system()` sites covered the RC lifecycle/service/network/VPN/storage/printer/iNIC/auth modules and the remaining RC C-file batches; status-only/fire-and-forget sites were left unchanged. Continue only where a caller demonstrably interprets a wait status as errno.

## Verification boundary

Exact observed Actions:

- SHA `fdaaf5c4e0c6810bb575c2355307767fa5e8fcb7`: PID 1 notification-queue regression #52675855190 PASS; workflow-size guard #52675855123 PASS; AI handoff #52675855233 PASS; process inventory/fail-closed job `163017226155` PASS.
- SHA `f1899e9cabb087450f52e8bf92adc0ea4da35a4c`: storage hotplug #52677084558 PASS (67 steps); USB modem identity #52677955557 PASS; AI handoff #52677955477 PASS.
- SHA `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`: corrected storage hotplug #52678259221 PASS.
- SHA `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`: VPNC xl2tpd attach/pppd rollback regression #52678955825 PASS after correcting the failure-gate/normalizer source assertion.
- SHA `3351295e1b996eabfc27478383a9c8421afa9564`: iNIC lifecycle #52679299729 PASS, including signal deferral, checked guest schedule, detached-daemon readiness, shared launch-errno regression and lifecycle lock tests; process lifecycle inventory #52679299690 PASS; AI handoff #52679299769 PASS; workflow-size guard #52679299741 PASS.
- SHA `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`: LAN-auth NVRAM credential snapshot #52679528588 PASS, including GNU89 transaction-policy tests and shared service launch-errno regression; LAN-auth gateway validation #52679528692 PASS; process lifecycle inventory #52679528562 PASS; AI handoff #52679528459 PASS; workflow-size guard #52679528568 PASS.
- Still IN_PROGRESS on exact SHA `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`: process inventory/fail-closed #52679528634, Wireless DBDC production cross-build #52679528717 (two board jobs), XY-C1 firmware validation #52679528528, and NVRAM transaction boundary audit #52679528487. Inspect their eventual exact-head results; do not infer PASS from other workflows.
- Exact SHA `c871c629ef09b1490f55c2c898119691881dc6fd` VPNC workflow #52678757554 failed in its embedded source checker (the failure gate was incorrectly asserted after normalization). Corrected order was committed in `50d577e...`, and the later exact 50d VPNC run passed. No production regression is indicated by that checker failure.
- No full firmware build, signed image, device boot or hardware-router test is claimed here; firmware L3/L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and the immutable backup ref; inspect the pending exact-head Actions listed above, starting with the first causal failed step/log for any FAIL. Do not wait on unrelated pending runs.
2. If those checks pass, continue the remaining caller-backed review of command-launch and cleanup callbacks outside the just-fixed paths. Only normalize a wait status when its caller demonstrably expects errno semantics; leave command-status and fire-and-forget APIs unchanged.
3. For each new defect: source change → targeted regression → one complete atomic commit → inspect Actions for that exact SHA. Keep the development log below its rotation threshold and update this handoff before context exhaustion.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, recheck relevant exact-head Actions, and verify this file still identifies the active task, validation boundary and exact first action.

If a next-session-critical fact is missing, stale or changed, update this file and commit the correction. Record Actions that move from PENDING to PASS/FAIL. If all checkpoint facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Do not manufacture documentation-only commits.

## Mandatory execution rules

- Recover once per handoff, then implement; do not repeat completed audits.
- Work in this order: source change → meaningful regression → atomic commit → exact-SHA Actions inspection.
- One logical task, one complete Git tree and one atomic main commit. Never create per-file half-commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
