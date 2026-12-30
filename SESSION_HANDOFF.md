# Cross-session execution mandate

Continue autonomous development on `main` across ChatGPT conversations. Recover the repository once per handoff, then implement rather than repeat completed audits. Each logical source/test/checker task must land as one atomic main commit: create all blobs, one complete tree and one commit, then advance `main` non-forced with the exact expected SHA. Never create partial per-file commits, force-push, or modify the frozen backup. Keep working until the active context is near exhaustion. Before context exhaustion, finish the safe slice and leave an exact checkpoint.

# Session Handoff

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default branch `main`.
- Parent `main` before this handoff refresh: `453704673561110eaab2c8a3fc5110b8c990299f` (``).
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. This branch remains immutable; do not modify it.
- PR #1 remains closed.
- Startup protocol, bootstrap instructions and handoff recovery were completed once in this conversation. The next session should confirm live `main` and backup once, then continue from this checkpoint; do not repeat the broad startup audit.
- Preserve GNU89, uClibc/MIPS and legacy ABI constraints. Regressions must exercise caller-backed behaviour; never relax assertions just to obtain green CI.
- Recent commits visible on `main`:
  - `453704673561110eaab2c8a3fc5110b8c990299f` fix(storage): restore SIGCHLD mask after Optware revoke
  - `a8498f718960fc3153f2259bedd7745189737cdf` test(rc): align FRP eval errno integration check
  - `d8046e6713b62c9db1f0b157f04f7308cc55fa09` fix(rc): restore SIGCHLD mask after Optware teardown
  - `c4977aa53dc972d3c8af963c3e2fc2ff40efdad8` docs: restore cross-session handoff mandate
  - `ff53aacba9384279ea6a682ad82d72f943c37221` test(rc): align RStats launcher errno contract
  - `025906f28de3684e59a8eed18d8e14bcec5001b4` test(rc): align LLTD launcher errno contract
  - `3c06af777eda34f79cad6b90180206e7029bb6bc` test(vpn): fix RPL2TP checker source binding
  - `6eea689402f8146f4a606ee19d41942ffd11c6d2` test(wifi): align RC 802.1X errno matcher
  - `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c` fix(vpn): normalize RPL2TP eval errno
  - `6c635ba482276fcee3f979c1c77d95d97ec40213` docs: checkpoint wireless errno fix and next task
  - `e38c383283f1e2835024e392427fe0127d6dcb49` fix(wifi): deduplicate lifecycle status include
  - `072de05abd273e42503c9e6f109ea9851f2b4511` test(wifi): assign 802.1X errno anchor before use
  - `40a28de5668ac16b192d354b9a4e384bd9dfcfaa` fix(wireless): normalize 802.1X eval wait status
  - `67ae04d229defade84a60ede0e9dc763bf2ce006` fix(rc): deduplicate watchdog errno include and align klogd check
  - `f15319ea91fd92a447395398c44b701ee502f671` test(httpd): align launcher errno source contract
  - `ee0d251efb4aabb54264c2e38c18308d017261a2` test(openvpn): align launcher status contracts

## Active task

### RC launch status / IPv6 wait-status normalization

- Confirmed and fixed several real places where an `eval()` positive child wait status could be confused with errno:
  - MTD Optware revocation hooks now have a deadline using the existing `STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS` budget. RUNNING/UNKNOWN result states expire and enter the existing private-process-group cleanup/reaper path; invalid clock/deadline fails closed. GNU89 policy coverage and caller integration assertions were added.
  - Telnetd, watchdog, OpenVPN, HTTPD, 802.1X and RPL2TP launcher errno contracts and stale CI source checkers were reconciled. RPL2TP's daemon and session launch paths clear errno and use `rc_service_eval_failure_errno()`; its rollback preserves the normalized primary errno.
  - The Process lifecycle LLTD and RStats checker contracts were aligned to `rc_service_eval_failure_errno()` after the production launchers were normalized.
- WAN6 source inspection identified the same status-domain defect in SIT/native IPv6 command paths. Current source checkpoint detection:
  - SIT eval-specific macro and 8 call sites: not confirmed.
  - Native eval-specific macro and 3 route-add call sites: not confirmed.
  - DHCPv6 client launcher uses eval-specific errno normalization: not confirmed.
  - Native-route runtime errno helper regression: not confirmed.
- Related verified source/checker commits found in the recent history:
  - `77617796be379c85fb62dd593759225ce5d75f69` fix(storage): bound MTD Optware firewall revoke hooks
  - `ff53aacba9384279ea6a682ad82d72f943c37221` test(rc): align RStats launcher errno contract
  - `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c` fix(vpn): normalize RPL2TP eval errno

## Verification boundary

Exact-head Actions runs observed on parent SHA `453704673561110eaab2c8a3fc5110b8c990299f`:
- #52664514073 Samba share configuration stability regression: IN_PROGRESS (`453704673561`)
- #52664513913 shared POSIX file-lock regression: IN_PROGRESS (`453704673561`)
- #52664514078 Transmission executable identity lifecycle regression: IN_PROGRESS (`453704673561`)
- #52664513727 XY-C1 Firmware Validation: IN_PROGRESS (`453704673561`)
- #52664513731 libdisk share-list output safety: IN_PROGRESS (`453704673561`)
- #52664513830 HTTPD Authentication and Security Regression: IN_PROGRESS (`453704673561`)
- #52664513982 vsftpd configuration publication stability regression: IN_PROGRESS (`453704673561`)
- #52664513762 NVRAM transaction boundary audit: IN_PROGRESS (`453704673561`)
- #52664513852 Process inventory and lifecycle fail-closed regression: QUEUED (`453704673561`)
- #52664513721 Storage application checked enable snapshot regression: IN_PROGRESS (`453704673561`)
- #52664513851 MiniDLNA configuration snapshot and INI safety regression: IN_PROGRESS (`453704673561`)
- #52664513797 USB storage hotplug stability regression: IN_PROGRESS (`453704673561`)
- #52664513753 USB modem WDM/NDIS physical identity stability: IN_PROGRESS (`453704673561`)
- #52664513703 Storage daemon start/stop errno regression: IN_PROGRESS (`453704673561`)
- #52664514092 Aria2 executable identity lifecycle regression: QUEUED (`453704673561`)
- #52664513818 Process lifecycle inventory - 453704673561110eaab2c8a3fc5110b8c990299f: QUEUED (`453704673561`)
- #52664513736 IPv6 service-type checked-read regression: QUEUED (`453704673561`)
- #52664513662 Wireless DBDC production cross-build: QUEUED (`453704673561`)
- #52664513722 AP/router mode checked-consumer regression: IN_PROGRESS (`453704673561`)
- #52664513684 Firefly configuration credential and INI safety regression: IN_PROGRESS (`453704673561`)
- #52664513870 NFS daemon start and reload lifecycle regression: IN_PROGRESS (`453704673561`)
- #52664513782 Firewall Startup Stability Regression: IN_PROGRESS (`453704673561`)

- Results above are the Actions state returned at checkpoint time; IN_PROGRESS and absent runs are not PASS. Re-query the exact SHA before changing any status.
- Earlier directly observed passes include Storage daemon start/stop errno regression #52659549529, Process lifecycle inventory #52659549433, watchdog signal lifecycle #52659768197, VPN server lifecycle #52659898882, OpenVPN credential staging #52659898929, HTTPD daemon lifecycle #52659978459, HTTPD security #52659978289, wireless 802.1X lifecycle #52660781888, WAN route operation #52661804127, and HTTPD Authentication #52661804095. These older passes apply only to their recorded commit SHAs and are not proof of the current head.
- The Process run #52661677188 exposed stale LLTD and RStats checker expectations in sequence; the LLTD correction landed in #025906f and the RStats correction is represented in the current branch history if present above. Inspect the current exact-head Process run through step 132.
- WAN6 native route rollback workflow must complete its targeted SIT/native regression checks on the current exact SHA. A source commit without its corresponding Actions PASS is not verified.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED. Do not claim XY-C1 firmware L3 unless the exact-head Build XY-C1, TRX validation and artifact upload succeed.

## Exact first action for the next GPT

1. Read this handoff, then confirm live `main` and frozen backup once. Do not repeat the completed startup audit.
2. Inspect Actions runs for the current code SHA `453704673561110eaab2c8a3fc5110b8c990299f`; distinguish PASS, FAIL and PENDING. Prioritize Process lifecycle step 132 and the WAN6 native-route rollback workflow.
3. Complete the WAN6 eval-status separation: add eval-specific checks for SIT/native startup, normalize rollback callback statuses at errno-style API boundaries, and add regression coverage before committing.
4. If any checker fails, inspect its job log, repair the actual caller/source/test contract, run the targeted regression, create one atomic commit, and inspect Actions for that exact SHA. PENDING workflows do not block independent work.
5. Do not claim a firmware artifact or hardware result without observing the Build, TRX, artifact and physical-router evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect live `main` and the frozen backup, compare the source baseline with this file, and recheck relevant exact-head Actions. Update this file only when a next-session-critical fact or first action is stale. Keep the root development log current without exceeding its validation limits.

## Mandatory execution rules

- Recover once per handoff, then implement; do not loop on completed audits or use documentation as a substitute for source fixes.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection.
- Never force-push, alter the frozen backup, create per-file intermediate commits, or report unobserved test/CI/build/hardware outcomes.
- Keep this handoff complete and update it before the next session ends.
