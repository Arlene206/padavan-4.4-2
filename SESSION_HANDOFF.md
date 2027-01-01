# Cross-session execution mandate

## Current repository state

- Live `main` before this checkpoint: `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`.
- Current product-source/test baseline: `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`. This checkpoint changes the process-lifecycle workflow contract and canonical records only; firmware source is unchanged.
- GPIO startup source/test sequence: `a23897ed73cf9e9e9c6a7d379d1e8e3693be36bd` (serialize singleton ownership), `447ea6039068a06772d5cc785b1ba5e5c6a17de6` and `ee67d706519977514f9ea1e3cf69e72068bce24f` (bounded transient identity retries), `b6a0e40a68181957dda067e1f2968d66fc456ff4` (reject invalid inventory state), `661ed532ecb0c908d84396a1cc0113e499320908` (gate readiness on subscriber setup), and `80a5a07b9b1e01ea58bdaed528941ed7222e7d80` (initialize event state before readiness publication). Checker/test follow-ups: `8d1db54cae9b90d7700a269f94fffe828c0ff687`, `8ecd0a673d973f5c603b3493c502e6cbe13a143f`, `2c484634d966d0d18b1315f2f751b0d67de6c90c`, and `606d887fac188c9fca006aa713d4d6548b4da2ce`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged, immutable and read-only.
- Six historical `work/*` refs remain untouched. Three compare fully behind main with no unique commits (`firefly-os-init-contract`, `firefly-os-init-publish`, `pptpd-checker-fix`). Three contain unique historical deltas requiring focused semantic review (`firefly-os-init-pidfile`: one commit; `pptpd-pidfile-hardening`: 26 commits; `xupnpd-rollback-grace`: two commits). Do not develop on these refs or delete them.
- Legacy PR #1 is closed/unmerged with 17 unique commits in AliDDNS files. The live roadmap still records OpenSSL `-hmac` argv exposure and CA-bootstrap validation as open; inspect the unmerged HMAC/CA changes against current main before deciding what can safely be ported directly to main.
- No local full checkout/toolchain or physical router is available. Do not claim local full-firmware or hardware validation.

## Completed source slice

### GPIO button daemon startup ownership and readiness

- `start_gpio_btn()` treats procfs inventory as a snapshot, not a mutex: detached daemon startup uses a private singleton lock and fails closed on invalid inventory states.
- Only UNKNOWN/EAGAIN identity races are retried; `gpio_btn_start_preflight_scan_status()` enforces the four-attempt bound and ETIMEDOUT result. Other scan errors fail closed.
- The daemon publishes the readiness lock only after successful netlink subscriber setup and after `btn_ev` initialization, so PID 1 cannot report readiness before the event loop is prepared.
- GPIO button startup/timing regression `#53214616744` PASS on exact `head_sha=80a5a07b9b1e01ea58bdaed528941ed7222e7d80`.

## Verification boundary

### Exact-head Actions on product/test SHA `80a5a07b9b1e01ea58bdaed528941ed7222e7d80`

- GPIO button startup and press timing `#53214616744`: PASS; all policy/runtime/source-contract steps completed.
- AP/router mode `#53214616818`, HTTPD Authentication/Security `#53214616710`, Process lifecycle inventory audit `#53214616677`, SkipDBv2 `#53214616733`, and NVRAM transaction audit `#53214616763`: PASS.
- Process inventory/lifecycle regression `#53214616637`: FAIL in job `164791074444`, step “Verify GPIO daemon retries transient procfs identity races”. All preceding steps passed. The inline check searched for the retry predicate, retry budget and timeout assignment inside `start_gpio_btn()`, but the implementation correctly places them in `gpio_btn_start_scan_retryable_unknown()` and `gpio_btn_start_preflight_scan_status()` in `gpio_btn_daemon_policy.h`. This is a stale workflow assertion, not a demonstrated C regression. This checkpoint moves the contract to the actual helpers and adds that header to both push and pull_request filters; verify its new exact-head run.
- XY-C1 Firmware Validation `#53214616689` and Wireless DBDC production cross-build `#53214616669`: IN_PROGRESS on the exact product/test SHA above at last check. L3 is NOT VERIFIED until XY-C1 Build/TRX/artifact and both DBDC target validations complete on the same source SHA.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Continue RC/service stop and rollback lifecycle review

- Prior review covered `init_main_loop()`, `init_router()`, `start_services_once()`, `stop_services_internal()`, `stop_services()`, `stop_services_without_usb_printer()`, `stop_services_lan_wan()`, `stop_misc()`, `RECORD_SERVICE_STOP`, and shutdown/firmware-update callers. No reproducible ignored-result defect was demonstrated.
- Next target: trace `stop_misc()` partial-stop semantics into `firmware_update_restore_misc_services()`. Confirm rollback restores every service whose stop may have taken effect, preserves the primary preparation error, and remains idempotent when stop completion is uncertain. Do not repeat completed startup/stop-result audits.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref; do not assume this checkpoint parent remains live.
2. Inspect the exact-head Process lifecycle push run for this workflow-contract correction. Diagnose the first causal failure if it is red; if pending, continue independent work.
3. Recheck XY-C1 `#53214616689` and Wireless DBDC `#53214616669` against `head_sha=80a5a07b9b1e01ea58bdaed528941ed7222e7d80`. Verify Build/TRX/artifact and DBDC target checks before any L3 claim.
4. Continue from `stop_misc()` into `firmware_update_restore_misc_services()`; do not repeat WAN DHCP renewal, firewall grant, PID-file authority or GPIO startup work.
5. Inspect PR #1's AliDDNS/HMAC/CA deltas and port only independently valid missing behavior directly to current `main` with tests.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
