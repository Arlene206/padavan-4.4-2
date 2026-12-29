# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `a5d3358af6bbf39331b5d0447b56cb4642ad6401` (`test(wan): preserve PPPoE checker diagnostic literal`). Always fetch live `main`; never assume this parent is still HEAD.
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
- On PPPoE startup errno SHA `ca3ecc97188980dde31dc97e929213e3364e7523`, WAN route #52566154548, WAN DHCP #52566154047, AI docs #52566153981, and many independent checks passed, including process lifecycle inventory #52566153559 and MiniUPnP/IPv6/APCLI/WAN IPv4/AP-mode/NVRAM tests.
- Firewall Startup #52566154098, USB modem identity #52566154011, Process lifecycle regression #52566154036, and XY-C1 #52566154055 all stopped at the same false source-check failure in `check_modem_wan_start_status.py`: the normalized C token stream preserves spaces inside string literals, but the checker incorrectly expected `"PPPoepassthroughstartupincomplete(status=%d)"`. The actual source literal is `"PPPoE passthrough startup incomplete (status=%d)"`. The GNU89 tests preceding this final checker all passed; this is a checker-contract mismatch, not evidence of a product compile/runtime defect.
- Wireless DBDC #52566154115 was IN_PROGRESS for both board jobs at the last poll.
- The preceding XY-C1 attempt on SHA `7899f53...` had failed on the earlier IPTV checker mismatch. The current checker correction must be followed by fresh exact-head host and firmware checks.
- No same-SHA XY-C1 Build/TRX/artifact PASS is yet established for the current WAN source changes. The latest checker-only correction at SHA `a5d3358af6bbf39331b5d0447b56cb4642ad6401` has exact-head Actions queued at the last poll. The system-control errno change in this checkpoint needs its own exact-head host and firmware runs.
- No physical-router L4 validation is claimed; no local checkout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Actions for this system-control errno fix and the preceding WAN IPTV/PPPoE fixes; inspect any failed job log before editing.
2. Verify XY-C1 Build/TRX/artifact on one identical production-source SHA, and separately verify DBDC Build/TRX/artifact on its own exact same SHA. Do not infer L3 from host checks.
3. Continue the P1 network/WAN/router-state review from the roadmap, tracing raw negative status through cleanup, logging and event-result aggregation.
4. Continue distinct RC/PID 1 and service-lifecycle defects only when a concrete unchecked failure path is demonstrated; do not reopen completed APCLI/AP/WDS/VPN slices without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
