# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Use bounded rollback for all SSH restart failures

Repository startup recovery, protocol restoration and frozen-backup verification were performed earlier; do not repeat the broad audit.

### Repository state
- This SSH restart final-postcondition cleanup slice is based on main parent `874a589cbb90178088541ad611d840224f0e1714`; fetch live main for the resulting SHA. Avoid docs-only SHA-chasing commits.
- Parent contains bounded rollback for SSH launcher/readiness and firewall failures, and HTTPD launcher/readiness/state-publication/firewall failures. The detect_link/detect_internet rollback work also remains present.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only; use only main for development.

### This slice
- `restart_sshd_unlocked()` no longer performs a one-stop/one-scan cleanup when the post-start backend snapshot fails. It calls `sshd_start_failure_recover()` under the existing SSH lifecycle lock, receives final merged process state/scan error, and forces firewall reconciliation as before.
- The firewall-refresh-failure path also uses the same helper and output state. All SSH restart paths now share the three-interval late-child grace and identity-aware stop adapter.
- SSHD source contract checks both restart recovery gates and rejects direct one-shot stops. Shared generic C tests cover late-child appearance, stable ABSENT, stubborn process, UNKNOWN and interrupted wait.

### Validation
- Parent SHA `874a589cbb90178088541ad611d840224f0e1714` exact-head host workflows had SSHD, HTTPD, Process, GPIO, AI, NVRAM and XY-C1 queued/pending at last poll. No ancestor result is treated as validation for this later change.
- Current exact-SHA Actions have not been inspected. Prioritize SSHD startup rollback, HTTPD daemon lifecycle, Process lifecycle, AI handoff and XY-C1. No local host compile or target build was run. L2 requires exact-head host PASS; L3 requires same-SHA MIPS build/TRX/artifact; physical L4 is unverified.

### Exact first action next session
1. Fetch live main and inspect exact-SHA SSHD, HTTPD, Process, AI and XY-C1 results; diagnose any failed job's first causal log.
2. Continue another distinct caller-backed P1 network/router initialization defect while queued Actions run. Do not reopen already-covered rollback work without new evidence.
3. Keep one complete tree and commit per logical task, updating main with non-forced expected-SHA protection.

## Mandatory checkpoint
Only update this handoff when resumable state or first action materially changes; do not create documentation-only SHA chase commits.
