# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic VPN client remote-route validation repair: `e1350aa8d6345d59637942506cfd025a3f25c2dc`. This commit advances `main`; fetch the live ref before any next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed initialization from `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` and the DHCPv6 start-rollback ownership fix from `6047034b45ab26f858923ec6cff7b289922b9e9f`. Checker/workflow/handoff descendants since `6047034` do not change firmware source.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### VPN client remote-route selector validation

- `vpn_client_route_lease_build_record()` reads optional `vpnc_rnet` and `vpnc_rmsk` as a pair. Before this slice, any invalid member caused an unconditional success return, so a partially configured or malformed remote subnet silently disabled the remote route while the up callback continued.
- New policy: both selectors absent/empty means no optional remote route; otherwise both must be valid IPv4 literals. A partial or malformed pair returns `EINVAL`, preventing the callback from publishing runtime state with a silently omitted route.
- Secure VCL1 route journal and callback/start-owner wiring are already present: IP-up publishes the exact route lease before side effects; IP-down retains the lease on failed deletion; pppd/L2TP start preflight replays stale routes only on confirmed ABSENT and preserves a live owner's lease. Do not re-audit this completed wiring unless exact-head tests expose a defect.

## Verification boundary

- Current main `e1350aa8d6345d59637942506cfd025a3f25c2dc`: WAN DHCP callback #47180380251 PASS; WAN route status #47180381542 PASS; AI handoff #47180381438 PASS; workflow-size #47180381698 PASS; Process lifecycle #47180380737 PASS. XY-C1 #47180380185 was still in `Build XY-C1` at the last poll; pre-build host regressions passed, while TRX verification and artifact upload were pending.
- `e1350` fixes the confirmed compile failure on source `6047034`: `rc.h` now declares the two-argument `start_dhcp6c(char *, int *)` API used and defined by `net_wan6.c`. This exact XY-C1 run must complete Build, TRX and artifact upload before recording L3 for the DHCPv6 source change.
- Earlier exact-source `6047034` XY-C1 #47177676785 failed because of the stale `rc.h` prototype; TRX verification and artifact upload did not run. The current `e1350` run is the first source run including the header correction.
- PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains its historical XY-C1 Build/TRX/artifact PASS (#47170529315). Physical-router L4 remains NOT VERIFIED.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` now rolls back only while `dhcp6_client_started` is true.
- The production build exposed a missing public declaration update: `net_wan6.c` had the two-argument definition/call while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updates `rc.h` and adds checker assertions. Current exact-head XY-C1 is validating this correction.
- WAN callback #47180380251 and WAN route #47180381542 passed on `e1350`; AI handoff #47180381438 and workflow-size #47180381698 passed. XY-C1 #47180380185 remains in progress at the `Build XY-C1` step.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions for the exact VPN route-lease hardening commit. Require the `vpn-server-stability` policy/file/callback tests and source checker to pass, then verify XY-C1 Build, TRX and artifact upload for the production `vpn_client.c` change. Diagnose any failure from exact-head job logs; do not claim L3 until the production artifact exists. After the slice is green, continue the next distinct P1 item from the roadmap. Preserve the immutable backup and all DHCPv6/PID-1 fail-closed invariants.

