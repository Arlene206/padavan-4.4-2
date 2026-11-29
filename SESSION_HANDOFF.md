## 2026-11-29 — Bound infosvr PID-file I/O retries under repeated signals

- Parent main SHA: `24e81119323f08461252cb777c89315d3dfc2fdf`. The infosvr PID-file policy retried `read()`/`write()` after `EINTR` indefinitely, including the final EOF check in owner matching. Under a persistent signal storm, daemon start or cleanup could remain in an unbounded syscall retry loop.
- Added an eight-consecutive-`EINTR` retry budget to PID publication and owner matching; successful byte progress resets the budget. Exhaustion returns `-1` with `errno=EINTR`, so startup/cleanup remains fail closed instead of hanging.
- Added injectable syscall macros and regressions for bounded and exhausted write retries, PID-byte reads, and the trailing EOF read. Exact local test and source checker status must be recorded after execution.
- Main-only parent work at `24e81119323f08461252cb777c89315d3dfc2fdf`: the AP DHCP host-publication source change at `7c30a7dcc9950781f095a837a26bbbfe87684c8f` and its source-contract repair at `24e81119323f08461252cb777c89315d3dfc2fdf` are present. At last observation, exact-head WAN DHCP callback `#46284650219`, IPv6 service-type `#46284650215`, MiniUPnP `#46284650195`, and AI handoff `#46284650217` were PENDING on parent SHA `24e81119323f08461252cb777c89315d3dfc2fdf`; recheck live status, do not infer they validate this new commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`; new infosvr PID-file reliability slice is based on `24e81119323f08461252cb777c89315d3dfc2fdf`.
- The prior iNIC health-check isolation fix is verified by exact-head Wireless, iNIC, AI handoff and XY-C1 Build/TRX/artifact Actions on `09e8cd444b3f087074aa1d7814940d568e45f9e0` (L3 PASS); physical RT3352 L4 remains NOT VERIFIED.
- The AP DHCP host-publication checker repair at parent `24e81119323f08461252cb777c89315d3dfc2fdf` has exact-head WAN DHCP, IPv6, MiniUPnP and AI handoff runs recorded above as PENDING at the last observation.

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
