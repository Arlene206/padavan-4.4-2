## 2026-11-29 — Parse full-width DHCPv6 option fields

- Parent main SHA: `f0ab027123014ee46932c79d29e9d0dd74da25e8`. RFC 8415 section 21.1 defines both option code and option length as 16-bit fields. The previous hardening rejected nonzero high bytes and narrowed received nested lengths to one byte, rejecting unknown options and payloads over 255 bytes.
- The production TLV validator, lookup/copy path, event exporter, IAADDR scan and cached IA_NA retransmission now use shared 16-bit network-order accessors. Regression fixtures accept unknown code 0x0102 and a 256-byte payload, and reject the truncated form.
- Exact-head udhcpc and XY-C1 verification are pending; do not claim firmware completion without Build XY-C1, TRX verification and artifact upload on the same SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; this source slice is based on `f0ab027123014ee46932c79d29e9d0dd74da25e8`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Bootstrap and backup inventory were restored once; do not repeat those audits.
- AP→router DHCP client stop and its source-checker correction are in parent history. WAN DHCP callback #46279857292 was running at the last poll; WAN route checker #46280008559 and AI handoff #46280008557 passed; XY-C1 #46280008563 remained in progress.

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

- Parent `f0ab027123014ee46932c79d29e9d0dd74da25e8`: WAN route checker #46280008559 PASS and AI handoff #46280008557 PASS. WAN DHCP callback #46279857292 was still pending; XY-C1 #46280008563 IN_PROGRESS. The new DHCPv6 parser slice requires fresh exact-SHA checks.
- Earlier DUID-bound commit `e099820bb72f9ed0c5b24098ee5ffae1b5e94e41`: udhcpc #46279443150 PASS, AI handoff #46279442587 PASS and MiniUPnP #46279442580 PASS; XY-C1 #46279442560 remained in progress at its last checkpoint.

## Active task

The full-width DHCPv6 TLV parser correction is the current source slice; validate it on exact-head udhcpc and XY-C1 Build/TRX/artifact. After this gate, resume LAN DHCP leasefail/live-transition work, incorporating the AP→router process-stop correction already landed. Avoid repeating DHCPv6 TLV lifetime/DUID and AP→router work.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-head udhcpc, AI handoff and XY-C1 Actions for the full-width parser commit. Require GNU89/Werror ASan/UBSan coverage for unknown 16-bit code, 256-byte and truncated payloads; require Build XY-C1, TRX verification and artifact upload on one SHA. Then continue LAN DHCP leasefail/live transitions. Keep the frozen backup untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
