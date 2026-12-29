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
- WDS bridge-only locals are conditionally declared for non-RT3352-MII builds. Host policy/source contracts passed on descendants. XY-C1 and DBDC Build/TRX/artifact runs passed for WDS product-source SHA `722edf694c34b7af28f232c0923a3ffe37c58e18`; do not transfer that evidence to later product-source changes.
- WAN startup preserves raw `-1/errno` from IPTV launch and final PPPoE passthrough startup across diagnostics and later independent WAN work. GNU89 regressions cover first-errno retention and EIO fallback.
- IPTV static route, multicast, VLAN publish/rollback, interface identity restore and diagnostics preserve their primary errno through cleanup. `RC_WAN_LOGMESSAGE` snapshots/restores errno.
- `restart_all_sysctl()` captures the first raw-negative errno from AP-mode lookup, conntrack, SYN-cookie, IGMP/MLD, WAN stop, PPPoE relay and SMB fastpath, then restores it after independent follow-up.
- iNIC startup bridge fix: `wireless_bridge_membership_record()` now clears errno before the raw bridge ioctl and captures its immediate errno. `start_inic_mii()` passes the returned negative bridge status directly to startup rollback instead of replacing it with generic `-EIO`. The GNU89 policy test models an `EACCES` bridge ioctl failure; the source checker enforces clear/call/capture/normalize and iNIC error-gate ordering.

## Verification boundary

- SHA `8085248f88e8f56a27c6dbfbe3eb04d468a50340`: AI handoff documentation #52565535780 PASS.
- SHA `5ff68f1a78dfe8c587a12c23bc821c69e90e748c`: `restart_all_sysctl()` first-negative errno change is present; WAN DHCP #52567147653 and AP/router checked consumer #52567147566 PASS.
- SHA `47af77071b7f88ddb63e1d2f1faf67d5a45116e5`: WAN DHCP #52569205810, HTTPD #52569204011, MiniUPnP select #52569203975, network/lease #52569203938, options #52569203904, NFQUEUE #52569203900, M-SEARCH #52569203890, UDP #52569203825, USB modem #52569203860, 802.1x #52569203858, Firewall #52569203816, Process lifecycle #52569203791, AI handoff #52569203787 and WAN route #52569203777 all PASS. XY-C1 #52569203896 was still building at the last poll.
- SHA `16f583f14e33247bbd7c9f006b717cc21098f472`: iNIC bridge attach now retains the returned negative status and immediate ioctl errno. Wireless radio-state #52570563641 FAILED at embedded YAML assertion line 1536 after its wireless policy/GNU89, bridge membership and AP-client snapshot regressions passed. The embedded workflow still expected the prior direct-call form at several iNIC ordering assertions; the code now assigns the helper result to `operation_status` and gates `fail_start`. Updated all identified embedded call-shape assertions and added an explicit order check for the status gate. This follow-up changes workflow contracts only.
- iNIC signal lifecycle #52570563895 and watchdog signal lifecycle #52570563884 were in progress; XY-C1 #52570563832 was queued; DBDC #52570563621 had both board builds in progress at the last poll. Recheck exact-SHA results after this workflow update.
- WDS L3 evidence applies only to SHA `722edf694c34b7af28f232c0923a3ffe37c58e18`; it does not cover the current WAN/iNIC source. No same-SHA XY-C1/DBDC Build+TRX+artifact PASS or physical-router L4 result is claimed. No local checkout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Wireless radio-state and confirm the workflow passes the former iNIC line-1536 contract. Inspect any next failing assertion rather than assuming the embedded workflow is fully updated.
2. Poll iNIC signal/watchdog lifecycle, XY-C1 Build/TRX/artifact and DBDC's two board builds/TRX/artifacts. Keep each firmware result tied to one identical exact production SHA.
3. Continue P1 WAN/network/router-state audit from concrete call paths, retaining first status/errno through rollback, independent cleanup and PID 1 publication.
4. Continue distinct PID 1/service-lifecycle work only when source and callers demonstrate a real unchecked failure.

heckout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Wireless radio-state, XY-C1 and DBDC Actions for this iNIC bridge errno fix. Inspect any failing job log.
2. Confirm XY-C1 Build, TRX verification and artifact upload on one identical production-source SHA; separately verify both DBDC board builds/TRX/artifacts on one identical SHA.
3. Continue P1 network/WAN/router-state review from concrete call paths, preserving original status/errno through rollback, independent cleanup and PID 1 result propagation.
4. Resume distinct PID 1/service-lifecycle tasks only when a caller-backed unchecked failure is demonstrated.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
