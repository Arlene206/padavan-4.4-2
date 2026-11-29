## 2026-11-30 — Fail closed when udhcpc cannot republish its daemon PID identity

- Parent main: `0c65b1490b53e4f2e2e7ffabc5ab8ddb22520072`. Exact p910nd SIGPIPE/idle-queue-drain workflow #46289989769 PASS; MiniUPnP #46289989768 and AI handoff #46289989774 also PASS. XY-C1 run #46289470413 remains IN_PROGRESS on the production source SHA `a17184597ae3a099a5cdba0fae325db0af7e7a01` (Build XY-C1 was still running; TRX/artifact pending at last poll).
- New DHCP defect: `client_background()` daemonizes then rewrites the pidfile to the child PID. If that atomic identity publication fails, `bb_perror_msg_and_die()` immediately exits. On the successful BOUND path the DHCP callback has already configured an address and lease deadlines, so this could leave the lease configured with no daemon to renew or expire it.
- The helper now returns the PID-file error. A failure during discovery-only `-b` exits with a failure status while no lease is active. A failure after BOUND schedules `DECONFIG_PENDING`, runs and retries the deconfig callback to completion, and exits nonzero. Added an explicit policy test and source-contract checks for both call paths.
- No local checkout is available; no local test is claimed. Exact-head udhcpc policy Actions and same-SHA XY-C1 Build/TRX/artifact are pending for THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is untouched.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; DHCP PID-publication failure fix parent `0c65b1490b53e4f2e2e7ffabc5ab8ddb22520072`.
- p910nd regression plus source checker is green on exact SHA `0c65b149` (#46289989769); AI handoff #46289989774 and MiniUPnP #46289989768 also PASS.
- p910nd production source is ancestor `a17184597ae3a099a5cdba0fae325db0af7e7a01`; XY-C1 #46289470413 was IN_PROGRESS at last poll. Do not claim Build/TRX/artifact until all are complete for that production SHA.
- This DHCP source change needs its own exact-head WSD? No: `udhcpc-script-status-stability.yml` and XY-C1 run for the exact new commit are the validation gates.
- Frozen backup remains untouched.

## Completed implementation

- PID 1 persisted-clock result propagation; wireless guest schedule input validation; WAN DHCP lease-duration alignment; DHCPv4 ARP-conflict DECLINE server identity; networkmap lifecycle serialization.
- iNIC fail-closed radio-off transitions and guest schedule fixes.
- U2EC unsigned-byte normalization and literal-safe logging.
- wsdd2 boot-info high-byte whitespace and NULL continuation-pointer fixes; exact-parent XML policy tests passed (#46289131872).
- p910nd bidirectional SIGPIPE resilience and idle-timeout printer-queue drain; exact SHA #46289989769 PASS.
- DHCPv4/DHCPv6 validation, lease-deadline, server identity, AP callback and client-lifecycle fixes are in history; this slice closes a further post-daemonization PID-file failure path.

## Verification boundary

- Exact SHA `0c65b1490b53e4f2e2e7ffabc5ab8ddb22520072`: p910nd #46289989769, AI handoff #46289989774 and MiniUPnP #46289989768 PASS.
- XY-C1 #46289470413 targets p910nd production source SHA `a1718459`; it was IN_PROGRESS at last check (Build running, TRX/artifact pending). Its result does not verify this new DHCP change.
- No local tests or current-source firmware build are claimed. Physical printer L4, MIPS/uClibc and router DHCP interoperability remain NOT VERIFIED.

## Active task

Verify the DHCP daemonization PID publication failure fix. Ensure the GNU89/Werror ASan/UBSan policy test and Python source-contract checker pass on the exact new SHA, then require XY-C1 Build/TRX/artifact on that same SHA. Afterward continue a fresh LAN DHCPv4 failover/leasefail edge case; pending jobs do not block independent work.

## Exact first action for the next GPT

Fetch Actions for the exact new main SHA. Require `udhcpc-script-status-stability.yml` to compile/run the GNU89/Werror ASan/UBSan policy suite and pass all source-contract checks. Require XY-C1 Build XY-C1, TRX verification and artifact upload for the same SHA. Repair any failure; if either job is pending, continue another independent DHCPv4 failover or daemon lifecycle defect. Keep hardware L4 explicitly unverified.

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
