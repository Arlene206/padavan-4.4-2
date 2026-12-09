## 2026-12-09 — Bound HTTP SID/NT token scanning and sanitize ctype input

- The optional UPnP event headers `SID:` and `NT:` scanned tokens with `isspace(p[n])` directly on network-supplied signed `char` bytes. High-bit bytes violate the ctype argument contract and can trigger undefined behavior; the loops also relied solely on a later CRLF to remain inside the header buffer.
- Added a bounded HTTP token-length helper using `isspace((unsigned char)byte)`; both header paths now limit scanning to the parsed header region. GNU89 ASan/UBSan policy tests cover high-bit input, multiple whitespace forms, and a non-NUL-terminated slice. The existing HTTP workflow and source contract exercise the change.
- Parent main: `7f47b60a8e8274a1448a32df9723dd133240b460`. Exact-SHA HTTP validation is pending.

---

## 2026-12-09 — Make SSDP CRLF checker independent of escaped character spelling

- The previous checker expression omitted the single quotes around the C character literal, so its expected token did not match the helper source. Replaced it with separate structural checks for the two-byte bound and second-byte comparison.
- Parent main: `9891910dcd4c72b8d092c53ac2ca84b6400458cb`. Exact-SHA CI pending.

---

## 2026-12-09 — Align SSDP framing checker with extracted CRLF helper

- Removed the obsolete source assertion for the inline packet-end scan after framing validation moved into `miniupnpd_ssdp_find_crlf_line()`; the checker now verifies the extracted helper's definition and bounded two-byte CRLF guard directly.
- Parent main: `138fd7db93a3e7816c785fbd0ebf4fc6479a559a`. Exact-SHA CI pending.

---

## 2026-12-09 — Reject incomplete SSDP M-SEARCH header blocks

- The bounded parser stopped scanning on missing/bare-LF/truncated CRLF but then continued using any earlier fields already parsed. It also did not require the terminating empty line. Added a bounded CRLF-line helper and require a complete header terminator before MX validation or response selection.
- Added GNU89 regression coverage for normal CRLF, the empty terminator, bare LF, missing line terminator and a one-byte truncated CRLF pair; the source checker requires the production parser to reject incomplete blocks.
- Parent main: `8a1c68c60df6bbe4a5a11c8981246b2e6880faf0`. Exact-SHA Actions validation pending; firmware and router validation not claimed.

---

## 2026-12-09 — Restore SSDP M-SEARCH MX response-window policy

- The bounded parser correctly rejects non-positive MX values, but the previous post-scan policy had been removed: strict mode still accepted a request without MX and oversized values were not capped; delay-only mode could pass the -1 sentinel into unsigned delay arithmetic. Restored protocol handling through a shared normalizer: strict mode rejects missing/invalid MX, delay-only mode defaults it to one second, and both cap values at five seconds.
- Added GNU89 regression coverage for absent, zero, default, boundary and oversized values, plus source-contract assertions that normalization precedes all response calculations.
- Parent main: `d68415c6d56819eab94232dce297ebb998768f33`. Exact-SHA Actions validation pending; no local firmware build or router validation claimed.

---

## 2026-12-09 — Bound SSDP M-SEARCH header parsing to the received datagram

- MiniUPnP's M-SEARCH parser dereferenced ST/MX/MAN field bytes before checking packet bounds and passed non-NUL-terminated datagram slices to `atoi()`. A short MAN value was compared as 15 bytes regardless of its received length. In delay-response builds, `MX: 0` could also reach an integer division-by-zero expression.
- Reworked the header scan to require complete CRLF lines and use bounded slices throughout. Added checked decimal parsing with explicit length and INT_MAX overflow rejection; malformed/zero MX now takes the existing missing-MX path (or the documented default in delay-only builds), and MAN requires an exact bounded value. GNU89 ASan/UBSan policy tests and production/path checks are wired into a dedicated workflow.
- Added a dedicated positive-MX parser regression so zero and overflow values are rejected by the same helper used in production, not only by a source-level assertion.
- Parent main: `9a3a533f8e55a2fb6829b0b52d7c30ea52defb04`. Exact-SHA regression and firmware cross-build validation are pending.

---

## 2026-12-09 — Remove pointer-before-buffer arithmetic from MiniUPnP config parsing

- `readoptionsfile()` decremented the newline pointer before checking the lower bound. Empty lines and all-whitespace lines could form a pointer one byte before the buffer; the `equals - 1` trim also formed a before-buffer pointer for malformed lines beginning with `=`. In addition, passing a negative signed `char` to `isspace()` is undefined unless it is converted to `unsigned char`.
- Added bounded left/right whitespace helpers and replaced all raw ctype calls in the parser with unsigned-char-safe policy use. GNU89 ASan/UBSan regression covers empty and whitespace-only lines, an empty key, ordinary key/value trimming and high-bit input bytes. The dedicated workflow and source contract are pending exact-SHA execution.
- Parent main: `0a8df7ff22874dde2827b31c95d04e02d95a3ede`.

---

## 2026-12-09 — Close stale 802.1x RADIUS sockets during configuration reload

- The reload path discarded the old RADIUS client sockets by setting their descriptor fields to `-1` without unregistering the event-loop readers or closing the file descriptors. This could leave stale descriptors monitored indefinitely and leak sockets on every reload. Added `eloop_unregister_read_sock()` to remove all registrations for a descriptor; RADIUS cleanup now cancels retry timers, flushes pending requests, unregisters and closes sockets, and uses the same cleanup path after initialization failures.
- GNU89 ASan/UBSan event-loop regression covers duplicate descriptor unregistration and preserving other readers. Exact SHA `adb691c6224b0be0eb730141f26d0f69cec7238e`: all sanitizer tests passed, but the Python source contract failed because it still required the old direct `Radius_client_flush()` reload call; the implementation now calls `Radius_client_clear()`, which performs the flush and socket cleanup. The next exact-SHA run exposed a second checker-only mismatch: its function marker omitted the `*rtapd` parameter in `Radius_client_deinit(rtapd *rtapd)`. Updated that source marker too; exact-SHA rerun is pending.
- Parent main: `adb691c6224b0be0eb730141f26d0f69cec7238e`.

---

## 2026-12-09 — Reject undersized and length-wrapped PCP options

- `ProcessIncomingPCPPacket()` read the PCP response bit at byte 1 even when the received datagram contained only one byte. The fixed receive buffer was zero-filled, but the parser still interpreted a byte that was not part of the datagram. Separately, `parsePCPOption()` stored the 16-bit option payload length plus its 4-byte header in `unsigned short`; values near 65535 wrapped to tiny totals and could make bytes inside an invalid option be parsed again as new options.
- Added a received-length guard for the response bit and an overflow-checked `unsigned int` option total-length calculation. GNU89 ASan/UBSan regressions cover short headers, 16-bit addition boundaries and overflow; source/trigger checks verify production use.
- Commit `19590b4ce658254537feea448f5d195e42bcc75d`: PCP GNU89/ASan/UBSan regression and production/path contract passed in MiniUPnP UDP run #48286893776; MiniUPnP select #48286893615, NFQUEUE #48286893798, HTTPD #48286893582, 802.1x #48286893768, process inventory #48286893876, workflow-size guard #48286893583 and handoff contract #48286893602 also passed. XY-C1 #48286894147 was still at Build XY-C1 (TRX/artifact pending); NVRAM #48286893557 was cancelled during the raw ioctl/kernel API audit, after its preceding regression checks passed.

---

## 2026-12-09 — Handle MiniUPnP control-socket accept failures safely

- The UNIX control listener logged `clientname.sun_path` with an unbounded `%s` immediately after `accept()`, before checking the return value. A failed accept left the peer address uninitialized, allowing an out-of-bounds stack read into logs; a successful accept could also return a non-NUL-terminated pathname.
- The daemon does not use the peer address, so it now calls `accept(sctl, NULL, NULL)`, handles failures before allocating or queuing a client, suppresses expected EINTR/EAGAIN diagnostics, and logs only the accepted descriptor. Added a GNU89 ASan/UBSan errno-policy regression and production source/CI contract.
- Parent main: `54497dea9d3579054d91e901c001fde022180649`. Exact-SHA MiniUPnP regression and firmware build checks are pending.

---

## 2026-12-09 — Prevent 32-bit timeout deadline wrap in the 802.1x event loop

- `eloop_register_timeout()` added unsigned API fields directly to signed `timeval` fields. On ILP32, usual arithmetic conversions can wrap before the microsecond carry is normalized, causing a timeout to be scheduled much earlier than requested; the final seconds field can also overflow.
- Added checked 64-bit intermediate arithmetic, explicit `LONG_MAX` range validation and fail-before-queue behavior. GNU89 ASan/UBSan regression covers maximum unsigned microseconds, simulated 32-bit deadline boundaries, overflow and invalid input; source/workflow checks cover production wiring.
- Parent main: `448e6e14286e19190fd33ec89d36da871ee91ea3`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Drop RADIUS requests when retransmission timer allocation fails

- `Radius_client_list_add()` ignored failure from `eloop_register_timeout()` when opening the retransmission queue. It still linked the message, leaving it permanently pending with no timer to retry it. The timer callback also ignored failure to schedule its next run, leaving all remaining messages stranded.
- First-schedule failure now frees only the new request before it enters the list. A later reschedule failure flushes the existing pending queue, preventing stale unretriable packets and memory retention. A small GNU89/ASan/UBSan policy regression covers both failure classes, with production-order and workflow contracts.
- Exact SHA `504773c3e50f22702b9a99c2f9b8eca1eb897fac`: both sanitizer executables passed, but the first source-contract run failed because the checker compared the flush against an earlier empty-queue `return`. The assertion now searches for the return after the flush; a clean exact-SHA rerun is pending.
- Parent main: `1135d6b0b4b17d32bfdc9b497d7c4fc3e757c77d`. Exact-SHA 802.1x sanitizer and source-contract results are pending.

---

## 2026-12-09 — Include 802.1x daemon sources in XY-C1 firmware validation triggers

- The XY-C1 firmware workflow watches numerous userland packages but omitted the complete `trunk/user/802.1x/` directory. Changes to the Ralink 802.1X daemon—including the event-loop and RADIUS receive fixes—could therefore merge without scheduling a firmware cross-build.
- Added the directory to the workflow's `push` path filters. The workflow file itself is also watched, so this commit schedules a current-main build and TRX verification.
- Parent main: `46b73a15937b80e0900a30694161c67ccc797b4f`. Exact-SHA firmware build, TRX validation and artifact upload are pending; this is CI trigger coverage, not a build result.

---

## 2026-12-09 — Bound 802.1x RADIUS packet debug dumps to received data

- `Radius_client_receive()` unconditionally inspected `buf[0]` even for an empty UDP datagram and printed a fixed 24-byte prefix for shorter datagrams. The bytes beyond `recv()`'s returned length were uninitialized stack contents and could be exposed in debug logs.
- Added a shared prefix-length policy, skip first-byte inspection for empty datagrams, and clamp debug output to the actual received length. Added GNU89 ASan/UBSan boundary cases and production source/CI path contracts.
- Parent main: `aff065be68d092654a384e0fc19b7085e12bbb6d`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Reject null 802.1x timeout callbacks before queueing

- `eloop_register_timeout()` accepted a NULL callback, inserted it into the timeout queue, and later dereferenced it in `eloop_run()`. The read-socket and signal registration APIs already reject NULL callbacks, but timeout registration lacked the same guard.
- Added an `EINVAL` rejection before allocation/queue insertion, GNU89 ASan/UBSan regression cases for NULL rejection and valid callback queue/cancel, and a source-order contract ensuring validation precedes allocation.
- Parent main: `301ef145ca424301c22f5a2427e013bd809fcb5e`. Exact-SHA 802.1x sanitizer and contract checks are pending.

---

## 2026-12-09 — Keep 802.1x event loop alive for signal-only registrations

- `eloop_run()` stopped whenever no timeout or read descriptor existed, even if one or more signals had been registered. A signal-only consumer therefore returned before waiting for or dispatching its requested signal. The existing tests always registered a pipe reader alongside signals and missed this case.
- Included `signal_count` in the event-loop continuation condition. Added a fork-based regression that sends SIGUSR2 into a signal-only `pselect(0, ...)` wait and verifies the callback runs inside the loop, plus a source-contract assertion.
- Parent main: `b3369c4cbb6b6e7badefc3c1be7bf4f615fad4a2`. Exact-SHA GNU89/ASan/UBSan regression is pending; no router/device test is claimed.

---

## 2026-12-09 — Do not treat arbitrary libusb probe errors as modem disappearance

- `checkSuccess()` treated every negative `libusb_claim_interface()` result as proof that the original modem had disconnected. That includes `LIBUSB_ERROR_BUSY`, `LIBUSB_ERROR_ACCESS`, and other failures that do not establish removal; with no target VID/PID supplied, the false disappearance was reported as a successful mode switch.
- Added a small result policy: only `LIBUSB_ERROR_NO_DEVICE` from claim or release proves disappearance. Other claim/release errors now fail the success check; release is attempted only after a successful claim.
- Added GNU89 ASan/UBSan cases for present, NO_DEVICE, BUSY, ACCESS and unexpected statuses, plus a production source-order contract and workflow/Makefile dependencies.
- Parent main: `05da8cd08dd0c72b7f04dbe0f8aa42a05a76d570`. Exact-SHA USB regression is pending; no firmware-build or device-level result is claimed.

---

## 2026-12-09 — Show all supported config input forms in CLI usage

- The interactive help synopsis only advertised `-c filename` although the same help text and man page also support the mutually exclusive `-f text` and `-t` sources. Expanded the synopsis to show all three accepted input forms.
- Added a production-source checker assertion so the synopsis cannot silently regress. The focused USB modeswitch workflow already watches both changed files.
- Parent main: `9ee9f0dd9d5320aa5544cb4e43b978ec88af35ba`. Exact-head GNU89/ASan/UBSan and Python source/CI contract results are pending; no firmware or hardware validation is claimed.

---

## 2026-12-09 — Finish bounded USB config string and source contracts

- `ParseParamString` now routes its four existing fixed-buffer fields through `usb_modeswitch_copy_config_string`, checking the actual destination capacity before copying and preserving the destination on failure. The regression covers exact-fit success, one-byte overflow rejection and invalid arguments.
- The CLI's `-c`, `-f` and `-t` config sources are mutually exclusive because the parameter loader caches the first stream. This is enforced before loading a second source and documented in `usb_modeswitch.1`.
- `ReadParseParam` now rejects a 51st valid stored parameter instead of silently ignoring subsequent config settings; line length and embedded NUL handling remain bounded.
- Commits: `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56` (single config source); `91bf3cbe1c778b4289ef90b2712ed43044057e2d` (repair newline-sensitive switch source contract); `866d3d6310559c163a8c65727f9b9d39c436057e` (bounded ParseParamString copy and regression); `8a71c3bc47b0979734cee777df4cf1adb7561e5a` (diagnostic newline); `4b53c6c9ce312a8276be0f200269653f51209e17` (checker loads usb_modeswitch.h); `d57b4b3d46b023f400ef904dc1db9f1a3e8d27e9` (destination contract in checker, initial regex was over-escaped); `80f5d5c65ac5ce565b9713fae6196fb721f89aa9` (correct the checker regex).
- Exact USB #48279690181 PASS on #80f5, including GNU89 ASan/UBSan policy tests and source/trigger contract. HTTPD #48279690242 is pending at the last poll. NVRAM #48279238736 PASS on production-bearing #8a71. XY-C1 #48279238703 remains in progress at Build XY-C1 after 47 preparation checks; TRX verification and artifact upload have not completed. No L3 or L4 claim.
- AI handoff validation on #495c49 and #866d3d failed because `SESSION_HANDOFF.md` did not include the mandatory `## Active task` section. This checkpoint adds it and updates the first next-GPT action.

---

## 2026-12-09 — Stop USB transfer loops on disconnect and reject truncated config inventories

- Audited the MobileAction special-mode sequence: its two class-control transfers and 18 interrupt transfers previously discarded every intermediate return code, so a disconnect could leave the remaining sequence issuing requests against a dead handle. Added one shared disconnect classifier and a cleanup-aware guard around all 20 transfers; only `LIBUSB_ERROR_NO_DEVICE` aborts immediately, preserving the legacy best-effort handling of protocol errors such as PIPE and TIMEOUT. GNU89 C regression covers disconnect vs non-disconnect results; the source contract requires every transfer call to pass through the guard.
- Followed the numeric-parser handoff into `ReadParseParam()`: its `while (token != NULL && numLines < MAXLINES)` loop silently stopped reading after 50 stored parameter lines and ignored any later settings. The reader now continues through blank/comment lines and explicitly aborts before indexing `ConfigBuffer` when a 51st valid parameter is encountered. Added capacity boundary cases for 0, 49, 50 and 51 entries and a source-order contract.
- Corrected six diagnostic strings that accidentally emitted literal `\\n` instead of newline escapes, including the new MobileAction disconnect diagnostic and numeric-argument/configuration error messages.
- Commits: `e9535210da54c0facabb7c5268bd5864a3384d4b` (MobileAction disconnect guard); concurrent numeric hardening `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`; `59287ad1ddffe593239442a124f5ee99da02ab34` (correct numeric checker regex after its first Python run failed); `2d5343d37067e7c16bf9e2868b1110e0b9b5014d` (config parameter-capacity guard and diagnostic escapes).
- Exact-head USB #48277662496 PASS (GNU89 sanitizer regression and Python source/CI contract); HTTPD #48277662565 PASS; Process inventory #48277662454 PASS. NVRAM #48277662422 remains in progress at raw ioctl/kernel NVRAM API audit. XY-C1 #48277662464 has 47 preparation steps passed and is currently at Build XY-C1; TRX and artifact steps have not yet run, so no L3 claim. No local compiler/MIPS toolchain or physical-router test is available.

---

## 2026-12-09 — Validate USB modeswitch numeric inputs and release-delay arithmetic

- Numeric CLI fields used `strtol(optarg, NULL, base)`, accepting suffixes and omitting `ERANGE`/field-range checks. Numeric config fields used the legacy `ParseParamHex/ParseParamInt` macros. `ResetUSB` and `CheckSuccess` were narrow `char` globals, and multiple paths evaluated `ReleaseDelay * 1000` as signed `int` before `usleep()`.
- Added one full-token integer parser shared by all 15 numeric CLI options and all 14 numeric configuration fields, with USB-width, bus/device-address and sentinel bounds. Promoted `ResetUSB` and `CheckSuccess` to `int`.
- Replaced each potentially overflowing release-delay multiplication with a helper that splits milliseconds into whole seconds and a sub-second microsecond remainder. Added GNU89 policy regressions for valid decimal/hex values, sentinels, empty/suffixed/whitespace input, bounds, long overflow, unchanged output on rejection, and `INT_MAX` delay decomposition.
- Exact-head USB/AI/XY-C1 Actions are pending for this commit. No local compiler, MIPS build or router runtime is available.

---

## 2026-12-09 — Preflight every MBIM configuration interface before class matching

- Follow-up review found that `findMBIMConfig()` still checked alternate-setting arrays inside the class-search loop. A valid MBIM class on an earlier interface could return before an invalid later interface in the same configuration was inspected. This was the same partial-inventory hazard already fixed in `detachDrivers()`.
- The MBIM path now preflights every interface alternate-setting count and pointer for the complete configuration before reading any interface class. The existing GNU89 host fixture covers mixed valid/invalid descriptor sets; the production source contract now asserts the full preflight and abort/cleanup happen before the class-search loop.
- The preceding exact-head USB #48272756186 failed only in the Python checker: a return-path assertion searched for a second device-list free after the terminal error return. Its ASan/UBSan C policy binary passed. Corrected the checker ordering contract in this slice. AI handoff #48272756313 also failed on two required exact wording tokens; the handoff below now includes them. New exact-head runs are pending.

---

## 2026-12-09 — Reject MBIM matches after an incomplete descriptor scan

- Review of `findMBIMConfig()` found that it accumulated `scan_error` for failed device/configuration descriptor reads and malformed interface alternate-setting arrays, but an MBIM-class hit later in the same scan returned its configuration immediately. This bypassed the final error check and could turn a partially observed device inventory into a successful MBIM result.
- The match path now frees the active configuration and returns `USB_MODESWITCH_MBIM_SCAN_ERROR` whenever an earlier scan error exists; only a complete scan may return a matching configuration. Added GNU89 policy cases for clean versus incomplete scan state and a source-order contract for cleanup/error-before-success.
- Exact-head USB/AI Actions for this commit remain pending. Parent USB #48271729766 passed on `723639a2d975c30764feba586de19fd4d5f50307`; XY-C1 #48271462534 is still building on the prior production-source SHA `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`. A fresh same-source XY-C1 Build/TRX/artifact run is required for this C change.

---

## 2026-12-09 — Fix USB checker declaration order after config-scan policy expansion

- Exact-head USB regression #48271462536 on `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`: the GNU89/ASan/UBSan policy binary passed through the new descriptor-scan checks, but the Python source checker raised `NameError` because its new target-class validation slice referenced `search_devices_start` before that variable was assigned later in the script. Changed the slice anchor to resolve the `search_devices()` source offset inline; production C is unchanged.

---

## 2026-12-09 — Treat malformed target-class configuration descriptors as incomplete scans
- The same host policy group now emits a separate CI marker for the synthesized malformed-structure status, matching the checker’s required marker inventory; removed trailing whitespace left on the four updated search-call lines.

- Follow-up review of `search_devices()` found a second silent-skip path: when a matching VID/PID had `TargetClass` enabled, `libusb_get_config_descriptor()` failure, a zero-interface configuration or a missing first alternate-setting array caused `goto NextToken` without marking the overall scan incomplete. The new descriptor-query sentinel from the prior slice therefore still could not distinguish this metadata failure from a normal target-class mismatch.
- Invalid target-class configuration/first-interface results now set the same incomplete-scan status (preserving a negative libusb status, or using libusb's `-99` OTHER code for structurally malformed successful output). All four callers already abort on the sentinel. Added policy coverage and a static assertion that the config-validation failure records the error before skipping the candidate.

---

## 2026-12-09 — Fail closed when USB device descriptor enumeration is incomplete

- `search_devices()` skipped a device whenever `libusb_get_device_descriptor()` failed, then returned a normal count or NULL. The main path interpreted that as a complete scan and could report “Nothing to do” or make target-device success/count decisions without knowing whether an inaccessible device was the requested modem.
- The scan now records the libusb error and returns a distinct `USB_MODESWITCH_DEVICE_SCAN_ERROR` sentinel. All four callers (initial target count, default-device lookup, Sony re-enumeration and post-switch target recount) abort on that status rather than converting an incomplete scan to a valid no-match. `SEARCH_BUSDEV` filters bus/address before querying descriptors on unrelated devices. Added host policy tests and static call-site/order contracts; exact-head Actions pending.

---

## 2026-12-09 — Preflight every USB interface before driver detachment

- Review of `detachDrivers()` found it skipped interfaces with invalid alternate-setting counts or NULL arrays. If a later interface was malformed but an earlier one valid, `checked` still became nonzero and the function could report success; most switching call sites ignore this return value.
- Added a complete structural preflight across every active interface before the first kernel-driver query or detach. Missing, zero-count, negative-count and NULL arrays now abort before driver-side effects. Added mixed valid/invalid GNU89 ASan/UBSan policy cases and source-order assertions. Exact-head USB Actions pending; firmware L3 requires Build/TRX/artifact on the same production source SHA.

---

## 2026-12-09 — Update the USB list-acquisition checker for bounded enumeration

- Exact-head USB run #48269878847 on `4d75beac2cb10d0bf7262b34cf83d972ac39e928` failed in the static checker before descriptor checks: an existing contract still searched for the previous sentinel-loop form (`if (libusb_get_device_list...)` / `while ((dev = devs[i++])`) after `search_devices()` had been converted to a returned count and bounded `for` loop. Updated the checker to locate the count-returning call and bounded loop, and to require cleanup of a partially returned list on failure. Host GNU89/ASan/UBSan policy tests had passed.

---

## 2026-12-09 — Align libusb list checks and diagnostics with the shared validator

- Source review of `4d75beac2cb10d0bf7262b34cf83d972ac39e928` caught two follow-up contract details before relying on its new Actions: the MBIM source checker still expected the old inline `count < 0 || list == NULL` test after both scans were switched to the shared policy helper, and the new `search_devices()` error messages contained double-escaped newline sequences. Updated the checker to require the shared count/pointer validator and its host regression marker, and corrected the C diagnostics to emit real newlines. No enumeration or reference-lifetime logic changed.

---

## 2026-12-09 — Bound and release repeated libusb device-list scans

- `search_devices()` allocated a libusb device list on every scan, including the Sony re-enumeration retry loop, but never called `libusb_free_device_list()`. The sentinel walk also trusted a non-NULL, terminated array without checking the returned count. Repeated discovery attempts could accumulate device-list allocations and device references until process exit.
- Changed the scan to validate the count/list pair and iterate only within the returned count. The selected result is explicitly retained with `libusb_ref_device()`; the full enumeration list is freed before return, the previous retained selection is unreferenced when replaced, and `close_all()` releases the final retained device after closing its handle. Reused the count/pointer policy for the MBIM scan and added GNU89/ASan/UBSan tests for zero/nonzero counts, negative errors and NULL lists. Exact-head Actions pending.

---

## 2026-12-09 — Filter MBIM scans by the requested default USB IDs

- Review of the no-bus/device `SEARCH_DEFAULT` path found `findMBIMConfig()` only compared VID/PID when `mode == SEARCH_BUSDEV`. Without `-g`, the MBIM probe could inspect the first enumerated USB device instead of the requested `DefaultVendor/DefaultProduct`, and could report another device's MBIM configuration.
- Added an explicit matching policy: VID/PID is always required, while bus/address matching is additionally enforced only for `SEARCH_BUSDEV`. The bounded scan now continues past matching devices with fewer than two configurations or no MBIM match, and returns distinct no-device (`0`), matching-device/no-MBIM (`-1`), and incomplete scan (`-2`) results. Added GNU89/ASan/UBSan host cases for default ID matching and bus/device restrictions. Exact-head Actions pending.

---

## 2026-12-09 — Align the MBIM source checker with the independent interface index

- Exact-head USB run #48268536380 on `3f1912af97418aa0b6b4e6fddb86e0d8779017b2`: the GNU89 ASan/UBSan test binary passed all policies. The checker progressed through the updated device-open assertions, then raised `ValueError` because its MBIM class-access contract still searched for the old shared index `config->interface[i]`; the implementation correctly uses the new independent `interface_index`. Updated the static assertion to the new index. No production code changes.

---

## 2026-12-09 — Fix the USB device-open source checker regex

- Exact-head USB modeswitch Actions run #48268243315 on `840c38da6910b956f76e4cc1a1f663610610f6be`: the GNU89 ASan/UBSan regression binary passed, including the new MBIM scan-result policy. The source checker failed because its regex was over-escaped and searched for literal backslashes rather than matching the parentheses in each `libusb_open` call. Corrected the pattern to match the three call sites; production C code unchanged.

---

## 2026-12-09 — Bound MBIM device enumeration and preserve scan errors

- `findMBIMConfig()` reused one integer for both the outer `devs[]` cursor and the inner interface loop. After inspecting a configuration, the next device lookup could jump by the interface count and read beyond the device list. Replaced the sentinel walk with a `libusb_get_device_list()` count-bounded loop and independent `device_index` / `interface_index` counters.
- Device-list acquisition, matching-device descriptor reads, configuration descriptor reads and invalid interface/alternate-setting arrays now propagate a distinct scan-error result (`-2`); the MBIM CLI exits nonzero so the Tcl caller can distinguish incomplete detection from a normal no-MBIM result. Added C policy and source-contract regressions. Exact-head Actions pending.

---

## 2026-12-09 — Do not continue USB mode switching after driver-enumeration failure

- Follow-up call-site review showed `detachDrivers()` is ignored by almost every switching path; returning the legacy `2` platform-not-supported code on an active-configuration query failure would let those paths continue sending mode-switch messages without knowing the driver/interface set.
- Kept `2` for the explicit `LIBUSB_ERROR_NOT_SUPPORTED` platform case, but active-configuration query/shape failure now reports the error and calls `abortExit()` before any switch sequence can proceed. Added a source contract distinguishing the fatal query failure from the platform fallback. Exact-head Actions pending.

---

## 2026-12-09 — Reject negative MBIM alternate-setting counts

- Review found `libusb_interface.num_altsetting` is a signed `int`, but the structural guard accepted `size_t`. A corrupt negative count would be converted to a large unsigned value and incorrectly pass the nonzero check when the pointer was non-NULL.
- Kept the validation parameter signed and require `num_altsetting > 0`; expanded the policy regression to reject negative and zero counts independently from NULL pointers, and pinned the signed-count contract in the source checker. Exact-head GNU89/ASan/UBSan and XY-C1 checks are pending.

---

## 2026-12-09 — Prevent Tcl command injection through USB modeswitch dispatcher arguments
- Follow-up source review corrected the C escape spelling in the generated Tcl wrapper and diagnostics: source strings now contain single `\\n` escapes, which produce actual newline bytes at runtime. The source checker pins this contract to prevent a literal backslash-n from reaching `Jim_Eval`.

- `dispatcher.c` previously interpolated raw `argv` values into Tcl brace syntax (`{%s}`) before passing the generated script to `Jim_Eval`. A value containing a closing brace and Tcl commands could terminate the outer `set argv` list and execute as script text; a local Tcl reproduction confirmed command execution.
- Added a bounded list-element serializer that represents every non-NUL argument byte as a two-digit `\\xHH` escape inside a quoted Tcl-list element. The dispatcher now uses the serializer, reserves worst-case encoded-list capacity, rejects over-limit input instead of silently dropping it, and reports the count of accepted arguments accurately.
- Interpreter allocation and evaluation failures now return nonzero after appropriate cleanup. Added GNU89/ASan/UBSan policy tests for hostile metacharacters, exact byte round-trip, and non-mutating capacity rejection; extended the static source/CI path contract. No local firmware toolchain is available; exact-head Actions and XY-C1 validation remain to be checked.

---

## 2026-12-09 16:24 CST (UTC+8) — Adjust DDNSTO PID-reuse fixture for the extra executable read

- Exact DDNSTO Actions run #48259889440 on `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` failed in the pre-existing PID-reuse-during-exe-lookup case before reaching the new exec-transition regression. The generation-change injection still ran at executable lookup 2 and the code failed closed, but the test expected a total of 2 lookups; the new post-UID executable re-read correctly performs a third lookup before the final starttime mismatch rejects the PID.
- Updated the fixture's total lookup expectation to 3 and clarified its failure message. No production code or signal policy changed. The new stable-PID/starttime/UID executable-inode switch case remains unverified until this upstream fixture proceeds.
- AliDDNS exact-head run #48259733426 and HTTPD #48259733445 completed PASS on parent #8ab; its XY-C1 validation is checked separately. No local checkout/toolchain; hardware L4 NOT VERIFIED.

---

## 2026-12-09 16:18 CST (UTC+8) — Recheck DDNSTO executable inode after UID metadata

- AliDDNS follow-ups #96, #e01, #2ca and #8ab corrected AWK `/proc/<pid>/stat` path parsing, aligned the group identity state, removed the redundant numeric-PGID list and fixed the nested-worker readiness-marker checker quoting. Exact-head AliDDNS run #48259733426 and HTTPD run #48259733445 were still in progress at this checkpoint.
- DDNSTO's post-pidof inventory already revalidated PID starttime and UID around a `/proc/PID/exe` inode read. However, `execve()` changes the executable without changing PID starttime; an inode switch after the single executable read but before the final starttime check could leave a stale program identity in the signal snapshot.
- Added a second executable inode read after the UID-after check and before final starttime validation/publication. It must match both the earlier `/proc/PID/exe` read and the installed daemon inode. A deterministic mock keeps PID, starttime and UID constant while switching the inode between those reads; it requires UNKNOWN/nonzero and an empty signal log. Extended source-order contract.
- This catches exec transitions observed during the metadata window; shell procfs checks still cannot make the final metadata-to-kill interval atomic. Exact-head DDNSTO/Process/XY-C1 pending. No local checkout/toolchain; physical router L4 NOT VERIFIED.

---

## 2026-12-09 16:05 CST (UTC+8) — Make AliDDNS group-stop CI failure diagnosable

- Exact follow-up #48257912156 on `f6b7ef72b912d38adb0c60e08051bbc60a5bb708` still failed at the nested-worker stop postcondition, despite adding a ready-file barrier. All earlier AliDDNS API/IPv4/IPv6/DNS/custom-script regressions passed; the separate Process lifecycle, AI handoff, HTTPD, 802.1x and MiniUPnP checks on this SHA passed. The broader Process umbrella was still running at last poll.
- The prior test barrier only proved that the child had started, not that the production procfs snapshot actually captured its PID generation. The fixture now writes its real PID to the ready marker, asserts that exact PID appears in the original group-member snapshot, independently revalidates the snapshot, and captures `logger` diagnostics from stop to stderr on failure. This distinguishes a member-scan miss from a later refresh/signal failure. Production source remains unchanged until the exact failure branch is known.
- The synthetic recycled-PGID case remains downstream of the real integration case and has not yet run. No local checkout/toolchain or L3/L4 claim.

---
## 2026-12-09 16:02 CST (UTC+8) — Synchronize AliDDNS nested-worker stop fixture

- Exact-head AliDDNS run #48257341560 on `879ee4a58aadd90dd3acefb79e919211e94f89a9`: shell syntax and API/IPv4/IPv6/DNS/custom-script regressions all PASS; lifecycle integration reached the real nested-worker stop case then failed with `stop did not terminate the keeper's nested worker group`. The new recycled-PGID synthetic test was not reached.
- The integration fixture launched a TERM-ignoring child and called stop immediately after verifying only the keeper leader/session. It did not establish that the child existed before the production group-member snapshot, making the security anchor set scheduling-dependent. Added a child-written ready marker and bounded 5-second wait before invoking stop; the source checker now requires this readiness barrier. Production source is unchanged in this follow-up.
- The parent commit's exact-head Process inventory, MiniUPnP UDP/select/NFQUEUE, 802.1x and HTTPD checks passed; XY-C1 #48257341573 was still pending at last poll. No local shell/MIPS checkout is available. The recycled-PGID fixture remains unexecuted until the integration test reaches its tail.
- Base main: `879ee4a58aadd90dd3acefb79e919211e94f89a9`. Exact-head follow-up Actions pending; L3/L4 NOT VERIFIED.

---

## 2026-12-09 15:54 CST (UTC+8) — Anchor AliDDNS process-group signals to original member generations

- Exact-head DNS Forwarder follow-up `753e650d80c3a6af0950e0859da7af317c899660`: launch-path lifecycle #48255884671 PASS; Process inventory #48255884612 PASS; XY-C1 #48255884790 remains in progress at Cross-build. The lifecycle fixture retains the running process between UNKNOWN and timeout cases.
- AliDDNS review found that stop stored only numeric PGIDs for isolated keepers. After the original session/group became empty, a recycled PGID could make `kill -0 -$pgid` succeed and authorize TERM/KILL against a new unrelated group. The existing PID/start_time check ran only during initial group classification, not during later stop polling/signaling.
- Added an initial snapshot of observable `pid.start_time` members for each private PGID/SID and revalidated at least one original member's PID generation and group/session IDs before each pending check and signal. If the original member set has vanished while `kill -0` still sees that numeric PGID, stop fails closed as UNKNOWN and sends no signal. The initial group leader must appear in its own snapshot; an original child can anchor the group after the leader exits.
- Added deterministic procfs regression: original child remains a valid anchor after leader exit; after all original members disappear and a new group reuses the PGID, refresh and KILL both return UNKNOWN without signaling. Local test execution unavailable; exact-head AliDDNS workflow pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-09 15:50 CST (UTC+8) — Keep DNS Forwarder restart fixture state stable

- Exact-head DNS Forwarder run #48255620036 confirmed the production status-propagation source contract, DNS parser/session/init/event-loop C tests and shell lifecycle setup all passed up to the restart fixtures. The new UNKNOWN-stop case then removed the still-live fake PID, so the following pre-existing timeout case observed ABSENT and returned 0 instead of its expected timeout status 1.
- Corrected only the test fixture: the UNKNOWN case now leaves its original live PID untouched for the subsequent timeout/rollback cases. Production restart code is unchanged.
- Exact rerun and XY-C1 remain pending. The failure was a regression-fixture ordering issue, not evidence of a product-source defect; hardware L4 NOT VERIFIED.

---

## 2026-12-09 15:49 CST (UTC+8) — Preserve DNS Forwarder restart stop status

- `dns_forwarder_locked_action(restart)` used `if ! func_stop` followed by `return 1`, flattening every stop error. In particular, process-inventory UNKNOWN (2) was silently converted to the same status as a confirmed stop timeout (1).
- Restart now captures the real return code in the `else` branch, reports it and returns it unchanged; a replacement is still never launched after failed stop.
- Added a lifecycle fixture for UNKNOWN process inventory during restart and extended the source checker to require exact status propagation. The test also asserts no signal and no replacement launch.
- Base main: `edc64a1cb3a97e745220e2565edef11678805f3e`. Exact-head DNS Forwarder, Process and XY-C1 Actions pending; local tests unavailable. Hardware L4 NOT VERIFIED.

---

## 2026-12-09 15:48 CST (UTC+8) — Fail closed on USB modeswitch config-line OOM

- A follow-up review of `ReadParseParam()` found an unchecked allocation: `ConfigBuffer[numLines] = malloc(...)` was immediately dereferenced by `strcpy`. Under memory pressure the parser would crash rather than fail safely.
- Added an injectable checked line-duplication helper. Production now detects NULL, reports the allocation failure, closes the active input stream and invokes `abortExit()` before increasing `numLines`. The line is never published partially.
- Added GNU89/ASan/UBSan regression for injected allocator failure, exact requested size, successful full copy and NULL input/allocator. The source checker enforces the null guard and abort before `numLines++`.
- Base main: `018036183ce391455d5710fcec66fed53939ee07`. Local test execution is unavailable; exact-head USB workflow, all triggered push Actions and XY-C1 pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-09 15:46 CST (UTC+8) — Align USB product-list checker with lookup order

- Exact-head USB modeswitch run #48254672724 on `3be7568cc45e963d1a7a5448e106392e22f4f252` compiled and passed the GNU89 ASan/UBSan parser and 16-bit ID boundary regression. Its static integration checker then failed because the new assertion incorrectly required `DefaultProductList` formatting before `libusb_init()`.
- The production sequence intentionally formats the target product list before libusb initialization, then formats the default product list immediately before the default-device lookup. The all-ID/class range guard already runs before libusb. Corrected the checker to enforce those actual call-order contracts without moving production behavior or weakening the pre-I/O validation.
- This is checker-only; no C source or test behavior changed. Parent main: `3be7568cc45e963d1a7a5448e106392e22f4f252`. Exact-head USB modeswitch rerun, remaining parent-SHA Actions and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-09 15:42 CST (UTC+8) — Reject out-of-range USB product IDs before formatting

- Source review of `usb_modeswitch.c` found that `DefaultProductList` is a five-byte buffer populated by `sprintf("%04x", DefaultProduct)`, while CLI/config parsing accepted unchecked `strtol` values. A product ID wider than 16 bits can write beyond the buffer into adjacent global state; invalid vendor/product/class values also reached device selection without descriptor-width validation.
- Added shared 16-bit USB ID and 8-bit interface-class policies, validated default/target IDs before formatting or libusb initialization, and replaced both target/default product-list formatting calls with a capacity-preflighted four-digit formatter. Existing zero/unset behavior and the `TargetProduct == -1` sentinel are preserved.
- Extended the GNU89 ASan/UBSan regression with valid 0/0xffff boundaries, negative/overflow rejection, small-buffer/NULL rejection, and canary preservation. Extended the production source checker; existing workflow triggers already cover every changed code/test/checker path.
- Base main: `f01ab876d7ac9ef363e6352f9734f2ac423032e4`. Local checkout/toolchain unavailable, so host tests were NOT RUN locally. Exact-head USB modeswitch Actions, repository push Actions, and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Validate /tmp trust boundary before VPN lifecycle locking

- Reviewed `vpn_server_lifecycle_lock.h`: the production wrapper opened `/tmp/.vpns.lifecycle.lock` directly, while the sibling `vpn_server_lease_lock.h` explicitly verifies `/tmp` using `lstat`, requiring a directory owned by root with the sticky bit. The lifecycle lock's comment also relies on a stable, root-private inode, but it did not enforce the directory property that prevents unprivileged unlink/replacement of the lock name.
- Added the same root-owned sticky-directory trust policy to the lifecycle lock and check `lstat("/tmp")` before opening its stable lock inode. Added focused regression coverage for accepted/rejected parent metadata and extended the VPN lifecycle static checker. Existing arbitrary-path lock tests remain available for contention/symlink/hardlink behavior; no workflow wiring change is needed because all affected files are already in both path filters.
- Parent main: `2cb7a6559f40f17e305e627e307f15e8237da3cd`. Exact-head VPN stability, other push Actions, and XY-C1 Build/TRX/artifact are pending. No cross-build/router result is claimed; physical L4 remains NOT VERIFIED.

---

## 2026-12-09 — Align PoPToP control checker with manager-owned cleanup

- Exact production source commit `75986311405e873507cabc3e544e7d0d75868f4e` passed PoPToP PID-file/startup run #48250708032, including the new manager-error policy binary and lifecycle source checker.
- Its separate control-signal run #48250707952 passed shell syntax and the SIGPIPE/select runtime policy binary, then failed in `scripts/check_poptop_control_select.py` because two source assertions still expected the old fatal `exit(-1)` and raw `return -1;`. The manager now deliberately returns `pptpd_manager_error_status(saved_errno)` so top-level daemon cleanup can stop BCrelay.
- Updated the control checker to enforce the new return contract, absence of fatal manager exits, errno-preserving error policy, and top-level BCrelay cleanup ordering. Added the manager-policy header to both workflow path filters so changes to the consumed policy retrigger the check. No production source or runtime test changed in this follow-up.
- Parent main: `75986311405e873507cabc3e544e7d0d75868f4e`. Exact-head checker-only workflow, remaining repository Actions and XY-C1 Build/TRX/artifact are pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Route PoPToP manager failures through daemon-owned cleanup

- `pptp_manager()` contained six fatal `exit(-1)` calls. The daemon starts BCrelay as a separate child before entering the manager; a manager-side exit bypasses `pptpd.c`'s post-manager cleanup, leaving BCrelay running after manager setup/descriptor/select failures.
- Changed fatal manager exits (plus signal-pipe read error) to return a negative failure status with original errno preserved. `pptpd.c` receives the failure and executes its existing BCrelay SIGTERM cleanup before daemon exit.
- Added a GNU89 manager-error policy regression for errno preservation and deterministic EIO fallback, wired into the PoPToP workflow, Makefile distribution/dependencies and static integration contract. Pidfile publication and client-accept behavior are unchanged.
- Parent main: `3f0ff206c8d56f00d77e0d2899b152df4b73f327`. Exact-head PoPToP regression, repository push Actions and XY-C1 Build/TRX/artifact are pending. Detect-internet source SHA d5 XY-C1 #48249364460 remained in progress at last poll; L3 is not yet verified. Physical L4 NOT VERIFIED.

---

## 2026-12-09 — Correct compact-token assertion in detect_internet source contract

- Production/test commit `d5e6596255ee9444efef9b7dd795e043c51174e6` was published and exact Actions launched. Detect-internet run #48249364530 passed all four GNU89/AddressSanitizer/UndefinedBehaviorSanitizer host binaries, including the new connect errno-preservation regression, then failed in the inline static checker at line 69.
- The checker compacted the source with `"".join(connect_body.split())` but searched for `"return ret;"`, which can never match the compact string `returnret;`. Corrected only that checker token. Production source and tests are unchanged.
- Exact run #48249364530 status: FAIL in source-contract checker only. XY-C1 #48249364460 was still in progress at this log entry; all other exact-SHA workflow results must be reconciled after the follow-up commit. Parent main: `d5e6596255ee9444efef9b7dd795e043c51174e6`. Physical L4 NOT VERIFIED.

---

## 2026-12-09 — Preserve detect_internet connection errors across close()

- Reviewed `detect_internet.c` and its status-bearing probe path. `di_connect_to_host()` explicitly restored the `FD_SETSIZE` error after closing an invalid descriptor, but the common `done_exit` cleanup closed the socket without preserving `errno` from the operation that caused the exit. A cleanup-time close error could therefore mask a connect refusal, select timeout or other primary failure.
- Added `detect_internet_connect_errno_after_close()`, used it after the final socket close, and added GNU89 host regressions for preserving `ECONNREFUSED`, falling back to `EIO` when the operation errno is missing, and not leaking cleanup errors after a successful connection. Extended the source-contract checker to require the save → close → restore order.
- Parent main: `e36891f2297dd5a3ef9224fbd1f5868d64a7532b`. Exact-head detect-internet, repository-wide push Actions and XY-C1 checks are pending. No local router/cross-compiler result is claimed. Physical L4 remains NOT VERIFIED.

---

## 2026-12-09 — Trigger AdGuardHome config verification when its identity fixture changes

- Exact AdGuardHome config-security run #48238984700 on `c78c4805df8b04cafedffd2546e8564868e1a6b1` passed shell syntax and every shell/runtime regression, then failed in the static checker because it also consumes a PASS marker from `trunk/user/adguardhome/tests/adguardhome_process_identity.sh`; that marker was not yet present at the run's revision.
- The identity marker/regression was subsequently added and passed exact process-identity run #48239082981 plus process-inventory run #48239083018 on `475e7aa5cfafea0ee016bcc540361c51c6d5b95e`. XY-C1 #48239083066 also passed Build, TRX verification and artifact upload on that source tree.
- The config workflow's push/pull_request path filters omitted the identity test file even though `scripts/check_adguardhome_config.py` reads it. Added the file to both filters so future changes to a consumed test cannot leave config integration unverified. No production source or test assertion changed; exact-head config-security run is pending.
- Parent main: `9a6144d1bbc363c8213b024e5d0fe3b1f7b7df42`. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Point HTTPD NAT input check at the snapshot builder

- Parent main: `aa887bb696f25d10be60862b09b8b8ac854656f0`. Exact-head HTTPD run #48246675032 passed the firewall filter/boot assertions repaired in the previous slice, then failed at a stale NAT assertion: the checker scoped `firewall_ipv4_address_is_safe(lan_ip_setting)` to legacy `ipt_nat_default(void)`, which is now a checked-read compatibility wrapper delegating to `ipt_nat_default_with_snapshot(int is_nat_enabled)`.
- Retarget the same IPv4 input-validation assertion to the snapshot builder body. This preserves the intended security contract and changes only the workflow checker, handoff and log; no production source changed.
- On parent SHA, AI handoff, workflow-size, MiniUPnP UDP/NFQUEUE/select and 802.1x Actions all passed. The corrected exact-head HTTPD rerun is pending. Firewall boot snapshot source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` remains L3-verified by XY-C1 #48244523991 (Build/TRX/artifact PASS); physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Remove contradictory HTTPD firewall boot snapshot assertion

- Parent main: `a760179beef7126d7c96739fae1513592d965a0e`. Exact-head HTTPD run #48245557366 passed its GNU89 host policy binaries and preceding integration assertions, then failed in the final firewall boot source contract: an earlier assertion required the snapshot-aware IPv4 filter builder and prohibited the legacy no-argument wrapper, while a later stale assertion still required that forbidden wrapper.
- Replace the contradictory assertion with an ordering contract requiring `ipt_filter_default_with_snapshot(firewall_enabled)` before firewall startup status evaluation. This changes only `.github/workflows/httpd-security.yml`; no product source or runtime behavior changed, and no test requirement was removed.
- Exact-head HTTPD and AI handoff Actions are pending for this correction commit. The firewall boot source tree `7c269174d0c0334f685eea8b6cdf0f72ebd42068` has exact XY-C1 run #48244523991 PASS for Build XY-C1, TRX verification and artifact upload (L3 VERIFIED for that source). Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Align HTTPD's firewall boot guard with atomic NVRAM reads

- The first HTTPD checker refresh on `649577d8c345a3aa2a8db13ad5d2aec12fe5ade3` correctly found the new IPv4 filter builder/wrapper split, but then reached a second stale block that still expected two independent `rc_read_firewall_boot_enabled()` calls and the old no-argument NAT/filter restore APIs.
- Replaced those assertions with checks for the single `rc_read_firewall_boot_enabled_snapshot()` invocation, both transaction callback families, the paired `fw_enable_x` / `wan_nat_x` fields, shared status propagation, and snapshot-aware IPv4 table builders. The pre-existing unreadable-enable-state policy regression remains required.
- Run #48245322636 therefore failed in the stale integration assertions after all preceding HTTPD steps passed; this correction is workflow/test-only. Exact rerun and current XY-C1 Build/TRX/artifact status remain pending.

---

## 2026-12-09 — Refresh stale CI source contracts after helper refactors

- On exact main SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068`, Detect-internet Signal Lifecycle Regression #48244523959 and HTTPD Authentication/Security Regression #48244524401 each failed in a static source-contract assertion; all preceding steps in their respective jobs passed.
- Detect-internet's check expected a direct `record_service_stop_status(...)` call inside `stop_services()`, but the implementation correctly routes each stop hook through `RECORD_SERVICE_STOP`, which resets errno, invokes the hook and records the first failure. The updated check verifies both the macro invocation and its helper/aggregate behavior.
- HTTPD's check expected the old `ipt_filter_default()` implementation itself to contain `return result;`. The firewall snapshot refactor moved rule generation to `ipt_filter_default_with_snapshot()`; the legacy wrapper now checked-reads the flag and delegates. The updated check pins this division while retaining the IPv6 builder assertion.
- These are test-contract corrections only; no production source behavior changed in this slice. Re-run both workflows on the new exact main SHA. XY-C1 Firmware Validation #48244523991 was in progress on production source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` at the last poll; reconcile its Build/TRX/artifact results separately. Physical router L4 remains unverified.

---

## 2026-12-09 — Read firewall and NAT boot gates from one NVRAM transaction

- Follow-up review found that the preceding boot-table snapshot fix still fetched `fw_enable_x` and `wan_nat_x` in two separate checked reads. Each value was passed consistently to its table builder, but a paired NVRAM update could still make the boot gate observe two different configuration generations.
- Replaced the independent reads with one `rc_wan_nvram_copy_snapshot()` transaction covering both keys. The transaction callbacks use `nvram_transaction_begin/get/end`; both cache-backed values are copied before the shared lock is released. A read or close failure invalidates the complete pair and leaves both prerequisites disabled.
- Added policy regressions for exact legacy string matching, missing/malformed values, invalid outputs and transaction errors. Updated the source checker and embedded workflow guard to require the transactional callbacks and single boot call.
- Base main: `23b13d95e15dee15b0776eb71004143ff854460d`. Exact-head tests, Actions and XY-C1 are pending; no local compiler or physical router is available, so no L3/L4 claim.

---

## 2026-12-09 — Align firewall startup integration guard with snapshot-taking boot builders

- Exact-head Firewall Startup Stability Regression #48243269589 passed the checked NVRAM checker, all initial firewall sanitizer binaries and the static-route regression, then failed in the embedded boot integration contract with `ValueError: substring not found`.
- The new boot code intentionally calls `ipt_nat_default_with_snapshot(nat_required)` and `ipt_filter_default_with_snapshot(firewall_enabled)`; the older embedded guard still searched for the no-argument NAT call and expected LAN/NAT reads inside the compatibility wrapper. The wrapper now delegates those reads to the snapshot builder. This was a stale test contract, not a production compile or policy-test failure.
- Updated the embedded workflow check to verify the checked boot values precede their respective snapshot calls, both table restores precede the WAN gate, the NAT compatibility wrapper delegates to the snapshot builder, and LAN/netmask/loopback reads remain checked before rule-file publication. The filter snapshot builder is now checked for boolean validation before file creation.
- Parent source SHA: `48918d18d17832ab817d83cd00b2ca5e7a8b9480`. Corrected workflow run is pending; no target firmware L3 or hardware L4 claim.

---

## 2026-12-09 — Bind boot default firewall tables to the checked enable snapshot

- `init_router()` captured checked `fw_enable_x` and `wan_nat_x` values for the WAN-start gate, but then called the default IPv4 filter/NAT builders that independently reread those same keys. A concurrent NVRAM update could therefore make the gate evaluate one state while the table builder successfully published the opposite state (for example, WAN startup requires NAT but the default NAT builder applies the disabled table).
- Added explicit snapshot-taking default-table entry points and passed the exact values already read by the boot gate. The legacy zero-argument entry points remain as checked-read wrappers for other callers; loopback and LAN addressing settings retain their own checked reads.
- Extended the existing firewall NVRAM source-contract checker to pin the snapshot call graph, reject a second enable-key read inside either boot builder, and validate the compatibility wrappers. The existing firewall startup workflow already runs this checker on these source paths.
- Parent main: `b9a01db39fe81713a5926542a7c55b3845de61f3`. Host execution and exact-head Actions are pending; no firmware L3 or router L4 claim.

---

## 2026-12-09 — Align LPRng PID probe checker with generation-aware queue status

- Exact-head LPRng SIGCHLD run #48239888584 passed the new queue-owner PID-generation policy under GNU89/ASan/UBSan and passed `check_lprng_child_identity.py`, then failed `check_lpd_pid_probe.py`. The latter still asserted that `Job_printable()` calls the numeric `lpd_server_pid_is_alive()` twice.
- The queue-owner change intentionally replaces those two direct probes with `lpd_server_job_pid_is_alive()`, which uses the recorded PID/start_time and procfs tri-state validation for modern records while retaining the positive-PID/EPERM-aware probe only for legacy hold records. The same checker already had a later block verifying the generation-aware wrapper for both job and destination records.
- Updated the stale first assertion to match the new wrapper and prohibit direct numeric PID probes from leaking into `Job_printable()`. The production source and tests are unchanged. Parent main: e758db49a110af973c60431f6453c324901c27bf.

---

## 2026-12-09 — Fix LPRng queue-owner source checker after API export

- Exact-head LPRng SIGCHLD regression #48239524251 passed all seven GNU89/ASan/UBSan host policy binaries, including the new queue-owner generation comparison, then failed its source integration checker before downstream tests ran.
- The production commit exported `lpd_job_server_identity_status()` from `lpd_jobs.c` and declared it in `lpd_jobs.h` so `getqueue.c` can share the validator. The checker still searched for the former `static int` definition, causing a Python `ValueError: substring not found`.
- Updated the checker to inspect the now-public definition and require its exact header prototype. No production code changed in this correction. Parent main: 762e3ad42ba04f455f7c5ed05c3e9755fac06e31.

---

## 2026-12-09 — Validate LPRng queue status against recorded PID generations

- `SERVER_IDENTITY` already stores the LPD PID plus Linux start time, and cleanup/removal paths validate that generation. `Job_printable()` only used `kill(pid, 0)`, so after PID reuse it could continue reporting an unrelated process as the print worker and leave the old job stalled.
- Reused the existing tri-state LPD generation validator for both job and destination status. Exact generation means active; confirmed absence/reuse means inactive; malformed or unreadable identity remains active (fail-closed). Older records without `SERVER_IDENTITY` keep the legacy PID probe.
- Added GNU89 unit coverage for generation precedence, PID-reuse handling, UNKNOWN fail-closed behavior, and legacy fallback; extended the PID-liveness integration checker and Broadcom Makefile dependency list.
- Parent main: `845f4bca508b7b6d4791b69ad8395317d7c32a11`.

---
## 2026-12-09 — Align AdGuardHome config contract with private process snapshot staging

- Exact-head config-security run #48238984700 had passed launcher syntax and the complete configuration/lifecycle regression, but its final Python source-contract checker still required the pre-fix first-pass write `adg_process_ids="$adg_process_ids ..."`. The production code now stages first-pass identities in `adg_scan_candidate_ids` and publishes only `adg_scan_verified_*` after the complete second identity pass.
- Updated the checker to require private candidate staging, forbid direct public PID/ID appends during the scan, retain the post-walk generation checks and final publication assertions, and verify the new UNKNOWN/no-partial-snapshot regression plus the top-level reset before pidof parsing.
- This is a stale test-contract correction; the original run did not identify a production regression. Parent main: 475e7aa5cfafea0ee016bcc540361c51c6d5b95e.

---

## 2026-12-09 — Normalize AdGuardHome regression fixture newlines

- Before relying on the new process-identity run, corrected two test fixture `printf` format strings that contained a literal double-backslash sequence instead of a single shell newline escape. The malformed stat record remains intentionally truncated; the pidof stub now emits a normal newline-terminated invalid token.
- Parent main: c78c4805df8b04cafedffd2546e8564868e1a6b1.

---

## 2026-12-09 — Keep AdGuardHome UNKNOWN process snapshots unpublished

- `adg_process_scan_once()` accumulated validated PID/start-time pairs directly into the public `adg_process_pids`/`adg_process_ids` globals while still walking procfs. A later live PID with malformed/unreadable metadata could return UNKNOWN after earlier daemons had already been exposed as a partial set. In addition, a malformed pidof result returned from `adg_process_state()` before the scanner reset could leave identities from a previous successful call visible.
- Stage first-pass matches in a private PID-generation list and publish the verified snapshot only after the complete scan and second identity pass succeed. Clear public outputs at the start of the top-level state query as well as the scanner.
- Added regressions for a valid early daemon followed by a malformed live procfs record, and for a malformed pidof result following a stale pre-populated snapshot. Both require UNKNOWN with empty public PID and identity outputs.
- Parent main: eca73d6aa7312e59a26318002ddd435f284e99c7. AdGuardHome process-identity Actions will be checked after publication.

---

## 2026-12-09 — Retry interrupted CheckPC STTY child wait

- The STTY portability probe's second child-wait loop treated `waitpid()` returning `EINTR` as a fatal test failure and stopped waiting, even though the child could still be running. The preceding lock test and later file-lock tests already retry `EINTR`.
- Made only non-`EINTR` wait errors fatal; interrupted waits now return to the loop and continue collecting the child status.
- Extended the LPRng SIGCHLD source-contract checker to pin the `Test_port()` STTY wait branch so the retry behavior cannot silently regress.
- Parent main: `eca73d6aa7312e59a26318002ddd435f284e99c7`.

---
## 2026-12-09 — Align DNS Forwarder legacy checker assertion with staged publication

- Exact-head DNS Forwarder workflow #48238437466 failed in the Python source-contract step before compiling/running host regressions. A second, older assertion later in the same checker still required direct appends to the public snapshot, contradicting the newly staged candidate buffer.
- Changed that stale expectation to enforce the no-public-prefix contract. The earlier new assertions already require candidate staging and one post-revalidation publication point.
- Parent main: 0a39b03133082da3db778b60e9e6f5590f60b41b.

---

## 2026-12-09 — Keep DNS Forwarder UNKNOWN snapshots unpublished

- A follow-up contract review found that `dns_forwarder_process_state()` appended initial pidof candidates directly to its public snapshot before validating the rest of the list and reconciling procfs/comm inventories. Although callers correctly failed closed on return status 2, diagnostics or future callers could observe a valid prefix alongside UNKNOWN, contradicting the no-partial-publication invariant.
- Introduced a private candidate snapshot used for pidof and exact-executable inventory merging. The public `dns_forwarder_snapshot` stays empty on every early UNKNOWN exit and is assigned exactly once, only after post-scan PID/start-time revalidation succeeds. Confirmed ABSENT and UNKNOWN remain distinct.
- Added a deterministic two-candidate regression: the first PID has the expected executable, the second live PID has an unrelated executable; the inventory must return UNKNOWN and expose no first-PID prefix. Updated the source contract checker.
- Parent main: 0e39ce3fb53b84e4c0727aba9cc851f043e10c63. Exact-head DNS Forwarder/Process/AI workflows and firmware-input gating will be rechecked.

---

## 2026-12-09 — Export DNS Forwarder race-test pidof counter

- Exact-head DNS Forwarder run #48237730274 passed the Python source checker, upstream-port parser, constructor rollback regression and event-loop regression, then failed in the new lifecycle case because its fake `pidof` subprocess expected `FAKE_PIDOF_CALLS_FILE` but the harness had not exported that test path.
- Exported the counter-file location alongside the other fake-process environment. The test's generated AWK entrypoint now uses ordinary shell parameter expansion.
- Parent main: 4613367337a8aba75b61f78431f95fc36a771fbe.

---

## 2026-12-09 — Fix DNS Forwarder race-test entrypoint quoting

- While reviewing the queued exact-head run, caught a shell-test harness issue before relying on its result: the generated AWK test entrypoint escaped shell parameter markers, which would prevent the injected test argument and captured status from expanding in the generated shell script.
- Corrected the AWK string literals so the generated test shell evaluates the argument, status and snapshot variables. Production process-snapshot code is unchanged.
- Parent main: dddaa7eadc7c45e8dbc216cc177bb8201b705e61.

---

## 2026-12-09 — Correct DNS Forwarder checker snapshot assertion

- Exact-head DNS Forwarder workflow #48237593677 failed at its first Python source-contract assertion, before any host test was run. The checker encoded a backslash before the literal shell `$`, so it expected a character absent from the production script; this was a checker-only mistake, not a product-source failure.
- Corrected the assertion to compare the literal shell assignment without the spurious backslash. The lifecycle regression and remaining workflow steps are being rerun on the new commit.
- Parent main: 159fa26e32f3cccbfe489585fa98d16c0e7e2e63.

---

## 2026-12-09 — Revalidate DNS Forwarder pidof snapshot after full inventory

- The initial `pidof` identities were merged into the published snapshot before the independent procfs and shared comm inventories finished. If a candidate exited or was recycled during those scans, the final comm inventory could correctly report ABSENT while the stale non-empty snapshot still made `dns_forwarder_process_state()` return RUNNING. An idempotent start could therefore report success while the daemon was absent.
- Revalidate every merged PID/start_time token after both inventories. Drop only positively vanished/zombie or changed-executable candidates; a live generation/UID/read uncertainty clears the snapshot and returns UNKNOWN. Publish only the fully revalidated set.
- Added a deterministic regression where the first pidof result captures PID 789, subsequent comm checks replace it with another generation and executable, and the function must return UNKNOWN with no published PID tokens. Updated the source-contract checker.
- Parent main: 7075e954a6ec85450d71cc85ad83b5ea8b08aa8d. Exact-head DNS Forwarder and XY-C1 validation will be checked after publication.

---

## 2026-12-09 — Align WAN DHCP callback contract with atomic DHCPv6 state publication

- Exact-head WAN DHCP callback regression #48235559399 passed all host binaries, including the new DHCPv6 callback generation regression, but its final static integration assertion still expected the old in-place state file to be both lock inode and data record. The production refactor now separates stable `.lock` acquisition, read-only state loading, and staged atomic rename.
- Updated the workflow contract to verify those three production roles separately, including ENOENT/allow-missing behavior, no-follow lock-file acquisition, and atomic temp-file publication.
- Parent main: 82f6a1a8329c24d31457f13bb8341a2c3b702c2a.

---

## 2026-12-09 — Move DHCPv6 generation cleanup declaration ahead of early test

- The first declaration-only correction was placed after an earlier test that already calls the cleanup helper. Exact-head GNU89 -Werror therefore reported the same implicit declaration; no production-source failure was involved.
- Moved the prototype immediately below the policy include so every regression sees it before use.
- Parent main: 465d8355f33c72a5f15bb7e3bcca6e260d034611.

---

## 2026-12-09 — Fix DHCPv6 generation test declaration order

- Exact-head DHCPv6 IA publication #48235281113 and WAN DHCP callback #48235281174 reached the new callback regression and failed under GNU89 -Werror because the new cleanup helper was called by an earlier test before its static definition. The production generation code and the preceding host regressions had compiled/passed up to this declaration diagnostic.
- Added the missing forward declaration in the test translation unit; no production behavior changed.
- Parent main: a08ef5ec48ba99fec86c01c30a6d30ac50f20964.

---

## 2026-12-09 — Atomically publish DHCPv6 callback generations

- The callback generation file also served as the fcntl lock inode. Its update truncated the only valid token before writing; a short write, I/O error, or interrupted process could leave an empty/partial record that every later start, stop, and callback rejected, permanently wedging DHCPv6 until /tmp was cleared.
- Split serialization into a stable sibling .lock inode and the replaceable generation record. New generations are written to a private sibling temporary file, checked, fsynced, and atomically renamed while the stable lock remains held. An unsuccessful partial write now removes only its temporary file and preserves the prior generation.
- Added regressions for a short write followed by EIO, unchanged prior generation after failure, lock-file symlink rejection, and stop/callback fencing across atomic state replacement. The existing DHCPv6 IA publication workflow compiles this production policy under GNU89 with ASan/UBSan.
- Parent main: b45803649d96a6a63c6fee38c5bd6d827600534b. Exact-head CI will be reconciled after commit publication.

---

## 2026-12-09 — Correct runsvdir host-test include path

- The source commit `2a6f00551a9ed983c57dd34fc56ae6422ecdf002` added the dedicated runsvdir SIGCHLD workflow. Reviewing the test's relative include against its actual `libbb/tests` directory showed it must traverse two parents to reach BusyBox's root `include` directory. Corrected the include and pinned the path in the static checker before relying on the first workflow result.
- The original exact-head run #48231974810 was pending at this correction; its result will be recorded separately. This is a test-build correction only; production source is unchanged.

---

## 2026-12-09 — Restore runsvdir child waits when SIGCHLD is inherited ignored

- `runit/runsvdir.c` waited for its `-s SCRIPT` child with `while (wait(NULL) != pid)`. An ignored `SIGCHLD` disposition survives `execve`; in that environment children are auto-reaped, `wait()` returns `ECHILD`, and the old loop spins forever, preventing the signal action from completing. Any other wait error also caused the same unbounded loop.
- Added a scoped SIGCHLD guard: save the inherited disposition, temporarily install `SIG_DFL` before spawning the script, reap any exited service children until the script is reaped, then restore the original disposition. The wait helper retries `EINTR` but propagates `ECHILD` and other terminal errors.
- Added GNU89 ASan/UBSan regressions for inherited `SIG_IGN` and real child wait, restoration, interleaved service-child reaping, EINTR retry, ECHILD/errno-less failures and invalid input. A static checker verifies guard/spawn/wait/restore ordering. Exact-head Actions are the test gate; no local compiler result is claimed in this connector-only environment.
- Parent main: `0e59ab67b889d3196df41336dbcfa8dfda641788`.

---

## 2026-12-08 — Fix BusyBox stat checker Python syntax

- Exact source SHA `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1` showed that the previously repaired PID-list checker now passes, but the newly added procps stat checker stopped at a Python `SyntaxError: unterminated string literal` on the literal used to assert the `%llu` format. This was a checker syntax failure, not a C compilation or regression failure.
- Simplified that source assertion to check the `%llu ` format token directly. On corrective SHA `23d9384b48a1f901c2202f961e9eaf9c8b2521ea`, AI handoff documentation run #48230924772 passed. BusyBox parser, pgrep identity and preceding sanitizer tests passed; re-run the full exact-head workflow after this repair.

---

## 2026-12-08 — Align BusyBox 64-bit regression and handoff contracts

- Exact source SHA `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1` compiled and passed the bounded stat parser regression, the 64-bit field-22 test, and the pgrep identity policy test. The broad BusyBox procps job then stopped at the static source checker because it still expected the former `overflowing start_time values are rejected` assertion text after the test was intentionally made specific to `ULLONG_MAX`.
- The AI handoff checker also required the canonical `## Active task` heading; the source commit's handoff had an equivalent but differently titled section. Updated the checker expectation and restored the required handoff heading. No production source was changed in this corrective commit; exact-head reruns are required.

---

## 2026-12-08 — Preserve 64-bit Linux process generations on 32-bit builds

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal writer. BusyBox stored and parsed it as `unsigned long`, which truncates on 32-bit MIPS after the counter exceeds `ULONG_MAX` (about 497 days at 100 Hz). This breaks PID-generation identity checks and can misorder `pgrep -o/-n` candidates on long-running routers.
- Widened the canonical stat parser, `procps_status_t`, public PID-generation APIs, candidate snapshots, timeout NOMMU re-exec serialization, and BusyBox consumers to `unsigned long long`. The scanner validates field 22 with the bounded parser and avoids re-parsing it through the 32-bit FAST_TOP helper. `ps etime` now formats the full counter.
- Added regressions for exact `4294967297` parsing (above 32-bit `ULONG_MAX`), full `ULLONG_MAX` parsing/overflow, 64-bit oldest/newest ordering and NOMMU timeout generation serialization. Static contracts enforce the 64-bit types and API use.
- Parent main: `936bdbc12401f96d15fc4a628cac2a1f07279fa4`. The existing BusyBox procps workflow already includes the modified production/test/checker paths in both push and pull-request filters. Exact-head Actions are the validation gate; no local firmware build or hardware validation is claimed.

---

## 2026-12-09 12:15 UTC+8 — Bound interrupted writes in wpa_supplicant PID-file publication

- The shared daemon PID-file writer retried `write(2)` after `EINTR` without a limit. A sustained stream of caught-signal interruptions could hold the post-daemonization startup path indefinitely before the PID file was published.
- Added an injectable writer seam and an eight-consecutive-`EINTR` limit. Positive write progress resets the consecutive retry budget; zero/oversized progress and errno-less failures return `EIO`, while genuine errors are preserved. Added GNU89 ASan/UBSan regression cases for partial writes interleaved with interruptions, retry exhaustion, zero progress, oversized results, errno-less failure and invalid descriptors. Existing workflow path filters already cover the header, test and checker.
- Parent main: `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc`. Source, tests, checker and this record are in THIS COMMIT. Local checkout/compiler tests were unavailable; exact-head Actions are the validation gate. No firmware L3 or physical-router L4 claim.

---

## 2026-12-09 — Complete BusyBox process selection and firmware trigger coverage

- BusyBox `pgrep -o/-n` selection now compares kernel process start times, and its complete-inventory/current-generation contract is covered by the source checker and sanitizer regression. Source commit `bdf679a221fcb3cfba4cd28e0da0dc626b238699` plus checker corrections `75f798e6848e2c37542c7674efa7d36fa74f1107`, `2f6afbad5b57ccaf5778f561095f89d6bfb6cf9c` and `87df3de47cd9f437fe6c690d5ac52fafce77ad92`.
- BusyBox `pidof -s` now stops after the first PID actually emitted across multiple names. Main source/policy commit `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`; testsuite regression `de079d140521ea321c02bcd5cf443e781517601c`; XY-C1 input-trigger correction `2c5c2289f2962e81c5df99f961baeb54907ddd32`.
- Exact-head BusyBox #48227340474 (43 steps), Process inventory #48227340401, storage #48227340428 (63 steps), HTTPD #48227340429, AI docs #48227341254 and workflow-size #48227340443 all PASSed on `de079d14`. The XY-C1 workflow #48227707854 for `2c5c228` had completed its guards and was still building; TRX/artifact were pending at the last inspection. No L3 claim for that SHA at this checkpoint.

---

## 2026-12-08 — Transmission reload regression is now explicitly gated

- Added argv-bearing procfs fixtures for Transmission reload identity, with the expected fd-backed config/log/PID-file argument tokens: `12ea409201f100ce7a3a37fd594b975214a1425f`.
- The dedicated Transmission identity workflow now runs `reload_status.sh` as well as the PID-reuse snapshot test; workflow path filters cover the production script, both tests, static checker, and workflow itself.
- Latest Transmission source commit checked: `303217bf1958a50164103b75f7b459836f062b89`. Workflow state: run #48223952578 failure, reload=not-listed.
- Current main before this log update: `66dca62f1a8e54db4358028c46d4e5a40bb3c3ab`; backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No firmware TRX or physical-router L4 result is claimed.

---

## 2026-12-08 — Tighten BusyBox process signalling and complete Transmission argv test fixture

- `41dad9aa036bf280563e532a3a93fb1fdd9b919f`: double-read start-stop-daemon `--user` UID metadata; treat changes between reads as UNKNOWN/EAGAIN. Exact BusyBox user-policy test/workflow and Process inventory workflow were observed PASS on this SHA.
- `ee451473918344cb4116b3025722d13a545f2bd5` plus checker correction `0d5acc2775db68215c9d489e1039c32eb04a164a`: make pkill exit status depend on successful `kill(2)`; policy host test with GNU89 + ASan/UBSan passed; corrected BusyBox and HTTPD workflows passed on exact SHA.
- `303217bf1958a50164103b75f7b459836f062b89` + `6921f310d78cdc1da097143d11f1262dfde81218`: bind Transmission daemon matching to managed argv and fd5; fix stale checker fixture quote contract. Transmission identity workflow passed on exact fix SHA.
- `12ea409201f100ce7a3a37fd594b975214a1425f`: fix reload-status test fixture to provide NUL-delimited argv with the required fd-backed config/log/PID paths. This corrects the stale failure on #48224125750, where missing fixture cmdline made identity resolution UNKNOWN.
- Transmission workflow was extended to execute `reload_status.sh`; exact workflow status is recorded in the handoff. No firmware L3 / physical L4 result is claimed.
- Current main during this handoff update: `17289500e229db60ac534bd20853f8c13382a2e7`; backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-08 — Distinguish FRP PID reuse from unknown procfs metadata

- Parent main: `908dc2f4728088c8cef22a7ebdd31464cca44ad7`. The second phase of `frp_service_pids()` treated both `frp_process_matches()` return 1 (definite identity mismatch/PID generation change) and return 2 (identity unavailable) as UNKNOWN. This caused the existing identical-command PID reuse stop regression to fail closed unnecessarily.
- Skip only a definite mismatch so a recycled PID cannot enter the original snapshot; preserve UNKNOWN for an extant procfs entry whose status/identity metadata is unreadable. Unexpected return states remain fail-closed.
- Added a shell fault-injection regression for a live process whose status file disappears during revalidation, and checker assertions for the 1/2/default tri-state branches. Exact-SHA FRP and firmware Actions pending; no target hardware test is claimed.

---

## 2026-12-08 — Preserve pthread_sigmask failures during Firefly startup

- Parent main: `7aa46dc70be30a857cd38299e5f3293211572ef0`. `_os_start_signal_handler()` compared `pthread_sigmask(SIG_BLOCK, ...)` with -1. POSIX pthread APIs return the error number directly and need not set errno, so positive EINVAL/EPERM values were incorrectly accepted as successful signal setup.
- Added `firefly_signal_mask_block_with()` and injected GNU89 regression cases for success/errno preservation, EINVAL, EPERM, unexpected negative status, and invalid arguments. Workflow #48207647779 on `3bebc347`: all C regression binaries PASS, source checker FAIL due matching the forward declaration instead of the definition. Checker correction #1 `298a1b61` still failed because its body parser advanced past the included opening brace. Checker correction #2 `e3b4e85d` slices from the final definition occurrence before invoking the shared body parser; exact-SHA Firefly workflow #48207989992 subsequently PASSed every step, including the source integration checker and transactional credential contract.
- `7aa46dc7` PoPToP control-signal/PID-file and NVRAM boundary actions PASS. XY-C1 #48207194557 and newer #48207647601 had passed host guards and were still in `Build XY-C1`; TRX/artifact not yet confirmed. No L3/L4 claim.

---

## 2026-12-08 — Reject incomplete or failed PoPToP signal-pipe reads

- Parent main: `8d54007dda2fa3afa0fd1af67d01baedc0c48100`. `sigpipe_read()` treated read(2) failure as signal number 0 and did not validate the returned byte count; EOF or a short record could leave the automatic signal variable uninitialized while callers continued their event loops.
- Add a testable exact-record reader that retries EINTR, preserves genuine read errors, maps EOF to EPIPE and partial records to EIO. The manager propagates fatal signal-pipe errors to pptpd's exit status; the control child closes the active session on the same failure.
- Host regressions cover exact record, EINTR, EAGAIN, EOF, short reads and invalid arguments; source contracts pin both caller gates and main status propagation. Exact-SHA PoPToP/XY-C1 Actions pending; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Fail closed when PoPToP cannot install signal handlers

- Parent main: `79f4228e557681362f7f996ca2564090cbbbbabf`. `sigpipe_assign()` discarded the return from `sigaction(2)`, so the manager could continue accepting connections without its SIGCHLD reaper, and a per-client control child could enter its session loop without the SIGTERM cleanup handler.
- Return installation errors through a testable policy wrapper. The manager now aborts before accepting connections unless both SIGCHLD and SIGTERM handlers are installed; the control child closes its signal pipe/client socket and returns failure if SIGTERM installation fails.
- Added GNU89/ASan/UBSan cases for success, invalid arguments and injected `sigaction()` failure, plus source contracts for both startup gates. Exact-head PoPToP and XY-C1 Actions pending; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Keep DHCPv6 control-socket diagnostics aligned with normalized errno

- Parent main: `8cefd0c7af1a06f2490eea41ac821f7b2cc0a770`. Follow-up review found the new recoverable `ifaddrconf()` socket/index error paths captured and normalized errno but restored it only after `bb_perror_msg()`. An errno-less socket failure could therefore print “Success”, and a close error could be logged instead of the primary SIOGIFINDEX failure, even though the caller eventually received the intended errno.
- Restore the normalized socket or interface-index errno both before and after the diagnostic call. Strengthened the static source contract to require capture → pre-log restore → diagnostic → post-log restore → return for both paths.
- The prior exact SHA `8cefd0c7` DHCPv6 IA workflow #48204215012 and AI handoff archive validator #48204215212 PASS; current source/XY-C1 actions are pending on this follow-up. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Repair DHCPv6 IA checker contract and rotate the root log

- Parent main: `846bb649dbfbebff0a397476008820c91a7fedc6`. Exact-head DHCPv6 IA run #48203791683 passed every GNU89/ASan/UBSan compilation and runtime policy test, including the new control-socket retry cases, then failed in the source checker because it called an undefined `preceded_by_errno_clear()` helper. Replaced that call with explicit ordering assertions local to the checker.
- The same SHA's handoff workflow #48203791441 correctly rejected a 120-entry root `dev_log.md`; performed the required 100-record lossless rotation into `docs/dev-log/2026/12/part-070.md`, retaining the newest 20 old records plus this new record. Updated the archive index with the source blob, exact shard size and blob SHA.
- Exact-head DHCPv6 IA source checker, AI handoff archive validator and broader Actions are pending on this repair commit. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Keep DHCPv6 IA updates retryable when control socket creation fails

- Parent main: `6594f698356ca91d508f5e5f0598f10e04cfc90e`. `ifaddrconf()` used `xsocket()`, whose fatal error path exited the DHCPv6 client before IA address/prefix publication or delegated-prefix cleanup could enter their existing retry handling.
- Replace the fatal helper with checked `socket()`; normalize an errno-less failure to EIO, log and restore the primary errno, then return -1. A socket-level ENODEV/ENXIO does not identify the named interface, so it must not be passed through the interface-disappearance completion policy. Also clear errno before SIOGIFINDEX and preserve that ioctl error across close and logging.
- Add GNU89 IA policy cases for EMFILE, ENODEV, ENXIO and errno-less socket failures, plus source-order assertions. Exact-head DHCPv6 IA host regression and XY-C1 validation pending; firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Preserve DHCPv6 send errno across socket cleanup

- Parent main: `ec9a7a06e31d46d08ebd884db6f1828f573d2364`. Both `d6_send_raw_packet()` and `d6_send_kernel_packet()` previously called close() before reporting bind/sendto/connect/write failures, allowing close errno to replace the primary packet operation error. Socket creation failures bypassed shared errno normalization too.
- Save primary errno before close, clear errno before each operation, capture socket creation errors before jumping to the report label, and route both senders through `udhcp_socket_operation_errno()` (including EIO fallback). Added source-order regression checks plus UDHCP push/PR and XY-C1 firmware-build path filters. Exact-head Actions pending.

---

## 2026-12-08 — Fix the vlmcsd lifecycle test pidof fixture

- Exact-head Process lifecycle run #48202047799 on `05b32895` failed before the launch-status assertion: a prior test refactor removed the call-count trigger but left an orphan `fi` and unconditional state mutation inside the generated mock pidof shell script, so /bin/sh returned syntax status 2.
- Remove the stale orphaned `fi`/unconditional mutation from the mock `pidof`. This lets the event-driven late-fork test reach its intended path: the mock logger injects a child only after startup timeout, and rollback verifies/stops that exact PID. The next assertion then exposed test-state leakage: the standalone stop case reused the late-fork `signals.log`; this commit clears that file before the stop case. Exact-head Process lifecycle Actions pending.

---

## 2026-12-08 — Guard long and malformed smaps lines in BusyBox procps

- Parent main: `bfe6f38af173192c2e5cc3c6193a1999523831cb`. `procps_read_smaps()` read mapping lines with a 1024-byte `fgets()`; a long path could continue into another buffer, and a hyphen in that continuation would be misread as a new mapping header. That malformed fragment then reached unbounded `skip_fields()`.
- Drain each truncated line continuation before parsing the next record; bound the four smaps header-field searches to the bytes read, and return EPROTO on an incomplete header. GNU89/ASan/UBSan helper regression passed in exact SHA run #48202047861; the source checker then failed solely because its extraction anchor searched for literal backslash-n rather than actual line breaks. Follow-up `5c9cee2f` uses the next function symbol as the boundary; exact-head run #48202516453 was still in progress at last check.
---

## 2026-12-08 — Capture errno on udhcp socket-creation failures

- Parent main: `b6445be90fdbb5d53f2ab5de0d0626b89071edec`. Full BusyBox compilation warned that `saved_errno` could be uninitialized in `udhcp_send_raw_packet()` and `udhcp_send_kernel_packet_impl()`: socket() failure jumped to `ret_msg` without the save performed at `ret_close`.
- Commit `1c3e407e` cleared errno before socket(), captured its failure errno and added a GNU89/ASan/UBSan regression; the C regression passed. Exact-head DHCP run #48200685323 failed only in checker ordering because `ret_msg` labels sat after errno normalization, so the socket-failure goto bypassed the helper.
- Follow-up `f7b8a2a2` moved both labels before errno normalization. Exact-head DHCP run #48200992002 completed SUCCESS (C regression and source checker). Also corrected `bb_perror_msg("interface", "UDP")` to `bb_perror_msg("interface %s", "UDP")` so the printf-format diagnostic includes its intended protocol label; checker now requires this.
- Exact-head DHCP socket workflow #48201222612 on `bfe6f38a` also completed SUCCESS; the corrected error-format assertion passed.
---

## 2026-12-08 — Fix the BusyBox pgrep PID-list policy include

- Parent main: `e3cc9384a1a871cc989e962848b8cbe85bf90e30`. Exact-head USB storage hotplug build #48199601407 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` failed compiling `procps/pgrep.c:421`: `procps_pidlist_vector_grow_with` was implicitly declared. The implementation is a static inline function in `include/procps_pidlist_policy.h`, but pgrep.c had not included that header.
- Added the direct include and made `check_busybox_pidlist_scan.py` require it. Exact-head BusyBox run #48200001530, Process lifecycle inventory #48200001166 and USB storage hotplug full build #48200001644 on `f3c6887b` all completed SUCCESS; no L3/L4 claims.
---

## 2026-12-08 — Preserve ten-digit descriptor names in BusyBox lsof

- Parent main: `24491567b2f38338a70626a5b241998660467c22`. `procps/lsof.c` previously used `safe_strncpy(..., 10)`, truncating 10-digit file descriptor names. It now validates canonical decimal FD names up to `INT_MAX` and copies the complete name only when the destination has room for the NUL terminator.
- Added GNU89/ASan/UBSan tests for 0/9/10-digit names, `INT_MAX`, out-of-range values, malformed names and insufficient capacity. Exact-head BusyBox procps run #48199601373 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` completed SUCCESS; process lifecycle inventory #48199601475 also completed SUCCESS.

---

## 2026-12-08 — Fail closed when fuser cannot identify proc-net socket device

- Parent main: `9455d1921a866c07bd6ee2dda58e3eb52cf9a88d`. `fuser` ignored `socket(AF_INET, SOCK_DGRAM)`, `fstat()` and `close()` failures while mapping proc-net socket inodes to descriptor device numbers. A missing/invalid device could silently omit real listeners from the result.
- Require successful socket creation, descriptor stat and close before parsing the table; clear errno before each call, preserve the first failure (EIO when unset), close the already-open proc-net stream and return `FUSER_SCAN_ERROR`. Added GNU89/ASan/UBSan policy cases for fd 0 and every failure stage, plus production source-order/cleanup checks. Exact-head run #48198760014 for source commit 3a7d878d failed only at the new static-checker assertion; all preceding GNU89/ASan/UBSan C regressions, including fuser policy, passed. The checker incorrectly required errno reset after close-error capture instead of immediately before close(). The checker was corrected once, but exact-head run #48199038282 still failed at the same checker step: the replacement assertion then checked the socket errno reset after socket() rather than before it. The corrected source contract was verified by exact-head BusyBox run #48199285121 on commit 24491567 (completed/SUCCESS), including all GNU89/ASan/UBSan policy regressions. No firmware L3 or hardware L4 claim.

---

## 2026-12-08 — Reset errno before BusyBox PID enumeration

- Parent main: d71587f9d6c6a76191cde8d719086a73dc1fd9c2. find_pid_by_name() now stages PID/start_time and revalidates candidates after the full procps_scan, but its EOF/error check also depends on errno.
- Added an explicit errno=0 immediately before enumeration so a stale errno inherited from a previous caller operation cannot turn normal end-of-directory into a false NULL/error result.
- Extended the source contract to require the reset precede the scan loop. Exact-head host/Process/XY-C1 Actions pending; no firmware L3 or physical-router L4 claim.

---

## 2026-12-08 — Align Crond lifecycle checker with shared process inventory

- Parent main: `2027da3885c9903d4ae5e23a8692a56e361578f6`. Crond run #48185550011 passed its GNU89/ASan/UBSan policy binaries, lifecycle-lock regression and crontab shell tests, then failed the source checker at the obsolete assertion that `pids.c` still contains `comm_match(p, procName)`.
- Shared `find_pid_by_name()` had already moved to `process_inventory_scan()` in `a248318`. The checker now follows that wrapper, validates fail-closed UNKNOWN handling/snapshot release and sentinel PID conversion, and confirms `proc_read_identity()` retains comm/argv basename matching plus Z/X zombie/dead-state exclusion. Detailed scanner semantics remain enforced by `check_shared_pids_procps_scan.py`.
- Checker-only correction; no production/runtime behavior changed. New exact-head Crond Actions pending. LPRng #48185774145 and XY-C1 #48185774191 on the prior head were still running; no firmware L3 or physical L4 claim.

---

## 2026-12-08 — Treat EPERM as live in LPRng queue PID probes

- Parent main: `a24831885761ccbdab90da988ff9ba0a8b2566b7`. `getqueue.c` used `kill(pid, 0) == 0` as a Boolean. A process owned by another UID yields `EPERM` although it exists; treating that as absent can misclassify an active job. Non-positive values also target process groups rather than a single server PID.
- Added a shared decision policy: positive PID plus successful probe or `EPERM` means alive; ESRCH and other failures remain not-alive. The production wrapper captures errno, restores the caller's errno and is used by job, destination and PID-file server status.
- Added GNU89/ASan/UBSan decision regressions and a source integration checker to the LPRng workflow. Exact-head Actions and XY-C1 Build/TRX/artifact pending; physical printer L4 NOT VERIFIED.

---

## 2026-12-08 — Route shared find_pid_by_name through validated process inventory

- Parent main: 957d6711d713cfa6280183d223e3d9de46111dbe. The BusyBox copy of find_pid_by_name() now stages PID/start_time and revalidates after enumeration; exact-head tests on 957d671 were pending at last poll.
- Found a second legacy implementation in trunk/user/shared/src/pids.c. It performed a single procps_scan() pass and returned PID-only matches, so execve() could change comm/argv after selection while PID/start_time stayed stable.
- Replaced the shared wrapper with process_inventory_scan(), which returns a completed identity-validated snapshot. The wrapper converts validated snapshot PIDs to the legacy sentinel-terminated list, preserves the empty-name allocated-list behavior, and returns NULL on UNKNOWN/inconsistent scans, overflow or allocation failure.
- Extended the shared procps contract checker and push/PR path filters to cover process_inventory.c/.h dependencies. Exact-head Actions pending; no target Build/TRX/L3 or hardware L4 claim.

---

## 2026-12-08 — Revalidate find_pid_by_name candidates before returning PIDs

- Parent main: 1ae300cbe9b79cca737062a907db9ed2936445e2. Exact-head BusyBox run #48183808502 passed the --exec and --name GNU89/ASan/UBSan tests and the corrected delegated metadata source contract. AI docs #48183808431 plus HTTPD, MiniUPnP UDP/NFQUEUE/select and 802.1x checks passed.
- find_pid_by_name() still returned PID-only matches from the initial procps_scan(). Because execve() preserves PID/start_time while changing comm/argv, a candidate could stop matching before the PID list was returned. It now stages PID/start_time, completes the enumeration, and revalidates each candidate with procps_pid_name_matches() before appending it.
- Incomplete initial scans or hard revalidation errors preserve the all-or-nothing NULL result; vanished, reused or no-longer-matching candidates are omitted. Updated the static contract to require full-scan completion before per-candidate revalidation.
- Exact-head host/Process inventory/XY-C1 validation pending. No target Build/TRX/L3 or hardware L4 is claimed.

---

## 2026-12-08 — Accept delegated comm metadata classification in BusyBox checker

- Parent main: d68582d569b5992a5e0efcadde21cf477fc1d31c. Exact-head BusyBox run #48183382086 compiled and passed both start-stop-daemon --exec and --name snapshot policy tests under GNU89/ASan/UBSan, then failed only at the source-checker assertion for pid_is_name().
- The checker assumed pid_is_name() itself calls start_stop_daemon_pid_metadata_result(). The implementation deliberately delegates bounded /proc/PID/stat parsing and disappearance-versus-hard-error classification to start_stop_daemon_read_comm(), and propagates the helper status. The checker now validates this delegation and retains pid_is_user()'s inline fail-closed assertion.
- Process inventory #48183381945, AI handoff docs #48183382003 and workflow-size guard #48183381962 passed. XY-C1 #48183381977 passed detector/input checks and was in Build XY-C1; TRX/artifact pending. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Stabilize start-stop-daemon --name matching across execve

- Parent main: 64491c9557e3305405292a7a40c31c765c7bff69. The -x double-read policy passed exact-head BusyBox GNU89/ASan/UBSan and source-contract run #48182661320 on ee5fc8c; Process lifecycle inventory #48182661046 passed.
- The same PID-generation blind spot applies to --name: /proc/PID/stat comm may change across execve(), but process start_time does not. A single read could become stale before the later generation check.
- Extracted bounded comm parsing, retained the 15-byte truncation guard, and require a second stat/comm read before a positive match. Changed snapshots fail closed with EAGAIN; disappearance remains a nonmatch.
- Added GNU89 policy tests for stable match/nonmatch, changed names and invalid inputs; wired them into ASan/UBSan, source-contract checks and XY-C1 path filtering.
- Also compacted the active roadmap audit note after AI documentation run #48182993352 failed because the file exceeded its 131072-byte hard limit by 140 bytes. Exact-head tests for this slice and the docs-size correction are pending; no target L3 or hardware L4 claim.

---

## 2026-12-08 — Remove warning-prone assertion from PoPToP test stub

- Parent main: ee5fc8c673b73aa8870b2a52ab0982466fa41b6e. The scripted fcntl fallback in `pptpd_sigpipe_policy_test.c` used `assert(!"unexpected fcntl command")`, which can trigger GCC's `-Waddress` diagnostic under the runner's `-Wall -Wextra -Werror`.
- Replaced it with an explicit `errno = EINVAL; return -1;` fallback. This retains deterministic fail-closed behavior while avoiding compiler-dependent string-literal truthiness warnings.
- No production behavior changed. Exact-head PoPToP Actions pending.

---

## 2026-12-08 — Fence start-stop-daemon executable matches against execve races

- Parent main: 902feba7e42c95b713c03109bbb29ef57de2a6ec. In start-stop-daemon -x, the first matching /proc/PID/exe read returned success immediately; the later PID start_time recheck cannot detect execve() because exec does not change process start_time. A process that execs another binary could therefore retain a stale positive executable match during predicate evaluation.
- Positive executable-path matches now require a second /proc/PID/exe read with an identical target. A changed target fails closed with EAGAIN; expected ENOENT/ESRCH races remain nonmatches. The existing cmdline fallback remains for an initial nonmatching exe path.
- Added a GNU89 policy regression for stable match/nonmatch, changed targets and invalid inputs; wired it into the BusyBox ASan/UBSan workflow and source checker. XY-C1 path filtering includes the new production policy header.
- Exact-head BusyBox procps, Process inventory and XY-C1 for this production change are pending. No local build or firmware L3 is claimed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Preserve child-exit wakeups when PoPToP self-pipe is full

- Parent main: afc35dde68af56b0cdf92dd4e62f783ba1c325db. The self-pipe write path can return EAGAIN when full. SIGTERM had a sticky flag, but SIGCHLD still relied solely on a queued integer record; if the pipe is full of unrelated events and the only child-exit record is dropped, the manager may not run its waitpid reaper until another signal arrives.
- Added a sticky SIGCHLD flag and event priority helper: SIGTERM first, SIGCHLD second, then the queued ordinary signal. Reading clears only the child flag; queued records remain for subsequent iterations. This coalesces child notifications safely because the reaper should drain all waitable children per SIGCHLD event.
- Added GNU89 tests for child priority, termination priority, and ordinary event preservation, plus source-contract assertions. Exact-head Actions pending.

---

## 2026-12-08 — Ensure Firefly configure regression triggers the actual firmware build

- Parent main: a24e4a1ec06f9a8fc56ce24427d6fb97ebdca3e6. XY-C1 run #48180471650 on 5063ed8 completed SUCCESS but skipped Build/TRX/artifact upload because the latest changed paths were test/checker-only. That meant the Firefly configure contract could pass without ever building the Firefly package.
- Added `scripts/tests/test_firefly_configure_failure.py` to `FIRMWARE_VALIDATION_CHECKERS` and made that exact regression path activate `has_firefly_package_changes()`. The workflow now treats the test as requiring a firmware build and enabling the Firefly package in the temporary XY-C1 config.
- Added a detector unit regression for both decisions. The existing XY workflow path filter already includes this file. Exact-head Actions pending.

---

## 2026-12-08 — Fail PoPToP self-pipe setup closed on fcntl errors

- Parent main: 5063ed890ff202eabe6dc8c517df71121fa06566. `sigpipe_create()` ignored both `F_SETFD(FD_CLOEXEC)` results; a failure to make the write end nonblocking returned without closing either pipe descriptor.
- Added a testable descriptor configuration helper that preserves existing descriptor/status flags, requires FD_CLOEXEC on both endpoints and O_NONBLOCK on the write endpoint, and stops at the first fcntl error. Creation now rejects duplicate initialization; any configuration failure closes both descriptors, resets them to -1, and restores the original errno. `sigpipe_close()` is idempotent for invalidated endpoints.
- Added GNU89/ASan/UBSan cases for read/write descriptor flags, each of F_GETFD/F_SETFD/F_GETFL/F_SETFL failures, and invalid descriptor input. Extended the source-contract checks. Exact-head Actions pending.

---

## 2026-12-09 — Bound SSDP M-SEARCH header parsing to the received datagram

- MiniUPnP's M-SEARCH parser dereferenced ST/MX/MAN field bytes before checking packet bounds and passed non-NUL-terminated datagram slices to `atoi()`. A short MAN value was compared as 15 bytes regardless of its received length. In delay-response builds, `MX: 0` could also reach an integer division-by-zero expression.
- Reworked the header scan to require complete CRLF lines and use bounded slices throughout. Added checked decimal parsing with explicit length and INT_MAX overflow rejection; malformed/zero MX now takes the existing missing-MX path (or the documented default in delay-only builds), and MAN requires an exact bounded value. GNU89 ASan/UBSan policy tests and production/path checks are wired into a dedicated workflow.
- Added a dedicated positive-MX parser regression so zero and overflow values are rejected by the same helper used in production, not only by a source-level assertion.
- Parent main: `9a3a533f8e55a2fb6829b0b52d7c30ea52defb04`. Exact-SHA regression and firmware cross-build validation are pending.

---

## 2026-12-09 — Remove pointer-before-buffer arithmetic from MiniUPnP config parsing

- `readoptionsfile()` decremented the newline pointer before checking the lower bound. Empty lines and all-whitespace lines could form a pointer one byte before the buffer; the `equals - 1` trim also formed a before-buffer pointer for malformed lines beginning with `=`. In addition, passing a negative signed `char` to `isspace()` is undefined unless it is converted to `unsigned char`.
- Added bounded left/right whitespace helpers and replaced all raw ctype calls in the parser with unsigned-char-safe policy use. GNU89 ASan/UBSan regression covers empty and whitespace-only lines, an empty key, ordinary key/value trimming and high-bit input bytes. The dedicated workflow and source contract are pending exact-SHA execution.
- Parent main: `0a8df7ff22874dde2827b31c95d04e02d95a3ede`.

---

## 2026-12-09 — Close stale 802.1x RADIUS sockets during configuration reload

- The reload path discarded the old RADIUS client sockets by setting their descriptor fields to `-1` without unregistering the event-loop readers or closing the file descriptors. This could leave stale descriptors monitored indefinitely and leak sockets on every reload. Added `eloop_unregister_read_sock()` to remove all registrations for a descriptor; RADIUS cleanup now cancels retry timers, flushes pending requests, unregisters and closes sockets, and uses the same cleanup path after initialization failures.
- GNU89 ASan/UBSan event-loop regression covers duplicate descriptor unregistration and preserving other readers. Exact SHA `adb691c6224b0be0eb730141f26d0f69cec7238e`: all sanitizer tests passed, but the Python source contract failed because it still required the old direct `Radius_client_flush()` reload call; the implementation now calls `Radius_client_clear()`, which performs the flush and socket cleanup. The next exact-SHA run exposed a second checker-only mismatch: its function marker omitted the `*rtapd` parameter in `Radius_client_deinit(rtapd *rtapd)`. Updated that source marker too; exact-SHA rerun is pending.
- Parent main: `adb691c6224b0be0eb730141f26d0f69cec7238e`.

---

## 2026-12-09 — Reject undersized and length-wrapped PCP options

- `ProcessIncomingPCPPacket()` read the PCP response bit at byte 1 even when the received datagram contained only one byte. The fixed receive buffer was zero-filled, but the parser still interpreted a byte that was not part of the datagram. Separately, `parsePCPOption()` stored the 16-bit option payload length plus its 4-byte header in `unsigned short`; values near 65535 wrapped to tiny totals and could make bytes inside an invalid option be parsed again as new options.
- Added a received-length guard for the response bit and an overflow-checked `unsigned int` option total-length calculation. GNU89 ASan/UBSan regressions cover short headers, 16-bit addition boundaries and overflow; source/trigger checks verify production use.
- Commit `19590b4ce658254537feea448f5d195e42bcc75d`: PCP GNU89/ASan/UBSan regression and production/path contract passed in MiniUPnP UDP run #48286893776; MiniUPnP select #48286893615, NFQUEUE #48286893798, HTTPD #48286893582, 802.1x #48286893768, process inventory #48286893876, workflow-size guard #48286893583 and handoff contract #48286893602 also passed. XY-C1 #48286894147 was still at Build XY-C1 (TRX/artifact pending); NVRAM #48286893557 was cancelled during the raw ioctl/kernel API audit, after its preceding regression checks passed.

---

## 2026-12-09 — Handle MiniUPnP control-socket accept failures safely

- The UNIX control listener logged `clientname.sun_path` with an unbounded `%s` immediately after `accept()`, before checking the return value. A failed accept left the peer address uninitialized, allowing an out-of-bounds stack read into logs; a successful accept could also return a non-NUL-terminated pathname.
- The daemon does not use the peer address, so it now calls `accept(sctl, NULL, NULL)`, handles failures before allocating or queuing a client, suppresses expected EINTR/EAGAIN diagnostics, and logs only the accepted descriptor. Added a GNU89 ASan/UBSan errno-policy regression and production source/CI contract.
- Parent main: `54497dea9d3579054d91e901c001fde022180649`. Exact-SHA MiniUPnP regression and firmware build checks are pending.

---

## 2026-12-09 — Prevent 32-bit timeout deadline wrap in the 802.1x event loop

- `eloop_register_timeout()` added unsigned API fields directly to signed `timeval` fields. On ILP32, usual arithmetic conversions can wrap before the microsecond carry is normalized, causing a timeout to be scheduled much earlier than requested; the final seconds field can also overflow.
- Added checked 64-bit intermediate arithmetic, explicit `LONG_MAX` range validation and fail-before-queue behavior. GNU89 ASan/UBSan regression covers maximum unsigned microseconds, simulated 32-bit deadline boundaries, overflow and invalid input; source/workflow checks cover production wiring.
- Parent main: `448e6e14286e19190fd33ec89d36da871ee91ea3`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Drop RADIUS requests when retransmission timer allocation fails

- `Radius_client_list_add()` ignored failure from `eloop_register_timeout()` when opening the retransmission queue. It still linked the message, leaving it permanently pending with no timer to retry it. The timer callback also ignored failure to schedule its next run, leaving all remaining messages stranded.
- First-schedule failure now frees only the new request before it enters the list. A later reschedule failure flushes the existing pending queue, preventing stale unretriable packets and memory retention. A small GNU89/ASan/UBSan policy regression covers both failure classes, with production-order and workflow contracts.
- Exact SHA `504773c3e50f22702b9a99c2f9b8eca1eb897fac`: both sanitizer executables passed, but the first source-contract run failed because the checker compared the flush against an earlier empty-queue `return`. The assertion now searches for the return after the flush; a clean exact-SHA rerun is pending.
- Parent main: `1135d6b0b4b17d32bfdc9b497d7c4fc3e757c77d`. Exact-SHA 802.1x sanitizer and source-contract results are pending.

---

## 2026-12-09 — Include 802.1x daemon sources in XY-C1 firmware validation triggers

- The XY-C1 firmware workflow watches numerous userland packages but omitted the complete `trunk/user/802.1x/` directory. Changes to the Ralink 802.1X daemon—including the event-loop and RADIUS receive fixes—could therefore merge without scheduling a firmware cross-build.
- Added the directory to the workflow's `push` path filters. The workflow file itself is also watched, so this commit schedules a current-main build and TRX verification.
- Parent main: `46b73a15937b80e0900a30694161c67ccc797b4f`. Exact-SHA firmware build, TRX validation and artifact upload are pending; this is CI trigger coverage, not a build result.

---

## 2026-12-09 — Bound 802.1x RADIUS packet debug dumps to received data

- `Radius_client_receive()` unconditionally inspected `buf[0]` even for an empty UDP datagram and printed a fixed 24-byte prefix for shorter datagrams. The bytes beyond `recv()`'s returned length were uninitialized stack contents and could be exposed in debug logs.
- Added a shared prefix-length policy, skip first-byte inspection for empty datagrams, and clamp debug output to the actual received length. Added GNU89 ASan/UBSan boundary cases and production source/CI path contracts.
- Parent main: `aff065be68d092654a384e0fc19b7085e12bbb6d`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Reject null 802.1x timeout callbacks before queueing

- `eloop_register_timeout()` accepted a NULL callback, inserted it into the timeout queue, and later dereferenced it in `eloop_run()`. The read-socket and signal registration APIs already reject NULL callbacks, but timeout registration lacked the same guard.
- Added an `EINVAL` rejection before allocation/queue insertion, GNU89 ASan/UBSan regression cases for NULL rejection and valid callback queue/cancel, and a source-order contract ensuring validation precedes allocation.
- Parent main: `301ef145ca424301c22f5a2427e013bd809fcb5e`. Exact-SHA 802.1x sanitizer and contract checks are pending.

---

## 2026-12-09 — Keep 802.1x event loop alive for signal-only registrations

- `eloop_run()` stopped whenever no timeout or read descriptor existed, even if one or more signals had been registered. A signal-only consumer therefore returned before waiting for or dispatching its requested signal. The existing tests always registered a pipe reader alongside signals and missed this case.
- Included `signal_count` in the event-loop continuation condition. Added a fork-based regression that sends SIGUSR2 into a signal-only `pselect(0, ...)` wait and verifies the callback runs inside the loop, plus a source-contract assertion.
- Parent main: `b3369c4cbb6b6e7badefc3c1be7bf4f615fad4a2`. Exact-SHA GNU89/ASan/UBSan regression is pending; no router/device test is claimed.

---

## 2026-12-09 — Do not treat arbitrary libusb probe errors as modem disappearance

- `checkSuccess()` treated every negative `libusb_claim_interface()` result as proof that the original modem had disconnected. That includes `LIBUSB_ERROR_BUSY`, `LIBUSB_ERROR_ACCESS`, and other failures that do not establish removal; with no target VID/PID supplied, the false disappearance was reported as a successful mode switch.
- Added a small result policy: only `LIBUSB_ERROR_NO_DEVICE` from claim or release proves disappearance. Other claim/release errors now fail the success check; release is attempted only after a successful claim.
- Added GNU89 ASan/UBSan cases for present, NO_DEVICE, BUSY, ACCESS and unexpected statuses, plus a production source-order contract and workflow/Makefile dependencies.
- Parent main: `05da8cd08dd0c72b7f04dbe0f8aa42a05a76d570`. Exact-SHA USB regression is pending; no firmware-build or device-level result is claimed.

---

## 2026-12-09 — Show all supported config input forms in CLI usage

- The interactive help synopsis only advertised `-c filename` although the same help text and man page also support the mutually exclusive `-f text` and `-t` sources. Expanded the synopsis to show all three accepted input forms.
- Added a production-source checker assertion so the synopsis cannot silently regress. The focused USB modeswitch workflow already watches both changed files.
- Parent main: `9ee9f0dd9d5320aa5544cb4e43b978ec88af35ba`. Exact-head GNU89/ASan/UBSan and Python source/CI contract results are pending; no firmware or hardware validation is claimed.

---

## 2026-12-09 — Finish bounded USB config string and source contracts

- `ParseParamString` now routes its four existing fixed-buffer fields through `usb_modeswitch_copy_config_string`, checking the actual destination capacity before copying and preserving the destination on failure. The regression covers exact-fit success, one-byte overflow rejection and invalid arguments.
- The CLI's `-c`, `-f` and `-t` config sources are mutually exclusive because the parameter loader caches the first stream. This is enforced before loading a second source and documented in `usb_modeswitch.1`.
- `ReadParseParam` now rejects a 51st valid stored parameter instead of silently ignoring subsequent config settings; line length and embedded NUL handling remain bounded.
- Commits: `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56` (single config source); `91bf3cbe1c778b4289ef90b2712ed43044057e2d` (repair newline-sensitive switch source contract); `866d3d6310559c163a8c65727f9b9d39c436057e` (bounded ParseParamString copy and regression); `8a71c3bc47b0979734cee777df4cf1adb7561e5a` (diagnostic newline); `4b53c6c9ce312a8276be0f200269653f51209e17` (checker loads usb_modeswitch.h); `d57b4b3d46b023f400ef904dc1db9f1a3e8d27e9` (destination contract in checker, initial regex was over-escaped); `80f5d5c65ac5ce565b9713fae6196fb721f89aa9` (correct the checker regex).
- Exact USB #48279690181 PASS on #80f5, including GNU89 ASan/UBSan policy tests and source/trigger contract. HTTPD #48279690242 is pending at the last poll. NVRAM #48279238736 PASS on production-bearing #8a71. XY-C1 #48279238703 remains in progress at Build XY-C1 after 47 preparation checks; TRX verification and artifact upload have not completed. No L3 or L4 claim.
- AI handoff validation on #495c49 and #866d3d failed because `SESSION_HANDOFF.md` did not include the mandatory `## Active task` section. This checkpoint adds it and updates the first next-GPT action.

---

## 2026-12-09 — Stop USB transfer loops on disconnect and reject truncated config inventories

- Audited the MobileAction special-mode sequence: its two class-control transfers and 18 interrupt transfers previously discarded every intermediate return code, so a disconnect could leave the remaining sequence issuing requests against a dead handle. Added one shared disconnect classifier and a cleanup-aware guard around all 20 transfers; only `LIBUSB_ERROR_NO_DEVICE` aborts immediately, preserving the legacy best-effort handling of protocol errors such as PIPE and TIMEOUT. GNU89 C regression covers disconnect vs non-disconnect results; the source contract requires every transfer call to pass through the guard.
- Followed the numeric-parser handoff into `ReadParseParam()`: its `while (token != NULL && numLines < MAXLINES)` loop silently stopped reading after 50 stored parameter lines and ignored any later settings. The reader now continues through blank/comment lines and explicitly aborts before indexing `ConfigBuffer` when a 51st valid parameter is encountered. Added capacity boundary cases for 0, 49, 50 and 51 entries and a source-order contract.
- Corrected six diagnostic strings that accidentally emitted literal `\\n` instead of newline escapes, including the new MobileAction disconnect diagnostic and numeric-argument/configuration error messages.
- Commits: `e9535210da54c0facabb7c5268bd5864a3384d4b` (MobileAction disconnect guard); concurrent numeric hardening `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`; `59287ad1ddffe593239442a124f5ee99da02ab34` (correct numeric checker regex after its first Python run failed); `2d5343d37067e7c16bf9e2868b1110e0b9b5014d` (config parameter-capacity guard and diagnostic escapes).
- Exact-head USB #48277662496 PASS (GNU89 sanitizer regression and Python source/CI contract); HTTPD #48277662565 PASS; Process inventory #48277662454 PASS. NVRAM #48277662422 remains in progress at raw ioctl/kernel NVRAM API audit. XY-C1 #48277662464 has 47 preparation steps passed and is currently at Build XY-C1; TRX and artifact steps have not yet run, so no L3 claim. No local compiler/MIPS toolchain or physical-router test is available.

---

## 2026-12-09 — Validate USB modeswitch numeric inputs and release-delay arithmetic

- Numeric CLI fields used `strtol(optarg, NULL, base)`, accepting suffixes and omitting `ERANGE`/field-range checks. Numeric config fields used the legacy `ParseParamHex/ParseParamInt` macros. `ResetUSB` and `CheckSuccess` were narrow `char` globals, and multiple paths evaluated `ReleaseDelay * 1000` as signed `int` before `usleep()`.
- Added one full-token integer parser shared by all 15 numeric CLI options and all 14 numeric configuration fields, with USB-width, bus/device-address and sentinel bounds. Promoted `ResetUSB` and `CheckSuccess` to `int`.
- Replaced each potentially overflowing release-delay multiplication with a helper that splits milliseconds into whole seconds and a sub-second microsecond remainder. Added GNU89 policy regressions for valid decimal/hex values, sentinels, empty/suffixed/whitespace input, bounds, long overflow, unchanged output on rejection, and `INT_MAX` delay decomposition.
- Exact-head USB/AI/XY-C1 Actions are pending for this commit. No local compiler, MIPS build or router runtime is available.

---

## 2026-12-09 — Preflight every MBIM configuration interface before class matching

- Follow-up review found that `findMBIMConfig()` still checked alternate-setting arrays inside the class-search loop. A valid MBIM class on an earlier interface could return before an invalid later interface in the same configuration was inspected. This was the same partial-inventory hazard already fixed in `detachDrivers()`.
- The MBIM path now preflights every interface alternate-setting count and pointer for the complete configuration before reading any interface class. The existing GNU89 host fixture covers mixed valid/invalid descriptor sets; the production source contract now asserts the full preflight and abort/cleanup happen before the class-search loop.
- The preceding exact-head USB #48272756186 failed only in the Python checker: a return-path assertion searched for a second device-list free after the terminal error return. Its ASan/UBSan C policy binary passed. Corrected the checker ordering contract in this slice. AI handoff #48272756313 also failed on two required exact wording tokens; the handoff below now includes them. New exact-head runs are pending.

---

## 2026-12-09 — Reject MBIM matches after an incomplete descriptor scan

- Review of `findMBIMConfig()` found that it accumulated `scan_error` for failed device/configuration descriptor reads and malformed interface alternate-setting arrays, but an MBIM-class hit later in the same scan returned its configuration immediately. This bypassed the final error check and could turn a partially observed device inventory into a successful MBIM result.
- The match path now frees the active configuration and returns `USB_MODESWITCH_MBIM_SCAN_ERROR` whenever an earlier scan error exists; only a complete scan may return a matching configuration. Added GNU89 policy cases for clean versus incomplete scan state and a source-order contract for cleanup/error-before-success.
- Exact-head USB/AI Actions for this commit remain pending. Parent USB #48271729766 passed on `723639a2d975c30764feba586de19fd4d5f50307`; XY-C1 #48271462534 is still building on the prior production-source SHA `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`. A fresh same-source XY-C1 Build/TRX/artifact run is required for this C change.

---

## 2026-12-09 — Fix USB checker declaration order after config-scan policy expansion

- Exact-head USB regression #48271462536 on `03fd14195dd80e1633e5d9a120e2aeb38bcbca3e`: the GNU89/ASan/UBSan policy binary passed through the new descriptor-scan checks, but the Python source checker raised `NameError` because its new target-class validation slice referenced `search_devices_start` before that variable was assigned later in the script. Changed the slice anchor to resolve the `search_devices()` source offset inline; production C is unchanged.

---

## 2026-12-09 — Treat malformed target-class configuration descriptors as incomplete scans
- The same host policy group now emits a separate CI marker for the synthesized malformed-structure status, matching the checker’s required marker inventory; removed trailing whitespace left on the four updated search-call lines.

- Follow-up review of `search_devices()` found a second silent-skip path: when a matching VID/PID had `TargetClass` enabled, `libusb_get_config_descriptor()` failure, a zero-interface configuration or a missing first alternate-setting array caused `goto NextToken` without marking the overall scan incomplete. The new descriptor-query sentinel from the prior slice therefore still could not distinguish this metadata failure from a normal target-class mismatch.
- Invalid target-class configuration/first-interface results now set the same incomplete-scan status (preserving a negative libusb status, or using libusb's `-99` OTHER code for structurally malformed successful output). All four callers already abort on the sentinel. Added policy coverage and a static assertion that the config-validation failure records the error before skipping the candidate.

---

## 2026-12-09 — Fail closed when USB device descriptor enumeration is incomplete

- `search_devices()` skipped a device whenever `libusb_get_device_descriptor()` failed, then returned a normal count or NULL. The main path interpreted that as a complete scan and could report “Nothing to do” or make target-device success/count decisions without knowing whether an inaccessible device was the requested modem.
- The scan now records the libusb error and returns a distinct `USB_MODESWITCH_DEVICE_SCAN_ERROR` sentinel. All four callers (initial target count, default-device lookup, Sony re-enumeration and post-switch target recount) abort on that status rather than converting an incomplete scan to a valid no-match. `SEARCH_BUSDEV` filters bus/address before querying descriptors on unrelated devices. Added host policy tests and static call-site/order contracts; exact-head Actions pending.

---

## 2026-12-09 — Preflight every USB interface before driver detachment

- Review of `detachDrivers()` found it skipped interfaces with invalid alternate-setting counts or NULL arrays. If a later interface was malformed but an earlier one valid, `checked` still became nonzero and the function could report success; most switching call sites ignore this return value.
- Added a complete structural preflight across every active interface before the first kernel-driver query or detach. Missing, zero-count, negative-count and NULL arrays now abort before driver-side effects. Added mixed valid/invalid GNU89 ASan/UBSan policy cases and source-order assertions. Exact-head USB Actions pending; firmware L3 requires Build/TRX/artifact on the same production source SHA.

---

## 2026-12-09 — Update the USB list-acquisition checker for bounded enumeration

- Exact-head USB run #48269878847 on `4d75beac2cb10d0bf7262b34cf83d972ac39e928` failed in the static checker before descriptor checks: an existing contract still searched for the previous sentinel-loop form (`if (libusb_get_device_list...)` / `while ((dev = devs[i++])`) after `search_devices()` had been converted to a returned count and bounded `for` loop. Updated the checker to locate the count-returning call and bounded loop, and to require cleanup of a partially returned list on failure. Host GNU89/ASan/UBSan policy tests had passed.

---

## 2026-12-09 — Align libusb list checks and diagnostics with the shared validator

- Source review of `4d75beac2cb10d0bf7262b34cf83d972ac39e928` caught two follow-up contract details before relying on its new Actions: the MBIM source checker still expected the old inline `count < 0 || list == NULL` test after both scans were switched to the shared policy helper, and the new `search_devices()` error messages contained double-escaped newline sequences. Updated the checker to require the shared count/pointer validator and its host regression marker, and corrected the C diagnostics to emit real newlines. No enumeration or reference-lifetime logic changed.

---

## 2026-12-09 — Bound and release repeated libusb device-list scans

- `search_devices()` allocated a libusb device list on every scan, including the Sony re-enumeration retry loop, but never called `libusb_free_device_list()`. The sentinel walk also trusted a non-NULL, terminated array without checking the returned count. Repeated discovery attempts could accumulate device-list allocations and device references until process exit.
- Changed the scan to validate the count/list pair and iterate only within the returned count. The selected result is explicitly retained with `libusb_ref_device()`; the full enumeration list is freed before return, the previous retained selection is unreferenced when replaced, and `close_all()` releases the final retained device after closing its handle. Reused the count/pointer policy for the MBIM scan and added GNU89/ASan/UBSan tests for zero/nonzero counts, negative errors and NULL lists. Exact-head Actions pending.

---

## 2026-12-09 — Filter MBIM scans by the requested default USB IDs

- Review of the no-bus/device `SEARCH_DEFAULT` path found `findMBIMConfig()` only compared VID/PID when `mode == SEARCH_BUSDEV`. Without `-g`, the MBIM probe could inspect the first enumerated USB device instead of the requested `DefaultVendor/DefaultProduct`, and could report another device's MBIM configuration.
- Added an explicit matching policy: VID/PID is always required, while bus/address matching is additionally enforced only for `SEARCH_BUSDEV`. The bounded scan now continues past matching devices with fewer than two configurations or no MBIM match, and returns distinct no-device (`0`), matching-device/no-MBIM (`-1`), and incomplete scan (`-2`) results. Added GNU89/ASan/UBSan host cases for default ID matching and bus/device restrictions. Exact-head Actions pending.

---

## 2026-12-09 — Align the MBIM source checker with the independent interface index

- Exact-head USB run #48268536380 on `3f1912af97418aa0b6b4e6fddb86e0d8779017b2`: the GNU89 ASan/UBSan test binary passed all policies. The checker progressed through the updated device-open assertions, then raised `ValueError` because its MBIM class-access contract still searched for the old shared index `config->interface[i]`; the implementation correctly uses the new independent `interface_index`. Updated the static assertion to the new index. No production code changes.

---

## 2026-12-09 — Fix the USB device-open source checker regex

- Exact-head USB modeswitch Actions run #48268243315 on `840c38da6910b956f76e4cc1a1f663610610f6be`: the GNU89 ASan/UBSan regression binary passed, including the new MBIM scan-result policy. The source checker failed because its regex was over-escaped and searched for literal backslashes rather than matching the parentheses in each `libusb_open` call. Corrected the pattern to match the three call sites; production C code unchanged.

---

## 2026-12-09 — Bound MBIM device enumeration and preserve scan errors

- `findMBIMConfig()` reused one integer for both the outer `devs[]` cursor and the inner interface loop. After inspecting a configuration, the next device lookup could jump by the interface count and read beyond the device list. Replaced the sentinel walk with a `libusb_get_device_list()` count-bounded loop and independent `device_index` / `interface_index` counters.
- Device-list acquisition, matching-device descriptor reads, configuration descriptor reads and invalid interface/alternate-setting arrays now propagate a distinct scan-error result (`-2`); the MBIM CLI exits nonzero so the Tcl caller can distinguish incomplete detection from a normal no-MBIM result. Added C policy and source-contract regressions. Exact-head Actions pending.

---

## 2026-12-09 — Do not continue USB mode switching after driver-enumeration failure

- Follow-up call-site review showed `detachDrivers()` is ignored by almost every switching path; returning the legacy `2` platform-not-supported code on an active-configuration query failure would let those paths continue sending mode-switch messages without knowing the driver/interface set.
- Kept `2` for the explicit `LIBUSB_ERROR_NOT_SUPPORTED` platform case, but active-configuration query/shape failure now reports the error and calls `abortExit()` before any switch sequence can proceed. Added a source contract distinguishing the fatal query failure from the platform fallback. Exact-head Actions pending.

---

## 2026-12-09 — Reject negative MBIM alternate-setting counts

- Review found `libusb_interface.num_altsetting` is a signed `int`, but the structural guard accepted `size_t`. A corrupt negative count would be converted to a large unsigned value and incorrectly pass the nonzero check when the pointer was non-NULL.
- Kept the validation parameter signed and require `num_altsetting > 0`; expanded the policy regression to reject negative and zero counts independently from NULL pointers, and pinned the signed-count contract in the source checker. Exact-head GNU89/ASan/UBSan and XY-C1 checks are pending.

---

## 2026-12-09 — Prevent Tcl command injection through USB modeswitch dispatcher arguments
- Follow-up source review corrected the C escape spelling in the generated Tcl wrapper and diagnostics: source strings now contain single `\\n` escapes, which produce actual newline bytes at runtime. The source checker pins this contract to prevent a literal backslash-n from reaching `Jim_Eval`.

- `dispatcher.c` previously interpolated raw `argv` values into Tcl brace syntax (`{%s}`) before passing the generated script to `Jim_Eval`. A value containing a closing brace and Tcl commands could terminate the outer `set argv` list and execute as script text; a local Tcl reproduction confirmed command execution.
- Added a bounded list-element serializer that represents every non-NUL argument byte as a two-digit `\\xHH` escape inside a quoted Tcl-list element. The dispatcher now uses the serializer, reserves worst-case encoded-list capacity, rejects over-limit input instead of silently dropping it, and reports the count of accepted arguments accurately.
- Interpreter allocation and evaluation failures now return nonzero after appropriate cleanup. Added GNU89/ASan/UBSan policy tests for hostile metacharacters, exact byte round-trip, and non-mutating capacity rejection; extended the static source/CI path contract. No local firmware toolchain is available; exact-head Actions and XY-C1 validation remain to be checked.

---

## 2026-12-09 16:24 CST (UTC+8) — Adjust DDNSTO PID-reuse fixture for the extra executable read

- Exact DDNSTO Actions run #48259889440 on `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340` failed in the pre-existing PID-reuse-during-exe-lookup case before reaching the new exec-transition regression. The generation-change injection still ran at executable lookup 2 and the code failed closed, but the test expected a total of 2 lookups; the new post-UID executable re-read correctly performs a third lookup before the final starttime mismatch rejects the PID.
- Updated the fixture's total lookup expectation to 3 and clarified its failure message. No production code or signal policy changed. The new stable-PID/starttime/UID executable-inode switch case remains unverified until this upstream fixture proceeds.
- AliDDNS exact-head run #48259733426 and HTTPD #48259733445 completed PASS on parent #8ab; its XY-C1 validation is checked separately. No local checkout/toolchain; hardware L4 NOT VERIFIED.

---

## 2026-12-09 16:18 CST (UTC+8) — Recheck DDNSTO executable inode after UID metadata

- AliDDNS follow-ups #96, #e01, #2ca and #8ab corrected AWK `/proc/<pid>/stat` path parsing, aligned the group identity state, removed the redundant numeric-PGID list and fixed the nested-worker readiness-marker checker quoting. Exact-head AliDDNS run #48259733426 and HTTPD run #48259733445 were still in progress at this checkpoint.
- DDNSTO's post-pidof inventory already revalidated PID starttime and UID around a `/proc/PID/exe` inode read. However, `execve()` changes the executable without changing PID starttime; an inode switch after the single executable read but before the final starttime check could leave a stale program identity in the signal snapshot.
- Added a second executable inode read after the UID-after check and before final starttime validation/publication. It must match both the earlier `/proc/PID/exe` read and the installed daemon inode. A deterministic mock keeps PID, starttime and UID constant while switching the inode between those reads; it requires UNKNOWN/nonzero and an empty signal log. Extended source-order contract.
- This catches exec transitions observed during the metadata window; shell procfs checks still cannot make the final metadata-to-kill interval atomic. Exact-head DDNSTO/Process/XY-C1 pending. No local checkout/toolchain; physical router L4 NOT VERIFIED.

---

## 2026-12-09 16:05 CST (UTC+8) — Make AliDDNS group-stop CI failure diagnosable

- Exact follow-up #48257912156 on `f6b7ef72b912d38adb0c60e08051bbc60a5bb708` still failed at the nested-worker stop postcondition, despite adding a ready-file barrier. All earlier AliDDNS API/IPv4/IPv6/DNS/custom-script regressions passed; the separate Process lifecycle, AI handoff, HTTPD, 802.1x and MiniUPnP checks on this SHA passed. The broader Process umbrella was still running at last poll.
- The prior test barrier only proved that the child had started, not that the production procfs snapshot actually captured its PID generation. The fixture now writes its real PID to the ready marker, asserts that exact PID appears in the original group-member snapshot, independently revalidates the snapshot, and captures `logger` diagnostics from stop to stderr on failure. This distinguishes a member-scan miss from a later refresh/signal failure. Production source remains unchanged until the exact failure branch is known.
- The synthetic recycled-PGID case remains downstream of the real integration case and has not yet run. No local checkout/toolchain or L3/L4 claim.

---
## 2026-12-09 16:02 CST (UTC+8) — Synchronize AliDDNS nested-worker stop fixture

- Exact-head AliDDNS run #48257341560 on `879ee4a58aadd90dd3acefb79e919211e94f89a9`: shell syntax and API/IPv4/IPv6/DNS/custom-script regressions all PASS; lifecycle integration reached the real nested-worker stop case then failed with `stop did not terminate the keeper's nested worker group`. The new recycled-PGID synthetic test was not reached.
- The integration fixture launched a TERM-ignoring child and called stop immediately after verifying only the keeper leader/session. It did not establish that the child existed before the production group-member snapshot, making the security anchor set scheduling-dependent. Added a child-written ready marker and bounded 5-second wait before invoking stop; the source checker now requires this readiness barrier. Production source is unchanged in this follow-up.
- The parent commit's exact-head Process inventory, MiniUPnP UDP/select/NFQUEUE, 802.1x and HTTPD checks passed; XY-C1 #48257341573 was still pending at last poll. No local shell/MIPS checkout is available. The recycled-PGID fixture remains unexecuted until the integration test reaches its tail.
- Base main: `879ee4a58aadd90dd3acefb79e919211e94f89a9`. Exact-head follow-up Actions pending; L3/L4 NOT VERIFIED.

---

## 2026-12-09 15:54 CST (UTC+8) — Anchor AliDDNS process-group signals to original member generations

- Exact-head DNS Forwarder follow-up `753e650d80c3a6af0950e0859da7af317c899660`: launch-path lifecycle #48255884671 PASS; Process inventory #48255884612 PASS; XY-C1 #48255884790 remains in progress at Cross-build. The lifecycle fixture retains the running process between UNKNOWN and timeout cases.
- AliDDNS review found that stop stored only numeric PGIDs for isolated keepers. After the original session/group became empty, a recycled PGID could make `kill -0 -$pgid` succeed and authorize TERM/KILL against a new unrelated group. The existing PID/start_time check ran only during initial group classification, not during later stop polling/signaling.
- Added an initial snapshot of observable `pid.start_time` members for each private PGID/SID and revalidated at least one original member's PID generation and group/session IDs before each pending check and signal. If the original member set has vanished while `kill -0` still sees that numeric PGID, stop fails closed as UNKNOWN and sends no signal. The initial group leader must appear in its own snapshot; an original child can anchor the group after the leader exits.
- Added deterministic procfs regression: original child remains a valid anchor after leader exit; after all original members disappear and a new group reuses the PGID, refresh and KILL both return UNKNOWN without signaling. Local test execution unavailable; exact-head AliDDNS workflow pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-09 15:50 CST (UTC+8) — Keep DNS Forwarder restart fixture state stable

- Exact-head DNS Forwarder run #48255620036 confirmed the production status-propagation source contract, DNS parser/session/init/event-loop C tests and shell lifecycle setup all passed up to the restart fixtures. The new UNKNOWN-stop case then removed the still-live fake PID, so the following pre-existing timeout case observed ABSENT and returned 0 instead of its expected timeout status 1.
- Corrected only the test fixture: the UNKNOWN case now leaves its original live PID untouched for the subsequent timeout/rollback cases. Production restart code is unchanged.
- Exact rerun and XY-C1 remain pending. The failure was a regression-fixture ordering issue, not evidence of a product-source defect; hardware L4 NOT VERIFIED.

---

## 2026-12-09 15:49 CST (UTC+8) — Preserve DNS Forwarder restart stop status

- `dns_forwarder_locked_action(restart)` used `if ! func_stop` followed by `return 1`, flattening every stop error. In particular, process-inventory UNKNOWN (2) was silently converted to the same status as a confirmed stop timeout (1).
- Restart now captures the real return code in the `else` branch, reports it and returns it unchanged; a replacement is still never launched after failed stop.
- Added a lifecycle fixture for UNKNOWN process inventory during restart and extended the source checker to require exact status propagation. The test also asserts no signal and no replacement launch.
- Base main: `edc64a1cb3a97e745220e2565edef11678805f3e`. Exact-head DNS Forwarder, Process and XY-C1 Actions pending; local tests unavailable. Hardware L4 NOT VERIFIED.

---

## 2026-12-09 15:48 CST (UTC+8) — Fail closed on USB modeswitch config-line OOM

- A follow-up review of `ReadParseParam()` found an unchecked allocation: `ConfigBuffer[numLines] = malloc(...)` was immediately dereferenced by `strcpy`. Under memory pressure the parser would crash rather than fail safely.
- Added an injectable checked line-duplication helper. Production now detects NULL, reports the allocation failure, closes the active input stream and invokes `abortExit()` before increasing `numLines`. The line is never published partially.
- Added GNU89/ASan/UBSan regression for injected allocator failure, exact requested size, successful full copy and NULL input/allocator. The source checker enforces the null guard and abort before `numLines++`.
- Base main: `018036183ce391455d5710fcec66fed53939ee07`. Local test execution is unavailable; exact-head USB workflow, all triggered push Actions and XY-C1 pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-09 15:46 CST (UTC+8) — Align USB product-list checker with lookup order

- Exact-head USB modeswitch run #48254672724 on `3be7568cc45e963d1a7a5448e106392e22f4f252` compiled and passed the GNU89 ASan/UBSan parser and 16-bit ID boundary regression. Its static integration checker then failed because the new assertion incorrectly required `DefaultProductList` formatting before `libusb_init()`.
- The production sequence intentionally formats the target product list before libusb initialization, then formats the default product list immediately before the default-device lookup. The all-ID/class range guard already runs before libusb. Corrected the checker to enforce those actual call-order contracts without moving production behavior or weakening the pre-I/O validation.
- This is checker-only; no C source or test behavior changed. Parent main: `3be7568cc45e963d1a7a5448e106392e22f4f252`. Exact-head USB modeswitch rerun, remaining parent-SHA Actions and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-09 15:42 CST (UTC+8) — Reject out-of-range USB product IDs before formatting

- Source review of `usb_modeswitch.c` found that `DefaultProductList` is a five-byte buffer populated by `sprintf("%04x", DefaultProduct)`, while CLI/config parsing accepted unchecked `strtol` values. A product ID wider than 16 bits can write beyond the buffer into adjacent global state; invalid vendor/product/class values also reached device selection without descriptor-width validation.
- Added shared 16-bit USB ID and 8-bit interface-class policies, validated default/target IDs before formatting or libusb initialization, and replaced both target/default product-list formatting calls with a capacity-preflighted four-digit formatter. Existing zero/unset behavior and the `TargetProduct == -1` sentinel are preserved.
- Extended the GNU89 ASan/UBSan regression with valid 0/0xffff boundaries, negative/overflow rejection, small-buffer/NULL rejection, and canary preservation. Extended the production source checker; existing workflow triggers already cover every changed code/test/checker path.
- Base main: `f01ab876d7ac9ef363e6352f9734f2ac423032e4`. Local checkout/toolchain unavailable, so host tests were NOT RUN locally. Exact-head USB modeswitch Actions, repository push Actions, and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Validate /tmp trust boundary before VPN lifecycle locking

- Reviewed `vpn_server_lifecycle_lock.h`: the production wrapper opened `/tmp/.vpns.lifecycle.lock` directly, while the sibling `vpn_server_lease_lock.h` explicitly verifies `/tmp` using `lstat`, requiring a directory owned by root with the sticky bit. The lifecycle lock's comment also relies on a stable, root-private inode, but it did not enforce the directory property that prevents unprivileged unlink/replacement of the lock name.
- Added the same root-owned sticky-directory trust policy to the lifecycle lock and check `lstat("/tmp")` before opening its stable lock inode. Added focused regression coverage for accepted/rejected parent metadata and extended the VPN lifecycle static checker. Existing arbitrary-path lock tests remain available for contention/symlink/hardlink behavior; no workflow wiring change is needed because all affected files are already in both path filters.
- Parent main: `2cb7a6559f40f17e305e627e307f15e8237da3cd`. Exact-head VPN stability, other push Actions, and XY-C1 Build/TRX/artifact are pending. No cross-build/router result is claimed; physical L4 remains NOT VERIFIED.

---

## 2026-12-09 — Align PoPToP control checker with manager-owned cleanup

- Exact production source commit `75986311405e873507cabc3e544e7d0d75868f4e` passed PoPToP PID-file/startup run #48250708032, including the new manager-error policy binary and lifecycle source checker.
- Its separate control-signal run #48250707952 passed shell syntax and the SIGPIPE/select runtime policy binary, then failed in `scripts/check_poptop_control_select.py` because two source assertions still expected the old fatal `exit(-1)` and raw `return -1;`. The manager now deliberately returns `pptpd_manager_error_status(saved_errno)` so top-level daemon cleanup can stop BCrelay.
- Updated the control checker to enforce the new return contract, absence of fatal manager exits, errno-preserving error policy, and top-level BCrelay cleanup ordering. Added the manager-policy header to both workflow path filters so changes to the consumed policy retrigger the check. No production source or runtime test changed in this follow-up.
- Parent main: `75986311405e873507cabc3e544e7d0d75868f4e`. Exact-head checker-only workflow, remaining repository Actions and XY-C1 Build/TRX/artifact are pending. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Route PoPToP manager failures through daemon-owned cleanup

- `pptp_manager()` contained six fatal `exit(-1)` calls. The daemon starts BCrelay as a separate child before entering the manager; a manager-side exit bypasses `pptpd.c`'s post-manager cleanup, leaving BCrelay running after manager setup/descriptor/select failures.
- Changed fatal manager exits (plus signal-pipe read error) to return a negative failure status with original errno preserved. `pptpd.c` receives the failure and executes its existing BCrelay SIGTERM cleanup before daemon exit.
- Added a GNU89 manager-error policy regression for errno preservation and deterministic EIO fallback, wired into the PoPToP workflow, Makefile distribution/dependencies and static integration contract. Pidfile publication and client-accept behavior are unchanged.
- Parent main: `3f0ff206c8d56f00d77e0d2899b152df4b73f327`. Exact-head PoPToP regression, repository push Actions and XY-C1 Build/TRX/artifact are pending. Detect-internet source SHA d5 XY-C1 #48249364460 remained in progress at last poll; L3 is not yet verified. Physical L4 NOT VERIFIED.

---

## 2026-12-09 — Correct compact-token assertion in detect_internet source contract

- Production/test commit `d5e6596255ee9444efef9b7dd795e043c51174e6` was published and exact Actions launched. Detect-internet run #48249364530 passed all four GNU89/AddressSanitizer/UndefinedBehaviorSanitizer host binaries, including the new connect errno-preservation regression, then failed in the inline static checker at line 69.
- The checker compacted the source with `"".join(connect_body.split())` but searched for `"return ret;"`, which can never match the compact string `returnret;`. Corrected only that checker token. Production source and tests are unchanged.
- Exact run #48249364530 status: FAIL in source-contract checker only. XY-C1 #48249364460 was still in progress at this log entry; all other exact-SHA workflow results must be reconciled after the follow-up commit. Parent main: `d5e6596255ee9444efef9b7dd795e043c51174e6`. Physical L4 NOT VERIFIED.

---

## 2026-12-09 — Preserve detect_internet connection errors across close()

- Reviewed `detect_internet.c` and its status-bearing probe path. `di_connect_to_host()` explicitly restored the `FD_SETSIZE` error after closing an invalid descriptor, but the common `done_exit` cleanup closed the socket without preserving `errno` from the operation that caused the exit. A cleanup-time close error could therefore mask a connect refusal, select timeout or other primary failure.
- Added `detect_internet_connect_errno_after_close()`, used it after the final socket close, and added GNU89 host regressions for preserving `ECONNREFUSED`, falling back to `EIO` when the operation errno is missing, and not leaking cleanup errors after a successful connection. Extended the source-contract checker to require the save → close → restore order.
- Parent main: `e36891f2297dd5a3ef9224fbd1f5868d64a7532b`. Exact-head detect-internet, repository-wide push Actions and XY-C1 checks are pending. No local router/cross-compiler result is claimed. Physical L4 remains NOT VERIFIED.

---

## 2026-12-09 — Trigger AdGuardHome config verification when its identity fixture changes

- Exact AdGuardHome config-security run #48238984700 on `c78c4805df8b04cafedffd2546e8564868e1a6b1` passed shell syntax and every shell/runtime regression, then failed in the static checker because it also consumes a PASS marker from `trunk/user/adguardhome/tests/adguardhome_process_identity.sh`; that marker was not yet present at the run's revision.
- The identity marker/regression was subsequently added and passed exact process-identity run #48239082981 plus process-inventory run #48239083018 on `475e7aa5cfafea0ee016bcc540361c51c6d5b95e`. XY-C1 #48239083066 also passed Build, TRX verification and artifact upload on that source tree.
- The config workflow's push/pull_request path filters omitted the identity test file even though `scripts/check_adguardhome_config.py` reads it. Added the file to both filters so future changes to a consumed test cannot leave config integration unverified. No production source or test assertion changed; exact-head config-security run is pending.
- Parent main: `9a6144d1bbc363c8213b024e5d0fe3b1f7b7df42`. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Point HTTPD NAT input check at the snapshot builder

- Parent main: `aa887bb696f25d10be60862b09b8b8ac854656f0`. Exact-head HTTPD run #48246675032 passed the firewall filter/boot assertions repaired in the previous slice, then failed at a stale NAT assertion: the checker scoped `firewall_ipv4_address_is_safe(lan_ip_setting)` to legacy `ipt_nat_default(void)`, which is now a checked-read compatibility wrapper delegating to `ipt_nat_default_with_snapshot(int is_nat_enabled)`.
- Retarget the same IPv4 input-validation assertion to the snapshot builder body. This preserves the intended security contract and changes only the workflow checker, handoff and log; no production source changed.
- On parent SHA, AI handoff, workflow-size, MiniUPnP UDP/NFQUEUE/select and 802.1x Actions all passed. The corrected exact-head HTTPD rerun is pending. Firewall boot snapshot source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` remains L3-verified by XY-C1 #48244523991 (Build/TRX/artifact PASS); physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Remove contradictory HTTPD firewall boot snapshot assertion

- Parent main: `a760179beef7126d7c96739fae1513592d965a0e`. Exact-head HTTPD run #48245557366 passed its GNU89 host policy binaries and preceding integration assertions, then failed in the final firewall boot source contract: an earlier assertion required the snapshot-aware IPv4 filter builder and prohibited the legacy no-argument wrapper, while a later stale assertion still required that forbidden wrapper.
- Replace the contradictory assertion with an ordering contract requiring `ipt_filter_default_with_snapshot(firewall_enabled)` before firewall startup status evaluation. This changes only `.github/workflows/httpd-security.yml`; no product source or runtime behavior changed, and no test requirement was removed.
- Exact-head HTTPD and AI handoff Actions are pending for this correction commit. The firewall boot source tree `7c269174d0c0334f685eea8b6cdf0f72ebd42068` has exact XY-C1 run #48244523991 PASS for Build XY-C1, TRX verification and artifact upload (L3 VERIFIED for that source). Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-09 — Align HTTPD's firewall boot guard with atomic NVRAM reads

- The first HTTPD checker refresh on `649577d8c345a3aa2a8db13ad5d2aec12fe5ade3` correctly found the new IPv4 filter builder/wrapper split, but then reached a second stale block that still expected two independent `rc_read_firewall_boot_enabled()` calls and the old no-argument NAT/filter restore APIs.
- Replaced those assertions with checks for the single `rc_read_firewall_boot_enabled_snapshot()` invocation, both transaction callback families, the paired `fw_enable_x` / `wan_nat_x` fields, shared status propagation, and snapshot-aware IPv4 table builders. The pre-existing unreadable-enable-state policy regression remains required.
- Run #48245322636 therefore failed in the stale integration assertions after all preceding HTTPD steps passed; this correction is workflow/test-only. Exact rerun and current XY-C1 Build/TRX/artifact status remain pending.

---

## 2026-12-09 — Refresh stale CI source contracts after helper refactors

- On exact main SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068`, Detect-internet Signal Lifecycle Regression #48244523959 and HTTPD Authentication/Security Regression #48244524401 each failed in a static source-contract assertion; all preceding steps in their respective jobs passed.
- Detect-internet's check expected a direct `record_service_stop_status(...)` call inside `stop_services()`, but the implementation correctly routes each stop hook through `RECORD_SERVICE_STOP`, which resets errno, invokes the hook and records the first failure. The updated check verifies both the macro invocation and its helper/aggregate behavior.
- HTTPD's check expected the old `ipt_filter_default()` implementation itself to contain `return result;`. The firewall snapshot refactor moved rule generation to `ipt_filter_default_with_snapshot()`; the legacy wrapper now checked-reads the flag and delegates. The updated check pins this division while retaining the IPv6 builder assertion.
- These are test-contract corrections only; no production source behavior changed in this slice. Re-run both workflows on the new exact main SHA. XY-C1 Firmware Validation #48244523991 was in progress on production source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` at the last poll; reconcile its Build/TRX/artifact results separately. Physical router L4 remains unverified.

---

## 2026-12-09 — Read firewall and NAT boot gates from one NVRAM transaction

- Follow-up review found that the preceding boot-table snapshot fix still fetched `fw_enable_x` and `wan_nat_x` in two separate checked reads. Each value was passed consistently to its table builder, but a paired NVRAM update could still make the boot gate observe two different configuration generations.
- Replaced the independent reads with one `rc_wan_nvram_copy_snapshot()` transaction covering both keys. The transaction callbacks use `nvram_transaction_begin/get/end`; both cache-backed values are copied before the shared lock is released. A read or close failure invalidates the complete pair and leaves both prerequisites disabled.
- Added policy regressions for exact legacy string matching, missing/malformed values, invalid outputs and transaction errors. Updated the source checker and embedded workflow guard to require the transactional callbacks and single boot call.
- Base main: `23b13d95e15dee15b0776eb71004143ff854460d`. Exact-head tests, Actions and XY-C1 are pending; no local compiler or physical router is available, so no L3/L4 claim.

---

## 2026-12-09 — Align firewall startup integration guard with snapshot-taking boot builders

- Exact-head Firewall Startup Stability Regression #48243269589 passed the checked NVRAM checker, all initial firewall sanitizer binaries and the static-route regression, then failed in the embedded boot integration contract with `ValueError: substring not found`.
- The new boot code intentionally calls `ipt_nat_default_with_snapshot(nat_required)` and `ipt_filter_default_with_snapshot(firewall_enabled)`; the older embedded guard still searched for the no-argument NAT call and expected LAN/NAT reads inside the compatibility wrapper. The wrapper now delegates those reads to the snapshot builder. This was a stale test contract, not a production compile or policy-test failure.
- Updated the embedded workflow check to verify the checked boot values precede their respective snapshot calls, both table restores precede the WAN gate, the NAT compatibility wrapper delegates to the snapshot builder, and LAN/netmask/loopback reads remain checked before rule-file publication. The filter snapshot builder is now checked for boolean validation before file creation.
- Parent source SHA: `48918d18d17832ab817d83cd00b2ca5e7a8b9480`. Corrected workflow run is pending; no target firmware L3 or hardware L4 claim.

---

## 2026-12-09 — Bind boot default firewall tables to the checked enable snapshot

- `init_router()` captured checked `fw_enable_x` and `wan_nat_x` values for the WAN-start gate, but then called the default IPv4 filter/NAT builders that independently reread those same keys. A concurrent NVRAM update could therefore make the gate evaluate one state while the table builder successfully published the opposite state (for example, WAN startup requires NAT but the default NAT builder applies the disabled table).
- Added explicit snapshot-taking default-table entry points and passed the exact values already read by the boot gate. The legacy zero-argument entry points remain as checked-read wrappers for other callers; loopback and LAN addressing settings retain their own checked reads.
- Extended the existing firewall NVRAM source-contract checker to pin the snapshot call graph, reject a second enable-key read inside either boot builder, and validate the compatibility wrappers. The existing firewall startup workflow already runs this checker on these source paths.
- Parent main: `b9a01db39fe81713a5926542a7c55b3845de61f3`. Host execution and exact-head Actions are pending; no firmware L3 or router L4 claim.

---

## 2026-12-09 — Align LPRng PID probe checker with generation-aware queue status

- Exact-head LPRng SIGCHLD run #48239888584 passed the new queue-owner PID-generation policy under GNU89/ASan/UBSan and passed `check_lprng_child_identity.py`, then failed `check_lpd_pid_probe.py`. The latter still asserted that `Job_printable()` calls the numeric `lpd_server_pid_is_alive()` twice.
- The queue-owner change intentionally replaces those two direct probes with `lpd_server_job_pid_is_alive()`, which uses the recorded PID/start_time and procfs tri-state validation for modern records while retaining the positive-PID/EPERM-aware probe only for legacy hold records. The same checker already had a later block verifying the generation-aware wrapper for both job and destination records.
- Updated the stale first assertion to match the new wrapper and prohibit direct numeric PID probes from leaking into `Job_printable()`. The production source and tests are unchanged. Parent main: e758db49a110af973c60431f6453c324901c27bf.

---

## 2026-12-09 — Fix LPRng queue-owner source checker after API export

- Exact-head LPRng SIGCHLD regression #48239524251 passed all seven GNU89/ASan/UBSan host policy binaries, including the new queue-owner generation comparison, then failed its source integration checker before downstream tests ran.
- The production commit exported `lpd_job_server_identity_status()` from `lpd_jobs.c` and declared it in `lpd_jobs.h` so `getqueue.c` can share the validator. The checker still searched for the former `static int` definition, causing a Python `ValueError: substring not found`.
- Updated the checker to inspect the now-public definition and require its exact header prototype. No production code changed in this correction. Parent main: 762e3ad42ba04f455f7c5ed05c3e9755fac06e31.

---

## 2026-12-09 — Validate LPRng queue status against recorded PID generations

- `SERVER_IDENTITY` already stores the LPD PID plus Linux start time, and cleanup/removal paths validate that generation. `Job_printable()` only used `kill(pid, 0)`, so after PID reuse it could continue reporting an unrelated process as the print worker and leave the old job stalled.
- Reused the existing tri-state LPD generation validator for both job and destination status. Exact generation means active; confirmed absence/reuse means inactive; malformed or unreadable identity remains active (fail-closed). Older records without `SERVER_IDENTITY` keep the legacy PID probe.
- Added GNU89 unit coverage for generation precedence, PID-reuse handling, UNKNOWN fail-closed behavior, and legacy fallback; extended the PID-liveness integration checker and Broadcom Makefile dependency list.
- Parent main: `845f4bca508b7b6d4791b69ad8395317d7c32a11`.

---
## 2026-12-09 — Align AdGuardHome config contract with private process snapshot staging

- Exact-head config-security run #48238984700 had passed launcher syntax and the complete configuration/lifecycle regression, but its final Python source-contract checker still required the pre-fix first-pass write `adg_process_ids="$adg_process_ids ..."`. The production code now stages first-pass identities in `adg_scan_candidate_ids` and publishes only `adg_scan_verified_*` after the complete second identity pass.
- Updated the checker to require private candidate staging, forbid direct public PID/ID appends during the scan, retain the post-walk generation checks and final publication assertions, and verify the new UNKNOWN/no-partial-snapshot regression plus the top-level reset before pidof parsing.
- This is a stale test-contract correction; the original run did not identify a production regression. Parent main: 475e7aa5cfafea0ee016bcc540361c51c6d5b95e.

---

## 2026-12-09 — Normalize AdGuardHome regression fixture newlines

- Before relying on the new process-identity run, corrected two test fixture `printf` format strings that contained a literal double-backslash sequence instead of a single shell newline escape. The malformed stat record remains intentionally truncated; the pidof stub now emits a normal newline-terminated invalid token.
- Parent main: c78c4805df8b04cafedffd2546e8564868e1a6b1.

---

## 2026-12-09 — Keep AdGuardHome UNKNOWN process snapshots unpublished

- `adg_process_scan_once()` accumulated validated PID/start-time pairs directly into the public `adg_process_pids`/`adg_process_ids` globals while still walking procfs. A later live PID with malformed/unreadable metadata could return UNKNOWN after earlier daemons had already been exposed as a partial set. In addition, a malformed pidof result returned from `adg_process_state()` before the scanner reset could leave identities from a previous successful call visible.
- Stage first-pass matches in a private PID-generation list and publish the verified snapshot only after the complete scan and second identity pass succeed. Clear public outputs at the start of the top-level state query as well as the scanner.
- Added regressions for a valid early daemon followed by a malformed live procfs record, and for a malformed pidof result following a stale pre-populated snapshot. Both require UNKNOWN with empty public PID and identity outputs.
- Parent main: eca73d6aa7312e59a26318002ddd435f284e99c7. AdGuardHome process-identity Actions will be checked after publication.

---

## 2026-12-09 — Retry interrupted CheckPC STTY child wait

- The STTY portability probe's second child-wait loop treated `waitpid()` returning `EINTR` as a fatal test failure and stopped waiting, even though the child could still be running. The preceding lock test and later file-lock tests already retry `EINTR`.
- Made only non-`EINTR` wait errors fatal; interrupted waits now return to the loop and continue collecting the child status.
- Extended the LPRng SIGCHLD source-contract checker to pin the `Test_port()` STTY wait branch so the retry behavior cannot silently regress.
- Parent main: `eca73d6aa7312e59a26318002ddd435f284e99c7`.

---
## 2026-12-09 — Align DNS Forwarder legacy checker assertion with staged publication

- Exact-head DNS Forwarder workflow #48238437466 failed in the Python source-contract step before compiling/running host regressions. A second, older assertion later in the same checker still required direct appends to the public snapshot, contradicting the newly staged candidate buffer.
- Changed that stale expectation to enforce the no-public-prefix contract. The earlier new assertions already require candidate staging and one post-revalidation publication point.
- Parent main: 0a39b03133082da3db778b60e9e6f5590f60b41b.

---

## 2026-12-09 — Keep DNS Forwarder UNKNOWN snapshots unpublished

- A follow-up contract review found that `dns_forwarder_process_state()` appended initial pidof candidates directly to its public snapshot before validating the rest of the list and reconciling procfs/comm inventories. Although callers correctly failed closed on return status 2, diagnostics or future callers could observe a valid prefix alongside UNKNOWN, contradicting the no-partial-publication invariant.
- Introduced a private candidate snapshot used for pidof and exact-executable inventory merging. The public `dns_forwarder_snapshot` stays empty on every early UNKNOWN exit and is assigned exactly once, only after post-scan PID/start-time revalidation succeeds. Confirmed ABSENT and UNKNOWN remain distinct.
- Added a deterministic two-candidate regression: the first PID has the expected executable, the second live PID has an unrelated executable; the inventory must return UNKNOWN and expose no first-PID prefix. Updated the source contract checker.
- Parent main: 0e39ce3fb53b84e4c0727aba9cc851f043e10c63. Exact-head DNS Forwarder/Process/AI workflows and firmware-input gating will be rechecked.

---

## 2026-12-09 — Export DNS Forwarder race-test pidof counter

- Exact-head DNS Forwarder run #48237730274 passed the Python source checker, upstream-port parser, constructor rollback regression and event-loop regression, then failed in the new lifecycle case because its fake `pidof` subprocess expected `FAKE_PIDOF_CALLS_FILE` but the harness had not exported that test path.
- Exported the counter-file location alongside the other fake-process environment. The test's generated AWK entrypoint now uses ordinary shell parameter expansion.
- Parent main: 4613367337a8aba75b61f78431f95fc36a771fbe.

---

## 2026-12-09 — Fix DNS Forwarder race-test entrypoint quoting

- While reviewing the queued exact-head run, caught a shell-test harness issue before relying on its result: the generated AWK test entrypoint escaped shell parameter markers, which would prevent the injected test argument and captured status from expanding in the generated shell script.
- Corrected the AWK string literals so the generated test shell evaluates the argument, status and snapshot variables. Production process-snapshot code is unchanged.
- Parent main: dddaa7eadc7c45e8dbc216cc177bb8201b705e61.

---

## 2026-12-09 — Correct DNS Forwarder checker snapshot assertion

- Exact-head DNS Forwarder workflow #48237593677 failed at its first Python source-contract assertion, before any host test was run. The checker encoded a backslash before the literal shell `$`, so it expected a character absent from the production script; this was a checker-only mistake, not a product-source failure.
- Corrected the assertion to compare the literal shell assignment without the spurious backslash. The lifecycle regression and remaining workflow steps are being rerun on the new commit.
- Parent main: 159fa26e32f3cccbfe489585fa98d16c0e7e2e63.

---

## 2026-12-09 — Revalidate DNS Forwarder pidof snapshot after full inventory

- The initial `pidof` identities were merged into the published snapshot before the independent procfs and shared comm inventories finished. If a candidate exited or was recycled during those scans, the final comm inventory could correctly report ABSENT while the stale non-empty snapshot still made `dns_forwarder_process_state()` return RUNNING. An idempotent start could therefore report success while the daemon was absent.
- Revalidate every merged PID/start_time token after both inventories. Drop only positively vanished/zombie or changed-executable candidates; a live generation/UID/read uncertainty clears the snapshot and returns UNKNOWN. Publish only the fully revalidated set.
- Added a deterministic regression where the first pidof result captures PID 789, subsequent comm checks replace it with another generation and executable, and the function must return UNKNOWN with no published PID tokens. Updated the source-contract checker.
- Parent main: 7075e954a6ec85450d71cc85ad83b5ea8b08aa8d. Exact-head DNS Forwarder and XY-C1 validation will be checked after publication.

---

## 2026-12-09 — Align WAN DHCP callback contract with atomic DHCPv6 state publication

- Exact-head WAN DHCP callback regression #48235559399 passed all host binaries, including the new DHCPv6 callback generation regression, but its final static integration assertion still expected the old in-place state file to be both lock inode and data record. The production refactor now separates stable `.lock` acquisition, read-only state loading, and staged atomic rename.
- Updated the workflow contract to verify those three production roles separately, including ENOENT/allow-missing behavior, no-follow lock-file acquisition, and atomic temp-file publication.
- Parent main: 82f6a1a8329c24d31457f13bb8341a2c3b702c2a.

---

## 2026-12-09 — Move DHCPv6 generation cleanup declaration ahead of early test

- The first declaration-only correction was placed after an earlier test that already calls the cleanup helper. Exact-head GNU89 -Werror therefore reported the same implicit declaration; no production-source failure was involved.
- Moved the prototype immediately below the policy include so every regression sees it before use.
- Parent main: 465d8355f33c72a5f15bb7e3bcca6e260d034611.

---

## 2026-12-09 — Fix DHCPv6 generation test declaration order

- Exact-head DHCPv6 IA publication #48235281113 and WAN DHCP callback #48235281174 reached the new callback regression and failed under GNU89 -Werror because the new cleanup helper was called by an earlier test before its static definition. The production generation code and the preceding host regressions had compiled/passed up to this declaration diagnostic.
- Added the missing forward declaration in the test translation unit; no production behavior changed.
- Parent main: a08ef5ec48ba99fec86c01c30a6d30ac50f20964.

---

## 2026-12-09 — Atomically publish DHCPv6 callback generations

- The callback generation file also served as the fcntl lock inode. Its update truncated the only valid token before writing; a short write, I/O error, or interrupted process could leave an empty/partial record that every later start, stop, and callback rejected, permanently wedging DHCPv6 until /tmp was cleared.
- Split serialization into a stable sibling .lock inode and the replaceable generation record. New generations are written to a private sibling temporary file, checked, fsynced, and atomically renamed while the stable lock remains held. An unsuccessful partial write now removes only its temporary file and preserves the prior generation.
- Added regressions for a short write followed by EIO, unchanged prior generation after failure, lock-file symlink rejection, and stop/callback fencing across atomic state replacement. The existing DHCPv6 IA publication workflow compiles this production policy under GNU89 with ASan/UBSan.
- Parent main: b45803649d96a6a63c6fee38c5bd6d827600534b. Exact-head CI will be reconciled after commit publication.

---

## 2026-12-09 — Correct runsvdir host-test include path

- The source commit `2a6f00551a9ed983c57dd34fc56ae6422ecdf002` added the dedicated runsvdir SIGCHLD workflow. Reviewing the test's relative include against its actual `libbb/tests` directory showed it must traverse two parents to reach BusyBox's root `include` directory. Corrected the include and pinned the path in the static checker before relying on the first workflow result.
- The original exact-head run #48231974810 was pending at this correction; its result will be recorded separately. This is a test-build correction only; production source is unchanged.

---

## 2026-12-09 — Restore runsvdir child waits when SIGCHLD is inherited ignored

- `runit/runsvdir.c` waited for its `-s SCRIPT` child with `while (wait(NULL) != pid)`. An ignored `SIGCHLD` disposition survives `execve`; in that environment children are auto-reaped, `wait()` returns `ECHILD`, and the old loop spins forever, preventing the signal action from completing. Any other wait error also caused the same unbounded loop.
- Added a scoped SIGCHLD guard: save the inherited disposition, temporarily install `SIG_DFL` before spawning the script, reap any exited service children until the script is reaped, then restore the original disposition. The wait helper retries `EINTR` but propagates `ECHILD` and other terminal errors.
- Added GNU89 ASan/UBSan regressions for inherited `SIG_IGN` and real child wait, restoration, interleaved service-child reaping, EINTR retry, ECHILD/errno-less failures and invalid input. A static checker verifies guard/spawn/wait/restore ordering. Exact-head Actions are the test gate; no local compiler result is claimed in this connector-only environment.
- Parent main: `0e59ab67b889d3196df41336dbcfa8dfda641788`.

---

## 2026-12-08 — Fix BusyBox stat checker Python syntax

- Exact source SHA `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1` showed that the previously repaired PID-list checker now passes, but the newly added procps stat checker stopped at a Python `SyntaxError: unterminated string literal` on the literal used to assert the `%llu` format. This was a checker syntax failure, not a C compilation or regression failure.
- Simplified that source assertion to check the `%llu ` format token directly. On corrective SHA `23d9384b48a1f901c2202f961e9eaf9c8b2521ea`, AI handoff documentation run #48230924772 passed. BusyBox parser, pgrep identity and preceding sanitizer tests passed; re-run the full exact-head workflow after this repair.

---

## 2026-12-08 — Align BusyBox 64-bit regression and handoff contracts

- Exact source SHA `8f33cc55a5206c6b38f6f3374f8bc2640e9bdef1` compiled and passed the bounded stat parser regression, the 64-bit field-22 test, and the pgrep identity policy test. The broad BusyBox procps job then stopped at the static source checker because it still expected the former `overflowing start_time values are rejected` assertion text after the test was intentionally made specific to `ULLONG_MAX`.
- The AI handoff checker also required the canonical `## Active task` heading; the source commit's handoff had an equivalent but differently titled section. Updated the checker expectation and restored the required handoff heading. No production source was changed in this corrective commit; exact-head reruns are required.

---

## 2026-12-08 — Preserve 64-bit Linux process generations on 32-bit builds

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal writer. BusyBox stored and parsed it as `unsigned long`, which truncates on 32-bit MIPS after the counter exceeds `ULONG_MAX` (about 497 days at 100 Hz). This breaks PID-generation identity checks and can misorder `pgrep -o/-n` candidates on long-running routers.
- Widened the canonical stat parser, `procps_status_t`, public PID-generation APIs, candidate snapshots, timeout NOMMU re-exec serialization, and BusyBox consumers to `unsigned long long`. The scanner validates field 22 with the bounded parser and avoids re-parsing it through the 32-bit FAST_TOP helper. `ps etime` now formats the full counter.
- Added regressions for exact `4294967297` parsing (above 32-bit `ULONG_MAX`), full `ULLONG_MAX` parsing/overflow, 64-bit oldest/newest ordering and NOMMU timeout generation serialization. Static contracts enforce the 64-bit types and API use.
- Parent main: `936bdbc12401f96d15fc4a628cac2a1f07279fa4`. The existing BusyBox procps workflow already includes the modified production/test/checker paths in both push and pull-request filters. Exact-head Actions are the validation gate; no local firmware build or hardware validation is claimed.

---

## 2026-12-09 12:15 UTC+8 — Bound interrupted writes in wpa_supplicant PID-file publication

- The shared daemon PID-file writer retried `write(2)` after `EINTR` without a limit. A sustained stream of caught-signal interruptions could hold the post-daemonization startup path indefinitely before the PID file was published.
- Added an injectable writer seam and an eight-consecutive-`EINTR` limit. Positive write progress resets the consecutive retry budget; zero/oversized progress and errno-less failures return `EIO`, while genuine errors are preserved. Added GNU89 ASan/UBSan regression cases for partial writes interleaved with interruptions, retry exhaustion, zero progress, oversized results, errno-less failure and invalid descriptors. Existing workflow path filters already cover the header, test and checker.
- Parent main: `3decd390624e6eaec4bd7ecfa03c5a0c0770cccc`. Source, tests, checker and this record are in THIS COMMIT. Local checkout/compiler tests were unavailable; exact-head Actions are the validation gate. No firmware L3 or physical-router L4 claim.

---

## 2026-12-09 — Complete BusyBox process selection and firmware trigger coverage

- BusyBox `pgrep -o/-n` selection now compares kernel process start times, and its complete-inventory/current-generation contract is covered by the source checker and sanitizer regression. Source commit `bdf679a221fcb3cfba4cd28e0da0dc626b238699` plus checker corrections `75f798e6848e2c37542c7674efa7d36fa74f1107`, `2f6afbad5b57ccaf5778f561095f89d6bfb6cf9c` and `87df3de47cd9f437fe6c690d5ac52fafce77ad92`.
- BusyBox `pidof -s` now stops after the first PID actually emitted across multiple names. Main source/policy commit `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1`; testsuite regression `de079d140521ea321c02bcd5cf443e781517601c`; XY-C1 input-trigger correction `2c5c2289f2962e81c5df99f961baeb54907ddd32`.
- Exact-head BusyBox #48227340474 (43 steps), Process inventory #48227340401, storage #48227340428 (63 steps), HTTPD #48227340429, AI docs #48227341254 and workflow-size #48227340443 all PASSed on `de079d14`. The XY-C1 workflow #48227707854 for `2c5c228` had completed its guards and was still building; TRX/artifact were pending at the last inspection. No L3 claim for that SHA at this checkpoint.

---

## 2026-12-08 — Transmission reload regression is now explicitly gated

- Added argv-bearing procfs fixtures for Transmission reload identity, with the expected fd-backed config/log/PID-file argument tokens: `12ea409201f100ce7a3a37fd594b975214a1425f`.
- The dedicated Transmission identity workflow now runs `reload_status.sh` as well as the PID-reuse snapshot test; workflow path filters cover the production script, both tests, static checker, and workflow itself.
- Latest Transmission source commit checked: `303217bf1958a50164103b75f7b459836f062b89`. Workflow state: run #48223952578 failure, reload=not-listed.
- Current main before this log update: `66dca62f1a8e54db4358028c46d4e5a40bb3c3ab`; backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No firmware TRX or physical-router L4 result is claimed.

---

## 2026-12-08 — Tighten BusyBox process signalling and complete Transmission argv test fixture

- `41dad9aa036bf280563e532a3a93fb1fdd9b919f`: double-read start-stop-daemon `--user` UID metadata; treat changes between reads as UNKNOWN/EAGAIN. Exact BusyBox user-policy test/workflow and Process inventory workflow were observed PASS on this SHA.
- `ee451473918344cb4116b3025722d13a545f2bd5` plus checker correction `0d5acc2775db68215c9d489e1039c32eb04a164a`: make pkill exit status depend on successful `kill(2)`; policy host test with GNU89 + ASan/UBSan passed; corrected BusyBox and HTTPD workflows passed on exact SHA.
- `303217bf1958a50164103b75f7b459836f062b89` + `6921f310d78cdc1da097143d11f1262dfde81218`: bind Transmission daemon matching to managed argv and fd5; fix stale checker fixture quote contract. Transmission identity workflow passed on exact fix SHA.
- `12ea409201f100ce7a3a37fd594b975214a1425f`: fix reload-status test fixture to provide NUL-delimited argv with the required fd-backed config/log/PID paths. This corrects the stale failure on #48224125750, where missing fixture cmdline made identity resolution UNKNOWN.
- Transmission workflow was extended to execute `reload_status.sh`; exact workflow status is recorded in the handoff. No firmware L3 / physical L4 result is claimed.
- Current main during this handoff update: `17289500e229db60ac534bd20853f8c13382a2e7`; backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-08 — Distinguish FRP PID reuse from unknown procfs metadata

- Parent main: `908dc2f4728088c8cef22a7ebdd31464cca44ad7`. The second phase of `frp_service_pids()` treated both `frp_process_matches()` return 1 (definite identity mismatch/PID generation change) and return 2 (identity unavailable) as UNKNOWN. This caused the existing identical-command PID reuse stop regression to fail closed unnecessarily.
- Skip only a definite mismatch so a recycled PID cannot enter the original snapshot; preserve UNKNOWN for an extant procfs entry whose status/identity metadata is unreadable. Unexpected return states remain fail-closed.
- Added a shell fault-injection regression for a live process whose status file disappears during revalidation, and checker assertions for the 1/2/default tri-state branches. Exact-SHA FRP and firmware Actions pending; no target hardware test is claimed.

---

## 2026-12-08 — Preserve pthread_sigmask failures during Firefly startup

- Parent main: `7aa46dc70be30a857cd38299e5f3293211572ef0`. `_os_start_signal_handler()` compared `pthread_sigmask(SIG_BLOCK, ...)` with -1. POSIX pthread APIs return the error number directly and need not set errno, so positive EINVAL/EPERM values were incorrectly accepted as successful signal setup.
- Added `firefly_signal_mask_block_with()` and injected GNU89 regression cases for success/errno preservation, EINVAL, EPERM, unexpected negative status, and invalid arguments. Workflow #48207647779 on `3bebc347`: all C regression binaries PASS, source checker FAIL due matching the forward declaration instead of the definition. Checker correction #1 `298a1b61` still failed because its body parser advanced past the included opening brace. Checker correction #2 `e3b4e85d` slices from the final definition occurrence before invoking the shared body parser; exact-SHA Firefly workflow #48207989992 subsequently PASSed every step, including the source integration checker and transactional credential contract.
- `7aa46dc7` PoPToP control-signal/PID-file and NVRAM boundary actions PASS. XY-C1 #48207194557 and newer #48207647601 had passed host guards and were still in `Build XY-C1`; TRX/artifact not yet confirmed. No L3/L4 claim.

---

## 2026-12-08 — Reject incomplete or failed PoPToP signal-pipe reads

- Parent main: `8d54007dda2fa3afa0fd1af67d01baedc0c48100`. `sigpipe_read()` treated read(2) failure as signal number 0 and did not validate the returned byte count; EOF or a short record could leave the automatic signal variable uninitialized while callers continued their event loops.
- Add a testable exact-record reader that retries EINTR, preserves genuine read errors, maps EOF to EPIPE and partial records to EIO. The manager propagates fatal signal-pipe errors to pptpd's exit status; the control child closes the active session on the same failure.
- Host regressions cover exact record, EINTR, EAGAIN, EOF, short reads and invalid arguments; source contracts pin both caller gates and main status propagation. Exact-SHA PoPToP/XY-C1 Actions pending; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Fail closed when PoPToP cannot install signal handlers

- Parent main: `79f4228e557681362f7f996ca2564090cbbbbabf`. `sigpipe_assign()` discarded the return from `sigaction(2)`, so the manager could continue accepting connections without its SIGCHLD reaper, and a per-client control child could enter its session loop without the SIGTERM cleanup handler.
- Return installation errors through a testable policy wrapper. The manager now aborts before accepting connections unless both SIGCHLD and SIGTERM handlers are installed; the control child closes its signal pipe/client socket and returns failure if SIGTERM installation fails.
- Added GNU89/ASan/UBSan cases for success, invalid arguments and injected `sigaction()` failure, plus source contracts for both startup gates. Exact-head PoPToP and XY-C1 Actions pending; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Keep DHCPv6 control-socket diagnostics aligned with normalized errno

- Parent main: `8cefd0c7af1a06f2490eea41ac821f7b2cc0a770`. Follow-up review found the new recoverable `ifaddrconf()` socket/index error paths captured and normalized errno but restored it only after `bb_perror_msg()`. An errno-less socket failure could therefore print “Success”, and a close error could be logged instead of the primary SIOGIFINDEX failure, even though the caller eventually received the intended errno.
- Restore the normalized socket or interface-index errno both before and after the diagnostic call. Strengthened the static source contract to require capture → pre-log restore → diagnostic → post-log restore → return for both paths.
- The prior exact SHA `8cefd0c7` DHCPv6 IA workflow #48204215012 and AI handoff archive validator #48204215212 PASS; current source/XY-C1 actions are pending on this follow-up. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Repair DHCPv6 IA checker contract and rotate the root log

- Parent main: `846bb649dbfbebff0a397476008820c91a7fedc6`. Exact-head DHCPv6 IA run #48203791683 passed every GNU89/ASan/UBSan compilation and runtime policy test, including the new control-socket retry cases, then failed in the source checker because it called an undefined `preceded_by_errno_clear()` helper. Replaced that call with explicit ordering assertions local to the checker.
- The same SHA's handoff workflow #48203791441 correctly rejected a 120-entry root `dev_log.md`; performed the required 100-record lossless rotation into `docs/dev-log/2026/12/part-070.md`, retaining the newest 20 old records plus this new record. Updated the archive index with the source blob, exact shard size and blob SHA.
- Exact-head DHCPv6 IA source checker, AI handoff archive validator and broader Actions are pending on this repair commit. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Keep DHCPv6 IA updates retryable when control socket creation fails

- Parent main: `6594f698356ca91d508f5e5f0598f10e04cfc90e`. `ifaddrconf()` used `xsocket()`, whose fatal error path exited the DHCPv6 client before IA address/prefix publication or delegated-prefix cleanup could enter their existing retry handling.
- Replace the fatal helper with checked `socket()`; normalize an errno-less failure to EIO, log and restore the primary errno, then return -1. A socket-level ENODEV/ENXIO does not identify the named interface, so it must not be passed through the interface-disappearance completion policy. Also clear errno before SIOGIFINDEX and preserve that ioctl error across close and logging.
- Add GNU89 IA policy cases for EMFILE, ENODEV, ENXIO and errno-less socket failures, plus source-order assertions. Exact-head DHCPv6 IA host regression and XY-C1 validation pending; firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Preserve DHCPv6 send errno across socket cleanup

- Parent main: `ec9a7a06e31d46d08ebd884db6f1828f573d2364`. Both `d6_send_raw_packet()` and `d6_send_kernel_packet()` previously called close() before reporting bind/sendto/connect/write failures, allowing close errno to replace the primary packet operation error. Socket creation failures bypassed shared errno normalization too.
- Save primary errno before close, clear errno before each operation, capture socket creation errors before jumping to the report label, and route both senders through `udhcp_socket_operation_errno()` (including EIO fallback). Added source-order regression checks plus UDHCP push/PR and XY-C1 firmware-build path filters. Exact-head Actions pending.

---

## 2026-12-08 — Fix the vlmcsd lifecycle test pidof fixture

- Exact-head Process lifecycle run #48202047799 on `05b32895` failed before the launch-status assertion: a prior test refactor removed the call-count trigger but left an orphan `fi` and unconditional state mutation inside the generated mock pidof shell script, so /bin/sh returned syntax status 2.
- Remove the stale orphaned `fi`/unconditional mutation from the mock `pidof`. This lets the event-driven late-fork test reach its intended path: the mock logger injects a child only after startup timeout, and rollback verifies/stops that exact PID. The next assertion then exposed test-state leakage: the standalone stop case reused the late-fork `signals.log`; this commit clears that file before the stop case. Exact-head Process lifecycle Actions pending.

---

## 2026-12-08 — Guard long and malformed smaps lines in BusyBox procps

- Parent main: `bfe6f38af173192c2e5cc3c6193a1999523831cb`. `procps_read_smaps()` read mapping lines with a 1024-byte `fgets()`; a long path could continue into another buffer, and a hyphen in that continuation would be misread as a new mapping header. That malformed fragment then reached unbounded `skip_fields()`.
- Drain each truncated line continuation before parsing the next record; bound the four smaps header-field searches to the bytes read, and return EPROTO on an incomplete header. GNU89/ASan/UBSan helper regression passed in exact SHA run #48202047861; the source checker then failed solely because its extraction anchor searched for literal backslash-n rather than actual line breaks. Follow-up `5c9cee2f` uses the next function symbol as the boundary; exact-head run #48202516453 was still in progress at last check.
---

## 2026-12-08 — Capture errno on udhcp socket-creation failures

- Parent main: `b6445be90fdbb5d53f2ab5de0d0626b89071edec`. Full BusyBox compilation warned that `saved_errno` could be uninitialized in `udhcp_send_raw_packet()` and `udhcp_send_kernel_packet_impl()`: socket() failure jumped to `ret_msg` without the save performed at `ret_close`.
- Commit `1c3e407e` cleared errno before socket(), captured its failure errno and added a GNU89/ASan/UBSan regression; the C regression passed. Exact-head DHCP run #48200685323 failed only in checker ordering because `ret_msg` labels sat after errno normalization, so the socket-failure goto bypassed the helper.
- Follow-up `f7b8a2a2` moved both labels before errno normalization. Exact-head DHCP run #48200992002 completed SUCCESS (C regression and source checker). Also corrected `bb_perror_msg("interface", "UDP")` to `bb_perror_msg("interface %s", "UDP")` so the printf-format diagnostic includes its intended protocol label; checker now requires this.
- Exact-head DHCP socket workflow #48201222612 on `bfe6f38a` also completed SUCCESS; the corrected error-format assertion passed.
---

## 2026-12-08 — Fix the BusyBox pgrep PID-list policy include

- Parent main: `e3cc9384a1a871cc989e962848b8cbe85bf90e30`. Exact-head USB storage hotplug build #48199601407 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` failed compiling `procps/pgrep.c:421`: `procps_pidlist_vector_grow_with` was implicitly declared. The implementation is a static inline function in `include/procps_pidlist_policy.h`, but pgrep.c had not included that header.
- Added the direct include and made `check_busybox_pidlist_scan.py` require it. Exact-head BusyBox run #48200001530, Process lifecycle inventory #48200001166 and USB storage hotplug full build #48200001644 on `f3c6887b` all completed SUCCESS; no L3/L4 claims.
---

## 2026-12-08 — Preserve ten-digit descriptor names in BusyBox lsof

- Parent main: `24491567b2f38338a70626a5b241998660467c22`. `procps/lsof.c` previously used `safe_strncpy(..., 10)`, truncating 10-digit file descriptor names. It now validates canonical decimal FD names up to `INT_MAX` and copies the complete name only when the destination has room for the NUL terminator.
- Added GNU89/ASan/UBSan tests for 0/9/10-digit names, `INT_MAX`, out-of-range values, malformed names and insufficient capacity. Exact-head BusyBox procps run #48199601373 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` completed SUCCESS; process lifecycle inventory #48199601475 also completed SUCCESS.

---

## 2026-12-08 — Fail closed when fuser cannot identify proc-net socket device

- Parent main: `9455d1921a866c07bd6ee2dda58e3eb52cf9a88d`. `fuser` ignored `socket(AF_INET, SOCK_DGRAM)`, `fstat()` and `close()` failures while mapping proc-net socket inodes to descriptor device numbers. A missing/invalid device could silently omit real listeners from the result.
- Require successful socket creation, descriptor stat and close before parsing the table; clear errno before each call, preserve the first failure (EIO when unset), close the already-open proc-net stream and return `FUSER_SCAN_ERROR`. Added GNU89/ASan/UBSan policy cases for fd 0 and every failure stage, plus production source-order/cleanup checks. Exact-head run #48198760014 for source commit 3a7d878d failed only at the new static-checker assertion; all preceding GNU89/ASan/UBSan C regressions, including fuser policy, passed. The checker incorrectly required errno reset after close-error capture instead of immediately before close(). The checker was corrected once, but exact-head run #48199038282 still failed at the same checker step: the replacement assertion then checked the socket errno reset after socket() rather than before it. The corrected source contract was verified by exact-head BusyBox run #48199285121 on commit 24491567 (completed/SUCCESS), including all GNU89/ASan/UBSan policy regressions. No firmware L3 or hardware L4 claim.

---

## 2026-12-08 — Reset errno before BusyBox PID enumeration

- Parent main: d71587f9d6c6a76191cde8d719086a73dc1fd9c2. find_pid_by_name() now stages PID/start_time and revalidates candidates after the full procps_scan, but its EOF/error check also depends on errno.
- Added an explicit errno=0 immediately before enumeration so a stale errno inherited from a previous caller operation cannot turn normal end-of-directory into a false NULL/error result.
- Extended the source contract to require the reset precede the scan loop. Exact-head host/Process/XY-C1 Actions pending; no firmware L3 or physical-router L4 claim.

---

## 2026-12-08 — Align Crond lifecycle checker with shared process inventory

- Parent main: `2027da3885c9903d4ae5e23a8692a56e361578f6`. Crond run #48185550011 passed its GNU89/ASan/UBSan policy binaries, lifecycle-lock regression and crontab shell tests, then failed the source checker at the obsolete assertion that `pids.c` still contains `comm_match(p, procName)`.
- Shared `find_pid_by_name()` had already moved to `process_inventory_scan()` in `a248318`. The checker now follows that wrapper, validates fail-closed UNKNOWN handling/snapshot release and sentinel PID conversion, and confirms `proc_read_identity()` retains comm/argv basename matching plus Z/X zombie/dead-state exclusion. Detailed scanner semantics remain enforced by `check_shared_pids_procps_scan.py`.
- Checker-only correction; no production/runtime behavior changed. New exact-head Crond Actions pending. LPRng #48185774145 and XY-C1 #48185774191 on the prior head were still running; no firmware L3 or physical L4 claim.

---

## 2026-12-08 — Treat EPERM as live in LPRng queue PID probes

- Parent main: `a24831885761ccbdab90da988ff9ba0a8b2566b7`. `getqueue.c` used `kill(pid, 0) == 0` as a Boolean. A process owned by another UID yields `EPERM` although it exists; treating that as absent can misclassify an active job. Non-positive values also target process groups rather than a single server PID.
- Added a shared decision policy: positive PID plus successful probe or `EPERM` means alive; ESRCH and other failures remain not-alive. The production wrapper captures errno, restores the caller's errno and is used by job, destination and PID-file server status.
- Added GNU89/ASan/UBSan decision regressions and a source integration checker to the LPRng workflow. Exact-head Actions and XY-C1 Build/TRX/artifact pending; physical printer L4 NOT VERIFIED.

---

## 2026-12-08 — Route shared find_pid_by_name through validated process inventory

- Parent main: 957d6711d713cfa6280183d223e3d9de46111dbe. The BusyBox copy of find_pid_by_name() now stages PID/start_time and revalidates after enumeration; exact-head tests on 957d671 were pending at last poll.
- Found a second legacy implementation in trunk/user/shared/src/pids.c. It performed a single procps_scan() pass and returned PID-only matches, so execve() could change comm/argv after selection while PID/start_time stayed stable.
- Replaced the shared wrapper with process_inventory_scan(), which returns a completed identity-validated snapshot. The wrapper converts validated snapshot PIDs to the legacy sentinel-terminated list, preserves the empty-name allocated-list behavior, and returns NULL on UNKNOWN/inconsistent scans, overflow or allocation failure.
- Extended the shared procps contract checker and push/PR path filters to cover process_inventory.c/.h dependencies. Exact-head Actions pending; no target Build/TRX/L3 or hardware L4 claim.

---

## 2026-12-08 — Revalidate find_pid_by_name candidates before returning PIDs

- Parent main: 1ae300cbe9b79cca737062a907db9ed2936445e2. Exact-head BusyBox run #48183808502 passed the --exec and --name GNU89/ASan/UBSan tests and the corrected delegated metadata source contract. AI docs #48183808431 plus HTTPD, MiniUPnP UDP/NFQUEUE/select and 802.1x checks passed.
- find_pid_by_name() still returned PID-only matches from the initial procps_scan(). Because execve() preserves PID/start_time while changing comm/argv, a candidate could stop matching before the PID list was returned. It now stages PID/start_time, completes the enumeration, and revalidates each candidate with procps_pid_name_matches() before appending it.
- Incomplete initial scans or hard revalidation errors preserve the all-or-nothing NULL result; vanished, reused or no-longer-matching candidates are omitted. Updated the static contract to require full-scan completion before per-candidate revalidation.
- Exact-head host/Process inventory/XY-C1 validation pending. No target Build/TRX/L3 or hardware L4 is claimed.

---

## 2026-12-08 — Accept delegated comm metadata classification in BusyBox checker

- Parent main: d68582d569b5992a5e0efcadde21cf477fc1d31c. Exact-head BusyBox run #48183382086 compiled and passed both start-stop-daemon --exec and --name snapshot policy tests under GNU89/ASan/UBSan, then failed only at the source-checker assertion for pid_is_name().
- The checker assumed pid_is_name() itself calls start_stop_daemon_pid_metadata_result(). The implementation deliberately delegates bounded /proc/PID/stat parsing and disappearance-versus-hard-error classification to start_stop_daemon_read_comm(), and propagates the helper status. The checker now validates this delegation and retains pid_is_user()'s inline fail-closed assertion.
- Process inventory #48183381945, AI handoff docs #48183382003 and workflow-size guard #48183381962 passed. XY-C1 #48183381977 passed detector/input checks and was in Build XY-C1; TRX/artifact pending. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Stabilize start-stop-daemon --name matching across execve

- Parent main: 64491c9557e3305405292a7a40c31c765c7bff69. The -x double-read policy passed exact-head BusyBox GNU89/ASan/UBSan and source-contract run #48182661320 on ee5fc8c; Process lifecycle inventory #48182661046 passed.
- The same PID-generation blind spot applies to --name: /proc/PID/stat comm may change across execve(), but process start_time does not. A single read could become stale before the later generation check.
- Extracted bounded comm parsing, retained the 15-byte truncation guard, and require a second stat/comm read before a positive match. Changed snapshots fail closed with EAGAIN; disappearance remains a nonmatch.
- Added GNU89 policy tests for stable match/nonmatch, changed names and invalid inputs; wired them into ASan/UBSan, source-contract checks and XY-C1 path filtering.
- Also compacted the active roadmap audit note after AI documentation run #48182993352 failed because the file exceeded its 131072-byte hard limit by 140 bytes. Exact-head tests for this slice and the docs-size correction are pending; no target L3 or hardware L4 claim.

---

## 2026-12-08 — Remove warning-prone assertion from PoPToP test stub

- Parent main: ee5fc8c673b73aa8870b2a52ab0982466fa41b6e. The scripted fcntl fallback in `pptpd_sigpipe_policy_test.c` used `assert(!"unexpected fcntl command")`, which can trigger GCC's `-Waddress` diagnostic under the runner's `-Wall -Wextra -Werror`.
- Replaced it with an explicit `errno = EINVAL; return -1;` fallback. This retains deterministic fail-closed behavior while avoiding compiler-dependent string-literal truthiness warnings.
- No production behavior changed. Exact-head PoPToP Actions pending.

---

## 2026-12-08 — Fence start-stop-daemon executable matches against execve races

- Parent main: 902feba7e42c95b713c03109bbb29ef57de2a6ec. In start-stop-daemon -x, the first matching /proc/PID/exe read returned success immediately; the later PID start_time recheck cannot detect execve() because exec does not change process start_time. A process that execs another binary could therefore retain a stale positive executable match during predicate evaluation.
- Positive executable-path matches now require a second /proc/PID/exe read with an identical target. A changed target fails closed with EAGAIN; expected ENOENT/ESRCH races remain nonmatches. The existing cmdline fallback remains for an initial nonmatching exe path.
- Added a GNU89 policy regression for stable match/nonmatch, changed targets and invalid inputs; wired it into the BusyBox ASan/UBSan workflow and source checker. XY-C1 path filtering includes the new production policy header.
- Exact-head BusyBox procps, Process inventory and XY-C1 for this production change are pending. No local build or firmware L3 is claimed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Preserve child-exit wakeups when PoPToP self-pipe is full

- Parent main: afc35dde68af56b0cdf92dd4e62f783ba1c325db. The self-pipe write path can return EAGAIN when full. SIGTERM had a sticky flag, but SIGCHLD still relied solely on a queued integer record; if the pipe is full of unrelated events and the only child-exit record is dropped, the manager may not run its waitpid reaper until another signal arrives.
- Added a sticky SIGCHLD flag and event priority helper: SIGTERM first, SIGCHLD second, then the queued ordinary signal. Reading clears only the child flag; queued records remain for subsequent iterations. This coalesces child notifications safely because the reaper should drain all waitable children per SIGCHLD event.
- Added GNU89 tests for child priority, termination priority, and ordinary event preservation, plus source-contract assertions. Exact-head Actions pending.

---

## 2026-12-08 — Ensure Firefly configure regression triggers the actual firmware build

- Parent main: a24e4a1ec06f9a8fc56ce24427d6fb97ebdca3e6. XY-C1 run #48180471650 on 5063ed8 completed SUCCESS but skipped Build/TRX/artifact upload because the latest changed paths were test/checker-only. That meant the Firefly configure contract could pass without ever building the Firefly package.
- Added `scripts/tests/test_firefly_configure_failure.py` to `FIRMWARE_VALIDATION_CHECKERS` and made that exact regression path activate `has_firefly_package_changes()`. The workflow now treats the test as requiring a firmware build and enabling the Firefly package in the temporary XY-C1 config.
- Added a detector unit regression for both decisions. The existing XY workflow path filter already includes this file. Exact-head Actions pending.

---

## 2026-12-08 — Fail PoPToP self-pipe setup closed on fcntl errors

- Parent main: 5063ed890ff202eabe6dc8c517df71121fa06566. `sigpipe_create()` ignored both `F_SETFD(FD_CLOEXEC)` results; a failure to make the write end nonblocking returned without closing either pipe descriptor.
- Added a testable descriptor configuration helper that preserves existing descriptor/status flags, requires FD_CLOEXEC on both endpoints and O_NONBLOCK on the write endpoint, and stops at the first fcntl error. Creation now rejects duplicate initialization; any configuration failure closes both descriptors, resets them to -1, and restores the original errno. `sigpipe_close()` is idempotent for invalidated endpoints.
- Added GNU89/ASan/UBSan cases for read/write descriptor flags, each of F_GETFD/F_SETFD/F_GETFL/F_SETFL failures, and invalid descriptor input. Extended the source-contract checks. Exact-head Actions pending.

---

