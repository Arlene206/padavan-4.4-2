## 2026-11-30 — Harden wsdd2 boot-info whitespace parsing for UTF-8 bytes

- Parent main: `852f0349da038de3e6dab8d8849967dbc9d1d9f1`. U2EC, MiniUPnP and AI handoff checks PASS on that exact SHA (#46287745562, #46287745573, #46287745604). XY-C1 #46286724942 completed Build XY-C1, TRX verification and artifact upload on its exact production SHA `7a9505776041634957a0a69d798a845a51125680`.
- `init_getresp()` reads `/proc/sys/dev/boot/info` using `fgets()` and passes each line to `set_getresp()`. Four `isspace(*char)` calls could receive UTF-8 bytes represented as negative signed chars on MIPS, violating the ctype argument contract and invoking undefined behavior.
- This slice replaces all four calls with an ASCII whitespace helper taking `unsigned char`, preserving the six C whitespace characters while leaving high-bit bytes as data. A GNU99/Werror ASan/UBSan fixture and source contract are integrated into the existing XML reflection workflow.
- Separate U2EC log-writer production SHA `256184ab3fe6931100e30653fa5cf23648f398e1` XY-C1 run #46287410500 was still building at last observation (TRX/artifact pending); the completed 7a run does not verify that later production source. This WSD source change also requires its own exact-head Build/TRX/artifact.
- No local checkout is available in this session; the new host regression has not been run locally. Exact-head CI is pending for THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` remains untouched.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`; parent of this WSD slice: `852f0349da038de3e6dab8d8849967dbc9d1d9f1`. Current task is WSD boot-info signed-char whitespace handling; U2EC product classification and literal log-writer fixes are implemented and their exact-head host checks pass.
- U2EC product-name discovery is in `trunk/user/u2ec/src/testusb.c`; the policy/test/checker paths already belong to `.github/workflows/u2ec-socket-io-stability.yml`, so the new commit will trigger both targeted host validation and XY-C1 (via firmware input path).
- Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not change it.

## Completed implementation

- Fixed PID 1 persisted-clock result loss in `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; validated wireless guest schedule date/window parsing in `51e049c17a6bad36bf8619aabbf5b3654ec3ac9f`; aligned WAN DHCP lease duration in `f516200d00808826368607ce896e1cbc9d316379`; corrected DHCPv4 ARP-conflict DECLINE server identity in `7b63da7555903b54b72933d27f1effc0639d5a1d`; serialized networkmap start/stop/restart in `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`; corrected Process checker source scope in `172210dedcc34df28e250574547fc381d241b4d1`.
- iNIC health-check force-disable uses the shared fail-closed MII radio transition; exact-main iNIC/Wireless and XY-C1 Build/TRX/artifact passed on `09e8cd444b3f087074aa1d7814940d568e45f9e0`. Physical router L4 remains NOT VERIFIED.
- Infosvr PID-file read/write/EOF retries now have an eight-consecutive-EINTR cap with progress reset. Infosvr daemonization failures preserve errno across socket close and return a stable nonzero status; the GNU89/Werror/ASan/UBSan policy regression and source checker pass on exact main SHA `3080db4bc3c612536e06b29b0a4f3ea788e5fbaf`.
- U2EC product-name case normalization now uses ASCII-only unsigned-byte handling instead of passing potentially negative signed chars to `toupper()`; the high-byte regression passed on 7a; the source checker was corrected on 63d and passes with the GNU89/Werror ASan/UBSan fixture.

## Verification boundary

- AP production host identity fix L3 is confirmed on exact SHA `aae4d386e56ca648173dfdddce0afc75a3665ee1`; HTTPD and Process source-contract corrections pass on exact SHA `c7fcde9`. Preserve lock → snapshot → success gate → internal publish → unlock.
- Infosvr daemon errno policy/test #46285845403, MiniUPnP #46285845385, AI #46285845442, Process #46285845477, NVRAM #46285845356 and XY-C1 Build/TRX/artifact #46285845421 all PASS on exact SHA `3080db4bc3c612536e06b29b0a4f3ea788e5fbaf`; infosvr L3 build validation is closed.
- Exact SHA `852f0349da038de3e6dab8d8849967dbc9d1d9f1`: U2EC #46287745562, MiniUPnP #46287745573 and AI handoff #46287745604 PASS. XY-C1 #46286724942 on exact production SHA `7a9505776041634957a0a69d798a845a51125680` completed Build, TRX and artifact upload successfully. Separate U2EC log-writer production SHA `256184ab3fe6931100e30653fa5cf23648f398e1` XY-C1 #46287410500 remained in progress at last observation; no L3 claim is made for that later source.
- Earlier iNIC L3 evidence is tied to `09e8cd444b3f087074aa1d7814940d568e45f9e0`; hardware-specific RT3352/USB printer L4 remains NOT VERIFIED.

## Active task

`set_getresp()` parses `/proc/sys/dev/boot/info` and previously passed plain `char` values to `isspace()` at four points. UTF-8/high-bit metadata bytes can be negative on signed-char targets and cause undefined behavior in ctype. This slice replaces those calls with an unsigned-byte ASCII helper and adds sanitizer regression coverage; exact-head XML workflow and XY-C1 are pending.

## Exact first action for the next GPT

Fetch Actions for the exact new WSD source SHA. Require `wsdd2-xml-reflection-regression.yml` to compile/run the GNU99/Werror ASan/UBSan boot-info byte-classification test and pass its production source checker. Require XY-C1 Build XY-C1, TRX verification and artifact upload on that same SHA for L3. MIPS/uClibc runtime, SOAP integration and physical L4 remain unverified; after this slice closes, continue with an independent module outside wsdd2.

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
