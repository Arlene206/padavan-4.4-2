# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Bound SSH and HTTPD rollback across firewall failures

Project startup state and the frozen-backup check were already restored earlier; do not repeat the repository-wide audit.

### Repository state
- Current SSHD firewall rollback slice is based on main parent `c1fa9dbd784b6fa2986068073f7fc23f246a74f3`; fetch live main to obtain the resulting SHA. Do not create a docs-only SHA chase.
- Parent contains: SSH failed-start grace; HTTPD launcher/readiness/UNKNOWN/timeout/state-publication/firewall grace; rotator-added detect_link/detect_internet failed-start grace; and the scoped SSHD/HTTPD local-declaration correction.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, strictly read-only. Only main is a development target.

### This slice
- `restart_sshd_unlocked()` previously used one stop and one immediate process scan after a firewall refresh failure. It now routes the same fail-closed operation through `sshd_start_failure_recover()`, which uses the shared three-interval identity-aware rollback while retaining the SSH lifecycle lock.
- The SSH recovery helper can now return its final merged presence and scan error to the restart caller. This preserves its existing UNKNOWN/ABSENT decision while retaining the primary firewall error/errno. Launcher/readiness callers pass null outputs and keep their prior behavior.
- SSHD source checker validates helper output state and the firewall call. Existing HTTPD/SSHD declaration ownership checks remain.

### Validation
- Parent `c1fa9dbd784b6fa2986068073f7fc23f246a74f3` exact Actions had HTTPD `51735061624`, SSHD `51735061505`, Process `51735061252`, GPIO `51735061544`, AI `51735061611`, NVRAM `51735061290`, and XY-C1 `51735061464` queued or pending at last poll. No exact-head PASS is inferred here.
- This commit's exact-head SSHD, HTTPD, Process, AI handoff and XY-C1 runs must be checked. No local compile or firmware build was performed. L2 requires exact host workflows; L3 requires same-SHA MIPS build/TRX/artifact; hardware L4 is unverified.

### First task next session
1. Fetch current main and inspect exact-SHA SSHD/HTTPD/Process/AI/XY-C1 workflows. Fix any failure from its first causal log.
2. Continue a distinct caller-backed P1 network or service initialization defect while queued workflows run; do not revisit already-implemented late-child recovery slices absent new evidence.
3. Use full-tree atomic commits and non-forced expected-SHA main updates.

## Mandatory handoff checkpoint
Update this only if resumable state or the next exact action changes; do not create a documentation-only SHA chase.
