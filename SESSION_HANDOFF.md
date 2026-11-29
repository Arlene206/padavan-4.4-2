## 2026-11-29 — Enforce RFC 8415 DHCPv6 DUID payload bounds

- Parent main SHA: `2ce73987a4ff6c3788f88d01af83b16d005d82b1`. The new atomic source/test/checker slice changes the shared DUID payload rule from a bare two-byte type to a 16-bit type plus the RFC-required 1–128 identifier octets (3–130 bytes total). Status Code continues to require only its two-byte code.
- Regression coverage now rejects 0, 1, 2 and 131-byte DUID payloads and accepts the 3-byte minimum and 130-byte maximum. The exact-head udhcpc and XY-C1 runs for this follow-up are pending; do not claim firmware completion until Build XY-C1, TRX output verification and artifact upload pass on one SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the LAN DHCP checker correction: `a788d99f29a466f6d2cc8a93bdb29d2428d17f74`; the preceding AP→router implementation is `a788d99f29a466f6d2cc8a93bdb29d2428d17f74`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Startup protocol and backup inventory were restored once; do not repeat bootstrap/audits of completed work.
- AP→router stop implementation `a788d99f29a466f6d2cc8a93bdb29d2428d17f74` was committed atomically with the source contract and docs. Exact-head WAN DHCP callback workflow `#46279680353` FAIL was solely in the new checker assertion at line 509: its no-space literal did not match the helper's space-preserving `compact()`. The corrected assertion is validated against the current source, but needs a fresh exact-head Actions run.
- At the time of the previous checkpoint, XY-C1 `#46279680217`, NVRAM `#46279680274`, HTTPD `#46279680301`, Process inventory `#46279680348`, WAN route `#46279680312`, DNSMasq `#46279680293`, and Process fail-closed `#46279680309` were still pending/in progress. Recheck exact runs for the new checker commit before attributing any pass.
- Earlier XY-C1 `#46277417435` on `e75dcc40649e0bbae719142a305ee0efe0ac7272` passed Build, TRX and artifact upload; historical only.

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

- Parent `2ce73987a4ff6c3788f88d01af83b16d005d82b1`: udhcpc event-script regression #46279081123 PASS; DHCPv6 client wait timestamp #46279081160 PASS; Process inventory #46279081109 PASS. NVRAM #46279081168, USB storage #46279081119 and XY-C1 #46279081170 were IN_PROGRESS at the last exact-head check. The DUID-bound follow-up requires fresh exact-SHA Actions.

- Wireless guest schedule parser `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`: iNIC #46273310062, AI handoff #46273310038, MiniUPnP #46273310016, NVRAM #46273310056 and Process #46273310079 PASS. XY-C1 #46272333158 predates that parser.
- Networkmap lifecycle product source `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: Networkmap source/C regressions PASS on `d87814f0407d7d4b31df9b3f404d06bea081dfbb`; XY-C1 #46274151194 PASS on exact product source with Build/TRX/artifact all PASS.
- DHCPv4 rebinding DHCPDECLINE source `7b63da7555903b54b72933d27f1effc0639d5a1d`: udhcpc #46275271005 PASS; XY-C1 #46275270887, NVRAM #46275270845, Process #46275270865 and USB hotplug #46275270804 PASS.
- WAN DHCP lease-duration alignment `f516200d00808826368607ce896e1cbc9d316379`: shared default/min/max constants and one-hour fallback when option 51 is absent. WAN DHCP callback #46276598127 PASS and XY-C1 #46276598173 PASS on exact SHA `a7117185580fe6d873c2b8a19f7a569fbc8a4b4f`. NVRAM transaction audit #46276249458 later completed PASS on `f516200d...`.
- HTTPD security contract correction `155b97a22e43cd32955c7f92717f4b7d1f0ea380` updates the stale LAN default-duration assertion. AI handoff #46276874953, MiniUPnP #46276874912 and HTTPD security #46276875042 were IN_PROGRESS when last checked.
- DHCPv6 nested TLV/IAADDR lifetime correction is THIS COMMIT. Require exact-head udhcpc source regression and XY-C1 Build/TRX/artifact verification before claiming L3. L4 physical-router/hardware runtime remains NOT VERIFIED.
## Active task

The RFC 8415 DUID payload bound fix is the current source slice; exact-head udhcpc regression and XY-C1 Build/TRX/artifact verification are the immediate gate. After verifying, continue the LAN DHCP leasefail/live-transition P1 review already identified in the prior handoff; avoid repeating completed deconfig, lease-clock and DHCPv6 TLV work.

## Exact first action for the next GPT

Fetch live `main` and check exact-head Actions for the DUID-bound commit. Confirm GNU89/Werror ASan/UBSan tests and source contracts pass; inspect XY-C1 Build, TRX verification and artifact upload at useful checkpoints. Recheck parent jobs still pending on `2ce73987a4ff6c3788f88d01af83b16d005d82b1` only if useful, then continue LAN DHCP leasefail/live-transition analysis. The frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
