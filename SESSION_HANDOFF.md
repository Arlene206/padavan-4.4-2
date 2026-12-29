# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `fbdf0ccc7e4ea1c75fe778e1bc529f4312ee8cb5` (`test(wifi): require iNIC bridge status gate`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build a complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Fixes a production linker defect: `RC_WAN_LOGMESSAGE` was defined inside the `USE_GMAC2_TO_GPHY/USE_GMAC2_TO_GSW` feature guard, but the three `wan_viptv_old_vlan_*identity/remove` callbacks compile for non-GMAC2 platforms too. Those callbacks therefore referenced an undefined external symbol in XY-C1.
- This commit moves the errno-preserving logging macro to unconditional file scope after the headers and before that guard. The WAN source checker now rejects any reintroduction of the conditional-only definition.
- Next independent source task: audit `ipup_vpns_main()` early error cleanup. Several validation/snapshot/lease-acquisition branches discard `vpn_server_lifecycle_lock_release()` results. Preserve the primary errno, log failed unlock/close operations, and add a policy/source regression.

## Verification boundary

- SHA `47af77071b7f88ddb63e1d2f1faf67d5a45116e5`: WAN DHCP, HTTPD, MiniUPnP, USB, 802.1x, Firewall, Process lifecycle, AI handoff and WAN route host regressions passed. XY-C1 #52569203896 failed at link with unresolved `RC_WAN_LOGMESSAGE`; TRX/artifact steps were skipped. This commit addresses that exact link failure.
- SHA `9fa0389a584dd8876f2c0fda5710e4a8cff9eff8`: AI handoff, workflow-size guard and other host regressions passed; Wireless radio-state #52571037720 failed at embedded assertion line 1539 because the YAML expected the obsolete `if (!all_started)` gate. Workflow-contract commits `fbdf0ccc...` then corrected the explicit status-gate assertion.
- Parent SHA `fbdf0ccc7e4ea1c75fe778e1bc529f4312ee8cb5`: Wireless radio-state #52571530084, MiniUPnP NFQUEUE #52571530079, network/lease #52571530258, UDP #52571530165, AI handoff #52571530161, M-SEARCH #52571530123, options #52571530142, select #52571530159 passed. XY-C1 #52571530163, HTTPD #52571530035 and 802.1x #52571530097 were in progress at last poll. No DBDC result was available on this exact SHA.
- No local checkout/cross-toolchain is available. Verify exact-SHA XY-C1 and DBDC builds, TRX validation and artifacts after commit. Earlier WDS L3 evidence applies only to `722edf694c34b7af28f232c0923a3ffe37c58e18`; no physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Poll exact-head WAN, XY-C1 and DBDC Actions. Confirm non-GMAC2 firmware no longer emits undefined `RC_WAN_LOGMESSAGE` references, and validate TRX/artifact on the same production SHA.
2. Audit and fix the ignored VPN server lifecycle-lock release results in `ipup_vpns_main()`, preserving the original error while surfacing cleanup failure; add regression and checker assertions.
3. Continue the remaining caller-backed WAN/network/router-state defects after the build result is reconciled.
4. Continue distinct PID 1/service-lifecycle items only where a concrete unchecked failure path is proven.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
