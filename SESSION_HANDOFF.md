# Active session update — OpenVPN PID read retry bound

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; parent for this source slice: `19b296e452e56785191412057b9ec9ab8eb0bd68`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is read-only.
- Startup protocol and previous project handoff were recovered once; do not repeat that audit.
- The prior AI handoff failure was due to exact case-sensitive phrase matching; this handoff contains the required literal `one atomic main commit`. Follow-up AI run #46216328275 was pending at last poll.
- Shared bounded EINTR retry policy is integrated in USB printer, storage/Samba/Optware, XUPnP, persisted-time, watchdog and firewall paths. LAN authentication and RWFS Optware caller gates passed on source commit bd3b88a.

## Active task

OpenVPN PID-file reads:
- `openvpn_read_process_identity()` caps consecutive EINTR failures and resets only after positive read progress; exhaustion follows existing cleanup and returns UNKNOWN.
- `openvpn_server_lease_parent_is_current()` bounds the server PID marker read; exhaustion fails the current-daemon fence.
- VPN server lifecycle workflow runs the shared retry-policy C regression and source-contract assertions for both production call sites.

## Verification boundary

- Shared retry policy regression passed in earlier Storage/Samba/EAPOL/Watchdog/Firewall jobs.
- This OpenVPN source slice requires exact-SHA VPN server lifecycle and OpenVPN client-secret validation.
- Source commit bd3b88a had NVRAM audit #46215951919 PASS, but XY-C1 #46215951921 remained in Build at last poll. Require same-SHA Build, TRX and artifact upload before firmware L3. No physical-router L4 claim.

## Exact first action for the next GPT

1. Poll exact-SHA VPN server lifecycle, OpenVPN client-secret and AI handoff Actions; fix the first causal failure.
2. Poll XY-C1 #46215951921 for source bd3b88a through Build, TRX verification and artifact upload.
3. Continue scanning RC/userland for another concrete stability/security issue, add regression coverage and commit atomically. Keep backup frozen.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Before context exhaustion, finish a safe source slice, commit atomically, inspect the exact-SHA Actions, and leave the next precise task, test results, CI state and firmware verification boundary.

Every logical task must produce one atomic main commit. Publish all changed blobs in one complete Git tree and one commit, then update main non-forced against its exact expected parent SHA. Never modify the frozen backup or claim unobserved results.
