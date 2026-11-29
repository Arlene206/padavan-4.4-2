## 2026-11-29 — Send DHCPDECLINE to the server that issued a rebinding ACK

- Parent main SHA: `d87814f0407d7d4b31df9b3f404d06bea081dfbb`. In `udhcpc`, a REBINDING DHCPACK can be accepted from a different server, but an ARP-conflict DHCPDECLINE was still populated with the previous lease's `server_addr`. The new atomic source/test/checker slice uses the ACK's effective server ID for the initial DECLINE and any `DECLINE_PENDING` retry.
- The helper preserves normal selected-server behavior and address-less initial offer compatibility. The regression covers alternate rebinding server identity and address-less offer identity; exact-head udhcpc and XY-C1 Actions for THIS COMMIT are pending.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Parent main SHA: `d87814f0407d7d4b31df9b3f404d06bea081dfbb`; fetch live main to resolve the resulting commit SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- Startup protocol and branch inventory were restored once; do not repeat bootstrap work or completed audits without new evidence.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup.
- Added GNU89 restore-policy regression cases and source-integration assertions in `scripts/check_dev_init_boot.py`.
- Corrected the checker whitespace assertion in `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`.
- Validated the wireless guest schedule date mask and HHMMHHMM fields before parsing. Malformed schedules preserve the historical unrestricted fallback; the shared parser is used by both iNIC recovery and the legacy radio time check. The GNU89/Werror ASan/UBSan regression covers non-binary day masks, non-digit fields and out-of-range hours/minutes (commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`).
- Serialized networkmap start/stop/restart with one cross-process lifecycle lock in product commit `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`. The ABSENT/start and running/refresh paths are protected by the same lock; the internal restart helper does not recursively acquire it. Added lock-path and fork-based exclusion regressions plus workflow/checker integration.
- Corrected two source-checker-only contract defects in commits `4685661015ddf8379c4385f9ac8b82beb7d0ad15` and THIS COMMIT: wrapper signature lookups now match split return-type lines, and the lifecycle-lock path constant is checked in the header rather than the C test.
- Corrected the unrelated firmware-flash scope in `scripts/check_process_lifecycle_integration.py` in `172210dedcc34df28e250574547fc381d241b4d1`: use its brace/comment/string-aware `c_function_body()` helper rather than a broad slice that included later notification-dispatch code.

## Verification boundary

- Wireless guest schedule grammar commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`: exact-head iNIC signal/lifecycle #46273310062 PASS; AI handoff contract #46273310038 PASS; MiniUPnP descriptor bounds #46273310016 PASS; NVRAM boundary #46273310056 PASS; Process lifecycle inventory #46273310079 PASS.
- Guest schedule parser's product-source L3 is not claimed: XY-C1 #46272333158 was for parent SHA `70c8b98d851955c0006b127a1e25252422f0a2ca`, preceding that parser.
- Networkmap lifecycle product commit `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: Networkmap exact-head source/regression #46274654677 PASS on descendant `d87814f0407d7d4b31df9b3f404d06bea081dfbb`; all GNU89/Werror ASan/UBSan C regressions, fork-based lock test and source contracts PASS. AI handoff #46274654572 PASS and MiniUPnP select bounds #46274654568 PASS on the same exact main SHA `d87814f0407d7d4b31df9b3f404d06bea081dfbb`.
- XY-C1 #46274151194 PASS on exact product-source SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: Build XY-C1 PASS, TRX output verification PASS, artifact upload PASS. This verifies the networkmap RC integration on that product source.
- The new DHCPDECLINE rebinding-server correction is in THIS COMMIT and needs exact-head udhcpc workflow, plus XY-C1 Build/TRX/artifact on a source SHA containing this DHCP change, before claiming L3.
- L4 physical-router/hardware runtime remains NOT VERIFIED.
## Active task

Continue the P1 whole-repository stability queue in `REFACTOR_ROADMAP.md`, prioritizing confirmed security or severe runtime faults. Do not repeat completed DHCP self-pipe, DHCP lease-clock/persistence, WSDD2, USB hotplug, Process inventory, MiniUPnP bounds, storage-time parser, SCUT crontab, WAN first-error, factory EEPROM exact-read, shared MTD read-status, wireless guest schedule grammar, or networkmap lifecycle serialization. Keep the remaining LAN DHCP leasefail/live transition work separate from this targeted rebinding DECLINE fix.

## Exact first action for the next GPT

Resolve THIS COMMIT's exact main SHA, fetch its `udhcpc-script-status-stability` run and check the XY-C1 run triggered by the DHCP source change. Require the new policy regression and source checker to PASS, and Build XY-C1, TRX output verification and artifact upload to PASS on one exact product-source SHA. Then resume the next concrete P1 stability defect outside the just-completed networkmap and DHCP rebinding DECLINE slices.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
