# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent `main` for this checkpoint: `632c1635920b4d0ad9e12b0e9eca8db4faf10ae4`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged; repository searches returned no open PRs or issues.
- There is no complete local checkout in this session. All build/test statements below are from the exact GitHub Actions runs, not local execution.

## Completed production change and verification

- `5dac71981e4ac616052ff455f113ebf9aafb078a` — `fix(init): keep router startup on SIGCHLD polling fallback`.
  - `init_signals()` used to merge failed SIGCHLD-handler installation into its required `first_status`. That poisoned PID 1's required signal-status gate and prevented `init_router()` startup even though the main loop had a bounded periodic child-reaping fallback.
  - The fix removes only the SIGCHLD status from the required startup result. Required SIGUSR1/SIGALRM, shutdown/fatal and SIGPIPE signal setup errors remain fatal.
  - Exact XY-C1 run #52146826359 completed SUCCESS: cross-build, `Build XY-C1`, TRX output verification and artifact upload all passed. Associated host regressions also passed. This is the production firmware build evidence for the source change.
- `632c1635920b4d0ad9e12b0e9eca8db4faf10ae4` — `test(pid1): align startup source contracts with fallback barriers`.
  - Updated PID 1 notification queue and mdev security source checkers for the shared pre-service protected-listener barrier and SIGCHLD polling fallback. These changes corrected stale checker expectations; they did not alter production C.
  - Every push workflow reported for this exact SHA completed SUCCESS: PID 1 notification queue #52147590841, PID 1 mdev hotplug security #52147590883, HTTPD security #52147590820, all listed MiniUPnP framing/parser bounds suites, 802.1x RADIUS/event-loop safety #52147590960, workflow file-size guard #52147590932, and AI handoff documentation #52147590796.
  - XY-C1 validation #52147590842 also reports SUCCESS, but build/TRX steps were skipped by change-based gating because this SHA changed only checkers/docs. Do not confuse it with the successful production build on `5dac719...`.
- Earlier checker/containment alignment commits:
  - `285bc34915b44bbc581ffe675f0e968f2dee8707` fixed UPnP/firewall stale source-check contracts.
  - `5d2db47393516e4a64267ac75c286acdf6963720` fixed VPN lifecycle checker expectations for the pre-service remote-listener stop barrier.
  - `24ebf6ef0c0895e92d2165e7cbf729d1bc36556e`, `caf75941edfd36ab6f053942c3d326f967dae5a0`, `cba1078178dac38ba3261d00c4e97bd06b52abbb`, and `c93ef0321696181128ecc919d91c0c5ddc8b21ff` are concurrent main-line changes to MiniUPnP mode handling and source checkers; their workflow outcomes were reconciled during this session.

## Current production source baseline

- `trunk/user/rc/src/init.c`: `21f3f307f5813b87d40f99f3fe67cb29eeb54c8e`.
- `trunk/user/rc/src/services.c`: `504335822a833de5af9b79b8c22b3aff7d576e94`.
- `trunk/user/rc/src/rc.c`: `8e16bfc9031747bc30379b718087d88a60a8f53a`.
- PID 1 startup-result policy and signal fallback tests are already part of the repository and passed the exact SHA Actions described above.
- Firewall/WAN/remote VPN/WireGuard/UPnP/ttyd pre-service containment is implemented and its host policy/source-check suites passed; do not re-audit it without new evidence.
- DHCPv6 IA cleanup, Wi-Fi DBDC/APCLI rollback, SSHD startup rollback, PID-file process identity and process inventory/lifecycle contracts have already had extensive review in recent sessions. Do not repeat those broad audits without a concrete regression or new failure.

## Next concrete task

Continue with storage-daemon stop/rollback semantics, starting at `trunk/user/rc/src/services_stor.c`:

1. Trace `stop_samba_locked()`, `stop_dms_locked()`, and their public callers through storage-operation lock acquisition/release and the callers that decide whether cleanup, fastpath state changes, restart or unmount may proceed.
2. Specifically verify that UNKNOWN/FAILED/CHANGED/TIMEOUT daemon states never authorize destructive follow-up, and that the primary stop errno survives fastpath/lock cleanup.
3. Inspect the existing storage service policy tests and workflow first. Add a regression and production fix only for a demonstrated contract violation; use a small atomic commit.
4. After the change, check Actions for that exact commit SHA. PENDING is not PASS; keep moving on independent work instead of waiting idly.

## Required workflow for the next GPT

1. Fetch live `main` and backup refs once; read this handoff and the relevant test/workflow.
2. Modify production source, add regression coverage, run the relevant Actions, create the full Git tree and one atomic commit, then update `main` with `force=false` and `expected_sha`.
3. Check all Actions for the resulting exact SHA. On FAIL, read the failed job log and fix the real mismatch; do not weaken assertions to make CI green.
4. Before ending, refresh this handoff only if the active task, latest SHA, CI state or first next action has changed.

## Verification boundary

- Exact firmware Build XY-C1 + TRX + artifact upload passed for production source SHA `5dac71981e4ac616052ff455f113ebf9aafb078a`.
- Exact `632c163...` push Actions listed above all passed; its firmware build was skipped by gating.
- No physical router bring-up, runtime fault injection on hardware, or L4 validation is claimed.
- Do not claim local tests or builds; no local checkout was used.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, production source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
