# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live main at checkpoint: `168482c8d2d2cb48b990e4e0821887d81058850e`.
- Last product-source/test baseline: `0d9d70931ea03231e5de1bb1163a92ba332989c0`. The live main is its fast-forward child containing the final WAN DHCP source-contract correction `168482c`; no firmware C source changed in that last checker-only commit.
- Development remains on `main`. The immutable `backup/pre-plugin-overhaul-2026-11-14` snapshot was verified during the one-time startup recovery at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify or re-audit it absent a concrete reason.
- No development branch, PR, force push or reset was used. All changes used complete Git trees and one commit per logical slice, with `force=false` and an `expected_sha` lease on main.
- Startup recovery and the required initial main/backup check were completed once in this conversation. Do not repeat the startup audit.

## Active engineering task

Continue the P1 network/WAN route lifecycle review. This session moved beyond helper-only tests and fixed concrete production caller defects in saved-gateway cleanup, static-route gateway validation and IPTV RFC3442 direct-default cleanup.

The exact next source-level inspection is classless DHCP route application and partial-failure cleanup:
1. Trace `control_dhcp_routes()` in `trunk/user/rc/src/net.c` through the route-list parser and each `route_add()`/rollback operation. Verify that a malformed or rejected later route cannot leave a partial set that is falsely published as successful.
2. Trace the initial and renewal paths in `udhcpc_bound()` and `udhcpc_viptv_bound()` in `trunk/user/rc/src/net_wan.c`, including RFC3442 direct routes, saved old gateway state, cleanup ordering and error precedence.
3. Add a focused GNU89 regression and source contract only when a reproducible production behavior defect is established. Preserve the direct-route sentinel semantics and normal-WAN strictness described below.

## Source commits completed in this session

- `6fac5c4073162b6d3e3f066c34171469b292dd93` — `fix(wan): validate previous DHCP gateway before route rollback`. Normal WAN saved host/default route cleanup and rollback now require a usable unicast gateway. Added invalid/malformed gateway regression cases.
- `071abab623eb38260ec791b7f9c033c8939523a5` — `fix(wan): validate persisted IPTV DHCP gateways`. Extended strict saved-gateway checks to IPTV BOUND old-default cleanup and IPTV deconfig.
- `16c9de608373164192b1b79b6fa221ade82c05d7` — `fix(wan): validate stored MAN gateway before route cleanup`. MAN teardown validates the persisted gateway before deleting routes.
- `8a1ed24b52a72ee305f8436adf5ced091af8c7a6` — `fix(network): reject unusable static route gateways`. Static routes accept exact `0.0.0.0` as direct/on-link or canonical usable unicast; reject malformed, loopback, multicast, class-E/reserved, limited broadcast and abbreviated aliases. Regression and workflow source contracts were added.
- `2b21b1912383f37f6fc7ecce495cc3aa2e45970a` — `test(network): align gateway regression contracts`. Reconciled the WAN/firewall checkers with the new strict configured/fallback gateway predicate.
- `0d9d70931ea03231e5de1bb1163a92ba332989c0` — `fix(wan): clean up IPTV direct default routes`. Found and fixed a concrete RFC3442 lifecycle bug: IPTV BOUND can install a direct default route with next hop `0.0.0.0`, but strict saved-gateway validation had blocked its later deconfig and failed-transition rollback. Added `dhcp_wan_route_transition_old_gateway_is_valid_or_direct()` and an explicit `allow_direct_gateway` route-context flag. The exception is enabled only in IPTV; normal WAN sets the flag to zero.
- `168482c8d2d2cb48b990e4e0821887d81058850e` — `test(wan): cover IPTV direct gateway cleanup contract`. Checker-only correction: require the direct-aware helper in IPTV BOUND. This fixed the stale source assertion that had failed the preceding commit's WAN DHCP workflow.

## Regression coverage and verification boundary

- `dhcp_wan_route_transition_policy.c` now exercises strict saved-gateway rejection and exact IPTV-only direct sentinel acceptance. The C fixture compiles under GNU89 with `-Wall -Wextra -Werror` and ASan/UBSan; it executed successfully in the WAN DHCP callback workflow on product SHA `0d9d709...`.
- Static-route policy tests cover exact direct-route sentinel and usable unicast, and reject NULL/empty, 0.0.0.1, loopback, multicast, class E, limited broadcast, malformed octets and abbreviated `127.1`.
- Exact-head Actions on live main `168482c8d2d2cb48b990e4e0821887d81058850e`: WAN DHCP callback state stability #48508488370 PASS (33/33 steps); HTTPD Authentication and Security Regression #48508488343 PASS (59/59 steps).
- Exact-head Actions on product source SHA `0d9d70931ea03231e5de1bb1163a92ba332989c0`: WAN route operation status #48508250280 PASS; Firewall Startup Stability #48508250252 PASS; process inventory #48508250151 PASS. WAN DHCP callback #48508250240 failed only at a stale source-contract string; the checker was corrected in child SHA `168482c`, where the exact WAN DHCP run passed. The host C policy test step itself had passed on `0d9d709`.
- Exact-head Actions on checker follow-up `2b21b1912383f37f6fc7ecce495cc3aa2e45970a`: WAN route #48507416588 PASS, Firewall Startup #48507416871 PASS, WAN DHCP #48507416513 PASS, HTTPD #48507416609 PASS, workflow-size guard #48507416680 PASS and AI handoff docs #48507417796 PASS.
- Earlier source SHA `8a1ed24...` had two checker-only failures (WAN route #48507024752 and Firewall Startup #48507024615) because those tests still expected the old syntax-only gateway validator. The contracts were repaired on `2b21b19...`; the corresponding exact-head checks passed there.
- Exact push workflows on product SHA `0d9d709...` still in progress at the last poll: XY-C1 firmware cross-build #48508250287 (Build XY-C1 step, 48/55 completed); NVRAM transaction boundary audit #48508249889 (22/24 steps, raw ioctl/kernel caller audit). Older XY-C1 run #48507416638 on `2b21b19...` was also in progress at Build. The next session should query those exact run IDs before treating them as completed.
- First strict-gateway commit `6fac5c4...` had 26/26 exact-head workflows pass. Do not infer a firmware build or hardware verification from host policy tests.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED. XY-C1 Build/TRX/artifact is not yet established for the new route changes while the above run remains pending. Target runtime/kernel behavior is not claimed.

## Immediate next action

Fetch the current main ref and poll only the outstanding exact-SHA Actions above: #48508250287 and #48508249889 on `0d9d709...`, plus #48507416638 on `2b21b19...`. Record their final outcome without rewriting history. If still pending, proceed with the classless DHCP route-add/partial-failure review under **Active engineering task** rather than waiting.

## Working constraints

- Preserve the saved-gateway distinction: normal WAN/MAN and persisted cleanup require usable unicast; only IPTV may opt into exact RFC3442 direct next hop `0.0.0.0` for delete/restore/deconfig.
- Preserve Padavan ABI, kernel 4.4, GNU89, BusyBox, MIPS/uClibc and existing NVRAM/config compatibility. Do not replace the route lifecycle with an incompatible modern API.
- For a logical code slice, fetch the latest main ref and relevant source/test files, create all blobs, one complete tree and one commit, then update main with `force=false` and the exact parent `expected_sha`. On a rejected lease, inspect the new head and rebuild; never force-push.
- Test the smallest policy fixture with GNU89/Werror and the repository's ASan/UBSan workflow. Then inspect the relevant Actions run by exact `head_sha`; a source-contract failure must be diagnosed separately from a production test/build failure.
- PENDING checks do not block independent review. Do not repeatedly poll the same run without a useful interval or new evidence.
- Update `dev_log.md` once per real milestone/commit. Keep its 20–119 complete-entry window; it currently has 46 entries and this checkpoint adds seven (53 total), below the rotation threshold. Do not rotate or modify archive indexes.
- Update this handoff only when the active task, source baseline, exact CI state or next action materially changes. Keep one live checkpoint; Git history is the revision archive.
- No routine handoff/roadmap snapshots, branch backups or extra PRs. Preserve the frozen backup permanently and do not touch it.
