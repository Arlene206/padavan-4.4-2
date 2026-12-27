# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the resulting source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live parent `main` SHA for THIS checker/doc slice: `285bc34915b44bbc581ffe675f0e968f2dee8707`.
- Active production/source baseline: `321d411cdc1621681fda58071423a78c142bed3c`; the intervening `285bc34915b44bbc581ffe675f0e968f2dee8707` commit aligned MiniUPnP and firewall source-checkers without changing production C.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged.
- No complete local checkout is available. Do not claim local host tests, ASan, MIPS/uClibc build, TRX, firmware or hardware validation.

## Active task and implementation state

Close the exact-head validation of the boot firewall/WAN listener containment barrier. The implementation is already present on main and the related policy tests exist:

- `trunk/user/rc/src/services.c`: `services_prepare_boot_listener_policy()` independently attempts protected wildcard, remote VPN/WireGuard, and UPnP stop groups. The remote stop registry contains `stop_vpn_server` and conditionally `stop_wireguard`; UPnP uses `stop_upnp` under its lifecycle lock. Each group records its own result and saved errno.
- `trunk/user/rc/src/firewall_startup_policy.h` and `tests/firewall_startup_policy.c`: group execution preserves each errno, attempts later groups after an earlier failure, checks AP-mode cleanup of remote VPN and UPnP, and skips all groups only when all are authorized.
- `trunk/user/rc/src/rc.c`: `init_router()` invokes the containment barrier and returns `INIT_ROUTER_RESULT_FATAL` on an unconfirmed stop before calling `start_services_once()`.
- `start_services_once()` is intentionally responsible for startup, not the pre-service VPN stop. The old VPN checker assertion that expected `vpn_stop_status` inside that function was stale and is replaced in THIS commit by checks for the remote stop registry, saved errno, AP-mode tests, and PID 1's abort-before-start ordering.
- Other stale UPnP/firewall assertions on parent `321d411` were repaired in commit `285bc34915b44bbc581ffe675f0e968f2dee8707`. Its exact-head Firewall Startup Stability #52145793747, MiniUPnP daemon lifecycle signal #52145793741, and MiniUPnP atomic configuration #52145793782 all completed SUCCESS.
- On parent `285bc349...`, Process inventory #52145793773 and XY-C1 Firmware Validation #52145793762 were IN_PROGRESS at the last exact-head check. Treat them as pending until queried again.
- Earlier VPN server lifecycle run #52145433223 on `321d411...` failed only because `scripts/check_vpn_server_lifecycle.py` expected the removed in-function VPN stop code. THIS commit repairs that checker; the VPN workflow result for THIS commit remains to be checked.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and query push Actions for THIS commit's exact SHA. Check VPN server lifecycle first, then Process inventory and AI handoff documentation; inspect the failed job logs for any genuine remaining contract mismatch. Do not count the parent `321d411` failure as the result of the corrected checker.
2. Reconcile any pending Process inventory / XY-C1 runs on `285bc34915b44bbc581ffe675f0e968f2dee8707`; do not poll repeatedly or wait idly.
3. Once the containment checks pass on the exact landed SHA, close this active barrier task and select the next high-priority stability defect from the whole-repository roadmap rather than re-auditing firewall/UPnP work.
4. Continue source/test → one atomic commit → exact-SHA push Actions. Create complete Git trees and use non-forced expected-SHA updates only.

## Verification boundary

- THIS commit changes a Python source checker plus this handoff and `dev_log.md`; no production C change.
- Existing firewall policy regressions passed through Firewall Startup Stability #52145793747 on parent `285bc349...`; no local execution is claimed.
- Exact-head VPN and AI handoff documentation Actions for THIS commit are pending until queried.
- Production firmware L3 is NOT VERIFIED; physical-router L4 is NOT VERIFIED.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
