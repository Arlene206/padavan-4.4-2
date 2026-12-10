# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current live `main`: `877adb1b08c60159737b2fb8352609092c09d8d2`. This is the checker-only correction atop `0be2a2b5f781159d5c6470084056df2ce654778a` and `f94f2d9b8280156df26ce98ca8e9178ece0d9ded`; the latter contains the retained WAN/IPTV direct-classless-default source fix. The accepted route-owner code still descends from `816e0e46d231be42c65367a18b942e93a39fa959` and preserves the `dr_enable_x` gate.
- The retained source fix `b4543e49148ee4090267151dc885ec4d51fc6e0c` handles shared ownership of overlapping classless DHCP routes. The later attempted force-replay split was reverted because it could reinstall NVRAM route strings even when `dr_enable_x` had deliberately prevented those routes from being installed.
- `313a5a3` introduced the `.github/workflows/xy-c1-firmware-validation.yml` apt-index refresh before ccache setup. The subsequent XY-C1 run on `0be2a2b` passed ccache setup and all host-side checks, then entered `Build XY-C1`; its final build/TRX result is still pending.
- Startup recovery and the initial main/backup check were completed once earlier in this conversation. Do not repeat that audit.
- Development remains on `main`. The immutable `backup/pre-plugin-overhaul-2026-11-14` snapshot was verified during the one-time startup recovery at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify or re-audit it absent a concrete reason.
- No development branch, PR, force push or reset was used. The rollback and workflow fix used complete Git trees and atomic commits, with `force=false` and an `expected_sha` lease on main.

## Active task

Continue the P1 DHCP route ownership/lifecycle review without repeating startup recovery or the frozen backup audit.

Current main `877adb1...` retains the source fix from `f94f2d9...`; `0be2a2b...` removes a stale comment and corrects the helper-boundary assertion, and `877adb1...` updates the IPTV deconfig source contract. These last two commits are checker/comment-only; the earlier force-replay split remains reverted.

Relevant accepted source behavior:
- Dynamic MAN BOUND/renew handles an RFC3442 direct default through its classless route-owner manifest, separately from the unicast MAN gateway path.
- WAN/IPTV and LAN BOUND rollback retain pre-transition DHCP route-option snapshots and replay through the ordinary checked DHCP route installer. This deliberately preserves the existing `dr_enable_x` gate.
- Shared route ownership from `b4543e4` is retained: an owner must not delete a route still needed by another DHCP route owner, nor claim an arbitrary pre-existing kernel route merely because route creation returns `EEXIST`.

Important rejected approach:
- Commit `66b91c82230dc302aaaa31e30114363f06c7fde2` introduced a `control_dhcp_routes_internal(..., restore_snapshot)` bypass that ignored `dr_enable_x` when replaying saved NVRAM strings. That is unsafe: if DHCP dynamic routes were disabled before the transition, the saved strings may exist while the owner manifest has no such installed routes. Force-replay could therefore activate routes that were deliberately disabled. Its dependent checker/workflow changes (`2db4434`, `f404c90`) were also removed. Do not reintroduce this bypass. A future exact-rollback design must capture and restore the actual owned manifest state, not infer prior installation from NVRAM options alone.

Next bounded review:
1. Inspect XY-C1 run #48534935581 on source-equivalent SHA `0be2a2b5f781159d5c6470084056df2ce654778a`; ccache setup and all host-side checks passed, and `Build XY-C1` was still in progress at last inspection. Record only the actual build/TRX outcome.
2. The classless-default metric review has distinguished the metric-0 owner-manifest route from a separate unicast WAN/MAN/IPTV gateway default at metric 1/2/10. Recheck relevant teardown/rollback call sites only if new evidence appears; do not broaden the direct-only exception.
3. Keep the existing `dr_enable_x` install/restore gate. Do not reintroduce force replay from NVRAM route strings without a tested snapshot of actual owned-manifest state.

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
- `b4543e49148ee4090267151dc885ec4d51fc6e0c` — `fix(wan): keep classless defaults under shared route ownership`. Retained fix for shared DHCP classless routes: cleanup follows owner manifests and must not remove routes still referenced by another owner. Exact-SHA WAN DHCP callback, WAN route operation and WAN IPv4 tests passed; its XY-C1 job failed before build at ccache package installation (apt could not locate ccache).
- `66b91c82230dc302aaaa31e30114363f06c7fde2` — `fix(wan): restore DHCP routes despite live feature toggle`. Reverted by `816e0e4`: its snapshot-only bypass ignored `dr_enable_x` and could install saved DHCP route strings that had never been installed while the setting was disabled. This is not an accepted source fix.
- `2db4434da559ecf096d262526f7eb341dbe1fa16` and `f404c90c2420cd45e32cd416a33b02eb4a194245` — checker/workflow adaptations to the temporary internal-function split; reverted together with that split.
- `816e0e46d231be42c65367a18b942e93a39fa959` — `revert(wan): preserve DHCP dynamic-route disable semantics`. One atomic eight-file restore to the exact `b4543e4` versions of the WAN source, DHCP policy/test and dependent checker/workflow files. This retains the shared-route-ownership fix while removing the force-replay bypass and its dependent test contracts.
- `313a5a3c1c260081aedba5889b8c62852d3195fa` — `fix(ci): refresh apt index before ccache setup`. Set `update-package-index: true` on the XY-C1 ccache action after exact b454 Actions showed package installation failing before firmware compilation because apt could not locate ccache.
- `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` — `fix(wan): retain unicast classless gateway route lifecycle`. Tightened the helper so only a direct `0.0.0.0/0 via 0.0.0.0` suppresses the separate legacy gateway route. Unicast classless defaults can coexist with metric-1/2/10 gateway routes alongside the metric-0 DHCP manifest route; WAN/IPTV rollback and IPTV deconfig must continue deleting/restoring the distinct legacy route. Added C coverage for matching unicast vs direct defaults.
- `0be2a2b5f781159d5c6470084056df2ce654778a` — `fix(ci): correct direct default helper source boundary`. Removed a stale broad comment and corrected a Python source-checker newline boundary; no route behavior changed.
- `877adb1b08c60159737b2fb8352609092c09d8d2` — `fix(ci): assert direct IPTV default ownership guard`. Updated the stale IPTV deconfig assertion to require the direct-only manifest guard while retaining cleanup of separate unicast defaults.


## Verification boundary

- Source fix `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` completed the direct-vs-unicast classless-default correction. Its exact-SHA WAN route-operation #48534679682, WAN interface-teardown #48534680292, WAN IPv4 connectivity #48534679878, and workflow-size #48534680042 runs passed.
- The WAN DHCP callback on `f94f2d9` first failed at the Python source checker because its helper boundary searched for a literal backslash-n. The follow-up `0be2a2b` corrected that boundary, after which the callback exposed a second stale assertion still requiring unconditional IPTV default deletion.
- On current main `877adb1b08c60159737b2fb8352609092c09d8d2`, WAN DHCP callback #48535172177: PASS, including the GNU89 C route-transition regression and the Python source contract. HTTPD authentication/security #48535172493: PASS.
- XY-C1 run #48534935581 on `0be2a2b` passed ccache setup, dependency installation and all host-only checks; `Build XY-C1` was IN_PROGRESS at last inspection. This source is semantically identical to `f94f2d9` (the later change only removes a comment and updates a checker); no completed firmware/TRX result is claimed.
- The earlier retained `b4543e4` / revert `816e0e4` WAN DHCP callback, route-operation and WAN IPv4 suites also passed. The feature-gate-bypassing force-replay experiment remains rejected and reverted.
- No local full firmware build or physical-router test is claimed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`; expected tip at this checkpoint is `877adb1b08c60159737b2fb8352609092c09d8d2`. Do not repeat startup recovery or the frozen-backup audit.
2. Inspect XY-C1 run #48534935581 (head `0be2a2b5f781159d5c6470084056df2ce654778a`): ccache and host-side checks passed; `Build XY-C1` was still running. Inspect build and TRX steps/logs before claiming firmware success.
3. WAN DHCP callback #48535172177 and HTTPD authentication/security #48535172493 passed on current main `877adb1`. Continue only with a concrete new route-owner defect; preserve direct-only classless default handling and the `dr_enable_x` gate.

## Working constraints

- Preserve the saved-gateway distinction: normal WAN/MAN persisted legacy gateway cleanup remains usable-unicast-only; IPTV alone may opt into exact RFC3442 direct next hop `0.0.0.0` for old-default delete/restore/deconfig. Dynamic MAN classless direct routes are a separate manifest-owned path and must not be reclassified as legacy gateway state.
- Preserve Padavan ABI, kernel 4.4, GNU89, BusyBox, MIPS/uClibc and existing NVRAM/config compatibility. Do not replace the route lifecycle with an incompatible modern API.
- For a logical code slice, fetch the latest main ref and relevant source/test files, create all blobs, one complete tree and one commit, then update main with `force=false` and the exact parent `expected_sha`. On a rejected lease, inspect the new head and rebuild; never force-push.
- Test the smallest policy fixture with GNU89/Werror and the repository's ASan/UBSan workflow. Then inspect the relevant Actions run by exact `head_sha`; a source-contract failure must be diagnosed separately from a production test/build failure.
- PENDING checks do not block independent review. Do not repeatedly poll the same run without a useful interval or new evidence.
- Update `dev_log.md` once per real milestone/commit. It had 56 complete entries before this milestone; this entry brings it to 57, within the 20–119 window. Do not rotate or modify archive indexes.
- Update this handoff only when the active task, source baseline, exact CI state or next action materially changes. Keep one live checkpoint; Git history is the revision archive.
- No routine handoff/roadmap snapshots, branch backups or extra PRs. Preserve the frozen backup permanently and do not touch it.

# Cross-session execution mandate

Continue the same repository task across GPT conversations. Use the GitHub data APIs to create all blobs, one tree, and one atomic main commit for each independently testable logical slice. Every source/test milestone must use one atomic main commit; never expose a partially-written multi-file tree. Before context exhaustion, finish or reduce the current slice to a safe independently testable unit, verify the relevant exact-SHA Actions, and preserve a precise handoff. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
