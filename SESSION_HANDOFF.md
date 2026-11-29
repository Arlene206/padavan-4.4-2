## 2026-11-29 — Correct DHCPv6 retry source-check boundary

- Parent main SHA: `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7`. BusyBox udhcpc run `#46281396825` compiled successfully and its GNU89/Werror ASan/UBSan retry-policy fixture passed; the source-check step failed only because its extracted D6 Reply slice excluded the `state = BOUND;` marker that the ordering assertion searched for.
- Corrected the checker slice boundary, added a source contract that every D6 script invocation captures its return status, removed a duplicate comment and avoided logging an already-pending cleanup as a fresh failure. The D6 retry implementation is otherwise unchanged.
- The exact-head udhcpc rerun and XY-C1 Build/TRX/artifact are pending. Do not claim firmware success until all build, TRX and artifact steps pass on one SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; this correction is based on `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched. Bootstrap/backup inventory were restored once.
- Parent `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7` exact-head: BusyBox udhcpc `#46281396825` FAILED at its source-contract step after its GNU89/Werror ASan/UBSan fixture PASS; XY-C1 `#46281396676` was IN_PROGRESS; AI handoff `#46281396646`, USB `#46281396657`, NVRAM `#46281396699`, process inventory `#46281396664`, wait timestamp `#46281396712`, and MiniUPnP `#46281396744` were queued/in progress at last poll.
- Full-width DHCPv6 parser parent `93cad03096ab15100f2d5e421bd6445b3075424e`: udhcpc `#46280370664`, wait timestamp `#46280370706`, MiniUPnP `#46280370633`, USB `#46280370623`, Process inventory `#46280370626` and AI handoff `#46280370616` PASS.
- Weekly guest schedule cross-day fix and its XY-C1 trigger path correction remain in parent history. Physical RT3352 recovery is L4 NOT VERIFIED.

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

- Parent `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7`: BusyBox udhcpc `#46281396825` FAILED only in source-contract slice assertion after compile/policy fixture PASS. XY-C1 `#46281396676` was IN_PROGRESS; AI handoff `#46281396646`, USB `#46281396657`, NVRAM `#46281396699`, Process inventory `#46281396664`, DHCPv6 wait timestamp `#46281396712` and MiniUPnP `#46281396744` were queued/in progress at last poll. The correction commit requires fresh exact-SHA checks.
- Full-width DHCPv6 parser parent `93cad03096ab15100f2d5e421bd6445b3075424e`: udhcpc `#46280370664`, wait timestamp `#46280370706`, MiniUPnP `#46280370633`, USB `#46280370623`, Process inventory `#46280370626` and AI handoff `#46280370616` PASS.

## Active task

The D6 event-script status propagation / DECONFIG_PENDING implementation is committed. Correct and rerun its source checker, then verify exact-head BusyBox and XY-C1 Build/TRX/artifact. Once green, resume the separate LAN DHCP leasefail/live-transition issue. Do not redo full-width TLV parsing, DUID bounds or the already-tested deconfig retry policy.

## Exact first action for the next GPT

Fetch exact-head Actions for the D6 source-check boundary correction. Require BusyBox GNU89/Werror ASan/UBSan and source contracts to PASS; require XY-C1 Build, TRX verification and artifact upload on one SHA. Then resume independent LAN DHCP leasefail/live-transition work. Frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
