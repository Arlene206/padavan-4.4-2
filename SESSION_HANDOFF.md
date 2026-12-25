# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Bound late SSHD and HTTPD failed-start cleanup

Startup recovery and the frozen-backup check were completed earlier in this continuous work stream. Do not repeat the repository-wide audit.

### Repository state and preservation
- HTTPD source/workflow/test-contract update in THIS COMMIT is based on main parent `a8238d6fd54ad1e7c51771a86f741ec7cff81b2f`; fetch current `main` to identify the resulting SHA. Do not create a follow-up commit solely to insert its own resulting SHA into this file.
- Previous product-source commit: `a8238d6fd54ad1e7c51771a86f741ec7cff81b2f`, adding grace rollback for failed SSH daemon starts. GPIO checker follow-up `85b7e47f117f47784fee525a8505eb052667792d` was validated by its exact-head GPIO run `51734038748` (SUCCESS).
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, use as a development base, or delete it. Only `main` is authorized for development; do not use `work/*` refs.

### Completed source slices
- SSHD: `trunk/user/rc/src/services.c` now uses `detached_daemon_start_rollback_with_grace_ops()` after failed Dropbear/OpenSSH startup, with stop/scan/wait adapters. The bounded three-interval grace remains under the SSH lifecycle lock, stops late children through the existing identity-aware path, treats UNKNOWN/wait errors as incomplete cleanup, and preserves the primary status/errno. The dedicated source contract was extended in `scripts/check_sshd_start_rollback.py`.
- HTTPD: `httpd_start_failure_recover()` now uses the same bounded helper and dedicated stop/scan/wait adapters under the HTTPD lifecycle lock. Existing `stop_httpd_locked()` still owns stop-state publication. A final RUNNING/UNKNOWN state republishes `httpd_started=1`; the original startup status/errno is preserved. The HTTPD workflow's inline source contract now checks the helper wiring and adapter operations.
- Both changes reuse the existing generic helper; the Process workflow compiles its deterministic GNU89/Werror/ASan/UBSan regression (late child, stable ABSENT, stubborn process, UNKNOWN, interrupted wait). SSHD and HTTPD dedicated workflows additionally run their existing policy/lock tests and source contracts. Roadmap marks both new rollback changes FIXED — NOT VERIFIED until current-head checks complete.

### Exact validation boundary
- Exact SHA `a8238d6fd54ad1e7c51771a86f741ec7cff81b2f` had SSHD run `51734238105`, Process lifecycle `51734237692`, HTTPD `51734238179`, GPIO `51734237937`, and XY-C1 `51734238115` all QUEUED at last poll. These are ancestor runs; do not count them as current-head validation.
- The HTTPD change in THIS COMMIT has not yet had its exact-main Actions inspected. Fetch the resulting `main` SHA, then inspect push runs for SSHD startup rollback, HTTPD daemon lifecycle, Process lifecycle, GPIO, AI handoff, NVRAM and XY-C1. If any fail, read the first causal log and fix on main. PENDING does not block independent work.
- No local host tests were run here. Do not claim L2 before relevant exact-head host checks pass. Do not claim L3 unless the exact production SHA completes MIPS build, TRX verification and artifact upload. No physical-router L4 has been performed.

### Exact first action for the next session
1. Fetch live `main` and inspect every relevant push run attached to that exact SHA, especially Process (shared detached-daemon regression), HTTPD, SSHD, GPIO and XY-C1. Distinguish PASS/FAIL/PENDING and fix any causal failure before declaring the slice validated.
2. If those runs are pending, continue an independent P1 service-lifecycle caller with the next concrete gap found in `trunk/user/rc/src/services.c`; do not repeat the completed SSHD/HTTPD late-child grace work.
3. Keep each logical change in one complete tree/commit and advance `main` using non-forced expected-SHA protection.

## Mandatory checkpoint
Before ending, compare live main, this handoff and exact-head Actions. Update this file only when the resumable facts or first action materially change; do not chase the resulting SHA with a docs-only commit.
