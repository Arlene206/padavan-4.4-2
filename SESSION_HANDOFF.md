# Current continuation checkpoint — 2026-11-29

This checkpoint supersedes older active-task and validation statements below. Continue directly from live `main`; one-time bootstrap recovery and branch inspection are already complete.

## Live Git state

- Repository: `Arlene206/padavan-4.4-2`, active branch `main`.
- Parent main SHA for this checker/handoff correction: `80249bd189bcc1889575eaa54f4a2f03bb79b73b`; resulting commit is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged.
- One complete Git tree/commit; update main with `force:false`, `expected_sha`. Never rewrite history.

## Current source slice: SmartDNS daemon argv

- Production fix: `f5a1a24c91ce636e93a547880c2c13abe054d375`. The optional coredump flag now enters daemon argv as a discrete `-S` token; disabled/empty selector adds no token; malformed selector fails closed. Normal startup, fallback and previous-instance restoration share the same launch helper.
- Exact-argv regression passed in DNSMasq workflow #46312438186 (disabled, enabled, empty and invalid selectors). Other SmartDNS shell regressions also passed in that run.
- Checker delimiter correction: `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e`; Process inventory/lifecycle #46312630950 PASS on that exact SHA.
- Rollback-count contract correction: `80249bd189bcc1889575eaa54f4a2f03bb79b73b`; MiniUPnP #46312909542 PASS and AI handoff #46312909593 PASS on that exact SHA. DNSMasq #46312909512 passed the argv, NVRAM, rollback-count and preceding DNSMasq checks but failed at one remaining stale restore assertion: it still expected the old direct `"$smartdns_Bin" ... "${args:-}"` invocation. Production restore now correctly delegates to `smartdns_launch_process()`, and the new assertion pins that helper plus launch-failure status propagation. THIS COMMIT updates the stale source contract.
- Exact DNSMasq rerun is pending. XY-C1 run #46312438205 is tied to production SHA `f5a1a24c`; Build was still running at last inspection and TRX/artifact upload had not completed. Do not claim L3 until Build, TRX verification and artifact upload pass on that same production source SHA. No hardware/L4 result.

## Previous completed slices — preserve, do not re-audit

- TRGMII explicit retry ceiling: source SHA `5831010b551db91095dcfeace685385eaba08a26`; RAETH regression #46310931104 PASS. RXC values already advance by fixed steps (4 MT7623, 8 MT7530) toward `0x68`; this is defense-in-depth, not a fix for a demonstrated infinite loop.
- U2EC scheduler FIFO notification: production `b8b4447eae27cc04c82f1cff434b690a7103fb0c`; checker fix `c450b1ce03a42568af1bd54e84163a2d4148892a`; exact U2EC #46309875512 PASS.
- iNIC startup sequencing: production `27cf3ea6341f0891577da31a3cbaf06b63614fb7`; wireless #46305591133 and iNIC signal lifecycle #46305591314 PASS on `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- RC timezone cache refresh: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`; timezone regression #46305723861 PASS.
- U2EC FIFO path validation #46307907678 PASS; U2EC PID-file and p910nd lock/PID validations are complete.

## Exact first action for the next session

1. Fetch live `main`; inspect DNSMasq lifecycle and AI handoff Actions filtered to THIS exact SHA.
2. Inspect XY-C1 run #46312438205 for production SHA `f5a1a24c`: Build, TRX and artifact steps individually. Do not treat checker-only descendant checks as firmware L3.
3. If DNSMasq fails, inspect only its failing checker assertion and repair the corresponding contract; if pending, continue a separate source-level stability/security task.
4. Continue broad cross-module implementation; do not repeat completed iNIC, timezone, U2EC FIFO, p910nd or TRGMII reviews.

