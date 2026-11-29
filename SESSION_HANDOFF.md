## 2026-11-29 — Preserve infosvr daemonization failure errno

- Active main before this checker repair: `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16`; it includes production AP DHCP host identity serialization `7c30a7dcc9950781f095a837a26bbbfe87684c8f`, its initial checker follow-up `24e81119323f08461252cb777c89315d3dfc2fdf`, and infosvr bounded PID-file EINTR work `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16`.
- AP race: `update_hosts_ap()` acquires `DNSMASQ_HOSTNAME_LOCK_FILE` before the two-key temporary lease snapshot and holds it through files and kernel-name publication. BOUND/RENEW and queued PID 1 refresh use the same current-tuple path. Deconfig only publishes static host identity after route/address/resolver cleanup and static metadata commit; host publish errors return to `DECONFIG_PENDING`.
- Exact SHA `24e81119323f08461252cb777c89315d3dfc2fdf`: WAN DHCP callback #46284650219, IPv6 service-type #46284650215, AI handoff #46284650217 and MiniUPnP #46284650195 all PASS.
- The production SHA `7c30a7dcc9950781f095a837a26bbbfe87684c8f` exposed stale contracts in DNSMasq, WAN route, HTTPD and Process. DNSMasq #46285189428, WAN route #46285189434, MiniUPnP #46285189432, AI handoff #46285189435 and XY-C1 Build/TRX/artifact #46285189453 pass on `aae4d386`. HTTPD #46285189465 and Process #46285189461 initially failed on stale `update_hosts_ap()` expectations; checker corrections are on `c7fcde9`, where HTTPD #46285525217 passes and Process #46285525174 remained in progress at last poll.
- Main's latest infosvr PID-file EINTR job #46284862992, Process inventory #46284863006, AI handoff #46284863017 and MiniUPnP #46284862898 PASS on `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16`; NVRAM #46284862961 and XY-C1 #46284862923 were pending at last poll. Earlier XY-C1 run #46284395753 on 7c30a was still building; it has not yet been counted as L3.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`; current parent SHA: `c7fcde9ca6b400033cf6dff6b4878c7d39c879b8`; the new atomic slice fixes infosvr `daemon()` errno handling and adds an injected-close regression.
- Production source fix `7c30a7dcc9950781f095a837a26bbbfe87684c8f` and its targeted checker updates `24e81119323f08461252cb777c89315d3dfc2fdf` are already on main. The new checker-only commit touches DNSMasq, WAN route, HTTPD and Process source-contract checks only; no production C source is modified.
- Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not change it.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; validated wireless guest schedule date/window parsing in `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; aligned WAN DHCP lease duration in `f516200d00808826368607ce896e1cbc9d316379`; corrected DHCPv4 ARP-conflict DECLINE server identity in `7b63da7555903b54b72933d27f1effc0639d5a1d`; serialized networkmap start/stop/restart in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; corrected Process checker source scope in `172210dedcc34df28e250574547fc381d241b4d1`.
- iNIC health-check force-disable uses the shared fail-closed MII radio transition; exact-main iNIC/Wireless and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`. Physical router L4 remains NOT VERIFIED.
- Infosvr PID-file read/write/EOF retries now have an eight-consecutive-EINTR cap with progress reset. Exact main infosvr-packets #46284862992 and associated Process inventory #46284863006 passed on `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16`.

## Verification boundary

- AP production fix L3 is confirmed: exact SHA `aae4d386e56ca648173dfdddce0afc75a3665ee1` passed XY-C1 Build, TRX and artifact upload; DNSMasq, WAN route, MiniUPnP and AI handoff also passed. The AP checker corrections are on `c7fcde9`; HTTPD passes exact-head and Process remains in progress at last poll. Preserve lock → snapshot → success gate → internal publish → unlock.
- The infosvr PID-file EINTR tests and source checker passed on `b0561b85`; the current daemonization errno handling fix includes a dedicated close-error regression and awaits exact-head infosvr + XY-C1 Actions.
- Infosvr bounded PID-file EINTR regression, Process inventory and NVRAM regressions passed on `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16`; exact-head XY-C1 had not completed on b0561. Earlier iNIC L3 evidence remains tied to `09e8cd444b3f087074aa1d7814940d568e45f9e0`.
- Physical router L4 remains NOT VERIFIED.

## Active task

The infosvr `daemon()` failure path now preserves its original errno across socket close, normalizes an unset errno to EIO, and returns a stable nonzero result. Verify the new injected-close unit test and source checker on exact-head infosvr Actions, plus XY-C1 Build/TRX/artifact for this source SHA. Also recheck Process #46285525174 on c7fc; HTTPD #46285525217 already PASS.

## Exact first action for the next GPT

Fetch Actions for the exact current main SHA. Require the infosvr daemonization errno unit test and source checker plus XY-C1 Build/TRX/artifact to pass on that SHA. Recheck Process lifecycle #46285525174 on c7fc; do not repeat the AP host snapshot race, DHCP callback status repair or prior iNIC audit. Physical router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; fixed the wireless guest schedule date/window parser in `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; aligned WAN DHCP lease duration publication in `f516200d00808826368607ce896e1cbc9d316379`; corrected DHCPv4 ARP-conflict DECLINE server identity in `7b63da7555903b54b72933d27f1effc0639d5a1d`; serialized networkmap start/stop/restart in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; corrected Process source-checker scope in `172210dedcc34df28e250574547fc381d241b4d1`.
- iNIC health-check force-disable now uses the shared fail-closed MII radio transition; iNIC/Wireless and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`.
- AP DHCP hostname snapshot/publication race fix is on `7c30a7dcc9950781f095a837a26bbbfe87684c8f`; source checker coverage now verifies lock-before-snapshot and deconfig publish-after-metadata order.

## Verification boundary

- New infosvr PID-file bounded-EINTR regression: run the GNU89/Werror ASan/UBSan fixture and full `scripts/check_infosvr_packets.py` checker locally; exact-head Actions remain PENDING until push runs for the resulting SHA complete.
- XY-C1 L3 is required because this changes a production header under `trunk/user/infosvr/**`; require Build XY-C1, TRX verification and artifact upload on the same exact SHA. Physical router L4 remains NOT VERIFIED.
- The parent-SHA WAN DHCP callback `#46284650219`, IPv6 service-type `#46284650215`, MiniUPnP `#46284650195`, and AI handoff `#46284650217` were PENDING on `24e81119323f08461252cb777c89315d3dfc2fdf` at last observation. Recheck for completion/failure; their result does not replace validation of the new source SHA.

## Active task

The infosvr PID-file owner helpers no longer retry `read()`/`write()` indefinitely on repeated `EINTR`; they have an eight-consecutive-interruption limit with progress reset and explicit failure. Verify the new GNU89/Werror ASan/UBSan fixture, source checker, exact-head infosvr Action and XY-C1 Build/TRX/artifact. Then resume any still-open parent DHCP/IPv6 checker verification and continue with the next independent stability defect. Do not repeat the prior iNIC or D6 audits.

## Exact first action for the next GPT

Fetch Actions for the exact new main SHA. Require `infosvr-packet-stability.yml` (bounded PID write/read/EOF EINTR regressions plus checker), AI handoff documentation, and XY-C1 Build XY-C1 + TRX + artifact upload to pass on one SHA. If any exact-head run is pending, continue another independent module; also resolve any parent-`24e8111` WAN DHCP/IPv6/MiniUPnP/AI run that becomes FAILED. Physical L4 is still NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit on the `main` branch. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
