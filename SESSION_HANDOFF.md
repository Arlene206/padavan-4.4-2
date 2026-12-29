# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `8085248f88e8f56a27c6dbfbe3eb04d468a50340` (`docs: restore mandatory handoff checkpoint contract`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Fetch it before every write, create the complete Git tree/commit atomically, and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable.
- PR #1 is closed; its valid CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- The WDS first-error startup/rollback slice is implemented for both radio bands. Each configured VIF is attempted, the first normalized interface-UP or bridge-attach failure is retained, cleanup preserves its own first error, and the public result restores the primary errno.
- WDS bridge-only locals are conditionally declared for non-RT3352-MII builds. Host policy/source contracts passed on the current descendants. XY-C1 and DBDC Build/TRX/artifact runs passed for the WDS product-source commit `722edf694c34b7af28f232c0923a3ffe37c58e18`; this is evidence for that firmware source tree, not automatically for later unrelated product-source changes.
- The subsequent WAN slice fixes a real status/errno gap: `start_wan_internal()` now clears errno before `launch_viptv_wan()`, captures a first negative `-1/errno` failure immediately, and still continues independent core-WAN startup work. The regression covers ENETDOWN retention across later errno clobbering and EIO fallback.
- The IPTV errno source checker now compares normalized C tokens for call → capture → status merge → diagnostic order.
- The next WAN fix closes a second first-error gap: the final `set_passthrough_pppoe(1)` call previously merged its status without snapshotting raw `-1/errno`. It now clears/captures errno into the existing WAN first-failure slot before diagnostics and final return. A GNU89 regression covers `ECONNREFUSED` surviving later `EBUSY` clobbering plus the errno-less `EIO` fallback; Firewall path filters now include the test file.

## Verification boundary

- SHA `8085248f88e8f56a27c6dbfbe3eb04d468a50340`: AI handoff documentation #52565535780 PASS.
- On PPPoE startup errno SHA `ca3ecc97188980dde31dc97e929213e3364e7523`, WAN route #52566154548, WAN DHCP #52566154047, AI docs #52566153981, and many independent checks passed, including process lifecycle inventory #52566153559 and MiniUPnP/IPv6/APCLI/WAN IPv4/AP-mode/NVRAM tests.
- Firewall Startup #52566154098, USB modem identity #52566154011, Process lifecycle regression #52566154036, and XY-C1 #52566154055 all stopped at the same false source-check failure in `check_modem_wan_start_status.py`: the normalized C token stream preserves spaces inside string literals, but the checker incorrectly expected `"PPPoepassthroughstartupincomplete(status=%d)"`. The actual source literal is `"PPPoE passthrough startup incomplete (status=%d)"`. The GNU89 tests preceding this final checker all passed; this is a checker-contract mismatch, not evidence of a product compile/runtime defect.
- Wireless DBDC #52566154115 was IN_PROGRESS for both board jobs at the last poll.
- The preceding XY-C1 attempt on SHA `7899f53...` had failed on the earlier IPTV checker mismatch. The current checker correction must be followed by fresh exact-head host and firmware checks.
- No same-SHA XY-C1 Build/TRX/artifact PASS is yet established for the current WAN source changes. No physical-router L4 validation is claimed; no local checkout/toolchain is available.

## Exact first action for the next GPT

1. Poll exact-head Actions after this checker correction; verify Firewall, USB modem, Process lifecycle, WAN and XY-C1 jobs progress beyond the corrected final source assertion. Inspect each failing job's actual traceback.
2. Verify XY-C1 Build, TRX verification and artifact upload on one identical product-source SHA. DBDC Build/TRX/artifact must also be checked on its own exact same SHA.
3. Patch the caller-backed `restart_all_sysctl()` first-errno gap for `set_passthrough_pppoe(1)`: clear/capture raw `-1/errno`, restore it before return after APP_SMBD work, and add a GNU89 regression + checker contract.
4. Continue other independent WAN/router lifecycle consumers only when a concrete unchecked `-1/errno` operation and downstream errno-clobber path are found.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
