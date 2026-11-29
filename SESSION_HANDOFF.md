## 2026-11-29 — Fail closed on iNIC health-check radio disable

- Parent main SHA: `1df824988d7f239830070c893a768c7d5c28e7ed`. In `check_inic_mii_rebooted()`, the NVRAM-disabled branch called `iwpriv RadioOn=0` directly and skipped `phy_isolate_inic(1)`. That violated the documented RT3352 MII isolation boundary: radio-off alone does not guarantee that the iNIC switch port is isolated.
- The health check now uses the shared `wireless_inic_radio_transition(0, ...)` sequence, which isolates first, attempts power-off even if isolation fails, and publishes disabled state only after successful hardware steps. Existing policy tests cover the order and failure case; iNIC and wireless-radio source checkers pin the shared transition.
- Exact-head GNU89/Werror policy tests, source contracts, and XY-C1 Build/TRX/artifact are pending. Do not claim firmware success until all firmware steps pass on one SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; this source slice is based on `1df824988d7f239830070c893a768c7d5c28e7ed`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- D6 DHCPv6 event-script status propagation / DECONFIG_PENDING fix passed BusyBox GNU89/Werror ASan/UBSan and source checker on `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64`; roadmap-cap correction is `1df824988d7f239830070c893a768c7d5c28e7ed`.
- Earlier iNIC lifecycle/signal and MiniUPnP checks passed on their recorded exact SHAs; this radio-health integration change requires fresh exact-head workflows.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Validated the wireless guest schedule date mask and HHMMHHMM fields before parsing. Malformed schedules preserve the historical unrestricted fallback; the shared parser is used by both iNIC recovery and the legacy radio time check. The GNU89/Werror ASan/UBSan regression covers non-binary day masks, non-digit fields and out-of-range hours/minutes (commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`).
- WAN DHCP bound callbacks now publish the same effective lease duration BusyBox uses internally, including its one-hour default when DHCP option 51 is absent. Shared default/minimum/maximum constants are in `dhcp_lease_policy.h`; the LAN callback policy aliases them, and a regression/source contract validates exact callback publication (commit `f516200d00808826368607ce896e1cbc9d316379`).
- DHCPv4 ARP-conflict DECLINE during REBINDING now uses the server identifier from the ACK being declined and preserves it across DECLINE_PENDING retries (commit `7b63da7555903b54b72933d27f1effc0639d5a1d`).
- Serialized networkmap start/stop/restart with one cross-process lifecycle lock in product commit `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`. The ABSENT/start and running/refresh paths are protected by the same lock; the internal restart helper does not recursively acquire it. Added lock-path and fork-based exclusion regressions plus workflow/checker integration.
- Corrected two source-checker-only contract defects in commits `4685661015ddf8379c4385f9ac8b82beb7d0ad15` and THIS COMMIT: wrapper signature lookups now match split return-type lines, and the lifecycle-lock path constant is checked in the header rather than the C test.
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- Prior D6 exact-head checks on `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64`: BusyBox, wait timestamp, Process inventory, USB and MiniUPnP passed. AI docs failure was corrected by roadmap cap commit `1df824988d7f239830070c893a768c7d5c28e7ed`; AI handoff-docs #46281620388 succeeded. XY-C1/p910nd #46281620397 was pending at last poll.
- The current iNIC force-disable slice requires exact-head iNIC signal, wireless-radio policy and XY-C1 Build/TRX/artifact verification.

## Active task

The iNIC health-check force-disable path now shares the fail-closed radio transition instead of bypassing switch-port isolation. Verify iNIC signal and wireless-radio-state workflows plus exact-head XY-C1 Build/TRX/artifact. Then continue the next independent stability item; do not redo D6 status/TLV work or prior iNIC lifecycle audits.

## Exact first action for the next GPT

Fetch exact-head Actions for the iNIC force-disable commit. Require wireless-radio policy C tests (isolate-before-power-off and isolation-failure still powers off), iNIC source contract, AI handoff, and XY-C1 Build/TRX/artifact on one SHA. If XY-C1 is pending, proceed with an independent userland stability slice. Frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
