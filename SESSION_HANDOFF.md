<!-- CURRENT_SESSION_STATUS_START -->
## Current session handoff — 2026-12-10 (PPPoE-MWAN partial-start rollback)

### Git state
- Repository: `Arlene206/padavan-4.4-2`.
- Previous source/test baseline: `4e6c2be497b4184278dc0e15b80732f34285dafb`; PPPoE-MWAN partial-start production fix: `6a1227685be0675e34fcb5ab9bd3839c82b8d314`; first checker-order correction: `7315334afe522b1ab4ce19447c60d12128d437b1`; index-space correction: `ef0c939dc487c5b92ea8bfa7def6d01ab17a043b`; VPN route-lease workflow contract refresh: `6f42e58f0553e3c9865bd3e3fe25de6802046334`; whitespace-normalization correction: `THIS COMMIT`. Fetch live main before any new write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (verified unchanged; read-only).
- Historical `work/*` branches are not workspaces. Keep new development on `main`.
- Create complete blobs/tree/one commit per logical slice; update main with `force:false` and exact `expected_sha`. No force push.
- No local MIPS cross-toolchain or physical router is available. Do not claim physical-device L4 validation.

### Verified source work and exact-SHA tests
- OpenVPN client credential publisher production change is on `2ddd771e5baa1835d5dd9b3b085ac972992ea71c`: publication outcome becomes true immediately after successful `renameat()`, before parent-directory sync, and is forwarded through the startup rollback path. GNU89/`-Wall -Wextra -Werror` ASan/UBSan regressions and source contracts passed on checker-only descendant `6124a09fcc00ea69c281e12edc4418fe27f10a3d`, run `48344322188`. Later commits did not alter this production source.
- VPN route-lease journal publication outcome handling is on production source SHA `8e7631fc52ccbbef977da6c6a70d77a984b19c57`; up/down callback publication and route-side-effect ordering is checked by the workflow. VPN lifecycle passed on source/test checkpoint `4e6c2be...`, run `48344492578`.
- This session repaired stale OpenVPN and VPN NVRAM source-contract expectations in `scripts/check_openvpn_client_secret.py` and `scripts/check_vpn_client_nvram_state.py`. These were checker-only changes; no new production C was changed by those repairs. Earlier failures were checker mismatches/Python quoting, not sanitizer failures.
- On exact source/test checkpoint `4e6c2be497b4184278dc0e15b80732f34285dafb`, Actions passed: AI handoff `48344492575`; VPN lifecycle `48344492578`; HTTPD security `48344492690`; MiniUPnP SSDP M-SEARCH `48344492664`; select bounds `48344492498`; NFQUEUE SSDP `48344492744`; network/lease text safety `48344493048`; 802.1x event-loop/RADIUS `48344492892`; options parser `48344492614`; UDP receive framing `48344492954`.
- After the prior handoff refresh, the exact handoff commit SHA `06250eb9b831dcc915af6f268e0774153fd79532` also passed AI handoff validation (`48345519670`) and the remaining triggered host regressions: MiniUPnP NFQUEUE `48345519646`, select bounds `48345519589`, UDP framing `48345519545`, SSDP M-SEARCH `48345519944`, options parser `48345519832`, network/lease `48345519676`, and 802.1x `48345519733`.
- Process lifecycle inventory `48343219229` and NVRAM transaction audit `48343219741` passed on `2ddd771e...`.

- PPPoE-MWAN partial-start rollback production change: `net_ppp.c` invokes the existing cleanup-only mode only after partial PPPD stop succeeds; if process stop fails, macvlan cleanup is skipped. Production source SHA: `6a1227685be0675e34fcb5ab9bd3839c82b8d314`.
- Exact WAN route-status runs `48349625688` (production commit `6a1227685be0675e34fcb5ab9bd3839c82b8d314`) and `48350564877` (first checker correction `7315334afe522b1ab4ce19447c60d12128d437b1`) passed the PPPoE detector, `mwan_lifecycle.sh`, and preceding GNU89/ASan/UBSan steps, then failed in two defects in the new partial-start source-contract checker (wrong branch order; then mixed index spaces). Both were checker-only defects and are corrected by `ef0c939dc487c5b92ea8bfa7def6d01ab17a043b1`.
- Exact WAN run `48351289657` on `ef0c939...` passed the PPPoE-MWAN contract and preceding host tests, then exposed a stale embedded VPN source contract (`*_publish_record` vs current `*_publish_record_ex`). Updated in `6f42e58f0553e3c9865bd3e3fe25de6802046334`.
- Exact WAN run `48352276001` on `6f42e58...` passed PPPoE-MWAN and preceding WAN regressions, then exposed that its newly refreshed `_ex` call tokens had not been whitespace-normalized although the callback source had been compacted before matching. Corrected both tokens in `THIS COMMIT`; exact-head rerun pending.
- XY-C1 run `48351289341` completed job SUCCESS but skipped Build XY-C1/TRX/artifact because the checker-only commit had no firmware-input delta. It does not establish L3 for PPPoE source SHA `6a1227685be0675e34fcb5ab9bd3839c82b8d314`. L3 and L4 remain NOT VERIFIED.
### Firmware validation boundary
- XY-C1 firmware validation run `48343219584` completed **SUCCESS** on production-source SHA `2ddd771e5baa1835d5dd9b3b085ac972992ea71c`.
- Exact job `148443171664`: `Build XY-C1` PASS; `Verify TRX output` PASS; artifact upload PASS. Artifact `XY-C1-firmware-2ddd771e5baa1835d5dd9b3b085ac972992ea71c`, ID `16306400470`, size 12,984,609 bytes, expires `2026-12-16T16:10:40Z`.
- This closes L3 for that production-source SHA. Do not overstate this as L3 evidence for unrelated later production changes; later main commits in this chain were checkers, logs ### First task for the next session
1. Fetch live `main` and inspect exact-head WAN route Actions after correcting both compacted PPP callback tokens to `vpn_client_route_lease_publish_record_ex(&route_lease,&route_lease_published)`. Run `48352276001` on parent `6f42e58f0553e3c9865bd3e3fe25de6802046334` passed PPPoE-MWAN and preceding WAN route tests, then failed only because the new token contained whitespace that was stripped from the inspected function.
2. L3 is still open for PPPoE production SHA `6a1227685be0675e34fcb5ab9bd3839c82b8d314`: XY-C1 run `48352275938` on test-only commit `6f42e58...` may again be host-only. Confirm whether Build XY-C1/TRX/artifact ran. Need an exact SHA with the changed production input in the relevant commit diff and all three steps PASS before claiming L3. L4 still requires physical router.
3. Frozen backup stays `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched. The name-only cleanup candidate in `mwan_cleanup_interfaces()` was traced across complete `trunk/user`: only `mwan.sh` creates reserved `macvlan1..255` names in current in-tree userland.
4. Production fix remains `6a1227685be0675e34fcb5ab9bd3839c82b8d314`: after partial PPPD stop succeeds, cleanup-only mode runs; on stop failure interfaces stay for a surviving daemon. Do not repeat the slice. After exact-head validation, continue with a distinct, source-backed WAN/network lifecycle issue.

### Mandatory handoff checkpoint
Re-fetch live main, exact-SHA Actions, frozen backup immutability, and root log count/size before ending. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit.

# Historical handoff archive — MiniUPnP lease/output safety (superseded by the current status above)\n\nThe material below is retained as historical project context. Its repository SHAs, active-task description, and next-session instructions refer to an earlier checkpoint; use the current status section at the top of this file for live state and next actions.\n\n# 2026-12-09 — Session handoff: MiniUPnP lease/output safety

# Cross-session execution mandate

Recover the repository once per session, then continue the same authorized engineering task across conversations. Work on `main` only. For each logical change, create every blob, one complete Git tree and **one atomic main commit**, then update `main` using `force:false` and `expected_sha` equal to the fetched parent. Validate the exact commit SHA with GitHub Actions. Do not wait on pending workflows when independent work is available. Before context exhaustion, finish a safe source slice and leave an accurate first action here. Do not ask the user what to do next.

## Current repository state

- Latest verified main at handoff preparation: `5eeb7c9620662255fd6dbda586c9d4eacf43cf30`. Re-fetch live `main` before every write; concurrent session work can advance it.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable; never modify, delete, rename, merge or use as a workspace. Historical `work/*` refs and closed PR #1 remain read-only.
- Startup protocol, handoff log and main/backup state were restored once in this session. Do not repeat completed startup audits.
- Work and commits stay on `main`. Build changes as one complete Git tree and one commit; update with `force:false` and `expected_sha` equal to the exact fetched parent. Never force-push.
- No local checkout or MIPS cross-toolchain is available. Do not claim a local C build, product firmware build, or physical-router validation.
- Root `dev_log.md` contains 60 records at this checkpoint. Keep the log below its governance rotation threshold and preserve archive/index integrity. `REFACTOR_ROADMAP.md` is near its 128 KiB hard limit; avoid expansion or broad rewrites.

## Active task

The current source slice is MiniUPnP indexed mapping protocol-output safety. The previous getter unconditionally copied the eight-byte `UDPLITE\0` string to caller buffers, while Tomato consumers supplied four-byte arrays; this corrupted adjacent stack data. The capacity-aware API now accepts `protocol_size`, returns a distinct buffer error, and all discovered in-tree consumers (Tomato save/delete, SOAP generic-entry, and the mapping-count helper) pass their real capacity. Tomato parser widths now preserve the complete UDP-Lite token. Mapping-count lookup errors propagate instead of being silently interpreted as end-of-list, and SOAP returns ActionFailed rather than publishing a partial count.

The GNU89 `-Wall -Wextra -Werror` ASan/UBSan regression and production-source contract both PASS on exact main SHA `5eeb7c9620662255fd6dbda586c9d4eacf43cf30` (MiniUPnP workflow run `48303694881`). All other observed host regression workflows on that same SHA also reached PASS, including HTTPD, SSDP M-SEARCH, UDP framing, NFQUEUE SSDP, select bounds, options parsing, 802.1x, and AI handoff contract. Earlier exact-SHA checker failures were source-contract-only (stale `%3s` expectation and then an undefined checker variable); they were corrected and the final run passed. Do not misreport those historical failures as sanitizer failures.

The C89 declaration fix in `reload_from_lease_file()` is on production SHA `c5e0ead94f0bc9a0ef002e579c063fb90d3e9fb4`, the parent of the latest documentation/checker-only SHA. XY-C1 workflow run `48303670690` is still in `Build XY-C1`; TRX verification and artifact upload have not yet completed. NVRAM audit run `48303670730` was still in its final raw-userland/kernel-API audit step. These remain pending; no L3 firmware/TRX or L4 router result is claimed.

## Completed engineering and current source coverage

- MiniUPnP indexed protocol lookup now uses an explicit destination capacity; UDP-Lite is represented without stack overwrite. Regression covers TCP, UDP, UDP-Lite, undersized output and NULL output.
- All known callers were migrated: SOAP generic-entry, Tomato save, Tomato delete, and `upnp_get_portmapping_number_of_entries()`. Tomato persistence parser widths accept seven-character protocol names.
- Mapping-count lookup now propagates clock/buffer failures; SOAP fails closed instead of reporting an incomplete count.
- Bounded lease replay has its C89 local declarations restored. The reader rejects NUL/overlong physical lines and strictly parses protocol, ports and timestamp before replay.
- The exact-SHA MiniUPnP sanitizer/source-contract workflow passed on `5eeb7c9620662255fd6dbda586c9d4eacf43cf30`; the AI handoff contract also passed on that SHA (`48303694680`).
- Product firmware validation is a separate gate. The in-progress XY-C1 job must complete Build, TRX verification and artifact upload on the production-bearing SHA before L3 can be reported.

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

1. Fetch live `main`; do not assume it is still `5eeb7c9620662255fd6dbda586c9d4eacf43cf30`. Keep the frozen backup read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check Actions for the newly fetched exact SHA. The last fully verified MiniUPnP text-policy result is run `48303694881` on `5eeb7c9620662255fd6dbda586c9d4eacf43cf30` (GNU89 ASan/UBSan compile, runtime and source-contract checker all PASS). The AI handoff contract run `48303694680` also PASS on that SHA.
3. Inspect XY-C1 run `48303670690` on production SHA `c5e0ead94f0bc9a0ef002e579c063fb90d3e9fb4`; the last observed active step was `Build XY-C1`. Continue checking until Build, TRX verification and artifact upload all finish. Inspect NVRAM run `48303670730` for its final audit result. Do not claim L3 before the three firmware steps pass on the same production-source SHA.
4. Continue the next independent source-backed defect. Do not repeat the indexed protocol-buffer fix, its four caller migrations, mapping-count error propagation, or the bounded lease replay declaration repair. If a workflow is pending, continue other independent work.

## Mandatory handoff checkpoint

Every session must inspect live main, exact-SHA workflow results, frozen backup immutability, root log count/size and whether this first action is accurate. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave this file untouched and do not create a no-op commit.
