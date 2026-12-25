# SESSION HANDOFF — 2026-12-25 (unknown router mode listener gate)

## Cross-session execution mandate
Continue on `main`; do not repeat startup recovery or broad audits already completed. For each logical source/test task: create all blobs, one complete Git tree, one commit, then update `main` with `force=false` and `expected_sha`. Inspect Actions on the exact source SHA. PASS → continue; FAIL → inspect logs and repair; PENDING → work on an independent task. No force push and no half-finished commits.

## Repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Latest source commit: `7669389c446c5f042cd79b04ef2e482de4d97599` — `fix(rc): fail closed on unknown router mode`.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Startup/bootstrap recovery and branch audit were done earlier in this session. Do not rerun them.

## Completed source slices
### Modem argument validation
- Six RAS dial-number consumers validate 1–32 ASCII digits, `*`, `#` before ATD/ATDT.
- Generic, TD-SCDMA and T0 require 1–32 ASCII letters/digits/dot/hyphen for APN; Sierra and NCM preserve their optional-empty legacy behavior while validating non-empty APNs with the same allowlist and 32-byte bound.
- Exact COMGT workflow `51792431888` on source `554cd9389f2a2819a7710c84e4d5f623c5983180`: PASS. Its final pseudo-modem command printed `COMGT dial-number and APN source contracts plus pseudo-modem consumer regressions: PASS`, including empty Sierra/NCM and invalid/boundary cases.

### Unknown AP/router mode no longer opens wildcard listeners
- `init_router()` deliberately falls back to AP-safe bridge setup after `get_ap_mode_status()` fails, and skips the router WAN/firewall path. Before this fix, the same fallback `is_ap_mode=1` flowed to `firewall_startup_policy_protected_listeners_boot_allowed()`, whose AP exception opened HTTPD, telnetd, SSHD and optional wildcard listeners even though the operating mode and router INPUT firewall were unverified.
- Added `firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_read_status, is_ap_mode, firewall_startup_status)`. A failed mode read always denies those listeners; a confirmed AP remains allowed without a router firewall; a confirmed router still requires successful firewall setup.
- `rc.c` now passes the original `ap_mode_status` to the checked policy. GNU89 ASan/UBSan policy tests cover confirmed router/AP, firewall failures, and unknown-mode AP-safe fallback. The Firewall Startup workflow's embedded source contract now requires that checked call and fail-closed branch.

## Exact-SHA CI checkpoint for `7669389c446c5f042cd79b04ef2e482de4d97599`
- `AP/router mode checked-consumer regression` `51793282615`: PASS.
- `Process lifecycle inventory` `51793282672`: PASS.
- `Router mode NVRAM update failure regression` `51793282556`: PASS.
- `Workflow File Size Guard` `51793282686`: PASS.
- `Firewall Startup Stability Regression` `51793282680`: IN_PROGRESS at checkpoint. Job `160119374061`; the general IPTV regression was running, firewall startup C regression and inbound-listener source contract were still pending. Check exact run; failure logs must be inspected.
- `XY-C1 Firmware Validation` `51793282701`: IN_PROGRESS at checkout; Build, TRX verification and artifact upload pending. L3 not yet verified.
- `AI handoff documentation contract` `51793282726`: IN_PROGRESS at checkout. Check after this handoff update.
- Many other path-filtered workflows were queued/in progress; inspect any relevant failures on this exact SHA before claiming broad PASS.

## Prior exact-head results still relevant
- Source SHA `554cd9389f2a2819a7710c84e4d5f623c5983180`: COMGT `51792431888`, AI docs `51792431924`, process inventory `51792431967`, 802.1x `51792431934`, MiniUPnP NFQUEUE `51792431941` and MiniUPnP UDP/header/parser/network/select checks `51792431897`, `51792431898`, `51792431909`, `51792431883`, `51792431914` all PASS. Its XY-C1 run `51792431907` was still at Build at last poll; no L3 claim.

## Exact first actions for next GPT
1. Poll Firewall Startup run `51793282680` for exact source SHA `7669389c446c5f042cd79b04ef2e482de4d97599`; confirm both the ASan/UBSan policy binary and the embedded inbound-listener source contract PASS. If FAIL, fetch job logs, fix the actual cause, add/adjust regression, commit atomically and check new-SHA Actions.
2. Poll same-SHA XY-C1 `51793282701` through Build, TRX validation and artifact upload; L3 requires all three PASS on this same production SHA. Poll AI docs `51793282726` and inspect any other relevant failures.
3. Continue with a distinct caller-backed P1 in RC/PID 1 startup propagation, service lifecycle/rollback, or network/router-state consistency. Previously reviewed PID1 result aggregation, notify result merging, process inventory completeness, and wireless restart paths had no new reproducible defect; do not repeat those audits without new evidence.
4. No physical-router/hardware L4 test has been performed. Do not claim L4.

