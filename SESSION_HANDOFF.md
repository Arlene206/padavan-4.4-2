# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checker slice: `c93ef0321696181128ecc919d91c0c5ddc8b21ff`.
- Current production startup source: `trunk/user/rc/src/init.c` blob `21f3f307f5813b87d40f99f3fe67cb29eeb54c8e`; `trunk/user/rc/src/services.c` blob `504335822a833de5af9b79b8c22b3aff7d576e94`; `trunk/user/rc/src/rc.c` blob `8e16bfc9031747bc30379b718087d88a60a8f53a`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout is available.

## Active tasks

1. Close stale source contracts following the pre-service protected-listener barrier and SIGCHLD polling fallback:
   - On parent `5dac71981e4ac616052ff455f113ebf9aafb078a`, PID 1 notification queue #52146826265 compiled and ran all host regressions successfully but its source contract still expected `stop_ttyd()` inside `start_services_once()`. Production registers `stop_ttyd` in `services_protected_listener_boot_stop_functions[]`, and `services_prepare_boot_listener_policy()` performs revocation before `start_services_once()`. This commit updates the checker to verify that barrier, errno propagation and launch ordering.
   - PID 1 mdev security #52146826301 passed the compiled host and boot-shell tests but its source checker still required SIGCHLD handler failure to be merged into required startup status. The corrected checker verifies polling fallback is enabled before the router gate and SIGCHLD status is excluded from that gate.
   - DNS Forwarder checker was already corrected in concurrent commit `c93ef0321696181128ecc919d91c0c5ddc8b21ff` to validate the same pre-service stop registry rather than a duplicate stop inside `start_services_once()`.

2. Preserve the production SIGCHLD fallback repair from `5dac71981e4ac616052ff455f113ebf9aafb078a`: `init_signals()` records SIGCHLD handler installation status separately; failure enables bounded periodic reaping and must not poison the required startup result. Required shutdown/fatal, SIGPIPE, SIGUSR1 and SIGALRM setup failures remain required.

## Exact first action for the next GPT

1. Fetch live `main` and query push Actions for the newly created SHA. Inspect PID 1 notification queue and PID 1 mdev security first; correct any remaining source checker failures without weakening runtime assertions.
2. Reconcile DNS Forwarder run #52147377841 and HTTPD Security #52147377793 on `c93ef0321696181128ecc919d91c0c5ddc8b21ff`; at the last check DNS was QUEUED and HTTPD IN_PROGRESS.
3. Reconcile outstanding exact-SHA work from `5dac719...`, especially XY-C1 Firmware Validation #52146826359, NVRAM transaction audit #52146826168, USB storage hotplug #52146826302, Wireless DBDC cross-build #52146826337 and MiniUPnP NFQUEUE #52146826490. Pending is not PASS; do not wait idly.
4. Continue a distinct P1 RC/PID1 startup-result or service-lifecycle defect from `REFACTOR_ROADMAP.md`; do not repeat completed firewall/UPnP audits without new evidence.
5. Use source/test → one atomic commit → exact-SHA push Actions, with full tree creation and non-forced expected-SHA update only.

## Verification boundary

- This slice changes GitHub Actions source-contract checks plus this handoff and development log; it does not change production C.
- On `5dac719...`, PID 1 notification host/policy regressions all passed before the stale ttyd source assertion. PID 1 mdev host policy and boot-shell tests all passed before the stale SIGCHLD aggregate assertion.
- No local host test, ASan, MIPS/uClibc build, TRX, firmware L3 or hardware L4 result is claimed. Production firmware L3 and physical-router L4 remain NOT VERIFIED.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
