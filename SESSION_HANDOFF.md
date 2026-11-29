## 2026-11-29 — Compact the iNIC roadmap row after exact AI-doc failure

- Exact-head AI docs `#46281573093` failed because `REFACTOR_ROADMAP.md` was 131,158 bytes, 86 bytes above the 128 KiB hard limit. The earlier attempt on parent `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7` had the same cause. Condensed the iNIC row; current file size is 130055 bytes.
- The independent DHCPv6 checker correction commit `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64` passed exact-head udhcpc `#46281573169`, Process lifecycle `#46281573210`, MiniUPnP `#46281573118`, and DHCPv6 wait timestamp `#46281573154`.
- XY-C1 `#46281573149` was IN_PROGRESS (cross-build job `#141404732870`); NVRAM `#46281573094` and USB `#46281573087` were IN_PROGRESS at last poll. No L3/L4 result is inferred.

## 2026-11-29 — Correct DHCPv6 retry source-check boundary

- Parent main SHA: `f9a1cfb966eaa6b3f521d23fe697fc5a143467b7`. BusyBox udhcpc run `#46281396825` compiled successfully and its GNU89/Werror ASan/UBSan retry-policy fixture passed; the source-check step failed only because its extracted D6 Reply slice excluded the `state = BOUND;` marker that the ordering assertion searched for.
- Corrected the checker slice boundary, added a source contract that every D6 script invocation captures its return status, removed a duplicate comment and avoided logging an already-pending cleanup as a fresh failure. The D6 retry implementation is otherwise unchanged.
- The exact-head udhcpc rerun and XY-C1 Build/TRX/artifact are pending. Do not claim firmware success until all build, TRX and artifact steps pass on one SHA.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live parent main: `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave untouched.
- Bootstrap and backup inventory were restored once; do not repeat those audits.
- DHCPv6 event-script status/DECONFIG_PENDING fix and its checker correction are committed; exact udhcpc `#46281573169` PASS, including GNU89/Werror ASan/UBSan and source contracts.
- Exact-head Process inventory `#46281573210`, MiniUPnP `#46281573118`, and DHCPv6 wait timestamp `#46281573154` PASS. AI docs `#46281573093` failed only because the roadmap exceeded its size limit by 86 bytes; this checkpoint reduces it to 130055 bytes and triggers a fresh docs run.
- XY-C1 `#46281573149` job `#141404732870` was still building; require Build, TRX and artifact success before claiming L3. NVRAM `#46281573094` and USB `#46281573087` were still in progress at last poll.
- Weekly guest schedule cross-day correction and XY-C1 production-header trigger fix remain in parent history. Physical RT3352 recovery is L4 NOT VERIFIED.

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

- DHCPv6 script status/DECONFIG_PENDING source correction: exact-head udhcpc run `#46281573169` PASS on `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64`, including GNU89/Werror/ASan/UBSan and source-integration assertions.
- Exact-head Process inventory `#46281573210`, MiniUPnP `#46281573118` and DHCPv6 wait timestamp `#46281573154` PASS.
- AI handoff `#46281573093` failed only due roadmap size (131,158 > 131,072 bytes); this checkpoint reduces the file below the limit. Fresh AI-doc run still required.
- XY-C1 `#46281573149` was in progress; verify Build XY-C1, TRX output and artifact upload on a single SHA. NVRAM `#46281573094` and USB `#46281573087` remained in progress at last poll.
- No physical RT3352 L4 validation is claimed.

## Active task

The DHCPv6 event-script retry correction and its source checker now pass exact-head udhcpc GNU89/Werror/ASan/UBSan. The AI handoff validator exposed a repeated 86-byte roadmap limit overrun; the iNIC matrix entry is compacted in this docs correction. Recheck exact-head AI docs, XY-C1 Build/TRX/artifact, NVRAM and USB; while any remains pending, continue independent stability investigation.

## Exact first action for the next GPT

Fetch live `main` and inspect the fresh AI handoff run triggered by this roadmap compaction. Require byte-limit/governance/archive checks to pass. Re-poll XY-C1 `#46281573149` and require Build XY-C1, TRX verification and artifact upload on one exact SHA; also recheck NVRAM `#46281573094` and USB `#46281573087`. Keep the frozen backup untouched and proceed with independent source work while checks are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
