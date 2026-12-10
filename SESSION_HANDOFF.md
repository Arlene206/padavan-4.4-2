# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current live main product-source SHA: `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb`. The next commit is documentation-only and contains this handoff plus its `dev_log.md` milestone entry; fetch the exact live ref and child Actions at takeover.
- Since the previous handoff, an independent concurrent commit `2c0e034569d230f70b66681f330edd3d182bcced` corrected an AliyunDrive checker. It was preserved unchanged; the latest source work was built as a fast-forward child of that main head.
- Startup recovery and the required initial main/backup check were completed once in this conversation. Do not repeat the startup audit.
- Development remains on `main`. The immutable `backup/pre-plugin-overhaul-2026-11-14` snapshot was verified during the one-time startup recovery at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify or re-audit it absent a concrete reason.
- No development branch, PR, force push or reset was used. All changes used complete Git trees and one commit per logical slice, with `force=false` and an `expected_sha` lease on main.

## Active task

Continue the P1 DHCP route lifecycle review; do not repeat startup recovery or re-audit the frozen backup.

Concrete defects fixed in the current chain:
- Dynamic MAN BOUND/renew now accepts an RFC3442 direct default `0.0.0.0/0 via 0.0.0.0` without asking the separate unicast MAN gateway helper to install a second gateway route. The classless route remains under the `wanx_` owner manifest.
- WAN and IPTV failed BOUND publication now replay the exact pre-transition classless/legacy route strings through the existing route validator and ownership manifest. They no longer suppress restoration after an NVRAM rollback failure or reconstruct a potentially mixed tuple from live NVRAM.
- LAN BOUND rollback uses the same immutable-snapshot approach through `add_dhcp_routes_from_snapshot()`, including when NVRAM rollback was incomplete.
- IPTV rollback no longer recreates a second metric-10 direct default when the captured classless route tuple already contains a direct RFC3442 /0. That route is restored exactly once through `manv_` ownership.

Next bounded review:
1. Trace `wan_dhcp_restore_old_routes()`, `manv_route_deconfig()`, and the normal WAN/MAN teardown callbacks for direct and unicast classless defaults. Preserve the intended distinction: classless routes live in the owner manifest; legacy gateway defaults may additionally use their normal interface metric.
2. Verify that no other rollback path adds an owner-managed route before replaying its snapshot. The ownership layer intentionally does not claim an untracked pre-existing kernel route merely because `route_add()` returns EEXIST.
3. Check exact-SHA XY-C1 Firmware Validation #48531203809. The focused WAN DHCP transition C regression and source contracts already passed on this SHA; diagnose any later build/TRX failure separately. Make further source changes only for a reproducible defect.

## Source commits completed in this session

- `6fac5c4073162b6d3e3f066c34171469b292dd93` — `fix(wan): validate previous DHCP gateway before route rollback`. Normal WAN saved host/default route cleanup and rollback now require a usable unicast gateway. Added invalid/malformed gateway regression cases.
- `071abab623eb38260ec791b7f9c033c8939523a5` — `fix(wan): validate persisted IPTV DHCP gateways`. Extended strict saved-gateway checks to IPTV BOUND old-default cleanup and IPTV deconfig.
- `16c9de608373164192b1b79b6fa221ade82c05d7` — `fix(wan): validate stored MAN gateway before route cleanup`. MAN teardown validates the persisted gateway before deleting routes.
- `8a1ed24b52a72ee305f8436adf5ced091af8c7a6` — `fix(network): reject unusable static route gateways`. Static routes accept exact `0.0.0.0` as direct/on-link or canonical usable unicast; reject malformed, loopback, multicast, class-E/reserved, limited broadcast and abbreviated aliases. Regression and workflow source contracts were added.
- `2b21b1912383f37f6fc7ecce495cc3aa2e45970a` — `test(network): align gateway regression contracts`. Reconciled the WAN/firewall checkers with the new strict configured/fallback gateway predicate.
- `0d9d70931ea03231e5de1bb1163a92ba332989c0` — `fix(wan): clean up IPTV direct default routes`. Found and fixed a concrete RFC3442 lifecycle bug: IPTV BOUND can install a direct default route with next hop `0.0.0.0`, but strict saved-gateway validation had blocked its later deconfig and failed-transition rollback. Added `dhcp_wan_route_transition_old_gateway_is_valid_or_direct()` and an explicit `allow_direct_gateway` route-context flag. The exception is enabled only in IPTV; normal WAN sets the flag to zero.
- `168482c8d2d2cb48b990e4e0821887d81058850e` — `test(wan): cover IPTV direct gateway cleanup contract`. Checker-only correction: require the direct-aware helper in IPTV BOUND. This fixed the stale source assertion that had failed the preceding commit's WAN DHCP workflow.
- `64838d143f361fc8c39194da3ece41131677dcab` — `fix(wan): preserve MAN classless direct default gateway`. On dynamic MAN, the validated classless route list is installed under the `wanx_` manifest before the separate gateway helper. RFC3442 permits the exact direct next hop `0.0.0.0` for /0; the old helper subsequently rejected that valid snapshot as non-unicast and made BOUND/renew route status fail. Added a checked gateway-route-required policy that skips only the separate unicast gateway/host/DNS route for empty or exact zero, while rejecting malformed/non-unicast non-empty values. Added a GNU89/Werror/ASan/UBSan regression, workflow step and ordering source contract.

- `d7b24bac9353c4cb091b14eec0b41e3c09440167` — `fix(ci): correct WAN gateway test shell continuations`. Corrected escaped shell continuations in the WAN route regression compile step after its first exact-SHA run exposed the malformed command.
- `7685e420f3df58805a35a6b2700940bea4efb8ff` — `test(wan): fix MAN gateway checker function lookup`. Corrected MAN gateway checker function extraction; a subsequent exact-SHA run identified a separate compaction-helper invocation issue, fixed in the following checker alignment.
- `79677b62d731601f40472c2f9a756e511a3ddebf` — `fix(wan): restore old DHCP routes after snapshot failure`. Captured old normal-WAN and IPTV route-option strings in the transition context and replayed them using `control_dhcp_routes()` after incomplete NVRAM rollback. Added a route snapshot restore policy and C regression.
- `8af2ae053bbb130a548058651f083dba91487271` — `test(wan): align DHCP rollback and MAN gateway contracts`. Fixed the MAN gateway checker normalization and extended callback integration assertions for immutable route restoration and normal-WAN/IPTV snapshot wiring.
- `2aaa55a627be0641bb190a1a6303018ecd4b3965` — `fix(lan): restore DHCP routes from pre-transition snapshot`. Added `add_dhcp_routes_from_snapshot()` and changed LAN cleanup/publication failure recovery to replay the captured previous route tuple even when NVRAM rollback was incomplete. Extended the callback integration contract.
- `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb` — `fix(wan): keep IPTV direct defaults with DHCP route owner`. During IPTV rollback, skip the legacy metric-10 default restore if the captured RFC3442/option-249 list already contains direct `0.0.0.0/0`; replay it once through the `manv_` route owner manifest. Added precedence, invalid-input and direct-default regressions plus source integration checks.

## Verification boundary

- Exact source SHA `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb` includes the IPTV direct-default ownership correction and its tests/checkers.
- Exact-SHA Actions on `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb`:
  - WAN DHCP callback state stability #48531203780: PASS. This includes compilation/execution of `tests/dhcp_wan_route_transition_policy.c`, retry-intent source check, and callback interface/publication order integration check.
  - WAN route operation status #48531203962: PASS.
  - WAN IPv4 connectivity status #48531204086: PASS.
  - AI handoff documentation contract #48531203923: PASS on this source SHA; the documentation-only child commit in this handoff must be checked again.
  - Workflow file-size guard #48531204014: PASS.
  - NVRAM transaction boundary audit #48531203925: PASS.
  - XY-C1 Firmware Validation #48531203809: IN_PROGRESS at checkpoint. Checkout and preceding policy checks passed; the remaining `Build XY-C1` and TRX verification steps had not completed. Do not claim a firmware/TRX artifact until this exact run completes.
- Exact checks on preceding source SHA `2aaa55a627be0641bb190a1a6303018ecd4b3965` also passed for WAN DHCP callback #48530291468, WAN IPv4 #48530291341, WAN route operation #48530290947, AI handoff contract #48530290901 and workflow file size #48530290952. Its XY-C1 #48530292018 was still running at the last check and is superseded for source validation by #48531203809.
- Earlier focused WAN IPv4 endpoint policy test was locally compiled/executed with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan: PASS. New DHCP route-transition policy regression passed in the exact-SHA callback workflow above.
- No full local firmware build or physical-router test is claimed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and check exact-SHA Actions for the documentation child created with this handoff. The source parent expected here is `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb`.
2. Resolve XY-C1 Firmware Validation #48531203809 for the exact source SHA. If it fails, inspect the failing step/log; do not mistake a checker failure for a firmware compile failure. The WAN DHCP callback, WAN route operation, WAN IPv4, NVRAM transaction audit and source-SHA handoff checker already passed.
3. Continue the bounded classless direct/unicast default teardown and rollback review under Active task. Do not repeat the one-time startup recovery.

## Working constraints

- Preserve the saved-gateway distinction: normal WAN/MAN persisted legacy gateway cleanup remains usable-unicast-only; IPTV alone may opt into exact RFC3442 direct next hop `0.0.0.0` for old-default delete/restore/deconfig. Dynamic MAN classless direct routes are a separate manifest-owned path and must not be reclassified as legacy gateway state.
- Preserve Padavan ABI, kernel 4.4, GNU89, BusyBox, MIPS/uClibc and existing NVRAM/config compatibility. Do not replace the route lifecycle with an incompatible modern API.
- For a logical code slice, fetch the latest main ref and relevant source/test files, create all blobs, one complete tree and one commit, then update main with `force=false` and the exact parent `expected_sha`. On a rejected lease, inspect the new head and rebuild; never force-push.
- Test the smallest policy fixture with GNU89/Werror and the repository's ASan/UBSan workflow. Then inspect the relevant Actions run by exact `head_sha`; a source-contract failure must be diagnosed separately from a production test/build failure.
- PENDING checks do not block independent review. Do not repeatedly poll the same run without a useful interval or new evidence.
- Update `dev_log.md` once per real milestone/commit. It had 55 complete entries before this milestone; this entry brings it to 56, within the 20–119 window. Do not rotate or modify archive indexes.
- Update this handoff only when the active task, source baseline, exact CI state or next action materially changes. Keep one live checkpoint; Git history is the revision archive.
- No routine handoff/roadmap snapshots, branch backups or extra PRs. Preserve the frozen backup permanently and do not touch it.

# Cross-session execution mandate

Continue the same repository task across GPT conversations. Use the GitHub data APIs to create all blobs, one tree, and one atomic main commit for each independently testable logical slice. Every source/test milestone must use one atomic main commit; never expose a partially-written multi-file tree. Before context exhaustion, finish or reduce the current slice to a safe independently testable unit, verify the relevant exact-SHA Actions, and preserve a precise handoff. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
