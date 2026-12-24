# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — RWFS Optware result-FD close-once cleanup

- Source checkpoint before this handoff commit: `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Defect: `stop_rwfs_optware()` previously cleared `rwfs_optware_result_fd` only when `close()` returned success. On Linux, `close()` releases the descriptor even when it reports `EINTR`; retaining the old integer can let a later cleanup close a different descriptor after that number is reused.
- Fix: `storage_optware_close_fd_once()` invalidates descriptor ownership before its sole close attempt and returns a stable errno value. Both Optware stop cleanup and asynchronous result consumption now use the helper. The result-reader logs close errors without retrying the released descriptor.
- Regression: `test_close_fd_is_invalidated_before_single_close_attempt` injects `EINTR`, asserts the owned descriptor is already `-1` inside the close callback, and asserts a second cleanup is a no-op. Static source contract checks both production call sites.
- The callback adapter is declared before the result-reader's first use to keep strict GNU89 builds free of implicit declarations.
- Logical commits in the active chain (newest first):
- `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87` — fix(storage): declare result close adapter before first use
- `c4b899fd406b8b39d96308c77d37b1013c877ac8` — fix(storage): scope close status to Optware result reader
- `0c00f8073b518277108cbcb3e2899901599e991d` — fix(storage): close Optware result channel exactly once
- `639ee09660c8e748fb2668cfd749790e2566b778` — fix(storage): invalidate Optware result fd before close
- `c37c80c2cbda0c2e86d2873e39b64325dc1946a5` — fix(samba): avoid child-wait source guard comment match
- `7fb5d59abb0d5e40bb02e2c99b07e92a82193208` — fix(samba): protect smbpasswd child from PID1 reaper race
- `a80c24bbdfd37bade0e776a0e53244daf2837929` — test(shadowsocks): publish ChinaDNS readiness after full fixture
- `4150bbbbcf3250f65783919c70bf09ac389f6d49` — test(shadowsocks): preserve ChinaDNS startup assertion
- No firmware image, router execution, or physical hardware test is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Source checkpoint at handoff preparation: `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- All source/test/checker multi-file changes use a complete Git tree and one commit, then non-force `update_ref` with `expected_sha`.

## Active task

The Optware result-FD close-once slice is committed. Validate the exact source SHA `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87` in Actions before declaring it complete. Do not repeat earlier lifecycle audits.

After this close-once slice passes, select a distinct, evidence-backed resource/process-lifetime defect. Previously completed work remains closed unless new exact-SHA evidence shows regression: RWFS Optware zombie-group teardown and PID publication; Samba smbpasswd/PID1 SIGCHLD ownership; ebtablesd child startup; USB printer child startup; PPPD sidecar-lock serialization; rp-l2tp exact-child reap; LPRng/vsftpd/SkipDBv2/XUPnPD process lifecycle fixes; Shadowsocks PID-unique ChinaDNS fixtures.

## Verification boundary

- Exact source SHA: `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87`.
- Crond daemon lifecycle stability regression: completed/success
- Router mode NVRAM update failure regression: completed/success
- watchdog signal lifecycle stability regression: completed/success
- Process inventory and lifecycle fail-closed regression: in_progress
- XY-C1 Firmware Validation: in_progress
- Process lifecycle inventory - b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87: completed/success
- MAC address conversion sentinel regression: completed/success
- WAN DHCP callback state stability regression: completed/success
- WAN route operation status regression: completed/success
- Service lifecycle ESRCH race regression: completed/success
- PID 1 mdev hotplug configuration security regression: completed/success
- AP/router mode checked-consumer regression: completed/success
- Firewall Startup Stability Regression: completed/success
- USB storage hotplug stability regression: in_progress
- HTTPD Authentication and Security Regression: completed/success
- NVRAM transaction boundary audit: in_progress
- EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy: completed/success
- DNSMasq lifecycle stability regression: completed/success
- USB modem WDM/NDIS physical identity stability: completed/success
- Samba child-wait race was addressed in `7fb5d59abb0d5e40bb02e2c99b07e92a82193208`; the follow-up source-comment correction `c37c80c2cbda0c2e86d2873e39b64325dc1946a5` had its Samba workflow reported PASS.
- RWFS Optware zombie-group/PID-publication validation reached PASS on exact SHA `8636b9771234d9cf09222a291f3449c585b6d9d7` (USB storage stability run `51597879547`).
- Shadowsocks ChinaDNS fixture readiness-order change is in `a80c24bbdfd37bade0e776a0e53244daf2837929`; inspect exact-head workflow history before claiming PASS.
- Regression sources and static checks are committed; do not report the new close-once C test as passed until an exact-SHA workflow completes successfully.

## Exact first action for the next GPT

Fetch live `main` and the frozen backup once. Check the exact-head Actions run for source checkpoint `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87`, especially the USB storage hotplug stability regression. If PASS, close this slice and move to a new proven issue; if FAIL, inspect the first failing step/log and fix only that defect; if PENDING or not dispatched, proceed with an independent task without waiting. Do not re-audit completed slices or modify the backup.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
