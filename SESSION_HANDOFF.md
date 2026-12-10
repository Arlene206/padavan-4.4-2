# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Latest production-source commit: `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6`, based on `14fa2f180672202a84c44f5a380e874492f50d3a`. LAN BOUND now captures the actual `lanv_` owner-manifest snapshot and restores only those records on partial cleanup/NVRAM publication failure; it no longer replays saved DHCP route strings. The WAN/IPTV path already uses the same exact-manifest approach. The `dr_enable_x` gate remains intact.
- The retained source fix `b4543e49148ee4090267151dc885ec4d51fc6e0c` handles shared ownership of overlapping classless DHCP routes. The later attempted force-replay split was reverted because it could reinstall NVRAM route strings even when `dr_enable_x` had deliberately prevented those routes from being installed.
- `313a5a3` introduced the `.github/workflows/xy-c1-firmware-validation.yml` apt-index refresh before ccache setup. Source-equivalent XY-C1 run #48534935581 on `0be2a2b` passed ccache setup, `Build XY-C1`, `Verify TRX output`, and artifact upload. Exact parent-source run #48536941596 on `422a360...` has now also completed successfully, including `Build XY-C1`, `Verify TRX output`, and artifact upload; this does not validate later source commit `366f93d...`.
- Startup recovery and the initial main/backup check were completed once earlier in this conversation. Do not repeat that audit.
- Development remains on `main`. The immutable `backup/pre-plugin-overhaul-2026-11-14` snapshot was verified during the one-time startup recovery at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify or re-audit it absent a concrete reason.
- No development branch, PR, force push or reset was used. The rollback and workflow fix used complete Git trees and atomic commits, with `force=false` and an `expected_sha` lease on main.

## Active task

Continue the P1 DHCP route ownership/lifecycle review without repeating startup recovery or the frozen backup audit.

The code baseline `422a360...` fixes LAN deconfig's second raw deletion of a classless direct default after owner-manifest cleanup. This slice closes the WAN/IPTV rollback gap by capturing actual owner-manifest entries under lock and restoring those exact records, rather than replaying saved DHCP option strings.

Relevant accepted source behavior:
- Dynamic MAN BOUND/renew handles an RFC3442 direct default through its classless route-owner manifest, separately from the unicast MAN gateway path.
- LAN BOUND and WAN/IPTV BOUND now capture actual owner-manifest entries under lock before teardown and restore only those records via the owner API. Neither rollback path infers installed state from NVRAM route strings. The new LAN API keeps `dr_enable_x` on subsequent add/reconciliation; teardown still removes previously installed owner routes even when the live add toggle is disabled.
- Shared route ownership from `b4543e4` is retained: an owner must not delete a route still needed by another DHCP route owner, nor claim an arbitrary pre-existing kernel route merely because route creation returns `EEXIST`.

Important rejected approach:
- Commit `66b91c82230dc302aaaa31e30114363f06c7fde2` introduced a `control_dhcp_routes_internal(..., restore_snapshot)` bypass that ignored `dr_enable_x` when replaying saved NVRAM strings. That is unsafe: if DHCP dynamic routes were disabled before the transition, the saved strings may exist while the owner manifest has no such installed routes. Force-replay could therefore activate routes that were deliberately disabled. Its dependent checker/workflow changes (`2db4434`, `f404c90`) were also removed. Do not reintroduce this bypass. A future exact-rollback design must capture and restore the actual owned manifest state, not infer prior installation from NVRAM options alone.

Next bounded review:
1. Exact-SHA route lifecycle validation for source commit `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6` is complete: WAN route operation run #48542574451 PASS and WAN DHCP callback run #48542574361 PASS. The owner-manifest GNU89/Werror/ASan/UBSan fixture passed in the route job.
2. Continue the P1 lifecycle audit across remaining teardown/recovery call sites. The latest pass checked MAN teardown's metric-2 legacy gateway/DNS routes versus metric-0 owner routes, WAN teardown's metric-1 default/host routes versus metric-0 manifest routes, and IPTV's metric-10 gateway default versus metric-0 DHCP inventory; these are distinct route tuples/metrics. LAN unicast classless /0 is handled by the dedicated gateway transaction, while its on-link /0 remains manifest-owned.
3. Preserve the `dr_enable_x` gate, shared-owner manifest locking, and exact rollback snapshots. Do not replay DHCP option strings as proof of installed routes. A next useful slice is to inspect failure/rollback coverage for LAN default-gateway transaction boundaries and MAN/IPTV teardown retries before changing production code.

## Source commits completed in this session

- `be6285147155d4925021b64d6308469263df90bc` — `docs: checkpoint DHCP route ownership rollback progress`. Updated the live handoff and development log after exact-head LAN rollback Actions were verified; AI handoff documentation contract #48543153016 PASS.
- `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6` — `fix(network): restore LAN DHCP routes from ownership snapshot`. Replaced LAN BOUND rollback of old option strings with exact `lanv_` owner-manifest capture/restore for partial route cleanup and NVRAM publication errors; added API declarations/implementation and updated the embedded callback workflow source contract. Exact-SHA WAN DHCP callback #48542574361 PASS; WAN route status #48542574451 PASS, including the owner-manifest GNU89/Werror/ASan/UBSan fixture.
- `14fa2f180672202a84c44f5a380e874492f50d3a` — `fix(network): exclude absent DHCP routes from rollback snapshot`. A manifest row whose delete returned `ESRCH`/`ENOENT` was removed from cleanup state but remained in the rollback image, so a later delete failure could resurrect a previously absent route. The snapshot now excludes that row and the C fixture covers ENOENT followed by EIO. Exact-SHA WAN route status #48541967257 PASS and WAN DHCP callback #48541966864 PASS.
- `366f93df270a473897e5afc03dc486b38a96f751` — `fix(wan): restore DHCP routes from owner manifest snapshot`. Added a lock-protected owner-manifest snapshot API; WAN/IPTV rollback now restores only routes previously recorded for that owner. Added a direct-default capture/delete/re-add C regression and callback workflow/source-checker updates. Exact child CI exposed two stale Python source assertions, being corrected in the follow-up.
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
- `b4543e49148ee4090267151dc885ec4d51fc6e0c` — `fix(wan): keep classless defaults under shared route ownership`. Retained fix for shared DHCP classless routes: cleanup follows owner manifests and must not remove routes still referenced by another owner. Exact-SHA WAN DHCP callback, WAN route operation and WAN IPv4 tests passed; its XY-C1 job failed before build at ccache package installation (apt could not locate ccache).
- `66b91c82230dc302aaaa31e30114363f06c7fde2` — `fix(wan): restore DHCP routes despite live feature toggle`. Reverted by `816e0e4`: its snapshot-only bypass ignored `dr_enable_x` and could install saved DHCP route strings that had never been installed while the setting was disabled. This is not an accepted source fix.
- `2db4434da559ecf096d262526f7eb341dbe1fa16` and `f404c90c2420cd45e32cd416a33b02eb4a194245` — checker/workflow adaptations to the temporary internal-function split; reverted together with that split.
- `816e0e46d231be42c65367a18b942e93a39fa959` — `revert(wan): preserve DHCP dynamic-route disable semantics`. One atomic eight-file restore to the exact `b4543e4` versions of the WAN source, DHCP policy/test and dependent checker/workflow files. This retains the shared-route-ownership fix while removing the force-replay bypass and its dependent test contracts.
- `313a5a3c1c260081aedba5889b8c62852d3195fa` — `fix(ci): refresh apt index before ccache setup`. Set `update-package-index: true` on the XY-C1 ccache action after exact b454 Actions showed package installation failing before firmware compilation because apt could not locate ccache.
- `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` — `fix(wan): retain unicast classless gateway route lifecycle`. Tightened the helper so only a direct `0.0.0.0/0 via 0.0.0.0` suppresses the separate legacy gateway route. Unicast classless defaults can coexist with metric-1/2/10 gateway routes alongside the metric-0 DHCP manifest route; WAN/IPTV rollback and IPTV deconfig must continue deleting/restoring the distinct legacy route. Added C coverage for matching unicast vs direct defaults.
- `0be2a2b5f781159d5c6470084056df2ce654778a` — `fix(ci): correct direct default helper source boundary`. Removed a stale broad comment and corrected a Python source-checker newline boundary; no route behavior changed.
- `877adb1b08c60159737b2fb8352609092c09d8d2` — `fix(ci): assert direct IPTV default ownership guard`. Updated the stale IPTV deconfig assertion to require the direct-only manifest guard while retaining cleanup of separate unicast defaults.
- `422a360f23afd079f8fdb1dcb7366cbcefc0f679` — `fix(lan): preserve shared direct DHCP default on deconfig`. After `del_dhcp_routes_by_prefix("lanv_", ...)` cleans the owner manifest, skip the second legacy raw `route_del()` only for the exact direct `0.0.0.0` gateway sentinel. This prevents LAN deconfig from bypassing shared-owner accounting while retaining legacy cleanup for valid unicast and upgrade-compatible gateway values. Added policy C regression and checker assertion.


## Verification boundary

- Parent source baseline `422a360f23afd079f8fdb1dcb7366cbcefc0f679` had exact-head WAN DHCP callback #48536941654 pass, including LAN direct-default deconfig C regression/source assertions; WAN route operation #48536941564, manual LAN resolver #48536941607, HTTPD #48536941749 and NVRAM transaction #48536941550 also passed.
- Source-equivalent XY-C1 run #48534935581 on `0be2a2b...` and exact parent-source run #48536941596 on `422a360...` both completed `Build XY-C1`, TRX verification and artifact upload successfully.
- Exact-child commit `366f93df270a473897e5afc03dc486b38a96f751` triggered WAN route operation #48539574163 and WAN DHCP callback #48539574054; both failed in stale Python source assertions, not in the production C regression. The route-owner GNU89/ASan binary completed before its checker failure; the callback's independent `check_wan_dhcp_retry_intent.py` step passed before the stale embedded assertion.
- Snapshot checker follow-up commit `14fa2f180672202a84c44f5a380e874492f50d3a`: exact-head WAN route status #48541967257 PASS and WAN DHCP callback #48541966864 PASS, including the owner-manifest regression.
- LAN rollback commit `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6`: exact-head WAN DHCP callback #48542574361 PASS and WAN route status #48542574451 PASS. All job steps passed, including the owner-manifest C regression and final route source/ordering checks.
- Handoff/log checkpoint commit `be6285147155d4925021b64d6308469263df90bc`: exact-head AI handoff documentation contract run #48543153016 PASS (live handoff/roadmap/archive integrity validator).
- Direct-vs-unicast classless-default correction `f94f2d9` and its route-operation/interface-teardown/WAN IPv4/workflow-size checks passed. Shared ownership `b4543e4` and feature-gate-preserving revert `816e0e4` remain retained.
- No local full firmware build or physical-router test is claimed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` (expected `be6285147155d4925021b64d6308469263df90bc` or a later descendant) and continue the P1 DHCP route lifecycle review. The LAN rollback commit's exact-SHA WAN route and WAN callback Actions are both PASS. Do not repeat startup recovery or frozen-backup inspection.
2. Inspect LAN's dedicated default-gateway transaction and its failure/retry contract, then continue MAN/IPTV teardown/rollback review. Only implement a source change when a concrete ownership, rollback, or idempotency defect is demonstrated.
3. Preserve actual owner-manifest rollback, shared route ownership and `dr_enable_x`; never switch to NVRAM route-string force replay.


## Working constraints

- Preserve the saved-gateway distinction: normal WAN/MAN persisted legacy gateway cleanup remains usable-unicast-only. IPTV rollback/deconfig and LAN deconfig may recognize the exact direct `0.0.0.0` sentinel only to avoid a duplicate legacy raw delete/restore after the DHCP owner manifest handles it; do not reclassify the direct sentinel as an ordinary unicast legacy gateway. Dynamic MAN/LAN classless routes remain manifest-owned.
- Preserve Padavan ABI, kernel 4.4, GNU89, BusyBox, MIPS/uClibc and existing NVRAM/config compatibility. Do not replace the route lifecycle with an incompatible modern API.
- For a logical code slice, fetch the latest main ref and relevant source/test files, create all blobs, one complete tree and one commit, then update main with `force=false` and the exact parent `expected_sha`. On a rejected lease, inspect the new head and rebuild; never force-push.
- Test the smallest policy fixture with GNU89/Werror and the repository's ASan/UBSan workflow. Then inspect the relevant Actions run by exact `head_sha`; a source-contract failure must be diagnosed separately from a production test/build failure.
- PENDING checks do not block independent review. Do not repeatedly poll the same run without a useful interval or new evidence.
- Update `dev_log.md` once per real milestone/commit. It has 58 complete entries before the current LAN milestone; this entry brings it to 59, within the 20–119 window. Do not rotate or modify archive indexes.
- Update this handoff only when the active task, source baseline, exact CI state or next action materially changes. Keep one live checkpoint; Git history is the revision archive.
- No routine handoff/roadmap snapshots, branch backups or extra PRs. Preserve the frozen backup permanently and do not touch it.

# Cross-session execution mandate

Continue the same repository task across GPT conversations. Use the GitHub data APIs to create all blobs, one tree, and one atomic main commit for each independently testable logical slice. Every source/test milestone must use one atomic main commit; never expose a partially-written multi-file tree. Before context exhaustion, finish or reduce the current slice to a safe independently testable unit, verify the relevant exact-SHA Actions, and preserve a precise handoff. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
