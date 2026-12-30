# Cross-session execution mandate

Continue autonomous development on `main` across cross-conversation ChatGPT sessions. Recover the repository once per handoff, then implement rather than repeat completed audits. Each logical source/test/checker task must land as one atomic main commit: create all blobs, one complete Git tree and one commit, then advance `main` non-forced with the exact expected SHA. Never create partial per-file commits, force-push, or modify the frozen backup. Keep working until the active context is near exhaustion. Before context exhaustion, finish the safe slice and leave an exact checkpoint.

# Session Handoff

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default branch `main`.
- Parent main SHA for this checkpoint: `b7d205e548b8944d46a1b33bed69d5d6b73f8905` (``).
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; this branch is immutable.
- PR #1 remains closed.
- Startup recovery and the broad initial audit were completed once in this development pass. Next session: read this file, confirm live main and backup once, then continue; do not repeat the completed audit.
- Preserve GNU89, uClibc/MIPS and legacy ABI. Regressions must cover caller-backed behavior; do not weaken tests to make CI pass.
- Recent main commits:
  - `b7d205e548b8944d46a1b33bed69d5d6b73f8905` test(wan6): align remaining IPv6 callback checkers
  - `6ecd65f615da39dce2ac289fec593e6f2975a507` docs(ai): refresh exact-head development handoff
  - `b43757f4ba640fe8d1d5f1270f99908be65c7d57` fix(storage): honor Optware restart marker retry deadline
  - `50e93e16fb8d7c49b2afdc4ee027c92b6da1ea27` test(wan6): align IPv6 callback and teardown contracts
  - `653b0bc68531a582479e5d64934f0598b1fe5ddf` test(wan6): resolve DHCPv6 launcher source definition
  - `b25887835197c2af4dc6ed802d78f6407b00276e` fix(wan6): normalize eval wait statuses as errno
  - `a6ca02ee7c3e34cbeb53b0a3b6474a9987764d4a` test(storage): match PID 1 deferred retry scheduler
  - `fb050ff140512392e49da2606db2c3804f4ea7c7` docs(ai): checkpoint RC lifecycle hardening
  - `453704673561110eaab2c8a3fc5110b8c990299f` fix(storage): restore SIGCHLD mask after Optware revoke
  - `a8498f718960fc3153f2259bedd7745189737cdf` test(rc): align FRP eval errno integration check
  - `d8046e6713b62c9db1f0b157f04f7308cc55fa09` fix(rc): restore SIGCHLD mask after Optware teardown
  - `c4977aa53dc972d3c8af963c3e2fc2ff40efdad8` docs: restore cross-session handoff mandate
  - `ff53aacba9384279ea6a682ad82d72f943c37221` test(rc): align RStats launcher errno contract
  - `025906f28de3684e59a8eed18d8e14bcec5001b4` test(rc): align LLTD launcher errno contract
  - `3c06af777eda34f79cad6b90180206e7029bb6bc` test(vpn): fix RPL2TP checker source binding
  - `6eea689402f8146f4a606ee19d41942ffd11c6d2` test(wifi): align RC 802.1X errno matcher

## Active task

### RC launcher wait-status and WAN6 hardening

- Earlier production work bounded PID 1's MTD Optware firewall-revocation worker with the existing `STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS` budget. RUNNING/UNKNOWN worker states are deadline-checked; timeout or invalid deadline goes through the private-process-group cleanup/reaper path and fails closed. Normal startup workers are not given this revoke timeout.
- Launcher errno handling/checker reconciliation has covered Telnetd, watchdog, OpenVPN, HTTPD, WiFi 802.1X, RPL2TP, LLTD and RStats. Preserve the distinction between `eval()` child wait status and errno-style APIs.
- WAN6 source checkpoint at parent SHA `b7d205e548b8944d46a1b33bed69d5d6b73f8905`:
  - SIT eval-specific call sites: `8`; old generic macro wraps eval: `false`.
  - Native route eval-specific call sites: `0`; raw eval remains nested in errno-style route-ledger wrapper: `true`.
  - DHCPv6 launch helper capture present: `false`; stale raw errno capture present: `false`.
  - Shared helper include count in `net_wan6.c`: `1`.
  - Native runtime helper regression invoked: `false`.
  - Native/SIT checker contracts: `false` / `false`.
- Do not equate these static source markers with a successful build or CI run.

## Verification boundary

Exact-head Actions on parent SHA `b7d205e548b8944d46a1b33bed69d5d6b73f8905`:
- #52666594320 Process inventory and lifecycle fail-closed regression: IN_PROGRESS (`b7d205e548b8`)
- #52666594471 GitHub Actions Workflow File Size Guard: success (`b7d205e548b8`)
- #52666594341 AI handoff documentation contract: success (`b7d205e548b8`)
- #52666594340 USB modem WDM/NDIS physical identity stability: failure (`b7d205e548b8`)
- #52666594379 XY-C1 Firmware Validation: IN_PROGRESS (`b7d205e548b8`)
- #52666594342 Firewall Startup Stability Regression: failure (`b7d205e548b8`)
- #52666594380 HTTPD Authentication and Security Regression: success (`b7d205e548b8`)
- #52666594365 WAN DHCP callback state stability regression: success (`b7d205e548b8`)
- #52666594349 WAN route operation status regression: success (`b7d205e548b8`)

- IN_PROGRESS/PENDING and missing runs are not PASS; query again for this exact SHA.
- Older directly observed passes remain scoped to their original SHAs only: storage daemon regression #52659549529; Process inventory #52659549433; watchdog #52659768197; VPN server #52659898882; OpenVPN credentials #52659898929; HTTPD daemon #52659978459; HTTPD security #52659978289; WiFi 802.1X #52660781888; WAN route operation #52661804127; HTTPD Authentication #52661804095. They do not prove the current parent SHA.
- Inspect Process lifecycle step 132 and WAN6 native-route/SIT rollback jobs whenever present; read failure logs, fix the actual contract, and retest.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED. Do not claim XY-C1 firmware L3 without exact-head build, TRX validation and artifact upload evidence.

## Exact first action for the next GPT

1. Read this handoff and confirm live `main` plus the frozen backup once. Do not repeat completed startup recovery.
2. Investigate exact-head failed runs #52666594340 USB modem WDM/NDIS physical identity stability, #52666594342 Firewall Startup Stability Regression from job logs and repair the underlying source/test contract.
3. Apply the sequence source change → targeted regression → one atomic commit → exact-SHA Actions inspection. Do not wait on unrelated pending jobs.
4. Continue independently reproducible fixes until context is near exhaustion, then leave the next exact checkpoint.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect live `main` and the frozen backup, compare source/test baselines with this file, and recheck relevant exact-head Actions. Update this file only when a next-session-critical fact or first action is stale. Maintain the root development log within its size and date-entry limits.

## Mandatory execution rules

- Recover once per handoff, then implement; do not substitute analysis or documentation for source fixes.
- One logical task, one complete Git tree and one atomic main commit. Never create per-file intermediate commits.
- Never force-push, modify the frozen backup, or report unobserved tests, CI, firmware builds, artifacts or hardware validation.
- Keep this handoff complete and update it before the next session ends.
