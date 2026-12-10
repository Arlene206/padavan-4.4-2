# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `95091bb4e449f759e87c0f97ae892005fdbde79b` — `test(wan6): align callback workflow with shared recovery helper`.
- One-time startup recovery was already completed. The immutable backup branch `backup/pre-plugin-overhaul-2026-11-14` remains the verified snapshot at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not repeat its audit or modify it without concrete need.
- Development remains directly on `main`. No feature branch, PR, reset, force push or force update was used. Multi-file changes are published through a complete tree and single commit, followed by a non-forced `update_ref` with the observed expected SHA.
- The DHCP route ownership invariants below remain in force: restore only lock-captured owner-manifest entries, never infer installed routes from NVRAM strings, never resurrect routes already absent, preserve `dr_enable_x`, and only restore legacy gateway routes when the exact delete succeeded. Incomplete persisted gateway/address/netmask snapshots continue to fail closed and retain metadata for retry.

## Active task and current verification

The latest bounded P1 source fix is the BusyBox ZeroConf callback rollback correction. Before `ed86414d5cd29fc3c73aeada149b3189d1474492`, zcip called a generic `deconfig` after any failed `config` callback. That was destructive when `zcip_bound()` / `zcip_viptv_bound()` rejected takeover during the prior-DHCP-route preflight before mutating the interface: generic deconfig could clear the previous address, delete routes, and clear IPTV lease metadata. The callback already owns its rollback for interface and NVRAM publication failures. The config-failure branch now logs and exits without generic deconfig; conflict recovery keeps its explicit deconfig and fail-closed checks.

Completed commits on the current line:
- `ed86414d5cd29fc3c73aeada149b3189d1474492` — changed BusyBox `zcip.c` config-callback failure handling and added a Python source contract.
- `986e36395c9b2dabc2cb0e9831c2facbde1be5b5` — retained `ifname6=sit1` as a WAN IPv6 recovery handle when failed SIT startup cannot remove the incomplete tunnel.
- `1d96cc963b20d1a1b451042b648233f66afcfecf` — updated native/SIT WAN IPv6 checkers to the shared recovery-identity helper.
- `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2` — fixed the whitespace-normalized zcip checker, strengthened both WAN/IPTV preflight assertions, and added `networking/zcip.c` to the XY-C1 path filter.
- `95091bb4e449f759e87c0f97ae892005fdbde79b` — updated the embedded WAN DHCP workflow assertion to the shared IPv6 recovery helper name after the preceding callback run exposed the stale expectation.

Exact-SHA validation on current `main` `95091bb4e449f759e87c0f97ae892005fdbde79b`:
- WAN DHCP callback state stability #48554172570: PASS (includes the zcip callback regression and the embedded WAN6 rollback contract).
- AI handoff documentation contract #48554172365: PASS.
- HTTPD Authentication and Security #48554172406: PASS.
- Workflow file-size guard #48554172460: PASS.
- XY-C1 firmware validation is being run against cumulative production source SHA `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2` by run #48553828104. All 48 setup/host-side checks passed; `Build XY-C1` was still IN_PROGRESS at last inspection and TRX verification/artifact upload had not started. Do not report firmware or TRX PASS until those steps complete. This run includes the zcip source and the SIT recovery code; later `95091` changed only the workflow's embedded checker assertion.
- Earlier failures were checker-only and have been superseded: `ed86414` run #48553259033 expected a spaced diagnostic after whitespace compaction; corrected in `20bb2f`. `20bb2f` run #48553827422 then failed only on the embedded checker still expecting `wan6_native_identity_retain()`; corrected in `95091`. No production source rollback was required.
- No local full firmware build, TRX artifact, or physical-router test is claimed. Hardware L4 remains NOT VERIFIED.

## Next task

1. Inspect exact run #48553828104 until its final conclusion. If `Build XY-C1` fails, inspect the precise failing step/log and fix only the confirmed cause; if PASS, verify the separate `Verify TRX output` and artifact steps.
2. Continue independent WAN/IPTV ZeroConf lifecycle review, focusing on the monitor's conflict-recovery and deconfig branches. Preserve the distinction: config rejection must not invoke generic deconfig, but a monitor-owned address that loses an ARP conflict still requires teardown; deconfig failure must stop conflict recovery rather than silently start probing another candidate.
3. Do not repeat the already-completed broad `wan6_down()` / SIT IPv4 route-record review. Its no-interface path retains the `sit_route4` record on real delete failure; the new SIT recovery-identity fix is now covered by dedicated GNU89 policy tests and source contracts. Resume there only with new evidence.
4. Update this handoff and `dev_log.md` after the next bounded source/CI result. Keep exact SHA/run status distinct; treat active builds as PENDING, not PASS.

## Source commits completed in this session



- 27b048e74717d1934ea313a72e332d4608771191 — fix(wan): retain MAN route tuple on incomplete snapshots. MAN teardown now requires a valid persisted address/netmask alongside a non-direct unicast gateway before considering legacy host/DNS route cleanup complete. Incomplete tuples fail closed, metadata is retained for retry, and independent safe cleanup remains attempted. Exact-SHA callback #48549292012 PASS; route operation #48549291819 PASS; HTTPD #48549291913 PASS; WAN interface teardown #48549291776 PASS. XY-C1 #48549291907 still IN_PROGRESS at last inspection.
- 61ecb1d59d6691c3095cf35de2e22f1e474f2f11 — test(wan): normalize gateway preflight source checks. Finalized the multiline C call checker using whitespace normalization. Exact-SHA callback #48548630077 PASS and HTTPD #48548629959 PASS.
- 35c7c53dc3fa2f94df6b2fbaa0b9e88ed7397d07 — test(wan): match multiline gateway preflight calls. Intermediate checker-only correction; callback #48548547569 FAIL and HTTPD #48548547538 CANCELLED. Superseded by 61ecb1d.
- 9b9869547e2c676816b12499e4a490bbf2b2a440 — fix(network): reject malformed persisted DHCP gateways before cleanup. Validates saved MAN/WAN/IPTV gateways before BOUND, DECONFIG or teardown route operations. Exact-SHA route operation #48548192787 PASS, HTTPD #48548192676 PASS and WAN interface teardown #48548192695 PASS; callback #48548192792 failed only at a stale one-line assertion for a wrapped C call and was resolved by 61ecb1d.


- `e42ccf683be6d156b58f75d81e810865c2c96f3f` — `test(network): fix LAN rollback checker extraction`. Corrected the HTTPD inline LAN gateway checker to extract the exact function body without relying on a nonexistent helper. HTTPD #48545917465 PASS; handoff validator #48545917455 PASS; workflow-size guard #48545917457 PASS.
- `b7c33b526b1a2df71cc7f0e602444df73250b3b1` — `test(network): align DHCP rollback source contracts`. Updated the HTTPD and WAN DHCP callback source assertions to require raw delete status and confirmed-removal flags. Callback #48545669065 PASS. The HTTPD job #48545669156 exposed a checker-only NameError in the first HTTPD assertion edit; fixed in `e42ccf6`.
- `cae648b6babd3656cd458b8bb1958be50c51f471` — `fix(network): restore only deleted WAN gateway routes`. Added host/default route removed flags; rollback restores legacy route tuples only when the exact raw delete returned 0, while restoring manifest entries from the locked ownership snapshot. Exact-SHA WAN route operation #48545119842 PASS; callback #48545120353 first stopped at a stale inline assertion, then callback #48545669065 PASS after checker alignment.
- `d0e6915b154047913ba7ba6d713170fddca319f8` — `fix(network): preserve absent LAN gateway during rollback`. The LAN gateway delete adapter now preserves raw `ESRCH`, preventing publication rollback from recreating an old gateway that was already absent. GNU89 fixture covers `ESRCH` followed by resolver publication `ENOSPC`. Callback #48544481606 and route status #48544481668 PASS; the legacy HTTPD assertion was corrected later and passed in #48545917465.
- `4935e862533634138a9fefa0e785bdcdc5f5f4bc` — `docs: record verified DHCP rollback checks and next audit`. Updated the session handoff after the LAN manifest rollback checks passed.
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

- Exact production-source SHA 27b048e74717d1934ea313a72e332d4608771191: WAN DHCP callback #48549292012 PASS (including the WAN lease/route retry policy regression and updated source checker); WAN route operation #48549291819 PASS; HTTPD #48549291913 PASS; WAN interface teardown #48549291776 PASS; IPv6 service-type checked-read #48549291854 PASS.
- For the same 27b048e SHA, XY-C1 firmware validation #48549291907 was IN_PROGRESS at last inspection: Build XY-C1 active, TRX verification/artifact upload pending. NVRAM transaction boundary #48549291905 and process lifecycle #48549291974 were also IN_PROGRESS. No conclusion has been claimed for these runs.
- The malformed-gateway source commit 9b9869547e2c676816b12499e4a490bbf2b2a440 had WAN route operation #48548192787 PASS, HTTPD #48548192676 PASS and WAN interface teardown #48548192695 PASS. Its callback #48548192792 initially failed only at the multiline source assertion; final whitespace-normalizing checker SHA 61ecb1d passed callback #48548630077 and HTTPD #48548629959.

- Parent source baseline `422a360f23afd079f8fdb1dcb7366cbcefc0f679` had exact-head WAN DHCP callback #48536941654 pass, including LAN direct-default deconfig C regression/source assertions; WAN route operation #48536941564, manual LAN resolver #48536941607, HTTPD #48536941749 and NVRAM transaction #48536941550 also passed.
- Source-equivalent XY-C1 run #48534935581 on `0be2a2b...` and exact parent-source run #48536941596 on `422a360...` both completed `Build XY-C1`, TRX verification and artifact upload successfully.
- Exact-child commit `366f93df270a473897e5afc03dc486b38a96f751` triggered WAN route operation #48539574163 and WAN DHCP callback #48539574054; both failed in stale Python source assertions, not in the production C regression. The route-owner GNU89/ASan binary completed before its checker failure; the callback's independent `check_wan_dhcp_retry_intent.py` step passed before the stale embedded assertion.
- Snapshot checker follow-up commit `14fa2f180672202a84c44f5a380e874492f50d3a`: exact-head WAN route status #48541967257 PASS and WAN DHCP callback #48541966864 PASS, including the owner-manifest regression.
- LAN rollback commit `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6`: exact-head WAN DHCP callback #48542574361 PASS and WAN route status #48542574451 PASS. All job steps passed, including the owner-manifest C regression and final route source/ordering checks.
- Handoff/log checkpoint commit `be6285147155d4925021b64d6308469263df90bc`: exact-head AI handoff documentation contract run #48543153016 PASS (live handoff/roadmap/archive integrity validator).
- Direct-vs-unicast classless-default correction `f94f2d9` and its route-operation/interface-teardown/WAN IPv4/workflow-size checks passed. Shared ownership `b4543e4` and feature-gate-preserving revert `816e0e4` remain retained.
- No local full firmware build or physical-router test is claimed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main (expected 27b048e74717d1934ea313a72e332d4608771191 or a later descendant). Do not repeat startup recovery or frozen-backup inspection.
2. Continue the WAN IPv6 route rollback integration audit around wan6_native_route_rollback() and wan6_down(). Inspect how the local eval("ip", "-6", "route", "del", ...) wrapper represents command failure before considering any idempotent-delete behavior; do not map generic shell failure to ESRCH without proof.
3. Re-check exact-SHA run #48549291907 when useful: it was building XY-C1 with all pre-build checks passed; TRX verification and artifact upload had not yet run. Also inspect #48549291905 and #48549291974 if their in-progress audit steps finish. Preserve dr_enable_x, shared owner manifest locking and retry metadata.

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
