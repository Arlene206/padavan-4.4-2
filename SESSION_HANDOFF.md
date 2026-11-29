## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch: `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory were completed once for this session. Do not repeat the recovery or re-audit completed milestones.
- QDMA TX descriptor-reclaim and queue-index policy/source-contract regression passes on exact main SHA `722a22a2c434f823a0cd39460fb714218de01699` (Actions #46232876220); AI handoff contract also passes (#46232876281).
- XY-C1 firmware validation is still running against product-source SHA `a13dff387f28aade738e9cc901b0a497b7a55bee` (run #46232590083). Later main commits through `722a22a` only changed the QDMA checker and development log; no newer XY-C1 result is confirmed. Do not claim a current-main firmware artifact or hardware test.

## Cross-session execution mandate

Continue the stability/security stream across userland and kernel code. Prefer bounded production fixes with regression coverage. Each logical source/test task is one complete Git tree and one atomic commit directly to `main`, published with a non-forced expected-SHA ref update. Never create a development branch or modify the frozen backup.

## Active task

- QMI status-file publication and reads in `trunk/user/rc/src/modem_qmi_status_file.h` previously retried `read()` and `write()` on `EINTR` without a bound. A sustained signal stream could pin an RC/hotplug path while it holds the global modem-session lock or publishes the durable pending-session marker.
- The bounded-I/O correction uses the existing `rc_io_retry_policy.h` budget (eight consecutive `EINTR` retries), resets the budget after positive progress, and propagates exhausted `EINTR` without converting it into false absence/success. Regression coverage injects repeated interruptions into the production read/write call sites; the USB/QMI workflow source contract pins the integration.
- A local sparse clone could not be created because the GitHub clone endpoint was unreachable. Exact-head USB/QMI sanitizer/source-contract and XY-C1 checks are therefore required for host and target validation.

## Exact first action for the next GPT

1. Inspect the exact-head USB modem identity/QMI workflow, Process inventory/lifecycle, AI handoff and XY-C1 run for the latest main SHA. Diagnose any FAIL from its first causal log; pending XY-C1 checks do not block independent work.
2. If the source/header/test contract passes, continue with a separate userland stability/security defect beyond the already bounded QMI status-file I/O path.
3. Keep the XY-C1 result for `a13dff387f28aade738e9cc901b0a497b7a55bee` separate from later documentation/checker SHAs. An older-source firmware build must not be described as a build of a newer product-source SHA.
4. Update this live checkpoint only when the active task or next action materially changes. Do not churn roadmap or other handoff documents.

No local firmware build, TRX artifact, device runtime or L4 hardware behavior is claimed unless exact-SHA evidence is retrieved.
