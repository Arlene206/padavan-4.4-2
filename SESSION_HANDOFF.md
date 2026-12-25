# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Bound SSH daemon failed-start rollback

Startup recovery, branch inventory, the frozen-backup status, the root protocol, and the handoff/roadmap were already restored earlier in this continuous work stream. Do not repeat the repository-wide audit.

### Repository and preservation state
- The atomic SSHD source/test-contract/handoff update in THIS COMMIT is based on main parent `85b7e47f117f47784fee525a8505eb052667792d`; fetch live `main` to identify its resulting SHA. Do not create a follow-up commit merely to replace the phrase THIS COMMIT with that SHA.
- The last product-source baseline before this slice was `9892c801ca18f3f2d3a0dc6554cf879c3eef65b9` (GPIO button failed-start rollback). Checker correction `85b7e47f117f47784fee525a8505eb052667792d` is a direct descendant.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is archival and must remain untouched. Only `main` is authorized for development. Do not use any `work/*` refs.

### Completed in this checkpoint
- In `trunk/user/rc/src/services.c`, SSHD failed-start recovery now uses `detached_daemon_start_rollback_with_grace_ops()` with dedicated stop, inventory and EINTR-safe wait adapters. The bounded three-interval grace loop remains inside the public SSH lifecycle lock, catches a late Dropbear/OpenSSH child after an initial ABSENT scan, stops newly visible children, treats UNKNOWN/wait errors as incomplete cleanup, and preserves the primary launch/readiness status and errno.
- `scripts/check_sshd_start_rollback.py` now asserts the helper wiring and the exact stop/scan/wait adapters. No public ABI or daemon selection/configuration behavior changed.
- The existing Process lifecycle workflow already compiles `trunk/user/rc/src/tests/detached_daemon_start_policy.c` on a `services.c` change; its behavioral cases cover late children, stable ABSENT, stubborn children, UNKNOWN and interrupted waits. The dedicated SSHD workflow compiles SSH policy and lock regressions and runs the changed source contract.
- `REFACTOR_ROADMAP.md` records SSHD as FIXED — NOT VERIFIED until exact-head Actions/target checks complete.

### Exact validation boundary
- Parent main `85b7e47f117f47784fee525a8505eb052667792d` had GPIO workflow `51734038748` queued; the new `services.c` commit should retrigger the GPIO workflow on the current head. Do not use an ancestor run as exact-current-head evidence.
- The previous exact-head GPIO run `51733733479` on `9892c801...` failed only in the checker: the four C policy regressions passed, but the Python checker parsed past a forward declaration. Commit `85b7e47...` fixed the definition locator.
- For THIS COMMIT, exact push Actions have not yet been inspected. Query the exact resulting main SHA and review SSHD startup rollback, Process lifecycle (including the shared detached-daemon C regression), GPIO button, HTTPD, AI handoff, NVRAM, and XY-C1 runs. If any relevant job fails, inspect its first causal log and fix it on main. PENDING jobs do not block independent work.
- No local host test was run here. Do not claim L2 until the exact host Actions pass. Do not claim L3 unless the exact production SHA completes MIPS build, TRX verification and artifact upload; no physical-router L4 evidence is available.

### Exact first action for the next session
1. Fetch live `main` and query push-triggered Actions for its exact SHA. Verify SSHD and Process lifecycle first; also inspect the exact-head GPIO and HTTPD fan-out plus XY-C1. Diagnose failures rather than treating a queued/in-progress run as PASS.
2. Once the SSHD slice is green or remaining checks are pending, continue the next distinct caller-backed P1 lifecycle defect in `trunk/user/rc/src/services.c`: `httpd_start_failure_recover()` still calls `stop_httpd_locked()` once and takes one immediate `httpd_process_presence()` snapshot. Review its full startup/restart callers and firewall/state publication semantics, then add the same bounded grace only if it preserves the existing lock, HTTPD state publication and primary-error contract.
3. Keep the fix and regression slice atomic; do not re-audit the already-closed IPTV, Telnetd, watchdog, USB-printer, GPIO, or optional-daemon grace work without new evidence.

## Mandatory checkpoint
Before ending, compare live main, this handoff and exact-head Actions. Update this file only if the resumable facts or first action materially change; never chase the resulting SHA with a documentation-only commit.
