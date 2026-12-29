# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `bf97f750737f3ceed9690de4149fa16d5dd35815` (`test(wan): normalize errno macro continuations`). Always fetch live `main`; never assume this parent is still HEAD.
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
- On SHA `ca3ecc97188980dde31dc97e929213e3364e7523`, WAN route #52566154548, WAN DHCP #52566154047, AI docs #52566153981, process inventory #52566153559 and many independent checks passed. Firewall #52566154098, USB #52566154011, Process lifecycle #52566154036 and XY-C1 #52566154055 failed at a checker literal mismatch; the GNU89 modem WAN regression itself had passed.
- On SHA `a5d3358af6bbf39331b5d0447b56cb4642ad6401`, Firewall #52566913055 and USB modem #52566913187 still failed, but at a second checker-only assertion for `RC_WAN_LOGMESSAGE`. The checker used space-folding `compact()` against a no-whitespace token string and did not strip the macro's C preprocessor backslash-newline continuations.
- The sysctl refresh caller fix is now in SHA `5ff68f1a78dfe8c587a12c23bc821c69e90e748c`. It captures first raw-negative errno across AP-mode resolution, conntrack, SYN-cookie, IGMP/MLD, WAN stop, PPPoE relay and SMB fastpath; restores errno before return; and adds `test_system_control_passthrough_errno_survives_fastpath_refresh()` plus source-contract checks. This commit's exact-head Firewall #52567147465 failed only at the same macro checker assertion, after the other policy tests and modem WAN tests passed.
- On `5ff68f1...`, WAN DHCP #52567147653, AP/router mode checked-consumer #52567147566 and several independent host regressions PASS. Firewall #52567147465 failed only at the WAN errno-macro checker assertion before the macro-boundary correction.
- On checker commit `bf97f750737f3ceed9690de4149fa16d5dd35815`, AI handoff #52567465788, WAN DHCP #52567465759, 802.1x #52567465745 and the MiniUPnP UDP/NFQUEUE/network/lease/options/M-SEARCH/select suites PASS. USB modem #52567465663 failed with a checker-only `ValueError` because it searched for the literal backslash-n sequence instead of the C source's actual blank line. WAN route #52567465742 failed a stale source assertion requiring `return status;`; the current rollback intentionally returns `wan_viptv_start_restore_failure_errno(status, first_failure_errno)`. Both failures occurred after the preceding GNU89/regression steps passed.
- At the last poll Firewall #52567465779, Process inventory #52567465762, HTTPD #52567465719 and XY-C1 #52567465825 were still running/queued. No same-SHA Build/TRX/artifact PASS is established for the combined WAN tree. No physical-router L4 validation is claimed; no local checkout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Actions after both checker fixes; ensure Firewall, USB modem and WAN route pass their corrected source contracts, and inspect any fresh traceback.
2. Verify XY-C1 Build/TRX/artifact and DBDC Build/TRX/artifact on identical production-source content; record each run's exact commit SHA and artifact evidence separately.
3. Continue the P1 network/WAN/router-state audit from the roadmap, tracing raw-negative status through cleanup, logging and any errno-dependent caller.
4. Continue PID 1/service lifecycle work only when the source and caller demonstrate a real unchecked failure path.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
