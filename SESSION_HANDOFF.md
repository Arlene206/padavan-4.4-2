## 2026-11-30 — Correct p910nd timeout checker whitespace expectations

- Parent main: `5212bec8b8245cda06f8b79fe592bc0ec7123f32`. The WSD XML reflection workflow #46288690064 and HTTP framing #46288690014 both PASS, as do MiniUPnP #46288690217, Process inventory #46288690061 and AI handoff #46288690028 on the exact parent SHA.
- `set_getresp()` treats `next` as optional elsewhere and its production caller `init_getresp()` explicitly passes `NULL`, but the empty/whitespace-only line branch unconditionally wrote `*next`. A blank line could dereference NULL and crash wsdd2.
- This slice routes empty-line success through a NULL-safe policy helper and adds a GNU99/Werror ASan/UBSan regression for NULL and non-NULL continuation pointers. The existing unsigned-byte whitespace test remains part of the same XML reflection suite.
- Exact XY-C1 run #46288690201 on parent `5212bec` was still in progress at last observation (cross-build not yet started); this follow-up production SHA requires its own Build/TRX/artifact completion for L3. No local checkout is available; the new test is not claimed as locally run.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`; parent of this p910nd timeout fix is `6c2627087d89010320965eff2a4620a67f8d1a2e`; the WSD blank-line NULL fix and its test include passed exact-head XML policy #46289131872.
- U2EC product-name discovery is in `trunk/user/u2ec/src/testusb.c`; the policy/test/checker paths already belong to `.github/workflows/u2ec-socket-io-stability.yml`, so the new commit will trigger both targeted host validation and XY-C1 (via firmware input path).
- Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not change it.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; validated wireless guest schedule date/window parsing in `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; aligned WAN DHCP lease duration in `f516200d00808826368607ce896e1cbc9d316379`; corrected DHCPv4 ARP-conflict DECLINE server identity in `7b63da7555903b54b72933d27f1effc0639d5a1d`; serialized networkmap start/stop/restart in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; corrected Process checker source scope in `172210dedcc34df28e250574547fc381d241b4d1`.
- iNIC health-check force-disable uses the shared fail-closed MII radio transition; exact-main iNIC/Wireless and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`. Physical router L4 remains NOT VERIFIED.
- Infosvr PID-file read/write/EOF retries now have an eight-consecutive-EINTR cap with progress reset. Infosvr daemonization failures preserve errno across socket close and return a stable nonzero status; the GNU89/Werror/ASan/UBSan policy regression and source checker pass on exact main SHA `3080db4bc3c612536e06b29b0a4f3ea788e5fbaf`.
- U2EC product-name case normalization now uses ASCII-only unsigned-byte handling instead of passing potentially negative signed chars to `toupper()`; the high-byte regression passed on 7a; the source checker was corrected on 63d and passes with the GNU89/Werror ASan/UBSan fixture.

## Verification boundary

- WSD boot-info high-byte whitespace and NULL continuation regressions/source checker passed exact parent `6c2627087d89010320965eff2a4620a67f8d1a2e` (#46289131872); the previous XML compile issue was only a missing fixture include corrected on 6c.
- On exact 6c, Process inventory #46289131925, MiniUPnP #46289131901 and AI handoff #46289131891 passed. XY-C1 #46289131942 and NVRAM #46289131867 remained in progress at last poll.
- On exact p910nd source SHA `a17184597ae3a099a5cdba0fae325db0af7e7a01`, the GNU89/Werror ASan/UBSan regression binary completed PASS. Its source checker failed because the new expectations omitted spaces while `compact()` collapses runs but retains one space; all affected checker literals are corrected in this follow-up.
- XY-C1 on a171 #46289470413 was in progress at last poll; require Build, TRX and artifact upload on one exact current SHA before L3.
- AP host identity L3 remains tied to `aae4d386e56ca648173dfdddce0afc75a3665ee1`; infosvr L3 remains tied to `3080db4bc3c612536e06b29b0a4f3ea788e5fbaf`; earlier iNIC L3 remains tied to `09e8cd444b3f087074aa1d7814940d568e45f9e0`. Physical USB printer L4 remains NOT VERIFIED.

## Active task

The p910nd idle-timeout source fix and GNU89/Werror ASan/UBSan test binary passed on source SHA `a171845`. Only the source checker failed: its `compact()` helper leaves single spaces but new literals omitted them. The assertions now match the actual normalization. Verify the exact-head p910 checker rerun and XY-C1 Build/TRX/artifact for the current SHA, then continue another independent userland defect.

## Exact first action for the next GPT

Fetch Actions for the exact current main SHA. Confirm the p910nd regression/source checker succeeds after correcting the normalized whitespace literals, and require XY-C1 Build/TRX/artifact on the same SHA. WSD XML policy and Process/MiniUPnP/AI checks passed on parent 6c; XY and NVRAM were pending there. Continue other work if any job is PENDING. Hardware printer L4 remains NOT VERIFIED.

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
