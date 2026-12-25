# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Complete HTTPD detached-start rollback coverage

Startup recovery, the frozen-backup check and the repo's continuous-development protocol were already restored earlier in this work stream. Do not repeat the repository-wide audit.

### Repository state and branch preservation
- Current slice is prepared on main parent `ee8d7ccdf52eb5fdd2a2785a482771762d647216`; fetch live `main` to obtain the resulting SHA. Do not create a doc-only follow-up to copy this commit's own SHA into this checkpoint.
- Parent `ee8d7ccdf52eb5fdd2a2785a482771762d647216` includes prior SSHD failed-start grace (`a8238d6fd54ad1e7c51771a86f741ec7cff81b2f`), HTTPD initial grace (`8a2d8f4cdd7fe74ade10912a451459bab99368ff`) and rotator-added detect_link/detect_internet rollback grace (`ee8d7ccdf52eb5fdd2a2785a482771762d647216`).
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never write it or use it as a development base. Only `main` is authorized; do not use `work/*` branches.

### Completed in this slice
- HTTPD's failed launch, initial/retry wait failure, UNKNOWN postcondition and final readiness timeout now all use `httpd_start_failure_recover()`. This follow-up also routes a failure to publish `httpd_started=1` through the same grace recovery instead of a one-shot stop.
- Primary status is copied into `errno` before rollback. The existing shared helper still runs under the HTTPD lifecycle lock through dedicated stop/scan/wait adapters; stop keeps the existing state-publication behavior; final RUNNING/UNKNOWN publishes `httpd_started=1`; original error is returned.
- The HTTPD workflow's inline contract now checks both readiness-timeout and running-state publication failure gates, rejecting the old direct return/one-shot-stop behavior. Process lifecycle already compiles the generic grace regression that covers late child, stable ABSENT, stubborn child, UNKNOWN and interrupted waits.
- SSHD grace work and the rotator's detect_link/detect_internet grace work are present on the parent tree. No ABI or configured backend selection change is intended.

### Validation evidence and limitations
- Exact SHA `8a2d8f4cdd7fe74ade10912a451459bab99368ff`: SSHD `51734449809` SUCCESS; HTTPD daemon lifecycle `51734449746` SUCCESS; GPIO `51734449532` SUCCESS. Process lifecycle `51734449752` and AI handoff `51734449479` were CANCELLED after a subsequent push, not PASS. XY-C1 `51734449530` was still IN_PROGRESS at the last poll.
- The current follow-up commit has not yet been checked against exact-head Actions. Inspect HTTPD daemon lifecycle, Process lifecycle (generic C rollback tests), SSHD, GPIO, AI handoff, NVRAM and XY-C1 for its exact SHA. Read causal job logs on any failure. PENDING does not block independent work.
- No local host test or target MIPS build was performed here. Do not claim L2 before exact-head host checks pass. Do not claim L3 unless the same SHA completes MIPS firmware Build, TRX verification and artifact upload. Physical-router L4 remains unverified.

### Exact first task for the next session
1. Fetch live `main` and inspect exact-SHA push runs for HTTPD, Process, SSHD, GPIO, AI handoff, NVRAM and XY-C1. Fix the first causal failure if any.
2. If checks are pending, continue a distinct caller-backed P1 service/network initialization gap. Do not reopen the already-implemented IPTV, Telnetd, GPIO, SSHD, HTTPD, optional-daemon, watchdog or detect_link/detect_internet rollback grace work unless new evidence exposes another missing path.
3. Preserve the single-tree/single-commit and non-forced expected-SHA update sequence.

## Mandatory handoff checkpoint
Before ending, compare live main, this handoff and exact-head Actions. Edit this file only when resumable facts or the first action materially change; do not chase the resulting SHA with another docs-only commit.
