# Cross-session execution mandate

Continue autonomous development on `main` across cross-conversation ChatGPT sessions. Recover the repository once per handoff, then implement rather than repeat completed audits. Each logical source/test/checker task must land as one atomic main commit: create all blobs, one complete Git tree and one commit, then advance `main` non-forced with the exact expected SHA. Never create partial per-file commits, force-push, or modify the frozen backup. Keep working until the active context is near exhaustion. Before context exhaustion, finish the safe slice and leave an exact checkpoint.

# Session Handoff

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default branch `main`.
- Parent main SHA before this checkpoint: `b43757f4ba640fe8d1d5f1270f99908be65c7d57`.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- PR #1 remains closed.
- Startup protocol and handoff recovery were performed once; the next session should check live `main` and backup once, then continue without a broad repeated audit.
- Preserve GNU89, uClibc/MIPS and legacy ABI. Regressions must cover the caller-backed behavior, not merely assert strings or relax contracts.
- Recent main commits:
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
  - `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c` fix(vpn): normalize RPL2TP eval errno

## Active task

### RC launch status / WAN6 eval wait-status separation

- Earlier work bounded the PID 1 MTD Optware revoke-worker lifetime using the existing `STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS` budget, with RUNNING/UNKNOWN deadline handling, fail-closed clock/deadline behavior and the existing private-process-group cleanup/reaper.
- Launcher errno fixes/checker reconciliation already covered Telnetd, watchdog, OpenVPN, HTTPD, WiFi 802.1X, RPL2TP, LLTD and RStats. Preserve the semantic distinction: `eval()` produces a child wait status; positive child exit status must not be misinterpreted as errno.
- Live source at parent SHA `b43757f4ba640fe8d1d5f1270f99908be65c7d57`: native=not confirmed, sit=present, dhcp6c=not confirmed, runtime=not confirmed, nativeChecker=not confirmed, sitChecker=not confirmed.
  - Native route add path: `0` eval-specific route calls observed.
  - SIT path: `8` eval-specific call sites observed.
- Continue only from the live code/CI state; do not assume a prior source patch passed merely because its markers exist.

## Verification boundary

Exact-head Actions on parent SHA `b43757f4ba640fe8d1d5f1270f99908be65c7d57`:
- #52666070845 Wireless DBDC production cross-build: IN_PROGRESS (exact SHA b43757f4ba64)
- #52666070866 Samba share configuration stability regression: success (exact SHA b43757f4ba64)
- #52666070942 MiniDLNA configuration snapshot and INI safety regression: success (exact SHA b43757f4ba64)
- #52666070853 Aria2 executable identity lifecycle regression: success (exact SHA b43757f4ba64)
- #52666070881 Transmission executable identity lifecycle regression: success (exact SHA b43757f4ba64)
- #52666070830 USB storage hotplug stability regression: IN_PROGRESS (exact SHA b43757f4ba64)
- #52666070887 NVRAM transaction boundary audit: IN_PROGRESS (exact SHA b43757f4ba64)
- #52666070860 Firefly configuration credential and INI safety regression: success (exact SHA b43757f4ba64)
- #52666070925 libdisk share-list output safety: success (exact SHA b43757f4ba64)
- #52666070816 USB modem WDM/NDIS physical identity stability: failure (exact SHA b43757f4ba64)
- #52666070914 AP/router mode checked-consumer regression: success (exact SHA b43757f4ba64)
- #52666070880 IPv6 service-type checked-read regression: success (exact SHA b43757f4ba64)
- #52666070886 shared POSIX file-lock regression: success (exact SHA b43757f4ba64)
- #52666070996 Storage application checked enable snapshot regression: success (exact SHA b43757f4ba64)
- #52666070884 HTTPD Authentication and Security Regression: success (exact SHA b43757f4ba64)
- #52666070844 vsftpd configuration publication stability regression: success (exact SHA b43757f4ba64)
- #52666070988 Process lifecycle inventory - b43757f4ba640fe8d1d5f1270f99908be65c7d57: success (exact SHA b43757f4ba64)
- #52666070862 NFS daemon start and reload lifecycle regression: success (exact SHA b43757f4ba64)
- #52666070868 Storage daemon start/stop errno regression: success (exact SHA b43757f4ba64)
- #52666070847 Firewall Startup Stability Regression: failure (exact SHA b43757f4ba64)
- #52666070780 Process inventory and lifecycle fail-closed regression: failure (exact SHA b43757f4ba64)
- #52666070943 XY-C1 Firmware Validation: failure (exact SHA b43757f4ba64)

- PENDING/IN_PROGRESS or absent runs are not PASS. Re-query the exact SHA before changing validation status.
- Older passes are scoped to their exact original commit SHAs and do not verify this parent: storage daemon #52659549529, process inventory #52659549433, watchdog #52659768197, VPN #52659898882, OpenVPN credentials #52659898929, HTTPD daemon #52659978459, HTTPD security #52659978289, WiFi 802.1X #52660781888, WAN route operation #52661804127 and HTTPD Authentication #52661804095.
- Review failed Process step 132 and WAN6 route/SIT rollback jobs if those workflows are present on the current SHA. A test/checker failure must be read from its job log and corrected at source.
- No physical router validation has been performed. Hardware L4 remains NOT VERIFIED. Do not claim XY-C1 firmware L3 without exact-head build, TRX verification and artifact upload.

## Exact first action for the next GPT

1. Read this handoff and confirm live `main` plus the frozen backup once. Do not repeat completed startup recovery.
2. Inspect the failed exact-head workflow(s) first: #52666070816 USB modem WDM/NDIS physical identity stability; #52666070847 Firewall Startup Stability Regression; #52666070780 Process inventory and lifecycle fail-closed regression; #52666070943 XY-C1 Firmware Validation. Read failed job logs, fix the originating source/test contract, and commit atomically.
3. Run the targeted regression, create one complete tree and one atomic commit, update `main` with expected-SHA non-forced compare-and-swap, then inspect Actions for that exact commit SHA.
4. PENDING workflows do not block other independent source fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect live `main` and the frozen backup, compare the engineering baseline with this file, and recheck relevant exact-head Actions. Update this file only when a next-session-critical fact or first action is stale. Keep the root development log current and within its size/entry validation limits.

## Mandatory execution rules

- Recover once per handoff, then implement; do not use planning or documentation as a substitute for source fixes.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection.
- Never force-push, alter the frozen backup, create per-file intermediate commits, or report unobserved test/CI/build/hardware outcomes.
- Keep this handoff complete and update it before the next session ends.
