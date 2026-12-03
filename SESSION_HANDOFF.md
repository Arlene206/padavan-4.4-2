# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic VPN server callback peer-validation repair: `add7ef178280b8345a700e9f0d88f6f63230fd1d`. This commit advances `main`; fetch the live ref before any next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed initialization from `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` and the DHCPv6 start-rollback ownership fix from `6047034b45ab26f858923ec6cff7b289922b9e9f`. Checker/workflow/handoff descendants since `6047034` do not change firmware source.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### VPN server down-callback peer identity validation

- `ipup_vpns_main()` rejected missing `PEERNAME`, but `ipdown_vpns_main()` passed `safe_getenv("PEERNAME")` unvalidated to `%s`, remote-LAN route ACL lookup and the optional hook argv. A missing value is undefined behavior for `%s`; route cleanup fails closed, but the hook can also receive a prematurely terminated argv.
- New shared `vpn_server_lease_peer_name_valid()` enforces non-empty, `< VPN_SERVER_LEASE_FIELD_SIZE`, and no control bytes while allowing ordinary spaces supported by the lease parser. Down callback now fails closed on missing/malformed identity, skips route deletion and hook dispatch, still attempts safe firewall cleanup and retains the lease row for stop-owner replay.
- The separate VPN client remote-route selector hardening is committed at `add7ef178280b8345a700e9f0d88f6f63230fd1d`; VPN lifecycle host regressions passed, exact XY-C1 product validation remains pending.

## Verification boundary

- Exact main `add7ef178280b8345a700e9f0d88f6f63230fd1d`: VPN server/client lifecycle #47181921397 PASS, including client remote-route policy regression, VCL1 file/callback tests and source checker; AI handoff #47181921429 PASS; workflow-size #47181921411 PASS; WAN route #47181922359 PASS; Process inventory #47181921671 PASS; HTTPD #47181921407 PASS; MiniUPnP UDP/NFQUEUE/select, 802.1x, firewall, DNSMasq, AP/router and PPP-options checks PASS.
- At the last exact-head poll on `add7ef`, XY-C1 #47181921265 remained queued/in progress with Build/TRX/artifact steps pending; NVRAM audit #47181921541 and Process regression umbrella #47181921883 were still running. Do not record L3 for VPN client source until XY-C1 Build, TRX verification and artifact upload all pass.
- Previous source `e1350aa8d6345d59637942506cfd025a3f25c2dc` XY-C1 #47180380185 was still at `Build XY-C1`; the later `add7ef` source build supersedes it and includes the `rc.h` DHCPv6 prototype correction plus VPN client change.
- PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains historical XY-C1 Build/TRX/artifact PASS (#47170529315). Physical-router L4 and BusyBox/MIPS runtime remain NOT VERIFIED.
- No local checkout/build or physical device was available in this execution. Do not claim local compilation or L4.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` rolls back only while `dhcp6_client_started` is true.
- The production build exposed a missing public declaration update: `net_wan6.c` used the two-argument API while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updates `rc.h` and adds checker assertions. Exact add7 XY-C1 includes this corrected header and is the current source proof still pending.

## VPN client route lease — source hardening committed

- `add7ef178280b8345a700e9f0d88f6f63230fd1d` adds strict paired validation for optional `vpnc_rnet`/`vpnc_rmsk`: both empty is allowed; otherwise both must be valid IPv4 literals. Partial/malformed pairs return `EINVAL` before route side effects.
- Exact add7 VPN lifecycle #47181921397 passed the route-policy GNU89/ASan/UBSan regression and `check_vpn_client_route_lease.py`. XY-C1 #47181921265 remained pending; require Build, TRX and artifact upload before L3.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions attached to the exact VPN server peer-validation commit. Require VPN server lifecycle policy tests and source checker to pass, then verify XY-C1 Build, TRX and artifact upload for current production sources. Diagnose failed source contracts from exact-head logs. Keep DHCPv6 header/API and VPN client source L3 gates accurate; do not claim L3 until the matching product artifact is present. Preserve the frozen backup and existing fail-closed lifecycle invariants.

