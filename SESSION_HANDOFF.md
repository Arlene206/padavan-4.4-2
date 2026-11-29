## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development continues directly on `main`.
- Source baseline for this atomic CI-contract repair: `6b651df590c8aedc2db59ddf5b1fbc9235a61add`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, never modify.
- Startup recovery and backup/PR status were completed once in this session. Do not repeat the already-completed audit.
- No local checkout/toolchain is available in this environment; changes are published as one Git tree and one commit through GitHub's Git data API with a non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Continue the same userland stability development stream across GPT conversations. Each logical source fix and its regression is one atomic main commit. Before context exhaustion, preserve the exact source SHA, executed tests, exact-head Actions state, remaining risks and next first action.

## Active task

- PID 1 SIGCHLD child reaping is bounded to eight EINTR retries in signal context; exhaustion defers WNOHANG draining to the main loop.
- Bridge-port M2U sysfs parameter reads use the shared bounded EINTR open/read policy, with injected success, exhaustion and error regressions.
- Synchronous `_eval()` child waiting uses a bounded exact-PID wait policy while SIGCHLD is blocked; exhaustion returns EINTR only after the caller restores its prior signal mask.
- Exact-head 6b CI found two downstream source-contracts which still described the old direct `waitpid(pid, &status, 0)` implementation. The production policy tests and the policy integration step ran successfully; the Process source parser itself selected the adapter call instead of its definition, while the GPIO checker asserted the obsolete direct-wait string. This atomic correction updates both consumers to assert the new bounded policy and adapter.

## Verification boundary

- Exact SHA `6b651df590c8aedc2db59ddf5b1fbc9235a61add` Actions:
  - Process lifecycle #46224964536 FAIL: C regression compilation and execution reached the new synchronous-wait policy test; the Python source contract failed because `body(source, "shutils_waitpid_call(")` matched the earlier call site in `_eval()` rather than the adapter definition.
  - GPIO lifecycle #46224964491 FAIL: its checker still required the removed direct `waitpid(pid, &status, 0)` spelling. The new source contract replaces that stale assumption.
  - AI handoff #46224964526 PASS; HTTPD #46224964559 PASS; shared stdio #46224964561 PASS; process inventory #46224964574 PASS; legacy wrapper #46224964531 PASS; WAN DHCP #46224964640 PASS; DNS Forwarder #46224964488 PASS.
  - XY-C1 firmware validation #46224964528 and NVRAM transaction audit #46224964489 were IN_PROGRESS at last observation. No L3 result is claimed; physical L4 remains NOT VERIFIED.
- cc SHA `cc2749a477ff3ea79cae4459a7d525661f550554`: process inventory #46224789069 PASS and USB modem WDM/NDIS #46224789040 PASS; AI docs #46224789093 failed on handoff requirements restored in 6b. Recheck any remaining run status only if it changes the current L3 assessment.
- Earlier commit checks are historical; never reuse them as validation for a later source SHA.
- No local checkout/toolchain is available, so local GNU89/ASan/UBSan results are not claimed.

## Exact first action for the next GPT

1. Fetch exact-head Actions for this CI-contract repair commit. Verify Process #46224964536 and GPIO #46224964491 rerun green, and ensure AI handoff #46224964526 remains compliant on the new SHA.
2. Check XY-C1 Build, TRX and artifact upload for the exact source SHA containing PID1, bridge-sysfs and synchronous _eval() fixes before claiming L3; check NVRAM if its source result is material.
3. Continue the cross-userland wait audit: inspect remaining direct child waits across `trunk/user/rc/src/init.c`, PPPD, shared utilities and daemons; retain exact-child ownership, bounded EINTR, signal-mask restoration and correct child reaping. Do not re-audit the now-bounded `_eval()` path.
4. Continue directly on `main`, one complete Git tree and one commit per logical task, non-forced expected-SHA update only. Do not create branches/PRs or modify the frozen backup.

Before context exhaustion, keep the handoff factually current. Do not fabricate local tests, Actions results, firmware artifacts or hardware results.
