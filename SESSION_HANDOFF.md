# Cross-session execution mandate

## Current repository state

- Live `main` before this checkpoint: `5a2fcf3fd112b4af1097bad310949099055b417e`.
- Current production/test source SHA: `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e`. Its descendants `46114cee9e88b7ed0b2f0c4e75c5c3e9b7e730df`, `696a064d4f4b7421f63af77371d4dae4c55a93b7`, and `5a2fcf3fd112b4af1097bad310949099055b417e` are checker-only changes to `scripts/check_wan_dhcp_retry_intent.py`; product source and C regression are unchanged.
- Source sequence: `810acc60a3fb81e0538530e84ba65fa76b5660fa` -> `14b0a0175b55522fa0202a86c72bc09482ca67f3` (WAN/IPTV fix) -> `9348b403adf7da7d617a9eb0b9ab420c05c33d84` (checker) -> `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e` (tri-state source/test) -> checker-only `46114cee9e88b7ed0b2f0c4e75c5c3e9b7e730df` -> `696a064d4f4b7421f63af77371d4dae4c55a93b7` -> `5a2fcf3fd112b4af1097bad310949099055b417e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged, immutable and read-only.
- Development is on `main` only. Each multi-file change uses one complete Git tree, one commit, then a non-forced expected-SHA ref update. No force-push or per-file partial commits. Continue this cross-conversation execution model.
- No local full checkout, firmware toolchain or physical router was available. Do not claim a local full build, local test run or hardware validation.

## Completed source slices

### Reconcile unchanged WAN DHCP renewals against current LAN subnet

- `14b0a0175b55522fa0202a86c72bc09482ca67f3` — `fix: recheck active WAN DHCP overlap after LAN changes`.
- WAN IPv4 and IPTV unchanged-lease renew fast paths previously skipped BOUND if lease IP/netmask did not change, even when LAN IP/netmask had since changed to overlap the active WAN address.
- Added `wan_dhcp_renew_lan_overlap_status()` in `trunk/user/rc/src/net_wan.c`: read `lan_ipaddr` and `lan_netmask` from one checked NVRAM snapshot, validate both tuples, and compare current subnets before the unchanged-lease fast path. Read/validation failure stops the renewal closed; a newly overlapping lease forces the matching BOUND reconciliation.
- BOUND overlap handling preserves a conflicting RENEW only when the previous address is proven safe. If the previous address also overlaps because LAN changed, BOUND can perform full teardown.
- `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e` adds tri-state old-address overlap: only a valid prior IP/mask proven non-overlapping is `0`; overlapping is `1`; missing/malformed metadata is UNKNOWN (`-1`) and cannot authorize retaining the active address. Added GNU89 policy coverage for UNKNOWN.
- Updated `scripts/check_wan_dhcp_retry_intent.py` to enforce coherent LAN snapshot ownership, current-LAN revalidation before fast path, and tri-state previous-address validation.

### Exact-head checker corrections

- The WAN callback workflow first exposed whitespace/comment-sensitive source-checker assertions, not failures in the C regression. The failures were inspected at their first causal step and corrected in subsequent checker-only commits: `9348b403adf7da7d617a9eb0b9ab420c05c33d84`, `46114cee9e88b7ed0b2f0c4e75c5c3e9b7e730df`, `696a064d4f4b7421f63af77371d4dae4c55a93b7`, and `5a2fcf3fd112b4af1097bad310949099055b417e`. The final exact-main workflow passes all steps.
- Earlier completed foundations retained: canonical firewall boot grants; PID-file signal-authority revalidation after ESRCH and identity loss; process replacement identity checks; PID 1 bounded child reaping. Do not reopen without new reproducible evidence.

## Verification boundary

### Exact-head Actions for current main `5a2fcf3fd112b4af1097bad310949099055b417e`

- WAN DHCP callback state stability regression `#53209400072`: PASS on exact `head_sha=5a2fcf3fd112b4af1097bad310949099055b417e`; the single job completed 40/40 steps successfully. This includes LAN DHCP deconfig, WAN DHCPv6 DNS withdrawal, WAN DHCPv4 renewal comparison, DHCP lease/route retry policy and retry-intent source checks.
- HTTPD Authentication and Security Regression `#53209400151`: PASS on the same exact `head_sha`.

### Exact production/test SHA `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e`

- XY-C1 Firmware Validation `#53209168880`: last checked IN_PROGRESS; pre-build host validation steps had passed, Build XY-C1 was running, TRX verification and artifact upload were pending.
- Wireless DBDC production cross-build `#53209168867`: last checked IN_PROGRESS.
- Both production runs attach to `b3bcc48a2e4e7bfbc5bf7d5b9d1025c318e5b63e`, which contains the production/test change. The checker-only descendants on current main do not alter that source/test tree.
- L3 is NOT YET VERIFIED for this WAN slice until XY-C1 Build, TRX verification and artifact upload all pass on the same production/test SHA. Physical-router L4 remains NOT VERIFIED. No full local firmware build was performed.

## Active task

### Continue RC/service stop and rollback lifecycle review

- Reviewed `init_main_loop()` prerequisite/optional status propagation, `init_router()` first-error aggregation, and `start_services_once()` checked startup results. No reproducible ignored-result defect was demonstrated.
- Also reviewed `stop_services_internal()`, `stop_services()`, `stop_services_without_usb_printer()`, `stop_services_lan_wan()`, `stop_misc()`, `RECORD_SERVICE_STOP` first-error/errno handling, and shutdown/firmware-update callers. Independent stop hooks continue after errors; first status/errno is retained. No concrete defect was demonstrated, so no speculative edit was made.
- Next distinct target: trace `stop_misc()` partial-stop semantics into `firmware_update_restore_misc_services()`; confirm rollback restores the services whose stop may have taken effect, preserves the primary preparation error, and remains idempotent when stop completion is uncertain. Then continue hook-by-hook lifecycle identity checks.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup ref; do not assume this documentation checkpoint remains the live head.
2. Poll XY-C1 `#53209168880` and Wireless DBDC `#53209168867`; verify each exact `head_sha`. If failed, inspect the first causal step and job log. If successful, verify XY-C1 Build, Verify TRX output and artifact upload before recording L3.
3. Continue the independent `stop_misc()` / firmware restoration review while either production run is pending. Do not repeat the WAN DHCP renewal, `start_services_once()`, firewall grant or PID-file authority slices.
4. For each logical fix: modify source, add regression, run tests, create all blobs and one complete tree, make one atomic main commit, then update `main` with `expected_sha` and `force=false`. Never create partial per-file commits or force-push.
5. Before context exhaustion, record exact main SHA, exact-head Actions, validation boundary and one concrete next task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
