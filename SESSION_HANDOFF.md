# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Correctly scope HTTPD / SSHD firewall rollback locals

Startup recovery and the frozen-backup check were already performed earlier; do not repeat the repository-wide audit.

### Repository state
- This declaration-scope correction is based on main parent `80bd3c27906a4707ba9850bf8b929af6dc87efe7`; fetch live `main` for the resulting SHA. Do not create a docs-only follow-up.
- The parent includes SSHD, HTTPD launcher/readiness/publication rollback grace and HTTPD firewall refresh grace, plus rotator-added detect_link/detect_internet grace.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only. Only `main` is authorized.

### Correction and validation honesty
- The previous HTTPD firewall cleanup patch accidentally removed `firewall_stop_status`, `firewall_stop_scan_error` and `firewall_stop_state` from `restart_sshd_unlocked()` because the common declaration text was matched at its first occurrence. It also left those no-longer-used locals in `start_httpd_locked()`. This was caught by diff review, not by a reported CI failure; parent `80bd3c27906a4707ba9850bf8b929af6dc87efe7` is NOT treated as verified.
- This commit restores the declarations exactly in SSHD and removes them from HTTPD. SSHD checker now pins its declarations and uses; HTTPD checker verifies those names are not declared in its scoped function body. The production HTTPD firewall rollback adapter/helper calls remain unchanged.
- Exact-head Actions for this correction are pending after publication. Inspect SSHD, HTTPD, Process lifecycle, AI handoff and XY-C1. No local test/build was run; do not claim L2 before exact host checks pass or L3 before same-SHA MIPS Build/TRX/artifact pass. Physical-router L4 unverified.

### Exact first action for next session
1. Fetch live `main` and inspect exact-head SSHD, HTTPD, Process, AI and XY-C1 results. If any source contract or build job fails, inspect the causal log and fix it.
2. Continue another distinct caller-backed P1 network/service initialization defect while pending jobs run. Do not reopen already-covered late-child rollback slices without new evidence.
3. Keep changes atomic via full tree/commit and non-forced expected-SHA update.

## Mandatory handoff checkpoint
Before ending, compare current main, this checkpoint and exact-SHA Actions. Only update this file if resumable facts materially change.
