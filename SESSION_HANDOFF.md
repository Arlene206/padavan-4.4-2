## 2026-11-29 — Parse full-width DHCPv6 option fields

- Parent main SHA: `f0ab027123014ee46932c79d29e9d0dd74da25e8`. RFC 8415 section 21.1 defines both option code and option length as 16-bit fields. The previous hardening rejected nonzero high bytes and narrowed received nested lengths to one byte, rejecting unknown options and payloads over 255 bytes.
- The production TLV validator, lookup/copy path, event exporter, IAADDR scan and cached IA_NA retransmission now use shared 16-bit network-order accessors. Regression fixtures accept unknown code 0x0102 and a 256-byte payload, and reject the truncated form.
- Exact-head udhcpc and XY-C1 verification are pending; do not claim firmware completion without Build XY-C1, TRX verification and artifact upload on the same SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; XY-C1 trigger correction is based on `dc6a3c8972fd7d01b5d6a3c5c2ad862f74a01d2c`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Bootstrap and backup inventory were restored once; do not repeat those audits.
- Guest schedule cross-day policy fix commit `dc6a3c8972fd7d01b5d6a3c5c2ad862f74a01d2c` passed exact-head iNIC signal lifecycle run `#46281050502`, including GNU89 checked schedule regression and source contract. XY-C1 did not trigger because the push filter omitted the included production header `wireless_guest_schedule_policy.h`; this checkpoint fixes that filter and adds a detector unit test.
- Full-width DHCPv6 TLV parser commit `93cad03096ab15100f2d5e421bd6445b3075424e`: exact-head udhcpc `#46280370664`, DHCPv6 wait timestamp `#46280370706`, MiniUPnP `#46280370633`, USB storage `#46280370623`, Process inventory `#46280370626` and AI handoff `#46280370616` PASS. XY-C1 `#46280370722` remained in progress at its last check.
- Parent head `dc6a3c8972fd7d01b5d6a3c5c2ad862f74a01d2c` iNIC validation passed. The new workflow/test commit must trigger a fresh XY-C1 Build/TRX/artifact run. Physical RT3352 recovery remains L4 NOT VERIFIED.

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

- Guest schedule cross-day correction: exact-head iNIC run `#46281050502` PASS, including the GNU89 checked schedule test and source contract. It predates the XY-C1 trigger correction.
- The XY-C1 run was not scheduled for `dc6a3c8972fd7d01b5d6a3c5c2ad862f74a01d2c` because the changed production header was missing from the workflow `paths` filter; the path-filter fix adds a contract test and must be validated by an exact-head workflow-file-triggered build.
- Full-width DHCPv6 TLV parser: exact-head udhcpc `#46280370664` and DHCPv6 wait timestamp `#46280370706` PASS on `93cad03096ab15100f2d5e421bd6445b3075424e`; its XY-C1 run `#46280370722` was still in progress at last check.
- No physical RT3352 L4 validation is claimed.

## Active task

The weekly guest AP schedule cross-day fix is committed and its exact-head iNIC regression passed. The XY-C1 workflow had a production-input trigger gap for the newly included schedule header; this commit adds the missing path filter and a unit test. Next require the exact-head XY-C1 workflow to build, verify TRX and upload its artifact; then continue the next independent P1 stability task.

## Exact first action for the next GPT

Fetch live `main`, then inspect the XY-C1 Firmware Validation run created by the `xy-c1-firmware-validation.yml` path-filter commit. Require detector tests, Build XY-C1, TRX verification and artifact upload to PASS on the same SHA. If no XY run exists, inspect the workflow event/path filter rather than assuming build success. Keep the frozen backup untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
