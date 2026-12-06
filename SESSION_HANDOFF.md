# SESSION HANDOFF

## Current checkpoint

- Repository: `Arlene206/padavan-4.4-2`.
- Main parent at start of this slice: `6b911ece7090b995694d1e907c9f2f684e4791f3`. This commit is the next atomic main commit after that parent; on takeover, fetch live `main` first and use its exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never update it.
- Startup protocol and backup state have already been restored in this conversation. Do not repeat the full repository audit.

## Active changes

1. `310f17c05aca4d34839b247192742e2b98e44bd2` added a final FTP process-presence sample in `stop_stor_apps()` immediately before aggregate `restart_firewall()`. RUNNING/UNKNOWN/invalid FTP state blocks the broad firewall/UPnP refresh and fails storage stop so eject callers abort and roll back. The helper preserves the procfs errno; the first stop/firewall errno is retained. GNU89 FTP policy test and `vsftpd-stability.yml` source contract were updated.
2. This checker synchronization fixes two stale assertions discovered on that commit:
   - `scripts/check_modem_wan_start_status.py` expected the old one-argument `ftp_stop_firewall_state_status(final_presence)` and a duplicated UNKNOWN errno branch. Production now correctly calls `ftp_stop_firewall_state_status(final_presence, probe_errno)`.
   - `scripts/check_ipv6_service_type_status.py` expected raw `unlink(tmp_ovpn_conf)`, but OpenVPN export already uses `config_file_unlink_staged(tmp_ovpn_conf)` and includes `config_file_sync.h`.
   The repairs assert the current safe APIs and preserve the ordering contract; no production code is changed by this checker-only slice.

## CI facts to retain

- On exact `310f17c0`: `vsftpd-config` #47683067494 PASS. Firewall Startup #47683067477 and XY-C1 #47683067498 failed only at the stale FTP checker assertion in `check_modem_wan_start_status.py:1530`, after earlier host C regressions passed. IPv6 #47683067698 failed only at the stale raw-unlink matcher in `check_ipv6_service_type_status.py:419`, after its three GNU89 policy tests passed.
- On exact parent `65f8090d61f161af2b191245967a343fe9c01995`, QMI WDM/NDIS #47682585610 and storage hotplug #47682585574 both PASS. These fix an earlier stale raw `unlink(QMI_CLIENT_ID)` checker mismatch by requiring `config_file_unlink_staged(QMI_CLIENT_ID)`.
- Exact parent `6b911ece7090b995694d1e907c9f2f684e4791f3` also had an independent USB modem WDM/NDIS failure (#47683158458) not yet diagnosed; IPv6 #47683158718 and Firewall Startup #47683158622 were the same known stale checker failures. XY-C1 #47683158684, storage #47683158423, NVRAM #47683158729 and process inventory #47683158444 were in progress at last poll. Process lifecycle inventory #47683158701 passed on this parent.
- The root `dev_log.md` contained 23 dated entries at parent `6b911ece`; this log entry makes 24. It remains below the 120-entry rotation threshold.
- Earlier VPN source: exact XY-C1 Build/TRX/artifact #47680717408 passed for production source SHA `1866cc21304dbbae8bb2aab253be1fd56db5efc3` (L3 only for that SHA). VPN/OpenVPN host tests #47681188695/#47681188637 passed on test/checker descendant `319feca083e7959c87bea8420ef8afbbb34b18fb`. Do not infer L3 for later source commits.
- Legacy PR #1 is closed/unmerged; its CA bootstrap/HMAC helper/test changes have evolved counterparts on main. No unique patch remains to port.

## Exact next actions

1. Fetch live `main` and inspect push-triggered Actions for this checker-sync commit by exact SHA. Confirm IPv6, Firewall Startup, XY-C1, and any run triggered by the changed checker files.
2. Diagnose the independent USB modem WDM/NDIS failure #47683158458 from its first failing job step and source log; preserve the QMI bounded-unlink implementation.
3. Re-check the new exact-SHA storage/FTP/Process/NVRAM/XY-C1 runs. PENDING means continue independent work; never wait idle.
4. Choose the next distinct caller-backed P1/P2 defect in `REFACTOR_ROADMAP.md`; do not repeat the FTP final-ABSENT gate, QMI raw-unlink checker fix, VPN EINTR cleanup or completed `/home/admin` cleanup.
5. If a failure is only a stale checker, update the checker to reflect the current production API rather than weakening source behavior.

## Development constraints

- Follow `AI_DEVELOPMENT_PROTOCOL.md` and the existing startup/handoff convention. Recover the repository once per session.
- Main-only development. For each logical change: complete all blobs, create one complete Git tree and one commit, then update `main` with `force:false` and `expected_sha` equal to the observed parent. Verify the resulting ref and exact-SHA Actions.
- Never force-push, create a development branch/PR, or modify the frozen backup.
- Preserve GNU89, uClibc, legacy board configuration and architecture compatibility. Add regression coverage with every production defect.
- Distinguish host/Actions L2, exact-source firmware build/artifact L3, and physical router L4. Router L4 has NOT been verified for the current work.
- Update this file and `dev_log.md` in each substantial checkpoint. Keep the handoff concise and factual.
