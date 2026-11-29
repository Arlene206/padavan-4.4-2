## 2026-11-29 — Repair source contracts for serialized AP DHCP host publication

- Current parent main SHA: `7c30a7dcc9950781f095a837a26bbbfe87684c8f`. The production race fix is committed there: AP hostname writers acquire `DNSMASQ_HOSTNAME_LOCK_FILE` before taking the temporary DHCP address/domain snapshot and retain it through file/kernel publication; deconfig only publishes static host identity after route/address/resolver cleanup and metadata commit.
- The exact-head WAN DHCP run `#46284395785` on `7c30a7dcc9950781f095a837a26bbbfe87684c8f` passed the GNU89/Werror ASan/UBSan DHCP lease and NVRAM policy tests plus `scripts/check_lan_dhcp_deconfig.py`. Its later inline source-contract step failed because it still expected `create_hosts_lan(lease_ip, lease_domain)` and the pre-lock AP snapshot sequence. Updated those assertions to require the current no-argument retry path and lock → snapshot → publish → unlock.
- Exact-head IPv6 checker run `#46284395748` also failed only because it searched the thin `create_hosts_lan()` wrapper for IPv6 reads now located in `create_hosts_lan_internal()`. Updated the checker to inspect the internal implementation. Both checker repairs still need exact-head CI verification.
- Parent `09e8cd444b3f087074aa1d7814940d568e45f9e0` passed iNIC, Wireless, Watchdog, NVRAM, HTTPD, Process, USB, MiniUPnP, AI handoff and XY-C1 Build/TRX/artifact. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; source fix commit: `7c30a7dcc9950781f095a837a26bbbfe87684c8f`; this checker-only repair is based on that exact SHA.
- The source fix changes `trunk/user/rc/src/net_lan.c`, its LAN DHCP checker, `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md` and `dev_log.md`. It uses one prelocked publisher for the current AP lease tuple, removes the earlier pre-commit static host publish from deconfig, and returns host-publication failures for BusyBox `DECONFIG_PENDING` retry.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; fixed the wireless guest schedule date/window parser in `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; aligned WAN DHCP lease duration publication in `f516200d00808826368607ce896e1cbc9d316379`; corrected DHCPv4 ARP-conflict DECLINE server identity in `7b63da7555903b54b72933d27f1effc0639d5a1d`; serialized networkmap start/stop/restart in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; corrected Process source-checker scope in `172210dedcc34df28e250574547fc381d241b4d1`.
- iNIC health-check force-disable now uses the shared fail-closed MII radio transition; iNIC/Wireless and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`.
- AP DHCP hostname snapshot/publication race fix is on `7c30a7dcc9950781f095a837a26bbbfe87684c8f`; source checker coverage now verifies lock-before-snapshot and deconfig publish-after-metadata order.

## Verification boundary

- Exact-head `7c30a7dcc9950781f095a837a26bbbfe87684c8f`: WAN DHCP lease/NVRAM GNU89/Werror ASan/UBSan C tests and `scripts/check_lan_dhcp_deconfig.py` passed. The WAN callback inline checker and IPv6 service-type integration checker failed on stale source-name/order assumptions; they are corrected in the current changes but remain unverified until their exact-head runs.
- Exact-SHA runs for XY-C1, DNSMasq, MiniUPnP, NVRAM, Process inventory, WAN route and HTTPD were still pending at the last poll on `7c30a7dcc9950781f095a837a26bbbfe87684c8f`. Do not claim current-SHA firmware validation. Physical router L4 remains NOT VERIFIED.

## Active task

Verify the source-checker compatibility repair. If any updated contract fails, inspect its job log and correct the exact stale assertion. Then require the WAN DHCP callback GNU89/Werror ASan/UBSan/source checker, IPv6 service-type checker and XY-C1 Build/TRX/artifact to pass on one SHA.

## Exact first action for the next GPT

Fetch Actions for the exact current main SHA and inspect `WAN DHCP callback state stability regression`, `IPv6 service-type checked-read regression` and `XY-C1 Firmware Validation`. The WAN DHCP failure must remain fixed without weakening the lock → snapshot → publish ordering contract. If any exact-head Action is pending, continue with the next independent stability issue; do not redo the source race investigation. Frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
