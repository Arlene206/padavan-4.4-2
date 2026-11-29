## 2026-11-30 — Fix remaining p910nd EOF checker token spacing

- Parent main: `5630b2312df55846dfbeaa4f506a6b884902a1b7`. Exact run #46289740460 completed the GNU89/Werror ASan/UBSan C regression executable successfully, then the Python source checker failed at line 115. The checker’s `compact()` helper preserves one space after the opening parenthesis in the normalized `writeBuffer()` call; the expected literal had none.
- This slice adds that one missing separator to the normalized expectation. No C source, test binary or source-contract assertion was weakened.
- Exact SHA `5630b231`: AI handoff #46289740495 and MiniUPnP #46289740483 PASS; p910nd #46289740460 FAILED only at checker line 115. The previous a171 source SHA’s XY-C1 run #46289470413 was still IN_PROGRESS at last observation; exact same-SHA Build/TRX/artifact evidence is still required for L3.
- No local checkout is available. The full p910nd runner must pass on this new SHA before closing L2.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is untouched.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; checker-repair parent `5630b2312df55846dfbeaa4f506a6b884902a1b7`.
- Production p910nd idle-timeout now stops further client reads and drains bytes already accepted for the printer before EOF completion, except after an output error. Its GNU89/Werror ASan/UBSan C regression executable exited zero on a171; the source checker had two whitespace-normalization expectation defects. The first was corrected on 5630; this commit corrects the next one.
- WSD boot-info UTF-8 high-byte and NULL optional-continuation regressions passed exact-parent XML reflection #46289131872 on `6c2627087d89010320965eff2a4620a67f8d1a2e`.
- On exact 5630, AI handoff #46289740495 and MiniUPnP #46289740483 PASS. The p910nd workflow #46289740460 fails at checker line 115; this is the item being corrected now.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must not be changed.

## Completed implementation

- PID 1 persisted-clock status propagation: `63d97c75ddb6496a75a7f96f3b633eceee2538c6`.
- Wireless guest schedule ASCII date/window validation: `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`.
- WAN DHCP lease duration alignment: `f516200d00808826368607ce896e1cbc9d316379`.
- DHCPv4 ARP-conflict DECLINE server identity: `7b63da7555903b54b72933d27f1effc0639d5a1d`.
- Networkmap lifecycle serialization: `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`.
- iNIC fail-closed radio-off transition and guest schedule checks; exact source and XY-C1 evidence remain tied to their recorded SHAs.
- U2EC unsigned-byte product-name normalization and literal-safe logging.
- wsdd2 boot-info high-byte whitespace and NULL continuation fixes, with exact-parent XML policy tests passing.
- p910nd bidirectional SIGPIPE resilience and idle-timeout queue-drain source fix.

## Verification boundary

- Exact SHA `a17184597ae3a099a5cdba0fae325db0af7e7a01`: p910nd GNU89/Werror ASan/UBSan regression binary exited zero; source checker failed because normalized expected expressions omitted spaces. Exact SHA `5630b2312df55846dfbeaa4f506a6b884902a1b7` fixed the first literal but failed at another missing space after the function opening parenthesis; this commit addresses it.
- Exact 5630 AI handoff #46289740495 and MiniUPnP #46289740483 PASS. Exact 5630 p910nd #46289740460 FAILS at the checker assertion. Previous XY-C1 run #46289470413 on a171 was still IN_PROGRESS at last check; L3 remains unverified.
- Physical printer disconnect, MIPS/uClibc runtime and hardware L4 remain NOT VERIFIED.

## Active task

Finish the p910nd timeout source-checker normalization repair. The C regression binary is already green; after this one-token assertion correction, verify the complete p910nd script on the new exact SHA. When green, resume the open LAN DHCPv4 failover/leasefail edge cases; if the workflow remains pending, continue independently rather than waiting.

## Exact first action for the next GPT

Fetch Actions for the exact new main SHA. Require `p910nd-sigpipe-regression.yml` to pass the GNU89/Werror ASan/UBSan C regression and the full Python source checker. Require XY-C1 Build XY-C1, TRX verification and artifact upload on the same production source SHA before L3. Then continue the open LAN DHCPv4 failover/leasefail work; keep physical printer L4 NOT VERIFIED.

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
