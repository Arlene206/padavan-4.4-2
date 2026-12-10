# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current live main product-source SHA: `64838d143f361fc8c39194da3ece41131677dcab`. The next commit is a documentation-only child containing this handoff and the matching `dev_log.md` entry; fetch the live ref and exact-SHA Actions at takeover rather than assuming this file predicts its own resulting SHA.
- Previous product-source baseline `0d9d70931ea03231e5de1bb1163a92ba332989c0` has since received exact XY-C1 Firmware Validation PASS (#48508250287) and WAN route operation PASS (#48508250280). Current source changes and their not-yet-final checks are documented below.
- Development remains on `main`. The immutable `backup/pre-plugin-overhaul-2026-11-14` snapshot was verified during the one-time startup recovery at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify or re-audit it absent a concrete reason.
- No development branch, PR, force push or reset was used. All changes used complete Git trees and one commit per logical slice, with `force=false` and an `expected_sha` lease on main.
- Startup recovery and the required initial main/backup check were completed once in this conversation. Do not repeat the startup audit.

## Active task

Continue the P1 WAN DHCP route lifecycle review. The first bounded review found no false-success defect in `control_dhcp_routes()`: it validates the selected complete route list before route side effects, tracks each installed DHCP route in the persistent owner manifest, and accumulates route-add failures for the BOUND callback. Do not reopen that already-reviewed parser/manifest work without new evidence.

A separate concrete caller defect was fixed in this session:
- On dynamic MAN BOUND/renew, `man_up_internal_with_route_status()` installs the classless DHCP route list under owner `wanx_` before calling `add_man_gateway_routes()`.
- RFC3442 permits exact `0.0.0.0` as a direct next hop, including for `0.0.0.0/0`. The classless parser and route owner accepted and installed this direct default, but the separate MAN gateway helper rejected the resulting gateway snapshot as non-unicast and returned `EINVAL` into DHCP route status.
- The helper now treats empty and exact `0.0.0.0` as no separate unicast gateway route, leaving the classless default solely with the `wanx_` manifest. Other malformed/non-unicast non-empty MAN gateways still fail closed.

Next source inspection:
1. Trace dynamic MAN BOUND/renew and DECONFIG/failed-publication transitions with the `wanx_` ownership manifest. Verify that a direct RFC3442 /0 is installed once, remains scoped to its manifest owner, and is removed/restored through the existing transition/teardown path after route or NVRAM publication failure.
2. Recheck `udhcpc_bound()` and `udhcpc_viptv_bound()` route status/error precedence around the new MAN gateway decision; retain the distinction that IPTV may use the direct sentinel for its old-default restore/delete path, while normal WAN/MAN legacy gateway cleanup remains strict.
3. Add a regression and production change only if a reproducible additional defect is established. Do not create a speculative policy-only change.

## Source commits completed in this session

- `6fac5c4073162b6d3e3f066c34171469b292dd93` — `fix(wan): validate previous DHCP gateway before route rollback`. Normal WAN saved host/default route cleanup and rollback now require a usable unicast gateway. Added invalid/malformed gateway regression cases.
- `071abab623eb38260ec791b7f9c033c8939523a5` — `fix(wan): validate persisted IPTV DHCP gateways`. Extended strict saved-gateway checks to IPTV BOUND old-default cleanup and IPTV deconfig.
- `16c9de608373164192b1b79b6fa221ade82c05d7` — `fix(wan): validate stored MAN gateway before route cleanup`. MAN teardown validates the persisted gateway before deleting routes.
- `8a1ed24b52a72ee305f8436adf5ced091af8c7a6` — `fix(network): reject unusable static route gateways`. Static routes accept exact `0.0.0.0` as direct/on-link or canonical usable unicast; reject malformed, loopback, multicast, class-E/reserved, limited broadcast and abbreviated aliases. Regression and workflow source contracts were added.
- `2b21b1912383f37f6fc7ecce495cc3aa2e45970a` — `test(network): align gateway regression contracts`. Reconciled the WAN/firewall checkers with the new strict configured/fallback gateway predicate.
- `0d9d70931ea03231e5de1bb1163a92ba332989c0` — `fix(wan): clean up IPTV direct default routes`. Found and fixed a concrete RFC3442 lifecycle bug: IPTV BOUND can install a direct default route with next hop `0.0.0.0`, but strict saved-gateway validation had blocked its later deconfig and failed-transition rollback. Added `dhcp_wan_route_transition_old_gateway_is_valid_or_direct()` and an explicit `allow_direct_gateway` route-context flag. The exception is enabled only in IPTV; normal WAN sets the flag to zero.
- `168482c8d2d2cb48b990e4e0821887d81058850e` — `test(wan): cover IPTV direct gateway cleanup contract`. Checker-only correction: require the direct-aware helper in IPTV BOUND. This fixed the stale source assertion that had failed the preceding commit's WAN DHCP workflow.
- `64838d143f361fc8c39194da3ece41131677dcab` — `fix(wan): preserve MAN classless direct default gateway`. On dynamic MAN, the validated classless route list is installed under the `wanx_` manifest before the separate gateway helper. RFC3442 permits the exact direct next hop `0.0.0.0` for /0; the old helper subsequently rejected that valid snapshot as non-unicast and made BOUND/renew route status fail. Added a checked gateway-route-required policy that skips only the separate unicast gateway/host/DNS route for empty or exact zero, while rejecting malformed/non-unicast non-empty values. Added a GNU89/Werror/ASan/UBSan regression, workflow step and ordering source contract.

## Verification boundary

- The new focused fixture `tests/wan_ipv4_connectivity_policy.c` compiles and executes locally with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan: PASS. It covers NULL, empty, exact direct sentinel, usable unicast, abbreviated, multicast and malformed gateway inputs.
- Source commit `64838d143f361fc8c39194da3ece41131677dcab` changes `net_wan.c`, `wan_ipv4_endpoint_policy.h`, the WAN IPv4 policy test, `check_wan_manual_gateway.py`, and `wan-route-status.yml` as one atomic main commit.
- Exact Actions on new source SHA `64838d143f361fc8c39194da3ece41131677dcab` at the latest checkpoint:
  - WAN IPv4 connectivity status regression #48527659276: IN_PROGRESS.
  - WAN route operation status regression #48527659437: QUEUED.
  - WAN DHCP callback state stability regression #48527659383: IN_PROGRESS.
  - XY-C1 Firmware Validation #48527659172: QUEUED.
  - GitHub Actions workflow file-size guard #48527659192: PASS.
  - AP/router mode checked-consumer regression #48527659233: PASS.
  - WAN 6rd multiple border-relay stability #48527659270: PASS.
  - AI handoff documentation contract #48527659328: IN_PROGRESS on this source SHA; this handoff update will create a child documentation SHA and must be checked again there.
- The earlier checkpoint main `6ee6d81513c44b79aad2b9d8ff8f62f3bb66c572` exact AI handoff documentation contract #48509898939 and its seven companion workflows all passed.
- The previous product baseline `0d9d70931ea03231e5de1bb1163a92ba332989c0` XY-C1 Firmware Validation #48508250287 has now completed PASS, as has WAN route #48508250280. This does not replace the queued XY-C1 check for the new source SHA.
- No full local firmware build or target cross-build result for source SHA `64838d1...` is claimed until its own XY-C1 run completes. No physical router test was performed; hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect Actions for the exact SHA. Expected source baseline at handoff is `64838d143f361fc8c39194da3ece41131677dcab`; the documentation-only commit that adds this handoff and the dev-log entry will be its child.
2. Resolve the new-source exact checks before relying on the source: WAN IPv4 connectivity #48527659276, WAN route operation status #48527659437, WAN DHCP callback #48527659383, and XY-C1 Firmware Validation #48527659172. Inspect the failed job/step if any checker fails; do not mislabel a source-contract failure as a C/runtime regression. The prior baseline XY-C1 #48508250287 is already PASS.
3. Continue the bounded MAN classless direct-default ownership and BOUND/renew/deconfig transition review under Active task. Do not repeat startup recovery or re-audit the frozen backup.

## Working constraints

- Preserve the saved-gateway distinction: normal WAN/MAN persisted legacy gateway cleanup remains usable-unicast-only; IPTV alone may opt into exact RFC3442 direct next hop `0.0.0.0` for old-default delete/restore/deconfig. Dynamic MAN classless direct routes are a separate manifest-owned path and must not be reclassified as legacy gateway state.
- Preserve Padavan ABI, kernel 4.4, GNU89, BusyBox, MIPS/uClibc and existing NVRAM/config compatibility. Do not replace the route lifecycle with an incompatible modern API.
- For a logical code slice, fetch the latest main ref and relevant source/test files, create all blobs, one complete tree and one commit, then update main with `force=false` and the exact parent `expected_sha`. On a rejected lease, inspect the new head and rebuild; never force-push.
- Test the smallest policy fixture with GNU89/Werror and the repository's ASan/UBSan workflow. Then inspect the relevant Actions run by exact `head_sha`; a source-contract failure must be diagnosed separately from a production test/build failure.
- PENDING checks do not block independent review. Do not repeatedly poll the same run without a useful interval or new evidence.
- Update `dev_log.md` once per real milestone/commit. It had 54 complete entries before this milestone; this entry brings it to 55, within the 20–119 window. Do not rotate or modify archive indexes.
- Update this handoff only when the active task, source baseline, exact CI state or next action materially changes. Keep one live checkpoint; Git history is the revision archive.
- No routine handoff/roadmap snapshots, branch backups or extra PRs. Preserve the frozen backup permanently and do not touch it.

# Cross-session execution mandate

Continue the same repository task across GPT conversations. Use the GitHub data APIs to create all blobs, one tree, and one atomic main commit for each independently testable logical slice. Every source/test milestone must use one atomic main commit; never expose a partially-written multi-file tree. Before context exhaustion, finish or reduce the current slice to a safe independently testable unit, verify the relevant exact-SHA Actions, and preserve a precise handoff. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
