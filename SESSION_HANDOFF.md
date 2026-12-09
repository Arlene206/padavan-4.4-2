# 2026-12-09 — Session handoff: MiniUPnP SSDP version validation

# Cross-session execution mandate

Recover the repository once per session, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create every blob, one complete Git tree and **one atomic main commit**, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with GitHub Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, finish a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- Source baseline at this checkpoint: `1372bbc40307e72cbb445d94369fdb3d170126f2`; documentation rotation is committed on top of the live `main`. Refetch live `main` before every further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable; never modify, delete, rename, merge or use as a workspace.
- Historical `work/*` refs and closed PR #1 remain read-only. Development and validation stay on `main`.
- Startup protocol, handoff log and main/backup state were restored once in this workstream. Do not repeat completed startup audits.
- No local checkout or MIPS cross-toolchain is available. Do not claim local C compilation, product firmware build or physical-router validation.
- Root `dev_log.md` had 120 records / 116039 bytes before this checkpoint; this rotation preserves the oldest 100 verbatim in `docs/dev-log/2026/12/part-072.md` and retains the newest 20 records / 17754 bytes. The index records the archive's exact blob SHA and size. `REFACTOR_ROADMAP.md` is 130856 bytes, below the 128 KiB hard limit (131072 bytes) by 216 bytes; avoid expansion or broad rewrites.

## Active task

The current source slice is MiniUPnP SSDP M-SEARCH request validation. In addition to strict MX presence/range policy (positive MX, capped at five seconds), delay-only defaulting (one second), and rejection of incomplete CRLF/header blocks, strict ST parsing now rejects zero-valued service versions. UPnP device/service type versions are one-based; the prior non-negative decimal parser had treated `...:0` as version zero, which could match a positive implemented version.

The latest source baseline also bounds HTTP SID/NT token scans and safely casts network bytes before ctype. The next action is exact-SHA validation of the zero-version regression, then continue independent review for a concrete source defect. XY-C1 and NVRAM workflows were pending on earlier exact heads; inspect their terminal results, but do not wait on pending jobs or claim L3 without Build, TRX verification and artifact upload passing on the same production-bearing SHA.

## Completed engineering and current source coverage

Recent USB modeswitch coverage includes bounded CLI message copies and config string copies; bounded config file/embedded lines; rejection of excess config parameters; a single configuration source per invocation; strict numeric full-token/range validation; overflow-free release-delay arithmetic; USB descriptor-width checks; checked libusb opens; VID/PID matching; device-list ownership cleanup; fail-closed descriptor scans; all-interface alternate-setting preflight; MBIM scan error policy; reset handle cleanup; driver-disconnect handling; and special-mode transfer failure cleanup.

Recent logical commits:
- `bfdce7ee4838373667ce21ce9e5ad3abd60313a9`: abort driver scanning when kernel-driver query/detach reports device disconnect.
- `c2c258c1b4f55ad2285df02ed64182cd0368b3f7`: stop retrying terminal USB reset errors and close/clear the handle exactly once.
- `0e90f37902f02a91771df75df5f1c9e4ea0fd977` and `184c8f6fbeb21d4f933ead06a46637e810a3a36f`: route fatal special-mode failures through shared cleanup and nonzero exit.
- `e9535210da54c0facabb7c5268bd5864a3384d4b`: guard all 20 MobileAction control/interrupt transfers against device disconnect.
- `4b8a1a6e34171f0ed0e49eee8ee2c8e61167725a`: strict CLI/config numeric parsing, widened reset/check fields and overflow-free release-delay decomposition.
- `59287ad1ddffe593239442a124f5ee99da02ab34`: fix numeric checker regex; exact USB #48277021495 and HTTPD #48277021831 PASS.
- `2d5343d37067e7c16bf9e2868b1110e0b9b5014d`: reject config parameter inventory overflow; exact USB #48277662496, HTTPD #48277662565, Process #48277662454 and NVRAM #48277662422 PASS.
- `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56`: reject repeated `-c`, `-f`, `-t` config sources; document their mutual exclusion.
- `91bf3cbe1c778b4289ef90b2712ed43044057e2d`: repair the config-source checker to use actual C source boundaries.
- `866d3d6310559c163a8c65727f9b9d39c436057e`: replace `ParseParamString`'s raw `strcpy` with a capacity-aware helper and add boundary regression coverage.
- `8a71c3bc47b0979734cee777df4cf1adb7561e5a`: normalize config-copy diagnostic newline.
- `4b53c6c9ce312a8276be0f200269653f51209e17`: load and inspect `usb_modeswitch.h` in the checker and require it in CI paths.
- `d57b4b3d46b023f400ef904dc1db9f1a3e8d27e9` / `80f5d5c65ac5ce565b9713fae6196fb721f89aa9`: add and then correct the four `ParseParamString` destination declaration contract in the Python checker.

- `8a1c68c60df6bbe4a5a11c8981246b2e6880faf0`: restore strict/delay-only SSDP MX handling and 1..5-second bounds; add GNU89 policy regression.
- `138fd7db93a3e7816c785fbd0ebf4fc6479a559a`: reject malformed/incomplete SSDP M-SEARCH header blocks and require the terminating CRLF empty line.
- `9891910dcd4c72b8d092c53ac2ca84b6400458cb` and `7f47b60a8e8274a1448a32df9723dd133240b460`: fix the SSDP source checker after helper extraction and validate the two-byte CRLF guard structurally.
- `1385c5ddb7f4ce29c8c2af5a7c65db931bf64d72`: bound MiniUPnP HTTP SID/NT token scans to the parsed header span and cast untrusted bytes to unsigned char before ctype.
- `1372bbc40307e72cbb445d94369fdb3d170126f2`: reject zero-valued SSDP service versions using the positive decimal parser; add a GNU89 regression and production source contract.

All four current `ParseParamString` destinations (`TargetProductList`, `MessageContent`, `MessageContent2`, `MessageContent3`) are `LINE_DIM` arrays. The full-line config reader limits the source string, and the bounded copy helper checks the true destination size. No further string overrun is currently evidenced.

## Exact-SHA validation

For documentation/log-rotation SHA `3092f011f4bcc097407ebc74cba53dc8eb7881ab`:
- AI handoff documentation contract #48291621615: PASS; root log count was 119 and all indexed archive sizes/blob hashes/inventory validated.
- MiniUPnP SSDP M-SEARCH bounds #48291621666: PASS.
- MiniUPnP UDP framing #48291621696, NFQUEUE SSDP framing #48291621633, select descriptor bounds #48291621678, options parser safety #48291621723, and 802.1x event-loop/RADIUS #48291621555: PASS.

For source SHA `1385c5ddb7f4ce29c8c2af5a7c65db931bf64d72`:
- MiniUPnP SSDP header bounds #48291152460, HTTPD authentication/security #48291153080, Process inventory #48291152776 and NVRAM transaction audit #48291152592: PASS.
- NVRAM audit log reported `RAW_USERLAND_BYPASS_COUNT: 0`, `KERNEL_NVRAM_API_REFERENCE_COUNT: 0`, and `KERNEL_NVRAM_WRITER_REFERENCE_COUNT: 0`.
- XY-C1 #48291152581 was in progress in `Build XY-C1`; TRX verification and artifact upload had not started at the last poll. No same-SHA L3 result.

For source SHA `1372bbc40307e72cbb445d94369fdb3d170126f2`:
- AI handoff validation #48292107331, SSDP #48292107177, HTTPD #48292107384, NVRAM #48292107583, Process #48292107273, XY-C1 #48292107181 and 802.1x #48292107420 were in progress at the last poll.
- The AI validation was expected to flag the just-added 120th root log record; the current documentation rotation moves the oldest 100 records to part-072 and leaves 20. Verify AI documentation contract on this rotation commit SHA.
- The new zero-service-version regression must pass GNU89 ASan/UBSan and the production source trigger checker on the exact new source SHA.

A historical production SHA `8a71c3bc47b0979734cee777df4cf1adb7561e5a` has a successful XY-C1 run #48279238703 and artifact #16271479699 (12,980,353 bytes, SHA-256 `2e6f13edacb7a4d96d1277b11757ad1e0ba7cc5044491ead294713ab5988d9b5`). This evidence applies only to that older SHA and must not be attributed to later code.

Known checker-only failures and fixes:
- #48290886148 on `9891910dcd4c72b8d092c53ac2ca84b6400458cb`: GNU89 compile and ASan/UBSan runtime passed; only the source checker retained an obsolete inline-scan assertion. It was corrected in #7f47.
- #48290886436 on `9891910...` and #48291152475 on `1385c5d...` failed because the root log count exceeded the governance window; the batch rotations for part-071 and part-072 address those conditions.
Do not label static/documentation checker failures as C sanitizer failures.

## Verification boundary

- GitHub Actions is the available host-test environment. No local C build, MIPS/uClibc runtime, modem hotplug test or physical-router L4 is claimed.
- L1 source review, L2 host/Actions, L3 product firmware/TRX and L4 physical-device evidence are distinct.
- A source commit is not firmware evidence. L3 requires Build XY-C1, TRX verification and artifact upload all pass on the same production-source SHA.

## Exact first action for the next GPT

Fetch live `main` and confirm the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`. Inspect exact-SHA Actions for this rotation commit and confirm AI handoff documentation PASS. Verify the zero-service-version SSDP regression on source SHA `1372bbc40307e72cbb445d94369fdb3d170126f2`. Then inspect whether XY-C1 #48292107181 has reached Build, TRX verification and artifact upload on that same source SHA; verify NVRAM #48292107583's audit findings. If any job is pending, continue an independent source-backed slice; do not wait. Do not repeat the completed SSDP MX/CRLF/positive-version fix, the completed NVRAM boundary audit, or old USB parser audits.
## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action is accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
