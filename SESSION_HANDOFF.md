## 2026-11-29 — Serialize AP DHCP hostname snapshot and publication

- Parent main SHA: `09e8cd444b3f087074aa1d7814940d568e45f9e0`. AP DHCP hostname refresh read the temporary address/domain snapshot before acquiring `DNSMASQ_HOSTNAME_LOCK_FILE`. A queued PID 1 refresh could stage lease A, wait while a newer BOUND callback published lease B, then overwrite `/etc/hosts`, `/etc/hostname` and kernel names with stale lease A.
- `update_hosts_ap()` now acquires the hostname lock before reading the two-key NVRAM snapshot and holds it through staged file replacement and kernel-name publication. Its internal publisher accepts the already-held descriptor so the lock is not recursively acquired or released by the helper. BOUND/RENEW and PID 1 retry paths now use this serialized current-tuple publisher.
- LAN deconfig publishes its restored static host identity only after route/address/resolver cleanup and the static DHCP metadata transaction succeed. A host publication failure returns to BusyBox `DECONFIG_PENDING`, retaining callback retry instead of committing incomplete host state. `scripts/check_lan_dhcp_deconfig.py` pins lock → snapshot → file/kernel publish → unlock and metadata → host publish → callback-success ordering.
- Exact-head WAN DHCP regression and XY-C1 Build/TRX/artifact are pending for the resulting source commit until their workflows report on its exact SHA. Do not infer target success from the parent build.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; source parent for this slice: `09e8cd444b3f087074aa1d7814940d568e45f9e0`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- The preceding iNIC health-check force-disable integration on `09e8cd444b3f087074aa1d7814940d568e45f9e0` passed iNIC signal #46282848516, Wireless radio #46282848593, AI handoff #46282848652, Watchdog #46282848633, NVRAM #46282848617, HTTPD #46282848608, Process inventory #46282848604, USB #46282848602 and MiniUPnP #46282848511. Exact-SHA XY-C1 #46282848630 passed Build XY-C1, TRX verification and artifact upload.
- D6 DHCPv6 event-script status propagation / DECONFIG_PENDING passed BusyBox GNU89/Werror ASan/UBSan and source checker on `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64`; roadmap cap correction is `1df824988d7f239830070c893a768c7d5c28e7ed`.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in product commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: `storage_load_time()` returns normalized errors, expected first-boot ENOENT and stale pre-baseline timestamps remain benign, first error is preserved, and `init_router()` folds real restore failures into boot DEGRADED status without stopping independent service startup. GNU89 policy regression and integration assertions are in `scripts/check_dev_init_boot.py`.
- Validated wireless guest schedule date masks and HHMMHHMM fields before parsing; malformed values preserve the legacy unrestricted fallback. Commit `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f` includes GNU89/Werror ASan/UBSan regression coverage.
- WAN DHCP bound callbacks publish BusyBox's effective lease duration, including the one-hour default when option 51 is absent; constants and regression landed in `f516200d00808826368607ce896e1cbc9d316379`.
- DHCPv4 ARP-conflict DECLINE during REBINDING uses the server identifier from the ACK being declined and preserves it across DECLINE_PENDING retries (`7b63da7555903b54b72933d27f1effc0639d5a1d`).
- Serialized networkmap start/stop/restart with one cross-process lifecycle lock in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; fork-based exclusion and source contracts are included.
- Corrected the Process checker firmware-flash scope in `172210dedcc34df28e250574547fc381d241b4d1` using the brace/comment/string-aware function extractor.
- iNIC health-check force-disable now uses `wireless_inic_radio_transition(0, ...)`, isolating the MII switch port before radio-off and withholding disabled-state publication on incomplete hardware transitions; exact-main iNIC/Wireless tests and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`.

## Verification boundary

- Parent SHA `09e8cd444b3f087074aa1d7814940d568e45f9e0`: exact-head iNIC, Wireless, Watchdog, NVRAM, HTTPD, Process, USB, MiniUPnP and AI documentation workflows passed. XY-C1 Build/TRX/artifact all passed on that same SHA.
- The AP hostname serialization change in the new commit still requires its own exact-head WAN DHCP GNU89/Werror ASan/UBSan and Python source checker, plus exact-head XY-C1 Build/TRX/artifact. Physical router L4 remains NOT VERIFIED.

## Active task

Verify the AP DHCP host-identity serialization commit on its exact SHA. On failure, inspect the specific failed job log, correct the source/checker and publish a separate atomic fix. On pending, proceed with the next independent DHCP/userland stability issue rather than waiting.

## Exact first action for the next GPT

Fetch Actions for the exact current main SHA. Require the WAN DHCP callback regression (GNU89/Werror ASan/UBSan plus `scripts/check_lan_dhcp_deconfig.py`) and XY-C1 Build, TRX verification and artifact upload to pass on that same SHA. Then investigate the remaining LAN DHCP failover/leasefail edge cases from `REFACTOR_ROADMAP.md`; do not redo the AP snapshot race, D6 status/TLV work or prior iNIC lifecycle audit. Frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
