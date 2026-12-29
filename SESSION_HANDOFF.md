# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `ccf2b741ee6a8aaf57bea4732389599461d1463e` (`test(wan): normalize multiline rollback contracts`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Fetch it before every write, create the complete Git tree/commit atomically, and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable.
- PR #1 is closed; its valid CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- The WDS first-error startup/rollback slice is implemented for both radio bands. Each configured VIF is attempted, the first normalized interface-UP or bridge-attach failure is retained, cleanup preserves its own first error, and the public result restores the primary errno.
- WDS bridge-only locals are conditionally declared for non-RT3352-MII builds. Host policy/source contracts passed on the current descendants. XY-C1 and DBDC Build/TRX/artifact runs passed for the WDS product-source commit `722edf694c34b7af28f232c0923a3ffe37c58e18`; this is evidence for that firmware source tree, not automatically for later unrelated product-source changes.
- The subsequent WAN slice fixes a real status/errno gap: `start_wan_internal()` now clears errno before `launch_viptv_wan()`, captures a first negative `-1/errno` failure immediately, and still continues independent core-WAN startup work. The regression covers ENETDOWN retention across later errno clobbering and EIO fallback.
- The IPTV errno source checker now compares normalized C tokens for call → capture → status merge → diagnostic order.
- The WAN boot path now snapshots raw `-1/errno` from its final `set_passthrough_pppoe(1)` call before logging and final return. A GNU89 regression covers `ECONNREFUSED` preservation and the errno-less `EIO` fallback.
- The system-control refresh path in `restart_all_sysctl()` now snapshots the first raw negative errno from mode resolution, conntrack, SYN-cookie, IGMP/MLD, WAN-stop, PPPoE-relay and SMB-fastpath operations. It restores that errno after independent follow-up and diagnostics; the regression verifies relay `ECONNREFUSED` survives later fastpath failure.

## Verification boundary

- SHA `8085248f88e8f56a27c6dbfbe3eb04d468a50340`: AI handoff documentation #52565535780 PASS.
- SHA `ca3ecc97188980dde31dc97e929213e3364e7523`: WAN route #52566154548, WAN DHCP #52566154047, AI docs #52566153981, process inventory #52566153559 and several independent checks passed; earlier Firewall/USB source-contract failures were checker-only and subsequently advanced through additional assertions.
- SHA `5ff68f1a78dfe8c587a12c23bc821c69e90e748c`: the `restart_all_sysctl()` source change captures first raw-negative errno across mode lookup, conntrack, SYN-cookie, IGMP/MLD, WAN stop, PPPoE relay and SMB fastpath, restores it before return, and adds a dedicated regression. WAN DHCP #52567147653 and AP/router consumer #52567147566 PASS.
- SHA `b1a36e047e16b12f61104733c2cb19d69feac4d4`: AI handoff #52568314917, WAN DHCP #52568314883, HTTPD #52568314813, 802.1x #52568314767 and MiniUPnP select/UDP/NFQUEUE/M-SEARCH/options/network suites PASS. USB modem #52568315018 and Firewall #52568314791 hit a source-order check that searched for a spaced diagnostic literal inside whitespace-stripped tokens. WAN route #52568314852 hit a publication-rollback check that did not normalize the multiline restore call. Process inventory #52568314869 stopped on the same WAN checker after its earlier process, WAN route-flush and modem policy regressions passed. These are checker formatting false failures; corrected in the current commit.
- SHA `ccf2b741ee6a8aaf57bea4732389599461d1463e`: MiniUPnP NFQUEUE #52568833695, M-SEARCH #52568833520, network/lease #52568833473, options #52568833365 and select #52568833499 PASS. USB #52568833321 and Firewall #52568833534 advanced beyond the earlier diagnostic-literal check, then failed because the sysctl checker searched for a spaced `return restart_status;` in a `compact_tokens()` stream. WAN route #52568833640 passed the earlier VLAN/rollback and startup checks, then exposed a stale static-IPTV contract: it expected a direct `route_status_accumulate` return instead of the current route + multicast aggregation followed by first-errno restoration. Both are checker-only mismatches and are corrected in the current commit. Process inventory #52568833311 and XY-C1 #52568833739 were still running at the last poll. No same-SHA firmware artifact PASS or hardware L4 result is claimed.
- XY-C1 #52568314810 was still in progress at the last poll. DBDC #52567147571 was still running on older product SHA `5ff68f1...`; it is not L3 evidence for later source. No same-SHA Build/TRX/artifact PASS or physical-router L4 validation is currently claimed. No local checkout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Actions after the sysctl return-token and static IPTV multicast/errno checker corrections. Inspect any new failure at the next assertion rather than assuming the scripts are now fully aligned.
2. Finish XY-C1 Build/TRX/artifact and separately verify both DBDC board builds plus TRX/artifacts, recording exact production-source SHAs and artifact IDs.
3. Continue caller-backed P1 network/WAN/router-state work only after the current exact-head regression queue is reconciled.
4. Resume PID 1/service lifecycle items only when source and caller evidence prove a concrete unhandled failure.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
