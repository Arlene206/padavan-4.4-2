## 2026-11-29 — Bound DHCPv6 TLV traversal and honor IAADDR lifetimes

- Parent main SHA: `155b97a22e43cd32955c7f92717f4b7d1f0ea380`. DHCPv6 option lookup and event-script parsing advanced past a TLV and then read the next option's length to update the remaining byte count. This could read beyond a final TLV; event-script parsing also read IAADDR/IAPREFIX fields without validating their full declared payload.
- This atomic source/test/checker commit uses bounded TLV-size calculation, validates nested payloads, decodes lifetimes from network byte order, discards zero-valid and preferred>valid addresses, corrects IAPREFIX offsets, and preserves 1–15 second lifetimes rather than extending them to 16 seconds. If no IAADDR in the Reply is usable, the client deconfigures and restarts discovery.
- GNU89/Werror ASan/UBSan regression cases and exact-source contracts added; exact-head Actions pending.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch `main`.
- Parent main SHA: `155b97a22e43cd32955c7f92717f4b7d1f0ea380`; fetch live main to resolve this commit's SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Startup protocol and backup branch inventory restored once; do not repeat bootstrap work.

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

- Wireless guest schedule parser `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`: iNIC #46273310062, AI handoff #46273310038, MiniUPnP #46273310016, NVRAM #46273310056 and Process #46273310079 PASS. XY-C1 #46272333158 predates that parser.
- Networkmap lifecycle product source `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: Networkmap source/C regressions PASS on `d87814f0407d7d4b31df9b3f404d06bea081dfbb`; XY-C1 #46274151194 PASS on exact product source with Build/TRX/artifact all PASS.
- DHCPv4 rebinding DHCPDECLINE source `7b63da7555903b54b72933d27f1effc0639d5a1d`: udhcpc #46275271005 PASS; XY-C1 #46275270887, NVRAM #46275270845, Process #46275270865 and USB hotplug #46275270804 PASS.
- WAN DHCP lease-duration alignment `f516200d00808826368607ce896e1cbc9d316379`: shared default/min/max constants and one-hour fallback when option 51 is absent. WAN DHCP callback #46276598127 PASS and XY-C1 #46276598173 PASS on exact SHA `a7117185580fe6d873c2b8a19f7a569fbc8a4b4f`. NVRAM transaction audit #46276249458 later completed PASS on `f516200d...`.
- HTTPD security contract correction `155b97a22e43cd32955c7f92717f4b7d1f0ea380` updates the stale LAN default-duration assertion. AI handoff #46276874953, MiniUPnP #46276874912 and HTTPD security #46276875042 were IN_PROGRESS when last checked.
- DHCPv6 nested TLV/IAADDR lifetime correction is THIS COMMIT. Require exact-head udhcpc source regression and XY-C1 Build/TRX/artifact verification before claiming L3. L4 physical-router/hardware runtime remains NOT VERIFIED.
## Active task

The DHCPv6 nested TLV and IAADDR lifetime source/test/checker slice is implemented in THIS COMMIT; exact-head regression and firmware verification are pending. The LAN DHCP leasefail/live transition work remains open and is the next P1 candidate after this verification.

## Exact first action for the next GPT

Resolve THIS COMMIT's exact main SHA and fetch the udhcpc-script-status and XY-C1 runs. Confirm GNU89/Werror ASan/UBSan coverage for truncated TLV, zero lifetime, preferred>valid and 1–15 second lifetimes; require Build XY-C1, TRX verification and artifact upload on the same exact SHA. Also check HTTPD run #46276875042 on `155b97a22e43cd32955c7f92717f4b7d1f0ea380`. Then inspect LAN DHCP leasefail/live transitions without repeating completed deconfig or lease-clock work.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
