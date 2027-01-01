# Cross-session execution mandate

## Current repository state

- Checker-fix base SHA: 973d64f0a9d7044a39ae84ecf6af84c85bc1a825; the successor commit is THIS COMMIT. Resolve the new exact SHA from live main.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve byte-for-byte and read-only.
- Continue only on main; no feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host CI is not target firmware or hardware validation.

## Active task

### Finish the NAT/DMZ transactional snapshot source contract

- Production fix 973d64f0a9d7044a39ae84ecf6af84c85bc1a825 captures wan_nat_x and conditional dmz_ip in one checked NVRAM transaction in start_firewall_ex_locked(). NAT-disabled/missing lazy reads, missing/oversized DMZ defaults and error propagation are preserved.
- Firewall Startup Stability run #53166976912 passed the NAT/DMZ C ASan/UBSan regression (step 12) and the new production caller source check. It failed only at step 19, a pre-existing later static check still looking for the deleted independent wan_nat_x and dmz_ip reads. This commit updates that stale check without production changes.
- The new policy helper and test compile/run against repository headers under GNU89, -Werror, ASan and UBSan on the exact production SHA above.

## Verification boundary

- NAT/DMZ regression: PASS on exact source SHA 973d64f0a9d7044a39ae84ecf6af84c85bc1a825.
- Full Firewall Startup Stability: FAIL on exact SHA 973d64f0a9d7044a39ae84ecf6af84c85bc1a825 only at stale final step 19. Steps 1–18 passed, including NAT loopback, LAN IPv4 and NAT/DMZ snapshot tests. Steps 20+ skipped after the failure and need the checker-only rerun.
- AI handoff documentation and HTTPD Authentication/Security triggered by 973d64f0a9d7044a39ae84ecf6af84c85bc1a825: PASS. Other completed jobs include the process lifecycle inventory, AP/router mode consumer check, WAN DHCP callback status and the earlier MiniUPnP/802.1x regressions; some independent jobs were still in progress at last poll.
- L3 target firmware build: NOT RUN. L4 hardware validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live main and inspect the Firewall Startup Stability Regression for this checker-fix SHA. Confirm steps 19 onward now run and pass, including rp_filter rollback, firewall transaction, module-table, route-flush and UPnP tests; diagnose any new first causal failure.
2. When the full firewall workflow is green, continue P1 configuration consistency review of the remaining WAN/MAN interface, protocol/IP and PPPoE-MAN selectors actually consumed together. Do not repeat the LAN pair or NAT/DMZ snapshot work without new exact evidence.
3. Keep backup branch frozen and preserve completed WAN/USB changes; no branches, PRs, force pushes or hardware claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
