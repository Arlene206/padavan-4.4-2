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

- On SHA `7899f53dff40ba8e5629f74434f72c637a50e69c`, the IPTV checker correction was verified by Firewall Startup #52565059952: PASS, and USB modem identity #52565059942: PASS. WAN route #52565059975, WAN DHCP callback #52565060383 and Process lifecycle regression #52565059930: PASS.
- The mandatory handoff wording was corrected on SHA `8085248f88e8f56a27c6dbfbe3eb04d468a50340`; exact-head AI handoff documentation #52565535780: PASS. Other unrelated MiniUPnP and 802.1x jobs on this docs-only SHA also passed.
- XY-C1 #52565059871 was still IN_PROGRESS on the product-equivalent SHA `7899f53...` at the last poll. The older XY-C1 run #52564395766 on `fa57fb9...` failed only at the former whitespace-sensitive IPTV source checker after the GNU89 policy tests and earlier source checks passed; the checker correction subsequently passed Firewall and USB exact-head jobs. No product compile failure was established by that old run.
- Wireless DBDC run #52564396344 on `fa57fb9...` remained IN_PROGRESS for both board builds at last poll. It predates the latest WAN edits and is not evidence for the current product tree.
- The latest WAN passthrough change requires fresh exact-SHA host regression runs and XY-C1 Build/TRX/artifact verification on the same source SHA before L3 can be claimed. The WDS-only L3 evidence on `722edf694c34b7af28f232c0923a3ffe37c58e18` does not transfer to the later WAN changes.
- No physical-router L4 validation is claimed. No local checkout/toolchain was available, so no local GNU89 or full firmware build is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and poll host/WAN Actions attached to the newest exact SHA. Diagnose any failure from its job log before editing.
2. Verify XY-C1 Build, TRX verification and artifact upload on one identical product-source SHA. Do not infer L3 from host tests or an earlier product SHA.
3. Continue the caller audit for `set_passthrough_pppoe(1)` in system-control refresh and other WAN/router transitions; preserve first errno only where the operation can return raw negative status.
4. Continue distinct P1 RC/PID 1, service-lifecycle and network/router-state defects from the roadmap; do not reopen closed APCLI/AP/WDS/VPN slices without new caller-backed evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
