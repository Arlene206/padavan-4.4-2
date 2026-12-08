## 2026-12-08 — Revalidate Transmission PID generations after complete procfs scan

- Transmission's inventory accumulated PID:start_time candidates during the /proc walk and immediately exposed the list. A later daemon's executable lookup could recycle an earlier PID after its identity had been accepted.
- The scanner now keeps initial matches private, revalidates each saved PID/start_time after complete enumeration, drops only vanished proc directories, and returns UNKNOWN with an empty public PID list if an extant candidate changed or became unreadable. It confirms the installed daemon executable inode again before publishing the verified snapshot.
- Added a deterministic race: inspection of PID 124's executable changes PID 123's start_time; the completed scan must return UNKNOWN, verify the trigger/replacement fixture, and publish no partial PID list. The Python source contract pins the ordering and the focused workflow already includes source, test and checker in both push and pull_request filters.
- Also restored the canonical handoff headings and cross-session mandate after exact AI docs run #48014349133 failed on the missing "# Cross-session execution mandate". Aria2 identity regression #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7; Process inventory/umbrella and XY-C1 were still in progress at last poll. This Transmission source slice's exact-head checks are pending. No local shell or firmware build claimed.

---

## 2026-12-08 — Revalidate Aria2 process generations after complete procfs inventory

- Aria2's per-PID matcher already checked start_time and executable identity around the executable lookup, but `aria_process_state_once()` published early matching PID:start_time pairs as it continued walking later `/proc` entries. A previously accepted PID could be reused while a later candidate was examined.
- Keep first-pass matches in a private candidate list, then re-run the exact PID/start_time/executable matcher for every candidate after enumeration. A vanished proc directory is dropped; an extant replaced, unreadable or executable-changed identity returns UNKNOWN. The public PID snapshot stays empty until the full pass and a final installed-binary inode/path check succeed.
- Added a deterministic fixture that recycles PID 123 while PID 124 is inspected and requires status 2 with no partially published list. Extended the Python source contract and roadmap. Exact-head Aria2 Actions pending; no local shell run or firmware build is claimed.
- Parent main: `2dc0442cf207e0f1e3216e77601cc53c8f9bb914`; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Fix DNS Forwarder escaped grep contract and restore mandatory handoff checkpoint

- Exact-head DNS Forwarder run #48013365788 on `b64619004bf94733eb06f1365b367bae5461c9ba` failed before shell tests because the checker expected unescaped quotes, while the actual generated awk print statement correctly contains shell-protecting backslashes around the grep pattern. The checker now asserts the exact escaped print form.
- AI handoff run #48013365786 failed because a concurrent handoff rewrite omitted the required mandatory checkpoint section and literal. Restored the explicit end-of-session accuracy/no-op gate and updated the verification boundary: Process inventory #48013365982 PASS; DNS and AI exact-head reruns pending; XY-C1 #48013365768 was still running at last poll.
- No firmware source changes in this correction. Parent: `b64619004bf94733eb06f1365b367bae5461c9ba`.

---

## 2026-12-08 — Fix DNS Forwarder late-PID fixture shell quoting

- Exact-head DNS Forwarder run #48012869203 passed the source contract and all four compiled policy/constructor/event-loop steps, then failed when the lifecycle test started: /bin/sh reported "NF: parameter not set". The generated test entry point embedded an awk $NF expression inside an awk program already single-quoted for the outer shell, so the inner quote terminated the shell string and triggered nounset expansion.
- Replaced that generated check with a grep -F " 2000" marker that contains no nested single quote, and pinned the safe expression in the Python source contract. Product scanner logic is unchanged.
- Parent main: 2907b3800bcd52cce65ad26877c7524038db47bf. Exact-head DNS Forwarder launch-path and AI handoff reruns are required; no local shell execution or firmware L3/L4 result is claimed.

---

## 2026-12-08 — Revalidate DDNSTO pidof identities after complete candidate scan

- DDNSTO validated each pidof candidate's start_time, owner UID and executable inode as it iterated the result, then published the accumulated snapshot. An early daemon PID could be recycled while a later PID was being validated, leaving a stale generation in the published signal target list.
- Added a second complete pass over captured PID/start_time pairs. It rechecks the original generation, owner UID before and after executable inode inspection, and the installed daemon inode before atomically publishing the final snapshot. A changed or unreadable extant candidate returns UNKNOWN; vanished candidates are dropped.
- Added a deterministic fixture with two pidof candidates: inspecting PID 12346 recycles already-validated PID 12345, and the completed inventory must return UNKNOWN with empty PID and signal snapshots. The DDNSTO source contract and roadmap now enforce this behavior. Exact-head DDNSTO/Process/XY-C1 Actions pending; no local test/build claimed.
- Parent main: `79964efaab583f04ce890644380fff6b5fe1e647`.

---

## 2026-12-08 — Keep shell comment compatible with C-style function extractor

- DNS Forwarder launch-path Actions #48012529551 reached the Python source-contract stage and failed because the checker’s brace scanner treated the apostrophe in a shell comment as the start of a character literal, then reported the function as unterminated.
- Reworded that comment without an apostrophe; scanner behavior and test logic are unchanged. Exact-head DNS Forwarder regression reruns on this comment-only source correction.
- Parent main: `46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1`.

---

## 2026-12-08 — Revalidate DNS Forwarder executable identities after full procfs scan

- DNS Forwarder's exact-executable `/proc` scanner validated each matching PID/start_time during enumeration, accumulated those tokens, and returned them without revisiting earlier candidates after later directories were inspected. An early daemon PID could be reused or exec/owner-changed during the remainder of the walk.
- Added a second pass over every captured PID:start_time using the existing UID/executable inode/start_time identity gate. An extant changed or unreadable identity invalidates the entire snapshot; vanished entries are dropped. The exported token list remains empty until all candidates and the installed binary inode are rechecked.
- Added a deterministic regression that recycles PID 123 while later PID 456 is inspected, requiring UNKNOWN and an empty published token list. Extended the launch-path static checker and roadmap. Exact-head lifecycle/Process/XY-C1 Actions pending; no local shell or firmware build is claimed.
- Parent main: `77dd675f4b3f38d1f23882ff9dfb1a721b722f35`.

---

## 2026-12-08 — Align AliDDNS identity contract with pinned-generation result

- Exact AliDDNS run #48011203200 on `2b184b65bf2a2d3396c979913b5317e4458aa7d2` passed shell syntax and every host regression, including the new full-procfs-scan PID-generation race. Its final Python source contract failed because it still required the old one-line `return 0` case arm.
- Updated the contract to require the exact keeper argv suffix plus the new captured `ALIDDNS_KEEPER_MATCHED_START_TIME` result. Production matcher and tests are unchanged; exact-head AliDDNS workflow reruns on this checker-only commit.
- Parent main: `2b184b65bf2a2d3396c979913b5317e4458aa7d2`.

---

## 2026-12-08 — Isolate AliDDNS full-scan race fixture from prior UID race

- The new later-PID generation-reuse regression shares the existing mocked `stat` function with a foreign-owner PID fixture. Reset that fixture's UID mode to its stable foreign value before starting the full inventory; otherwise the previous owner-change test could make PID 110 UNKNOWN and abort the scan before the intended post-enumeration assertion.
- Test-only isolation; production source and the pinned PID/start_time algorithm are unchanged. Exact AliDDNS lifecycle Actions on this test commit must prove the trigger occurs and the stale first PID is rejected.
- Parent main: `133e316735504dbfb540200dabb8828ad18ebb44`.

---

## 2026-12-08 — Revalidate AliDDNS keeper identities after full procfs scan

- AliDDNS discovered and fully validated each matching `scriptfilepath keep` process while iterating the procfs cmdline glob, but published the PID list immediately after the loop. An early keeper PID could be recycled while later PIDs were inspected; a replacement carrying the same exact argv could then be mistaken for the original process and signalled during stop.
- Successful matcher results now expose the validated start_time. Inventory construction stores PID:generation pairs, then re-runs the exact UID/argv matcher for every candidate while requiring the original start_time. A vanished candidate is dropped; a still-present changed or unreadable process invalidates the complete snapshot and clears the published PID list.
- Added a deterministic regression that changes the first keeper PID generation during inspection of the next PID and requires inventory failure with no published keeper PIDs. Extended the static source contract and roadmap. Exact-head AliDDNS Actions and XY-C1 are pending; no local test/build is claimed.
- Parent main: `88f6afd0787c78ce9ff26c061fc8d3833c245fb3`.

---

## 2026-12-08 — Revalidate AdGuardHome identities after full procfs inventory

- AdGuardHome's scanner fully validated each matching PID's start_time, executable and exact argv while walking `/proc`, but returned the accumulated PID list without revisiting earlier matches after later entries were scanned. An early daemon PID could be reused or exec/argv/owner-changed before the completed inventory was published.
- Added a final pass over every matched PID/start_time. It brackets the repeated executable/argv/start_time validation with owner UID checks; vanished PIDs are removed, while an extant changed or unreadable identity returns UNKNOWN. Public PID/identity lists are cleared until the full pass succeeds.
- Added a deterministic regression that changes the first PID generation when the later daemon directory is inspected, requiring `adg_process_state` to return UNKNOWN and publish no PID set. Extended the AdGuardHome source contract and roadmap. Exact-head process-identity/config-security and firmware Actions pending; no local shell run claimed.
- Parent main: `55d6e76f88ba18c9888f1b831852658f1130bd19`.

---

## 2026-12-08 — Update PID-reuse signal-gate read accounting

- Exact AliyunDrive lifecycle #48009793211 on `7658fb943a618e63d72d58b6ed3f368acd5d4901` passed the new full-scan PID-generation and multi-process UID race regressions, but reached an existing signal-gate regression whose fixture still expected six `/proc/PID/stat` reads.
- The new procfs-only final pass adds two bounded generation observations before the existing pidof-snapshot reconciliation, so the fixture must observe eight reads. The assertion still requires zero targeted or unexpected signals when the PID generation changes.
- Test-only correction; no production source changed. The exact-head lifecycle suite is rerun by this commit. QEMU binary CLI passed on the preceding exact source; AI handoff and Process inventory passed on `7658fb9`.

---

## 2026-12-08 — Correct completed procfs snapshot read count

- The first test-only correction changed the baseline false-negative procfs fixture from three to four `stat` reads, but the new final snapshot deliberately reads starttime both before and after its UID/executable bracket. The completed stable-candidate path therefore performs five total reads.
- Corrected the fixture's expected count to five. The separate late-generation race still changes at the first post-enumeration read (four) and remains independently asserted as UNKNOWN.
- Exact AliyunDrive workflow #48009576969 on `07d328bffada3e933ff048af8d9c142b893f2ab0` failed only at that baseline read-count assertion; syntax and QEMU CLI checks passed. This commit reruns the exact-host lifecycle gate. No product source changed.

---

## 2026-12-08 — Align procfs fallback fixture with final inventory pass

- The first exact-head AliyunDrive lifecycle run for `c35b308288592d75de2711989f9cd02e706c9e6b` passed shell syntax and bundled MIPSel QEMU CLI compatibility, then failed the baseline false-negative procfs fixture. The implementation now deliberately adds one final `/proc/PID/stat` generation read after full enumeration; the older fixture still expected the pre-change three-read count.
- Corrected that assertion to four while retaining the exact PID/starttime, kernel-thread/zombie exclusion and directory-scan coverage. The dedicated late-generation and multi-process UID tests remain in place.
- This is a test expectation correction only; no product source changed. The exact-head AliyunDrive lifecycle workflow is rerun by this commit. Parent: `c35b308288592d75de2711989f9cd02e706c9e6b`.

---

## 2026-12-08 — Revalidate procfs-only daemon identities after full inventory scan

- AliyunDrive WebDAV's procfs fallback validated each matching PID while walking `/proc`, then returned the accumulated PID set without rechecking early candidates after later entries had been scanned. A candidate could be recycled, exec'd or change UID after its per-PID checks but before the overall snapshot was returned; unlike the separate pidof-derived subset, procfs-only candidates had no completed-scan revalidation.
- Added a post-enumeration pass over every procfs-derived identity. It confirms the saved starttime, current non-zombie/non-kernel state, expected UID, executable device/inode, and repeats UID/executable/starttime observations before publishing the final list. A vanished PID is removed; an extant ambiguous or changed identity returns UNKNOWN.
- Added deterministic regressions for starttime drift after the per-PID scan and for a primary PID changing owner after a second same-binary process has been enumerated. Updated the AliyunDrive static source contract and roadmap. No local checkout was available, so no local shell/QEMU test is claimed; exact-head Actions are required.
- Parent main: `2f84a518417e6fd9f6e93f88c34e783c13670330`. This source/test/checker slice is committed atomically; AliyunDrive lifecycle/QEMU, AI docs and XY-C1 Build/TRX/artifact checks must be verified on the resulting exact main SHA. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Verify ZeroTier planet snapshot bytes before publication

- Parent main: `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`. `zerotier_import_planet_file()` captured an MD5 digest for the uploaded file and checked that the source pathname still matched after `cp`, but did not hash the private `planet.new` file. A same-inode writer could transiently change the source during the copy and restore the original bytes before the post-copy source check; the private copy could then contain torn bytes while the original source digest appeared unchanged.
- Added a digest check of the private stage against the initial source digest immediately after `cp` and before Base64 encoding or publication. A missing/unreadable stage or any byte mismatch aborts through the existing rollback/cleanup path.
- Added a caller regression that deterministically substitutes a same-length torn stage while restoring the source inode and bytes before the source post-copy check. It requires the import to fail, preserve the original upload, last-good planet file and NVRAM value, and remove the private stage. Extended the lifecycle source checker to pin both the digest comparison and its ordering before encoding.
- Exact-head ZeroTier lifecycle #48007624639 PASS (shell syntax, caller regression and source contracts). XY-C1 #48007624663 is still pending Build/TRX/artifact. AI handoff #48007624870 exposed a roadmap 128 KiB overflow (131,215 bytes); this checkpoint compresses verbose dashboard rows and restores byte headroom. No local firmware build or physical-router L4 claim.

---

## 2026-12-08 — Preserve USB config newline semantics after NUL-safe read

- Parent main: `92df6125324f769f090ece66007bd7eed8329c1a`. Its exact-head USB regression #48006772207 failed at the new NUL-line alignment assertion. The byte-counted reader had correctly rejected and consumed the embedded-NUL physical line, but it also stripped every ordinary LF; the existing `ReadParseParam()` consumer and the regression expect short lines to retain the newline as `fgets()` did.
- Updated the byte-counted reader to preserve LF/CRLF bytes whenever they fit, and to preserve the legacy full-buffer probe behavior for a terminal CRLF when the payload already fills the destination. It still counts every byte explicitly, rejects embedded NUL, drains the whole physical line after an error, and returns overlong before NUL when both limits are violated. The previously added binary regression now verifies that the next valid setting is returned with its expected newline.
- The prior source SHA #48006772207 USB job failed only at `embedded NUL config line remainder was not consumed`; this was caused by the newline representation mismatch, not failure to drain input. The new correction must be re-run on its own exact SHA. On parent SHA `92df6125324f769f090ece66007bd7eed8329c1a`, AI docs #48006772331 and 802.1x #48006772095 PASS; MiniUPnP UDP #48006772092, NFQUEUE #48006772001 and select #48006772023 PASS. XY-C1 #48006772332, NVRAM #48006772020, process #48006772067 and HTTPD #48006772032 were still in progress at last poll.
- No local checkout/compiler; no local test claim. L3 requires exact-head XY-C1 Build/TRX/artifact; L4 NOT VERIFIED.

---

## 2026-12-08 — Reject embedded NUL bytes in USB modeswitch config lines

- Parent main: `78cff2158687c3a4a9984e2f464f878da466affd`. Review of the complete-line reader from `78cff2158687c3a4a9984e2f464f878da466affd` found a parser-boundary defect: `fgets()` may read embedded NUL bytes, but `strlen(destination)` stops at the first NUL. A line such as `k=v\\0x=y\\n` could be accepted as the shorter `k=v` setting while suffix bytes were exposed as another setting; an oversized line with an early NUL could also bypass the length check.
- Replaced `fgets()+strlen()` with an explicit byte-counted `fgetc()` loop. It consumes the complete physical line, preserves CR bytes except the CR in CRLF, enforces the 1023-byte payload bound without truncation, rejects embedded NUL with a distinct status, and clears the destination on rejection.
- The production wrapper now reports embedded NUL explicitly and aborts before parsing a partial value. Added a binary tmpfile regression with an embedded NUL followed by suffix text and a second valid setting; it asserts rejection/clearing and confirms the next line remains aligned. The source checker pins byte-counted NUL detection, wrapper handling and regression markers.
- On parent SHA `78cff2158687c3a4a9984e2f464f878da466affd`: USB bounds #48006230410 PASS, AI docs #48006230415 PASS, workflow size guard #48006230449 PASS and 802.1x #48006230441 PASS. XY-C1 #48006230424, NVRAM #48006230418 and process #48006230489/#48006230472 were still in progress at last poll. The new production SHA requires its own exact-head USB and XY-C1 Build/TRX/artifact runs.
- No local checkout/compiler was available; no local C test or firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Reject truncated USB modeswitch config-file lines

- Parent main: `199a37fb2bfac9b63972b5b514e6cd09e45544ca`. The config-file/stdin branch of `ReadParseParam()` used `fgets(Str, LINE_DIM-1, file)` twice. A line longer than the fixed buffer was silently split: the first fragment could be parsed as a complete setting and the remainder could be mistaken for a separate key. This path is distinct from the `-f` embedded-token overrun fixed in `94ba719fc6838da5e0f0c58ae967b636f537eae6`.
- Added a bounded complete-line reader for file/stdin input. It accepts at most 1023 payload bytes (with or without a final newline), consumes the remainder of an overlong physical line and reports an explicit failure before any partial config value is parsed. I/O errors also fail closed.
- Added GNU89 host regressions for maximum-length lines with and without newline, overlong lines, and EOF. Extended the source checker and added `trunk/user/usb-modeswitch/**` to the XY-C1 firmware workflow path filter so changes in this firmware package trigger cross-build validation.
- No local checkout/compiler is available; exact-head host regression and XY-C1 Build/TRX/artifact results are pending at commit creation. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Cover 6rd mapping-length and /3 prefix boundaries

- Parent main: `94ba719fc6838da5e0f0c58ae967b636f537eae6`; this is a host-regression/checker-only hardening slice. The 6rd parser uses `wan6_sixrd_prefix_mapping_is_valid()` to require the IPv4 suffix bits to fit after the delegated IPv6 prefix, but the existing address-policy test did not exercise that arithmetic or the exact 2000::/3 boundary.
- Added GNU89 cases for maximum and adjacent-invalid mapping lengths (IPv4 mask /0 with IPv6 /96 vs /97; /24 with /120 vs /121; /31 with /128), invalid mask/prefix bounds, and the first/last accepted global-unicast /3 prefixes plus immediate outside neighbors. The source checker now pins the mapping formula and requires all boundary cases.
- No product C source/header changed. The previous current production prefix policy remains in `08f2d49f7b953457385ef7ef835126270e415097`; exact-head 08f2 6rd, DHCP callback, WAN route, NVRAM, process, MiniUPnP, HTTPD, 802.1x and AI-doc Actions passed. XY-C1 #48004769967 was still IN_PROGRESS at Build XY-C1 when last checked; TRX/artifact pending. A later concurrent `main` commit `94ba719fc6838da5e0f0c58ae967b636f537eae6` adds the separate USB modeswitch embedded-line bounds fix; its focused USB regression #48005555645 PASS, NVRAM audit #48005555613 IN_PROGRESS, and no exact-head XY-C1 run had appeared in the initial inventory. Do not claim L3 for either source slice until the matching firmware checks complete.
- No local checkout/compiler was available. L4 (physical-router) remains NOT VERIFIED.

---

## 2026-12-08 — Bound USB modeswitch embedded configuration lines

- Parent main: `08f2d49f7b953457385ef7ef835126270e415097`. `ReadParseParam()` copied every `-f` embedded configuration token into the fixed `Str[LINE_DIM]` buffer with `strncpy(..., LINE_DIM-1)` and did not guarantee a trailing NUL when a token was at least 1023 bytes. The following `strlen()`, `strchr()` and configuration copies could then read beyond the buffer.
- Added a capacity-aware config-line helper and routed both the initial `##` marker and every following embedded line through it. Lines up to 1023 bytes are copied with their terminator; longer lines fail closed before parsing rather than being truncated or read unterminated.
- Extended the GNU89 boundary regression for 1023/1024-byte lines, smaller destinations, invalid pointers and guard/destination preservation. The production checker now requires both parser call sites to use the helper and pins the fail-closed branch. The existing focused workflow covers all changed source, helper, test and checker paths.
- No local checkout/compiler is available; no local test result is claimed. Exact-head USB regression and XY-C1 firmware Build/TRX/artifact checks are pending at commit creation. MIPS/uClibc runtime and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Restrict 6rd prefixes to global-unicast space

- Parent main: `3038c4565ab0d047e68f5803d34f355a0e965f0c`. The shared IPv6 endpoint predicate intentionally permits ULA and link-local addresses for directly connected peers, but a 6rd domain uses the service provider's normally allocated IPv6 prefix. RFC 5969 Section 11 describes 6rd as using the provider address space normally delegated by an RIR; accepting `fdxx::/8` or `fe80::/10` as a provider prefix would accept a non-provider scope through the generic unicast predicate.
- Added `wan6_sixrd_prefix_is_global_unicast()` requiring the 2000::/3 global-unicast allocation before the existing generic endpoint checks. Prefix normalization still clears RFC 5969 reserved host bits first. The generic WAN endpoint policy remains unchanged so link-local and ULA next hops continue to work where appropriate.
- Extended the GNU89 6rd prefix regression to reject ULA, link-local and the well-known NAT64 translation prefix, while retaining the RFC 5969 `2001:db8::/32` example as a syntactically valid global-prefix fixture. Updated the 6rd checker to pin the range predicate and each negative test. The existing path-filtered workflow already includes the helper, test and checker.
- 6rd regression #48004173302 PASS on exact SHA `3038c4565ab0d047e68f5803d34f355a0e965f0c`; HTTPD #48004173428, NFQUEUE #48004173458, AI docs #48004173495, select #48004173224, 802.1x #48004173271 and UDP #48004173277 also PASS on that exact SHA. Production source SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` has XY-C1 #48003961198 still IN_PROGRESS at Build XY-C1; TRX and artifact pending. This new product helper change requires a fresh exact-head 6rd and XY-C1 run. No local checkout/compiler; no local test claim. L4 NOT VERIFIED.

---

## 2026-12-08 — Fix 6rd checker to inspect the prefix-policy header

- Parent main: `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`. The exact-head run #48003812098 for the preceding implementation completed its three compiled C regressions and SIT rollback checker successfully, then failed in `scripts/check_wan6_sixrd_relay.py`: a new assertion looked for `wan6_sixrd_prefix_normalize_usable()` in the `POLICY` variable, which intentionally reads only `wan6_sixrd_option_policy.h` (the relay-list parser). The normalizer lives in `wan6_sixrd_prefix_policy.h`.
- Added a distinct `PREFIX_POLICY` source and bound the normalizer assertion to that header. The corrected production source SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` restores the DHCP selector call and relay assignment; its own exact-head 6rd, WAN route, DHCPv6 and XY-C1 workflows were still running at this checkpoint.
- No product C file changed in this checker correction. No local checkout/compiler was available. Do not mark the slice green until #48003961125 (6rd regression) and downstream current-head Actions complete; XY-C1 must pass Build/TRX/artifact on the exact 6cf production source. L4 remains NOT VERIFIED.

---

## 2026-12-08 — Correct 6rd source integration after diff review

- Parent main: `169fdd2ce028fb59de3901e8e3f35b8eb21a8591`. Review of the previous commit's full diff caught two mechanical integration mistakes before treating its Actions as validation: the DHCP selector call's function-name prefix had been dropped after the new early-return check, and the direct SIT 6rd branch had lost the assignment from the validated relay snapshot to its local route/gateway string.
- Restored the full checked `wan6_read_nvram_match_status()` call and the `sit_relay = sit_relay_text` assignment. The source-contract checker now asserts that the direct 6rd branch retains both the validated relay variable and endpoint, and its PASS message is emitted only after all assertions.
- No change to the intended security rule: normalize the DHCP-provided 6rd prefix, reject non-unicast classes, and do so before publishing the address/size/relay tuple. The parent SHA's exact-head Actions were still in progress at the last poll; this correction needs its own exact-head WAN 6rd, DHCPv6, WAN route and XY-C1 Actions. No local C compiler was available, so do not claim a local compile.
- Earlier exact production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` passed Build/TRX/artifact in XY-C1 #48001210519. This follow-up source SHA still needs its own L3 result; L4 remains NOT VERIFIED.

---

## 2026-12-08 — Reject unusable DHCP 6rd prefixes before NVRAM publication

- Parent main: `e2752e04ba892c5d2cfb167a5735f14cf22237cb`. `store_ip6rd_from_dhcp_status()` validated IPv6 syntax, mapping lengths and host-bit normalization, but omitted the usable-unicast check that `start_sit_tunnel()` later required. It still published the parsed address/size/relay tuple to NVRAM. A multicast, IPv4-embedded, loopback or unspecified prefix could therefore replace a usable saved tuple and make the next WAN restart fail.
- Added `wan6_sixrd_prefix_normalize_usable()` to combine RFC 5969 host-bit clearing with the shared IPv6 unicast policy. The DHCP callback rejects unusable prefixes before `wan6_publish_6rd_snapshot()`; WAN preflight and direct 6rd tunnel startup use the same helper so the policy cannot drift.
- Extended the GNU89 IPv6 address regression for multicast, IPv4-mapped and unspecified prefixes. The 6rd source-contract checker now enforces both the combined helper and validation-before-publication ordering. The existing `wan6-sixrd-relay-stability.yml` workflow covers the C regression and integration checker.
- No local checkout/compiler was available; host C/ASan/UBSan and exact-SHA firmware Actions must validate this commit. Previous production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` passed XY-C1 Build, TRX verification and artifact upload in #48001210519; this new production-source SHA needs its own L3 run. On checker/docs SHA `e2752e04ba892c5d2cfb167a5735f14cf22237cb`, WAN route #48001521668, AI handoff #48001521723 and HTTPD #48001521604 passed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Align IPTV endpoint checker with shared IPv4 policy

- Base main: `bc1e2faee7721a550d7ab464ae641b3853f52226`; production/source fix remains `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`.
- Exact-head WAN route #48001210501 passed all compiled regression steps, including static IPTV startup policy, then failed only in `scripts/check_wan_manual_gateway.py:62`. The source contract incorrectly searched for `inet_pton()` inside `wan_viptv_static_policy.h`; the production helper intentionally delegates to `wan_ipv4_literal_is_usable_unicast()` in `wan_ipv4_endpoint_policy.h`, where strict `inet_pton()` parsing and usable-unicast classification live.
- Updated the contract to require the shared endpoint-policy include and delegation for both address and gateway. It retains strict endpoint parsing assertions in the shared header and all existing positive/negative runtime cases. No C source or runtime validation policy changed.
- Exact WAN DHCP #48001210502 PASS on the same source SHA. XY-C1 #48001210519 was still IN_PROGRESS after host checks began; Build/TRX/artifact remained pending, so L3 NOT VERIFIED. No physical-router test; L4 NOT VERIFIED.
- No local checkout/compiler was available. This checker correction and refreshed handoff require exact-head Actions.

---

## 2026-12-08 — Restore required handoff checkpoint contract

- Base main: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`. This is a documentation-only validation correction; no firmware source changed.
- Exact-head AI handoff documentation run #48001210503 failed in `scripts/check_ai_handoff_docs.py` because the compact handoff omitted the mandatory checkpoint heading and exact required sentence, and also lacked required canonical section headings / the cross-session execution mandate. Restored those contract elements while keeping the checkpoint focused on the static IPTV gateway initialization fix.
- The handoff now distinguishes the source baseline from later documentation commits, retains the frozen-backup/PR constraints, and gives the next GPT an exact action: fetch current main and inspect its exact-head push Actions before closing the static-IPTV slice.
- Run #48001210503 is a push run for `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`; this follow-up requires a fresh exact-head AI handoff validation. No local checkout was available. L3 and L4 remain NOT VERIFIED.

---

## 2026-12-08 — Read and validate static IPTV gateway before use

- Base main: `00c3958e6ff5180334e966c314ed8ff356ee76f9`; this commit fixes a real uninitialized-read defect in `trunk/user/rc/src/net_wan.c:launch_viptv_wan()`. The strict static IPTV gateway validator received `viptv_gate_setting` before its checked NVRAM copy, so it read uninitialized stack bytes.
- The callback now obtains the checked gateway snapshot before validating the address/netmask/gateway tuple, and copies all validated values into local startup buffers before any old-VLAN removal or new interface setup. Empty and canonical `0.0.0.0` gateway sentinels remain supported; unusable configured gateways fail closed.
- Updated `scripts/check_wan_vlan_setup.py` and the WAN DHCP workflow's embedded source contract to require gateway read → checked return → strict tuple validation → local copies → VLAN teardown. Existing GNU89 IPv4-policy regression continues to cover canonical, alias, loopback, multicast, class-E and optional-gateway cases; no assertion was weakened.
- Parent exact-head push failures: WAN route #48000007271 (`00c3958...`) stopped at the stale `check_wan_vlan_setup.py:690` expectation for the old `is_valid_ipv4()` call; WAN DHCP #48000006807 on the same SHA passed earlier regression steps and failed in its final embedded source contract for the same obsolete matcher. Both failures were checker-contract mismatches after preceding policy regressions passed; triage also exposed the uninitialized gateway read fixed here.
- XY-C1 #48000007387 on parent `00c3958...` passed firmware-input detection and remained IN_PROGRESS at Build XY-C1; TRX verification and artifact upload were pending. This commit needs its own exact-head Actions. L3 and physical-router L4 are NOT VERIFIED.
- No local checkout/compiler was available; host C tests were not run locally. GitHub Actions are the execution/validation path for this change.

---

## 2026-12-08 — Harden static IPTV IPv4 endpoint validation

- Base main: `07efc606dc95fc15782454c608b39aa69148c2f5`; strict WAN/LAN resolver and gateway work is in `ba62b54d864cfd72a08b55f04803e7503534d3d0`, with stale deconfig-checker repair `07efc606dc95fc15782454c608b39aa69148c2f5`.
- Found a separate static IPTV path that still accepted `inet_aton()` shorthand/octal/hex aliases for its interface address, netmask and gateway, and treated `0.0.0.0` as a present gateway, potentially installing a meaningless default route.
- Added canonical usable-unicast address validation and contiguous netmask validation; optional gateway accepts only empty/NULL, canonical `0.0.0.0` sentinel, or usable unicast. Address publication, gateway snapshot, and the route callback all defend the same policy; a malformed non-empty gateway now fails before interface/NVRAM/route side effects.
- Added GNU89 regression coverage for private/link-local positives; abbreviated/octal/hex, loopback, multicast, invalid netmask negatives; and empty/zero gateway semantics. Extended `check_wan_manual_gateway.py` to guard the production call sites and test cases. Exact-SHA Actions pending; no local compiler available.

---

## 2026-12-08 — Align LAN deconfig source contract with strict gateway policy

- Base main: `ba62b54d864cfd72a08b55f04803e7503534d3d0`; LAN/WAN DNS strict-literal source change is `ba62b54d864cfd72a08b55f04803e7503534d3d0`.
- Exact-head WAN DHCP callback #47999049428 compiled and passed DHCP lease-input and LAN DHCP callback regressions, then failed at `scripts/check_lan_dhcp_deconfig.py:186`: a pre-existing assertion still required `is_valid_ipv4(snapshot.static_gateway)`. The source now correctly uses `dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway)` for restoration/fallback, so the stale source assertion is updated. No production source changed in this follow-up.
- Manual LAN resolver route-failure regression #47999049408 PASS on `ba62b54...`; WAN route status was still running at inspection. Exact-head rerun is pending after this checker update.
- XY-C1 on preceding WAN-only SHA `a0d2b6...` had entered the actual Build XY-C1 step; final TRX/artifact status was not yet available. Current strict-LAN source SHA has a separately queued XY-C1 run.

---

## 2026-12-08 — Extend strict IPv4 validation across LAN resolver paths

- Base main: `a0d2b6f4387911ccd6409a25571ad4178e34f1f4`; prior WAN-only commit `a0d2b6f4387911ccd6409a25571ad4178e34f1f4` has WAN DHCP callback #47998369068 PASS. WAN route #47998369077 failed only because the source checker requested nonexistent `del_man_gateway_routes()`; the actual teardown function is `man_down_internal()`. Corrected that check.
- Generalized the endpoint-based nameserver predicate to `resolver_ipv4_nameserver_is_usable()` and applied it to all five WAN DNS route/resolver call sites and LAN manual/automatic/DHCP/deconfig resolver publication. This rejects inet_aton shorthand/octal/hex aliases, loopback and non-unicast space while retaining private and link-local unicast DNS.
- LAN configured gateway predicates now use the strict gateway validator; conntrack cleanup only accepts canonical usable unicast LAN addresses. Kept legacy parsing only for AP/lease route-delete cleanup to ensure routes created by older firmware can still be removed.
- Extended LAN source contracts to guard the resolver and gateway callers; extended manual LAN resolver contract likewise. Existing GNU89 resolver regression covers strict literals. Exact-SHA tests pending; no local compiler available.
- XY-C1 #47998369221 had passed host checks and entered real Build XY-C1 at last poll; TRX verification and artifact upload were pending. Do not claim L3 until all three succeed.

---

## 2026-12-08 — Reject non-literal and non-unicast WAN DNS inputs

- Base main: `f87cf10e2ecb6688cc1fe933a38381296c7e6d03`; the preceding inline DHCP checker repair SHA `f87cf10e2ecb6688cc1fe933a38381296c7e6d03` had no push runs visible in the first exact-head poll.
- Confirmed a legacy IPv4 validation gap: shared `is_valid_ipv4()` delegates to `inet_aton()` and accepts shorthand/octal/hex spellings (for example `127.1`, `0x7f000001`, and `010.0.0.1`). WAN resolver generation and MAN DNS host-route add/delete used that permissive predicate directly on static/VPN/WAN DNS tokens.
- Added `wan_resolver_ipv4_nameserver_is_usable()` using the existing strict `inet_pton` + usable-unicast endpoint policy. All three resolver upstream sources and both MAN DNS route loops now reject aliases, loopback, multicast, reserved and broadcast space while preserving RFC1918 and link-local unicast DNS servers.
- Extended the resolver GNU89 regression with canonical/private/link-local positives and shorthand/octal/hex/loopback/non-unicast negatives; extended `check_wan_dns_read_status.py` to assert all five production consumers use the strict policy. Local compiler unavailable; exact-SHA Actions pending.
- Firmware L3 and physical-router L4 NOT VERIFIED for this production slice.

---

## 2026-12-08 — Correct IPTV DHCP option-validation ordering contract

- Base main: `488cde6d46db5e05fd03bd8e4fca93f66e9fe088`; preceding checker-only fix: `488cde6d46db5e05fd03bd8e4fca93f66e9fe088`.
- Exact-head WAN DHCP callback #47997575192 failed only at the embedded `Verify WAN callback applies interface before publishing lease state` assertion (Python line 583). The contract expected legacy option 33 (`routes`) to be read before RFC3442 option 121, but `udhcpc_viptv_bound()` correctly validates option 121 first, then option 249, and only then reads/validates option 33. The compiled DHCP policy, LAN deconfig regression, dltime publication and other earlier steps passed.
- Updated the inline contract to require the actual security-relevant order: 121 read/validate → 249 read/validate → option 33 read/effective-list/validate; it also asserts the option-249 presence/fallback selector. No product C source changed. Exact-head rerun is pending at commit creation.
- The same Actions run's other completed workflows: route status #47997575187 PASS, AI handoff #47997575156 PASS, MiniUPnP UDP #47997575144 PASS, MiniUPnP NFQUEUE #47997575127 PASS, MiniUPnP select #47997575187 PASS (same run id noted only once in GitHub run list); workflow-size guard #47997575201 PASS. HTTPD #47997575073 was still in progress at inspection.
- XY-C1 build/TRX/artifact status from the preceding exact source baseline remains host-only/not verified; physical router L4 NOT VERIFIED.

---

## 2026-12-08 — Normalize the remaining WAN DHCP inline route contract

- Base main: `c325e4c8cbf78784e1bc462b8e5fea3abe8306ea`; preceding checker repair: `c325e4c8cbf78784e1bc462b8e5fea3abe8306ea`.
- Exact-head WAN route status #47996995686 PASS and AI handoff documentation #47996995635 PASS. WAN DHCP callback #47996995644 passed its compiled DHCP policy, LAN deconfig, and `check_wan_dhcp_dltime_publication.py` steps, then failed in the inline `Verify WAN callback applies interface before publishing lease state` contract at lines 327–328. The workflow compared a multiline `control_dhcp_routes()` predicate using whitespace-sensitive strings.
- The two assertions now operate on `control_routes_compact`, matching the adjacent whitespace-independent source checks. No production C source was changed. Exact-head WAN DHCP validation for this correction is PENDING at commit creation.
- Corrected the handoff: LAN DHCP classless static-route reconciliation is already implemented (core `118f8a2`, with on-link and option-249 follow-ups), including per-BOUND/RENEW route reconciliation and deconfig ownership cleanup. Do not repeat that completed work. XY-C1 #47996995577 on source baseline `cbb7998...` was host-only; Build/TRX/artifact were skipped, so L3 remains NOT VERIFIED.

---

