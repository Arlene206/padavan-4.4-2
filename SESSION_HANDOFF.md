# Cross-session execution mandate

## Current repository state

- Live `main` before this documentation correction: `3186a4c522484db1aa5f300192a5d6ed46b3b297`.
- Current firmware production-source/test SHA: `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`. Commit `3186a4c` changes only the process-lifecycle workflow assertion and canonical records; no firmware source was changed.
- GPIO source sequence: `a23897ed73cf9e9e9c6a7d379d1e8e3693be36bd`, `447ea6039068a06772d5cc785b1ba5e5c6a17de6`, `ee67d706519977514f9ea1e3cf69e72068bce24f`, `b6a0e40a68181957dda067e1f2968d66fc456ff4`, `661ed532ecb0c908d84396a1cc0113e499320908`, and `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`; workflow/checker follow-ups include `8d1db54cae9b90d7700a269f94fffe828c0ff687`, `8ecd0a673d973f5c603b3493c502e6cbe13a143f`, `2c484634d966d0d18b1315f2f751b0d67de6c90c`, `606d887fac188c9fca006aa713d4d6548b4da2ce`, and `3186a4c522484db1aa5f300192a5d6ed46b3b297`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. All historical `work/*` refs remain untouched.
- Historical PR #1 is closed/unmerged. Its older AliDDNS HMAC/CA changes are superseded by current main's EVP_MAC HMAC helper, stdin-only secret transport, CA bundle validation/rollback, tests and CI; no PR branch port is needed.
- No local full firmware checkout/toolchain or physical router is available. Remote exact-SHA builds establish L3 only; physical-router L4 remains unverified.

## Completed source slice

### GPIO button daemon startup ownership and readiness

- Detached startup uses a private singleton lock, treats procfs inventory as a snapshot, fails closed on invalid inventory and retries only UNKNOWN/EAGAIN identity races within the four-attempt bound.
- Readiness is published only after successful netlink subscriber setup and `btn_ev` initialization.
- GPIO startup/timing regression `#53214616744` PASS on production SHA `80a5a07`; the duplicated umbrella assertion was corrected in `3186a4c` to check the actual policy helpers in `gpio_btn_daemon_policy.h`.

### Stop-group and firmware-update restoration review

- Traced `stop_misc()`, `RECORD_SERVICE_STOP`, `kill_services()` and `firmware_update_restore_misc_services()`. Independent stop attempts preserve the first error; restore starts are identity-checked/idempotent and retain the primary firmware-preparation errno. No new reproducible source defect was found, so no C change was made.
- The firmware-update source contract verifies DNSMasq refresh after VLMCSD teardown and on abort restoration. The Process lifecycle umbrella also runs firmware-update snapshot/rollback, notification propagation and VLMCSD startup-grace checks.

## Verification boundary

### Exact-head Actions

- Product-source SHA `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`: GPIO `#53214616744`, AP/router `#53214616818`, HTTPD `#53214616710`, Process inventory audit `#53214616677`, SkipDBv2 `#53214616733`, NVRAM audit `#53214616763`, XY-C1 `#53214616689`, and Wireless DBDC `#53214616669` all PASS.
- XY-C1 `#53214616689`: Build XY-C1, TRX verification and artifact upload all PASS; artifact `XY-C1-firmware-80a5a07b9b1e01ea58bdaed528941ed7222e7d80`, 13,100,801 bytes.
- Wireless DBDC `#53214616669`: JCG-Q10Pro and JCG-836PRO cross-build, TRX verification and uploads PASS; artifacts 18,556,457 and 21,688,891 bytes respectively.
- Process inventory/lifecycle umbrella `#53214616637` failed on the old SHA because its GPIO assertion looked for retry code in the caller instead of the policy header. The corrected workflow in `3186a4c` passed as `#53215476261` on exact head `3186a4c522484db1aa5f300192a5d6ed46b3b297`; all jobs and steps completed successfully.
- On `3186a4c`, HTTPD `#53215476588`, MiniUPnP UDP/M-SEARCH/select/NFQUEUE/input regressions `#53215476284`, `#53215476218`, `#53215476216`, `#53215476266`, `#53215476273`, workflow file-size guard `#53215476334`, and 802.1x event-loop/RADIUS `#53215476235` PASS.
- AI handoff validator `#53215476227` failed only because this handoff omitted the exact required phrase `Before context exhaustion`. This checkpoint adds the missing rule and updates the stale GPIO/firmware evidence; the new exact-head validator run is pending.
- L3 is verified for production source `80a5a07` only. Physical-router L4 is NOT VERIFIED.

## Active task

### Continue DNSMasq/WINS/VLMCSD service-state consistency review

- Firmware-update VLMCSD DNSMasq refresh and abort-restore ordering are now covered by `scripts/check_firmware_update_notification.py`; the exact Process umbrella `#53215476261` passed its source-contract and lifecycle regression steps.
- Next inspect runtime WINS/NMBD and VLMCSD transitions for a remaining stale DHCP option 44 or `_VLMCS._tcp` publication window, including failed start/stop and refresh error propagation. Continue only on a distinct reproducible gap; do not repeat the completed GPIO, WAN DHCP-overlap, PID-file authority or `stop_misc()` audits.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref; confirm their heads before making any change.
2. Inspect the exact-head AI handoff validator run triggered by this checkpoint. If it fails, fix the first causal checker requirement; if pending, continue the independent WINS/VLMCSD review.
3. Continue from `start_wins()` / `stop_wins()` and `start_vlmcsd()` / `stop_vlmcsd()` into their DNSMasq refresh callers. Verify only live process inventory can authorize local DHCP option 44 or `_VLMCS._tcp`; preserve external WINS values and primary stop/start errno.
4. For any confirmed defect, add a focused GNU89 regression and source-order contract, then run exact-SHA Actions and the XY-C1/DBDC build gates when firmware production inputs change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
