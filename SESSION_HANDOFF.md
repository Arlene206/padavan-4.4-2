# Cross-session execution mandate

Continue the same repository development across GPT conversations. Recover once, then execute; do not repeat completed audits or wait on pending independent CI. Complete one safe source slice, test it, create all changed blobs and one complete Git tree, create one commit, then update `main` with non-forced compare-and-swap against the exact parent SHA. Never modify the frozen backup or fabricate results. Before context exhaustion, inspect live exact-SHA Actions and leave the next precise task here.

# Session Handoff

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Source parent for this slice: `2b64bb9889c7c9b5317177b47bc803abc669120e`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Startup protocol and historical handoff were recovered once in this conversation; do not repeat recovery/audit.
- Prior source slices: USB printer exec-pipe EINTR bound (#af9aa6e); shared RC I/O policy for Samba/Optware/XUPnP/time (#24e053, reset correction #931186, checker alignment #d0aa030); watchdog and firewall procfs retry bounds (#2b64bb9).
- Exact parent Actions on `2b64bb9889c7c9b5317177b47bc803abc669120e`: watchdog, firewall, DNSMasq, Process lifecycle/inventory, WAN DHCP callback, FULLCONENAT, HTTPD auth/daemon, IPv6 service type and WAN route PASS. NVRAM #46215577373 and XY-C1 #46215577290 remained running at last poll. AI handoff #46215577271 failed solely because this file was 70,185 bytes against a 65,536-byte hard limit; this compact rewrite addresses it.
- Root `dev_log.md` is a rolling window; detailed dated history is retained in indexed `docs/dev-log/`.

## Active task

Bound remaining RC unbounded EINTR loops in LAN authentication and RWFS Optware:
- `auth_kabinet_write_password_file()`: cap consecutive interruptions while writing its private temporary credential; exhaustion follows the existing cleanup/unlink error path.
- `common_ex.c`: cap Optware worker `waitpid()`, process-group reap, result-pipe read and all three child result writes. Successful reap progress resets the budget; exhaustion propagates an error and cannot report successful startup.
- Storage, Samba and EAPOL workflows compile the shared GNU89/Werror ASan/UBSan retry regression and verify production call sites.

## Verification boundary

- Shared `rc_io_retry_policy.c` previously passed host GNU89/Werror/ASan/UBSan testing. New auth/Optware integration requires exact-SHA workflow verification.
- Parent AI check failed only on handoff byte limit; source code was not tested by that job. Verify the next exact-SHA AI run.
- Do not claim L3 until XY-C1 Build, TRX verification and artifact upload all pass on the same SHA. No physical router/hardware L4 validation is claimed.

## Exact first action for the next GPT

1. Check exact-SHA Storage, Samba and EAPOL jobs and their new source contracts/shared policy test.
2. Check AI handoff, watchdog, firewall, Process, NVRAM and XY-C1 on that same SHA; diagnose first causal failure. PENDING does not block independent work.
3. Require same-SHA XY-C1 Build/TRX/artifact PASS before L3, then continue another bounded stability/security slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Mandatory cross-session checkpoint

Before context exhaustion, finish a safe source slice, commit atomically, inspect exact-SHA Actions and leave the exact first task and verification boundary here.

## Cross-session execution mandate

One atomic main commit per logical task. Publish all blobs, one complete Git tree and one commit, then update main non-forced against its exact expected parent SHA. Before context exhaustion, record exact SHA, test results, CI status, firmware boundary and next action.
