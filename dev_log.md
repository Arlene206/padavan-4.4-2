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

## 2026-12-08 — Repair DHCP route checker whitespace contracts

- Base main: `03d07c77c6362af55812ef14a7c3c3ae3417252c`; exact production/test baseline: `cbb7998b6ed813772e51cc1fc1732225baf9a2af`. This is a checker and handoff correction only; firmware/product source is unchanged.
- WAN DHCP callback run #47996167243 failed at `scripts/check_wan_dhcp_dltime_publication.py:136` because the assertion compared a raw multiline C condition as one whitespace-sensitive string. The preceding compiled GNU89 ASan/UBSan DHCP lease and LAN callback regressions passed. The checker now matches a whitespace-compacted condition.
- WAN route status run #47996167251 failed at `scripts/check_dhcp_gateway_unicast.py:79` because `lan_bound` was compacted before comparison while the expected token retained spaces. The assertion now uses the compact spelling. The preceding DHCP lease and DHCP route-ownership C regressions passed.
- No local checkout/compiler was available in this session; these exact-head failures were triaged from their GitHub Actions job logs. Exact-head Actions for this repair are PENDING at creation and must be checked on the resulting main SHA.
- XY-C1 #47996167194 on `cbb7998...` ran host checks successfully but skipped Build XY-C1, TRX verification and artifact upload via the firmware-input detector; L3 for this source baseline is NOT VERIFIED. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Order DHCP classless routes before Router in the PRL

- Parent main: `fea268cd566b02a4fecc79d979750f6cdc883b65`. RFC 3442 requires a client supporting option 121 to place it before Router option 3 and legacy Static Routes option 33 in the Parameter Request List. BusyBox previously generated the PRL by ascending option number, so Router 3 was requested before option 121 even after the LAN launcher began requesting `-O121`.
- Updated BusyBox `udhcp/dhcpc.c:add_client_options()` to emit requested option 121 first, Microsoft compatibility option 249 second, and all remaining requested options in their existing numeric order. The generic loop explicitly skips 121/249 to avoid duplicates. Router and option-33 requests remain enabled.
- Extended `scripts/check_dhcp_gateway_unicast.py` to inspect the actual BusyBox request builder and enforce the option-code definitions, required ordering, and duplicate-skip contract. This checker is run by the WAN route status workflow. No local checkout/compiler is available; exact-SHA CI is required.
- Exact-head WAN route regression #47988645985 PASS on `2fd940ca6dc1cde943bfd34a0f4ee119108bc7e5`; its DHCP gateway-unicast preflight passed, including the new BusyBox PRL ordering contract. WAN DHCP #47988645987, HTTPD #47988646076 and AI handoff #47988646173 also PASS on the same SHA. Exact XY-C1 #47988646028 is still IN_PROGRESS at Build XY-C1; TRX verification and artifact upload are pending. Earlier production SHA `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1` has Build, TRX and artifact gates completed PASS in #47987366209.
- Scope boundary: LAN DHCP now requests classless options and honors their effective default gateway, but does not yet install all non-default RFC 3442 classless routes. That remains a separate lifecycle/route-ownership task. Physical-router L4 remains NOT VERIFIED.

---
## 2026-12-08 — Simplify HTTPD LAN DHCP launcher extraction boundary

- Parent checker commit: a50e34940f0950cca342fd726d476171194a495d. Review of the generated inline Python identified that its quoted newline boundary was encoded as a literal backslash+n, not a Python newline escape; it would not match the C source's actual next-function boundary.
- Simplified the source extraction to search directly for the next stop_udhcpc_lan( signature after start_udhcpc_lan(). The two required -O121/-O249 assertions remain. No product source changed.
- HTTPD run #47987591421 on parent a50e349 is the first run with the prior source-boundary attempt; the current workflow correction will be checked on its own exact head. Production SHA 72d18d6b59b4583ac82a4f7f7bc81269470bc4b1: WAN DHCP #47987366205 PASS and WAN route #47987366368 PASS. XY-C1 #47987366209 remains IN_PROGRESS at Build; TRX/artifact pending. Physical-router L4 NOT VERIFIED.

---
## 2026-12-08 — Fix HTTPD inline checker helper for LAN DHCP option requests

- Parent production/checker SHA: `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1`. Exact WAN DHCP callback #47987366205 PASS; AI handoff #47987366265 PASS; workflow-size guard #47987366285 PASS.
- HTTPD security #47987366425 reached `Verify DHCP lease input and renewal reconciliation`; its compiled DHCP lease policy regression passed (`DHCP lease input policy regression: OK`), then the new launcher contract failed with `NameError: name 'body' is not defined`. The HTTPD workflow's inline checker does not define that helper. Replaced the call with its existing source-range extraction pattern, then retained assertions that both `-O121` and `-O249` are present.
- This is workflow/docs-only; no production source changed. WAN route #47987366368 and exact XY-C1 #47987366209 remain IN_PROGRESS. XY must still pass Build, TRX verification and artifact upload on production SHA `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1`. Physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Request classless routes in the AP-mode LAN DHCP client

- Parent main: `0fe823f587a1fb3859fe74e5edb2081ceac5bbde`; production launcher: `trunk/user/rc/src/net_lan.c:start_udhcpc_lan()`.
- Follow-up inspection found that BusyBox's DHCP option table marks Router option 3 as `OPTION_REQ`, but RFC3442 option 121 (`0x79`) and Microsoft option 249 (`0xf9`) have no `OPTION_REQ` flag. The AP-mode LAN launcher did not pass `-O121` or `-O249`; consequently, the new shared gateway selector could not reliably receive the classless options whose precedence it was intended to enforce.
- Added explicit `-O121` and `-O249` requests to the AP-mode LAN `udhcpc` argv. Extended the LAN callback checker, DHCP gateway checker, WAN DHCP inline contract and HTTPD inline contract to require both request flags. No option-33 request or non-default LAN static-route installation is introduced in this bounded fix.
- Exact-main WAN DHCP callback, WAN route status, HTTPD security, AI handoff and XY-C1 firmware Build/TRX/artifact Actions are PENDING at commit creation. The prior production source `2bbff092b08f0738770ed8df28efe5a2ce5e986d` passed XY-C1 #47985315574 Build, TRX verification and artifact upload; this new production SHA requires its own exact-head checks. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Update DHCP gateway-unicast checker for LAN classless precedence

- Parent main: `f3015a8af38a44f04d9256159f155189531198e4`. Follow-up checker review found one remaining direct-Parser expectation in `scripts/check_dhcp_gateway_unicast.py`: it still required `udhcpc_lan_bound()` to call `dhcp_lease_router_option_parse()`, even though the production callback now uses the shared RFC3442/249/Router gateway selector.
- Replaced that stale assertion with caller-level checks for `dhcp_lease_gateway_option_select()`, absence of the Router-only parser, environment reads for options 121/249, option-121 precedence and option-249 fallback gates, and selection before the existing LAN network transaction. Existing gateway policy checks and compiled C regressions remain intact.
- This is checker/docs only; no production source changed. Exact-head WAN route status and documentation/workflow guard Actions are PENDING at commit creation. Exact HTTPD #47985948680, WAN DHCP #47985694463 (previous checker SHA), workflow-size guard #47985948783 and AI handoff #47985948722 PASS on their respective exact checker SHAs.
- Production source SHA remains `2bbff092b08f0738770ed8df28efe5a2ce5e986d`. XY-C1 #47985315574 is still IN_PROGRESS at Build XY-C1; TRX verification and artifact upload remain pending. L3 remains PENDING; physical-router L4 NOT VERIFIED.

---

## 2026-12-08 — Refresh HTTPD workflow's DHCP LAN caller contract

- Parent checker commit: `ecacb5e99630b23ea7fd77b3f8908ffb603e746e`. Exact WAN DHCP callback #47985694463 PASS; exact workflow-size guard #47985694489 PASS; exact AI handoff docs #47985694380 PASS.
- HTTPD security workflow #47985694374 failed in its `Verify DHCP lease input and renewal reconciliation` inline source checker with `ValueError: substring not found`: it still searched for the removed LAN Router-only parser call. The independently compiled DHCP lease policy executable ran and reported `DHCP lease input policy regression: OK`; the failure is stale test wiring, not a C policy regression.
- Updated `.github/workflows/httpd-security.yml` to enforce the same LAN callback contract as the WAN DHCP workflow: options 121/249 read and gated by presence, shared gateway selector, no direct Router-only parser, malformed selected options rejected before network/NVRAM mutation, and both invalid Router and shared unicast-gateway regression cases retained.
- Exact production source under validation remains `2bbff092b08f0738770ed8df28efe5a2ce5e986d`; XY-C1 #47985315574 is IN_PROGRESS at Build XY-C1 with TRX verification and artifact upload pending. This commit is checker-only and must not be mistaken for a new firmware validation.

---

## 2026-12-08 — Refresh WAN workflow contract for LAN DHCP gateway selector

- Parent production SHA: `2bbff092b08f0738770ed8df28efe5a2ce5e986d`. Exact WAN DHCP callback #47985315593 completed FAILURE only at the final inline source-order checker: it still searched for the removed Router-only parser and its old log text. All preceding workflow steps passed, including both compiled ASan/UBSan policy binaries and `scripts/check_lan_dhcp_deconfig.py` with the new AP-mode RFC3442/249 caller assertions.
- Updated `.github/workflows/wan-dhcp-callback-stability.yml` to enforce the new contract instead: shared gateway selector present, Router-only parser absent, options 121/249 read and passed according to presence/precedence, malformed selected option rejected before network application and NVRAM publication, with both Router and shared unicast-gateway C regressions retained.
- Exact Process inventory #47985315647 PASS; exact Process lifecycle #47985315585 PASS. AI handoff #47985315588 PASS; manual LAN resolver route failure #47985315810 PASS. Exact XY-C1 #47985315574 is IN_PROGRESS at Build XY-C1; TRX verification and artifact upload remain pending.
- This checker/workflow-only follow-up has exact-head Actions PENDING at creation. Production code at `2bbff092b08f0738770ed8df28efe5a2ce5e986d` has passed DHCP C policy compile/run and the dedicated LAN DHCP source checker; final complete WAN inline contract awaits its updated rerun.

---

## 2026-12-08 — Apply classless-route gateway precedence to AP-mode LAN DHCP

- Parent main: `e1e277b986b05c6d107ffc04feeafb4a79597002`; production caller: `trunk/user/rc/src/net_lan.c:udhcpc_lan_bound()`; integration contract: `scripts/check_lan_dhcp_deconfig.py`.
- The repository-wide caller scan found the only remaining production bypass of `dhcp_lease_gateway_option_select()`: AP-mode LAN DHCP parsed Router option 3 directly, even when RFC3442 option 121 (or Microsoft option 249 fallback) was present. A classless list with no /0 could therefore leave/install the Router-option default route contrary to the same precedence already enforced in WAN/IPTV callbacks.
- LAN bound/renew now selects option 121 first, option 249 only when 121 is absent, and Router option 3 only when neither classless option is present. The shared selector validates the selected route list and clears the output gateway on malformed input; an authoritative classless list without /0 produces an empty gateway so the existing transactional path removes the prior default route. The existing GNU89/ASan/UBSan policy regression already covers 121 precedence, empty/no-default suppression, 249 fallback and malformed selected lists; the source contract now binds the LAN caller to that tested helper.
- No classless non-default routes are newly installed by this bounded fix; LAN DHCP retains its existing route-installation scope and now resolves only the effective default next hop consistently.
- The WAN DHCP checker escape follow-up is on `e1e277b986b05c6d107ffc04feeafb4a79597002`; exact WAN DHCP #47985148815 is queued at commit time. Exact Process #47984822226 completed PASS. Original production XY-C1 #47984087229 remained IN_PROGRESS at Build XY-C1; TRX/artifact pending. This production commit requires its own exact Build/TRX/artifact Actions before L3 verification. Physical-router L4 NOT VERIFIED.

---

## 2026-12-08 — Correct DHCP source-contract backslash escaping

- Parent main: `044033fa9d92d0061e1a24651d8ac7b29cadac6a`; checker-only correction in `scripts/check_lan_dhcp_deconfig.py`. No product source changed.
- Exact WAN DHCP callback #47984822432 on parent SHA passed both GNU89 ASan/UBSan binaries, including `DHCP lease input policy regression: OK`, then failed the static contract at line 969 because the Python expected string used `\0`, which Python interprets as a NUL byte. The checker now uses an escaped backslash so the expected value matches the literal C source spelling `'\\0'`.
- Exact Process lifecycle #47984822226 was still running after step 121; LLTD lifecycle #47984822194 passed. Exact XY-C1 #47984822260 correctly took the host-only path for checker/documentation-only changes and skipped Build/TRX/artifact; production-source XY-C1 #47984087229 on `00a837255e151162e1f8947ab33d9ced26212bad` remained IN_PROGRESS at Build. L3 remains PENDING; hardware L4 NOT VERIFIED.
- This commit’s exact-head Actions are PENDING at creation.

---

## 2026-12-08 — Repair stale DHCP and process lifecycle CI contracts

- Parent main: `00a837255e151162e1f8947ab33d9ced26212bad`; checker-only fix in `scripts/check_lan_dhcp_deconfig.py` and `scripts/check_process_lifecycle_integration.py`; no product source changed.
- Exact WAN DHCP callback #47984087258 on the parent SHA compiled and passed the DHCP lease policy regression, then failed at line 969 because the checker incorrectly forbade `next_gateway[0]` in the invalid-parse branch. Production intentionally clears the output buffer before returning “changed”; the contract now requires that reset to precede the failure return, preserving the null/zero-capacity preflight.
- Exact Process lifecycle inventory #47984087337 on the parent SHA passed its preceding inventory and lifecycle regressions, then failed at line 2614 because a duplicated stale assertion expected `restart_lltd_unlocked()` to call the enable-checking wrapper `start_lltd_unlocked()`. The implementation correctly reuses the already checked enable snapshot and calls `start_lltd_enabled_unlocked()`; the checker now matches that implementation. No runtime or compiler failure was reported.
- Parent exact-head results: WAN route #47984087233 PASS; AI handoff #47984087294 PASS; HTTPD #47984087195 PASS; Process lifecycle inventory and WAN DHCP callback failed only at the two stale assertions above. Exact XY-C1 #47984087229 is still IN_PROGRESS on production SHA `00a837255e151162e1f8947ab33d9ced26212bad`, at Build XY-C1; TRX verification and artifact upload are pending. L3 remains PENDING; physical-router L4 remains NOT VERIFIED.
- This commit’s exact-head Actions are PENDING at creation. No local checkout/compiler was available, so validation must come from the new exact-head Actions.

---

## 2026-12-07 — Reject non-unicast DHCP Router and classless-route next hops

- Parent main: `6009552d022a10b34ad8a96545e48125f814a73d`; shared policy/test: `trunk/user/rc/src/dhcp_lease_policy.h` and `tests/dhcp_lease_policy.c`; source contract: `scripts/check_dhcp_gateway_unicast.py`.
- Caller-backed defect: DHCP Router option 3, RFC3442 option 121, Microsoft option 249 and legacy option 33 validated next hops only as syntactically valid nonzero IPv4. That accepted loopback, multicast and class-E values as route gateways. Added a separate endpoint-backed unicast predicate; Router option 3 validates every list item, and options 33/121/249 validate only next-hop tokens. Destination/prefix validation remains unchanged.
- LAN DHCP bound transaction independently rejects a configured unsafe new gateway before deleting the old route or changing the address. Empty/zero withdrawals and permissive old-route cleanup remain intact. Regression covers RFC1918/link-local, loopback, class-zero, multicast, class-E, broadcast, malformed literals, later invalid Router list entries, legacy/classless routes, and no-side-effect transaction rejection.
- Exact parent `6009552d022a10b34ad8a96545e48125f814a73d`: WAN route #47983676062 PASS (including static MAN gateway checker); Process inventory #47983675933 PASS; watchdog #47983676125 PASS; HTTPD #47983676297 PASS; infosvr #47983676055 PASS; WAN ARP #47983676063 PASS; WAN daemon route/control companion actions shown by this parent commit are pending as noted in handoff. XY-C1 #47983675842, Process lifecycle inventory #47983676194, NVRAM transaction audit #47983676377 and USB hotplug #47983676306 were IN_PROGRESS at commit creation. L3 remains PENDING until Build XY-C1, TRX verification and artifact upload pass on one exact production SHA. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Reject unsafe static MAN WAN gateways before route creation

- Parent main: `9617666a35703db6290c3c34a584d9b41bdf6a1b`; production caller: `trunk/user/rc/src/net_wan.c:add_man_gateway_routes()`; shared policy: `wan_ipv4_endpoint_policy.h`; source contract: `scripts/check_wan_manual_gateway.py`.
- A second caller-backed route path used `is_valid_ipv4()` (`inet_aton` + nonzero) before installing a static MAN WAN gateway host/default route and optional DNS routes. Loopback, multicast, reserved class-E and inet_aton-only aliases passed that check. The path now preserves the prior empty/zero no-gateway behavior, but returns `EINVAL`, records the route error and sets errno before any route attempt when a configured value is not a strict usable-unicast literal.
- Reused the tested shared IPv4 endpoint policy; the integration checker proves validation and error propagation precede all route additions. Exact WAN-route, XY-C1 and companion workflows are pending at commit creation; no local compiler is available.
- Manual LAN slice `9617666a35703db6290c3c34a584d9b41bdf6a1b`: manual-LAN route policy #47982444026, watchdog #47982444152, AI handoff #47982444111, workflow-size #47982444181, IPv6 service-type #47982444071, wireless #47982444004, WAN route status #47982444041 and DNSMasq #47982444375 PASSED. Process inventory #47982444058 PASSED; umbrella Process #47982444147 remained in progress. XY-C1 #47982444027 remained in progress; L3 requires Build, TRX and artifact upload on one exact source SHA. Physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Reject unsafe manual LAN next-hop gateways before route or resolver changes

- Parent main: `2b7251205a2f92271e4c6638045f285089067442`; source and regression: `trunk/user/rc/src/net_lan.c`, `manual_lan_resolver_policy.h`, `tests/manual_lan_resolver_policy.c`, and `scripts/check_manual_lan_resolver_route.py`.
- Caller-backed gap: `lan_up_manual()` used legacy `is_valid_ipv4()` (`inet_aton` + nonzero) to decide whether a configured LAN next hop could receive a default route and be reused as fallback DNS. It accepted loopback, multicast, reserved class-E and legacy shorthand literals. The path now preserves empty and `0.0.0.0` as the existing no-gateway sentinels but requires every configured nonzero gateway to be strict dotted-quad usable unicast before taking the resolver lock or changing routes/files.
- Route installation and resolver fallback share the same validated boolean. GNU89 regression covers optional sentinels, RFC1918/link-local gateways, loopback/multicast/class-E/global broadcast, malformed/out-of-range input and inet_aton-only aliases. The source contract enforces validation before lock/route/resolver side effects. Exact manual-LAN, XY-C1 and companion Actions are pending; no local compiler was available.
- Exact validation baseline `2b7251205a2f92271e4c6638045f285089067442`: watchdog regression #47981752640, HTTPD security #47981752561, Process inventory #47981752637, AI handoff #47981752629, workflow-size guard #47981752768, MiniUPnP NFQUEUE #47981752598, UDP #47981752603, select #47981752569 and 802.1x #47981752581 all PASSED. XY-C1 #47981752557 was still at Build XY-C1; L3 remains pending until Build/TRX/artifact pass together on one exact source SHA. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Align watchdog workflow contract with captured HTTPD probe result

- Parent main: `3d5aaa882313b228491c2030249321aa2c9dc3ed`; checker-only changes in `.github/workflows/watchdog-signal-stability.yml` and `.github/workflows/xy-c1-firmware-validation.yml`.
- Exact watchdog run #47981499128 on `3d5aaa882313b228491c2030249321aa2c9dc3ed` compiled and executed all policy tests, including the new HTTPD probe-command failure cases; the NTP/service-lifecycle integration checker also passed. Its final inline integration contract failed because it still searched for the old one-line `doSystem("wget ...")` expression after the production code began assigning the result to `probe_command_result`.
- Updated the inline contract to bind the captured `doSystem()` call, require the result-status helper and regression, and verify failure cleanup precedes the HTTPD-dead decision. Added the HTTPD probe policy test to XY-C1's watched input paths so test-only changes also retain exact-build verification where required. Exact reruns are pending; L3 remains PENDING until a single production SHA passes Build/TRX/artifact.

---

## 2026-12-07 — Keep HTTPD watchdog from restarting after probe command execution failure

- Parent main: `b2e36363593d4709f1ef793c7e55992bb2824f5e`. Production: `trunk/user/rc/src/watchdog.c`; policy/test: `watchdog_httpd_probe_policy.h` and `tests/watchdog_httpd_probe_policy.c`; source contract: `scripts/check_watchdog_ntp_lifecycle.py`.
- Caller-backed defect: `httpd_check_v2()` ignored `doSystem()`'s return value. If `system()` could not launch/wait for the shell, or the shell reported `wget` missing/not executable (126/127), the result file stayed absent; the existing ENOENT retry path then misclassified an unavailable probe runner as a dead HTTPD and could trigger a service restart.
- The watchdog now skips the liveness decision on `system() == -1`, shell 126/127, or abnormal command termination. Ordinary completed wget statuses (including connection failure/timeout) still follow the existing HTTPD liveness path. The GNU89 policy regression covers wait/launch errors, missing/unexecutable commands, signal termination, and ordinary wget failures; the source checker enforces command-status validation before any HTTPD-dead decision.
- GitHub Actions is the validation path for this slice; no local checkout/compiler was available in this session. Exact-head watchdog, HTTPD and firmware Actions are pending at commit creation. The prior DBDC production SHA `f59e0b77a293e352eb3f9aff11f6012d34b8373f` remains L3 PENDING until corrected exact XY-C1 #47981146822 completes Build, TRX and artifact upload; physical-router L4 is NOT VERIFIED.

---

## 2026-12-07 — Align modem/WAN source checker with peer-aware APCLI helper

- Parent `dd64fa14b792de585e66786e4fabbc628e0fdc24`. The wireless radio-state regression #47980970035 PASSED after the guest-isolation checker signature was updated.
- The prior XY-C1 run #47980751267 reached the final LAN restart first-error regression, then failed only because `scripts/check_modem_wan_start_status.py` still searched for the old two-argument `check_apcli_wan()` function signature. Updated the matcher to the checked peer-aware signature; no compiler error or firmware source failure was reported.
- The oversized roadmap note was removed in the previous follow-up; its content remains in SESSION_HANDOFF.md and dev_log.md. Exact XY-C1 and any AI handoff rerun are pending.

---

## 2026-12-07 — Align the wireless checker and handoff size guard with the DBDC APCLI change

- Parent `f59e0b77a293e352eb3f9aff11f6012d34b8373f`. Exact wireless restart marker #47980751203 PASSED the new GNU89 policy regression and source wiring contract.
- Wireless radio-state #47980751645 reached the final independent guest/WAN integration checker, then failed because that checker still named the pre-change two-argument `check_apcli_wan()` signature. Updated it to assert the new peer-aware signature and both DBDC/fallback call branches; the policy and implementation had compiled and the earlier workflow steps passed.
- AI handoff #47980751251 failed only because the added roadmap entry exceeded the repository's 131072-byte hard limit by 684 bytes. Removed that redundant queue note; this material task and CI evidence remain recorded in SESSION_HANDOFF.md and dev_log.md. Exact reruns pending; XY-C1 #47980751267 was in progress on f59 at last poll.

---

## 2026-12-07 — Reconcile APCLI WAN after both-band DBDC wireless restart

- Parent main `cdf6621ac60067e94349af7d603c4fa112798cdc`. In DBDC config reloads, either `restart_wifi_wl()` or `restart_wifi_rt()` stops and restarts both bands' APCLI interfaces. The old final `check_apcli_wan()` call only considered the notifying band; when MAN/WISP selected the peer APCLI, `try_wan_reconnect()` was skipped even though that peer had been cycled.
- Extend the checked recovery snapshot with the peer radio state already read for the restart. A shared policy determines whether the configured WISP interface belongs to either restarted band; one coherent decision still performs at most one full WAN restart on MAN/WISP identity mismatch. A band-only restart remains scoped to its own band.
- GNU89 regression covers primary/peer band selection, peer disabled, no peer restart, unknown WISP identity and invalid band. The wireless restart workflow now asserts both DBDC callers supply the correct peer-state snapshot and preserve first-error aggregation.
- Exact wireless marker/radio-state Actions and XY-C1 Build/TRX/artifact are pending for the new production-source SHA. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — DNSMasq ARP rollback ownership and WAN 6rd checker follow-up

- Parent main `cd684dbd60e5a37b37eb417453cb4c62dddd7916`; production fix `740aa54f3a93002bbd7ed207e14544e17fbe4dc1`. During `restart_dhcpd_locked()` stop failure, the newly snapshotted `current_ethers` file had not yet been applied to kernel ARP. Passing it to `dnsmasq_generated_state_restore_previous()` could clear a matching pre-existing ARP entry owned elsewhere. The stop-incomplete rollback now passes `NULL` for the unapplied current snapshot; the new regression asserts this and its ordering before ARP apply.
- Exact DNSMasq lifecycle #47978244725 on 740aa PASSED all steps, including the new checker contract and GNU89/ASan/UBSan DNSMasq regressions.
- WAN 6rd #47978133104 on ancestor cd684 passed all compile/runtime regressions and SIT identity integration, then failed only because `check_wan6_sixrd_relay.py` required a standalone quoted broadcast token while the test's invalid trailing relay string embeds it after a valid first relay. Corrected the checker to assert the address substring actually present in the test. The exact rerun is pending.
- Exact XY-C1 #47978244782 is IN_PROGRESS on 740aa. L3 remains PENDING until Build XY-C1, TRX verification and artifact upload all pass; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Reject non-unicast IPv4 SIT endpoints and gateways

- Parent `bf78bebd4bbbd4fb31e5caeb3323bf75229e5d9a`. Production: `net_wan6.c`, `wan6_identity_policy.h`; new shared policy: `wan_ipv4_endpoint_policy.h`.
- Strict `inet_pton(AF_INET)` syntax alone allowed loopback, multicast, limited broadcast and reserved class-E values in SIT local/remote endpoints, 6rd relays, route ownership records and nonzero gateways.
- The predicate rejects class-zero, loopback, multicast and >=224 first-octet ranges; private and link-local unicast remain valid. Existing `0.0.0.0` optional-gateway direct-route semantics are preserved.
- Identity/route-record and 6rd relay regressions cover rejected classes and valid private/link-local addresses. Both source checkers and workflow path filters bind the shared policy to these tests. Exact WAN6 and XY-C1 Actions are pending for this production SHA.

---

## 2026-12-07 — Correct AliDDNS malformed-argv wildcard branch selection

- Parent main `b5af815ee2a9eb53b92f55360d5b1c6748d2bda0`; checker and handoff only. Production keeper logic remains at `28338e5b2a183472e70513b6809c773ed7d69ad6`.
- API transport #47976444502 passed every shell/runtime/HMAC test, including malformed argv/PID-reuse injection, but the new checker sliced the first `*)` substring, belonging to `''|*[!0-9]*)`, rather than the default wildcard case arm. It now anchors the actual tab-indented `*)` line in both newline-count and unterminated-argv cases and validates helper/return ordering.
- AI handoff #47976444539 failed only because the added roadmap note raised its UTF-8 size to 131452 bytes (>131072). Removed that redundant roadmap duplicate; the detailed handoff and dev_log records remain. HTTPD #47976444531 passed.
- Current firmware source SHA `f8fb3dd` awaits XY-C1 #47975681954 (Build still running); the exact WAN6, Process, DHCPv6, WAN route, NVRAM, HTTPD and AI checks on f8 passed. L3 is not verified.

---
## 2026-12-07 — Make AliDDNS malformed-argv assertions branch-semantic

- Parent main `f8fb3dd8e56380c0bc71b2fcce4da01bf34b3821`; this checker-only slice changes `scripts/check_aliddns_api_transport.py`. The production PID-generation fix remains `28338e5b2a183472e70513b6809c773ed7d69ad6`.
- API transport #47962066778 passed shell/runtime/HMAC tests, including PID reuse during malformed-byte sampling, then failed only the static checker because the prior matcher hard-coded indentation in the empty-cmdline branch. The current checker removed that whitespace assumption but still relied on a fixed helper-call count.
- Replaced the fixed count with branch-scoped semantic checks requiring same-UID/start-time revalidation before NON-MATCH return in literal-SOH, empty-cmdline, newline-containing and unterminated-argv paths. Exact API transport rerun is triggered by this checker commit.
- XY-C1 #47961420683 completed Build, TRX and artifact upload for the exact AliDDNS production commit `28338e5`. Current firmware SHA `f8fb3dd` still awaits XY-C1 #47975681954; WAN 6rd, Process, AI, DHCPv6 IA, WAN route rollback, NVRAM audit and HTTPD exact-head Actions pass.

---
## 2026-12-07 — Validate SIT tunnel and canonical 6rd prefix address classes

- Parent main `c1667e0c2885eca6d066721ad7f7ec59ae7147c8`. Production: `trunk/user/rc/src/net_wan6.c`; test: `tests/wan6_address_policy.c`; workflow/checker: `wan6-sixrd-relay-stability.yml` and `check_wan6_sixrd_relay.py`.
- Both `wan6_up()` preflight and direct `start_sit_tunnel()` previously accepted any parseable IPv6 address/prefix in 6IN4/6RD, unlike native addresses and next hops that use `wan6_address_is_usable_unicast()`. Unspecified, loopback, multicast and embedded-IPv4 forms were not explicitly rejected.
- 6IN4 now checks the actual parsed interface address. 6RD first masks ignored suffix bits, then checks the canonical prefix class in both preflight and direct startup. Preflight rejection occurs before `stop_dhcp6c()`.
- Added cases to the GNU89 sanitizer test for canonical 6rd prefixes, multicast, unspecified `/0`, mapped IPv4 forms and invalid prefix lengths. Bound production call sites to the regression in the source checker and added the test to the exact-path workflow.
- Exact-head Actions pending at commit creation. L3 requires exact XY-C1 Build/TRX/artifact PASS; physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Fail closed on stale guest VIF when main AP is down

- Parent main `353db603644c3a0506c19318275cba1ba08cc212`; production files: `net_wifi.c` and `wireless_guest_isolation_policy.h`; regression: `wireless_guest_isolation_policy.c`.
- Both guest control functions returned success immediately when the main AP was confirmed down, before reading the guest VIF state. This bypassed fail-closed cleanup if a stale guest VIF remained active after partial radio shutdown or driver/state divergence.
- Changed the gate to probe the guest VIF first. Main-down + guest-known-down remains a successful no-op; guest-known-up records `-ENETDOWN` and enters the existing down/detach/verify rollback; guest-state read errors enter the unknown-state rollback. Shared isolation failure still escalates to both guest bands.
- Added pure policy tests for all state combinations and strengthened standalone and inline workflow contracts to require guest-state probe < main-down decision < generic unknown-state branch. Exact Wireless/Process/XY-C1 validation is pending at commit creation; L3 is not yet verified. Physical-router L4 behavior NOT VERIFIED.

---


## 2026-12-07 — Standardize WAN teardown function extraction after staged-call matcher fix

- Parent main `058e3abf850f658ed516b970dd8a03d9bf5932e2`; follow-up commit `6247f57b2238b346c078f2a46f7180dc0033228a`. Path: `scripts/check_process_lifecycle_integration.py`; production source unchanged.
- The original Process inventory failure #47973056063 on `0cb77db` was caused by stale literal matchers for direct DHCP calls. The staged-call markers were aligned on `058e3ab`, and exact push run #47973578229 on that SHA PASSED.
- The follow-up on `6247f57` replaces both `stop_wan_locked()` body splits with the existing declaration-aware and brace-balanced `c_function_body()` helper. Current `net_wan.c` has a single signature occurrence, so the old split already selected the definition; this is a consistency/future-resilience refactor, not the cause or fix for the earlier failed assertion.
- Targeted validation against live `net_wan.c` passed the staged-call presence/order checks and the no-direct-per-PID-signal guard. Exact Process #47973962810 and HTTPD #47973962784 on `6247f57` were IN_PROGRESS at last poll; AI handoff #47973962841 PASSED.
- XY-C1 #47972383579 on production SHA `d553dcc` passed Build, TRX verification and artifact upload; L3 VERIFIED. Physical-router L4 NOT VERIFIED.

---
## 2026-12-07 — Correct shared WAN DHCP source contract in process integration checker

- Parent main `0cb77db43e94e7404905a6f0bafb23458e9570ac`. Path: `scripts/check_process_lifecycle_integration.py`.
- Exact Process inventory/lifecycle run #47973056063 on `0cb77db43e94e7404905a6f0bafb23458e9570ac` passed the guest-isolation checker and earlier WAN/LAN DHCP PID-bound teardown checks, then failed at line 1489 because the process-integration script expected direct one-line DHCP release/stop calls. The current `stop_wan_locked()` implementation stages these results in `operation_status` and formats calls over multiple lines.
- Replaced the stale literal patterns with exact staged-call prefixes and retained ordering checks: DHCP SIGUSR2 release < bounded PID-file stop < unrelated WAN daemon stop, with the old per-PID signal path forbidden. Exact-head Process rerun pending. Wireless #47973055969 on 0cb77db PASS; XY-C1 #47972383579 on d553dcc still building, so L3 pending Build/TRX/artifact. Physical L4 NOT VERIFIED.

---


## 2026-12-07 — Replace removed guest isolation test in checker manifest

- Parent main `386034761cb149e498292f9041395564c42c8dad`; production source SHA under test: `d553dcc72580600bfc0dd235cae154089d47f961`. Path: `scripts/check_guest_lan_isolation_status.py`.
- Exact Wireless #47972870657 on `386034761cb149e498292f9041395564c42c8dad` passed all policy binaries, the first corrected guest-control contract and the secondary control-function contract, then failed at line 444 because the checker still required the deleted test name `test_guest_activation_isolation_failure_requires_rollback`.
- Replaced the manifest entry with the new all-band shared-failure regression. The checker now no longer refers to the removed policy helper/test. Exact rerun pending. XY-C1 #47972383579 on d553dcc remains in progress; L3 pending Build/TRX/artifact. L4 NOT VERIFIED.

---


## 2026-12-07 — Complete secondary guest isolation checker source contract

- Parent main `2a1710046ecbff3f363a024597d1ee6432279868`; production source SHA under test: `d553dcc72580600bfc0dd235cae154089d47f961`. Path: `scripts/check_guest_lan_isolation_status.py`.
- Exact Wireless #47972670521 on `2a1710046ecbff3f363a024597d1ee6432279868` passed all C policy binaries and the first guest source checker block, then failed at line 260. This was a second independently duplicated stale matcher for the two public control functions, again expecting the removed enable-only isolation predicate. The same checker is also invoked by Process inventory/lifecycle; its d553 run #47972383577 failed at the earlier stale line 197.
- Updated the second checker block to require both shared-isolation failure guards and both global fail-closed calls while retaining unknown interface-state rollback assertions. Exact reruns pending. XY-C1 #47972383579 on d553dcc was still in progress; no L3 claim until Build, TRX and artifact all pass. Physical-router L4 NOT VERIFIED.

---


## 2026-12-07 — Update standalone guest isolation checker for global rollback

- Parent main `d553dcc72580600bfc0dd235cae154089d47f961`; source fix under test: `d553dcc72580600bfc0dd235cae154089d47f961`. Path: `scripts/check_guest_lan_isolation_status.py`.
- Exact Wireless radio state regression #47972383418 on d553dcc passed the guest-isolation policy binary (`Wireless guest LAN isolation status aggregation: PASS`), then failed at standalone checker line 197 because that checker still required the removed `guest_on`-gated isolation rollback helper. The workflow's inline checker was already aligned; this standalone assertion was a missed second consumer.
- Replaced stale checks with semantic source-order assertions requiring both global fail-closed calls, with the local rollback path retained only for ordinary enable/start errors. Exact-head rerun pending. XY-C1 #47972383579 was still running on d553dcc; no L3 claim until Build/TRX/artifact all pass. L4 physical-router behavior NOT VERIFIED.

---


## 2026-12-07 — Fail closed on shared wireless guest isolation errors

- Base `507bfff59aa6313bd13a80377faba6b83986c7c7`; this commit changes `net_wifi.c`, `wireless_guest_isolation_policy.h`, the guest isolation policy test, and the wireless radio CI source contract.
- Both manual guest-band controls call `restart_guest_lan_isolation()`, which rebuilds shared two-band isolation. Previously, a failed apply was rolled back only when `guest_on` was true and only for the current band. The peer guest AP could remain active without verified `isolate_mode`/ebtables state, and a disable request had no peer fail-closed rollback.
- Both paths now run `wireless_guest_restart_fail_closed()` on a failed shared isolation pass, regardless of enable/disable direction. That helper already tears down all board-present guest bands and accounts for RT3352's alternate bridge ports. The existing local rollback is retained for unrelated enable/start failures; a failure on its subsequent shared-policy reapply also escalates globally.
- Added unit coverage for the shared-failure predicate and board-specific rollback masks. Updated workflow checks to enforce both global rollback points. Exact-SHA Actions and XY-C1 L3 remain pending at commit creation.

---


## 2026-12-07 — Verify current production firmware tree and close DHCP workflow gates

- Base main `c45569ba5444c114c056f86d86c6fb7fc691b4db`. WAN DHCP callback #47970457549 on `edd54dc` and HTTPD Authentication/Security #47970728561 on `c45569b` both PASS. The exact c45569b AI handoff #47970728795, workflow file-size guard #47970728501, MiniUPnP select #47970728560, UDP #47970728943, NFQUEUE #47970728707, and 802.1x #47970728951 also PASS.
- XY-C1 #47969723488 on `42587e8f485e5a6c6922fe07d805b19fdc3995b1` completed Build XY-C1, TRX verification, and artifact upload (steps 45–47 all SUCCESS). Git compare from 42587e8 to c45569b shows only workflow, checker and documentation paths changed; no production firmware input changed after that successful build. Current production-source L3 is therefore VERIFIED.
- Physical-router L4 remains NOT VERIFIED. The next source review is wireless radio/restart caller error propagation, not another round of the now-green DHCP workflow source assertions.

---

## 2026-12-07 — Align HTTPD workflow DHCP teardown source markers

- Base main SHA: `edd54dc5289f48780bc937fecf6f9a5f870b235b`; result: THIS COMMIT. Path: `.github/workflows/httpd-security.yml`.
- Exact HTTPD security #47970457537 on `edd54dc` failed in the final bounded service termination/WAN stop checker at inline Python line 70. It looked for old direct one-line DHCP signal and stop calls and a direct WAN daemon stop; production now stages each return status in `operation_status` and uses multiline arguments.
- Aligned those three markers to the actual call sites while retaining the strict IPv6 → DHCP release → bounded DHCP stop → unrelated WAN daemon stop order check. No production source changed. WAN DHCP callback #47970457549 on the same parent SHA PASSED. XY-C1 #47970208227 on bd6f had Build/TRX/artifact skipped (no production inputs changed), so firmware L3 remains unverified; physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Match WAN DHCP workflow checks to staged teardown calls

- Base main SHA: `bd6f0f776f92e6462f74c5007702b4de5a71db07`; result: THIS COMMIT. Path: `.github/workflows/wan-dhcp-callback-stability.yml`.
- Exact WAN DHCP callback #47970208190 on `bd6f0f7` passed the deconfig regression and its C policy binaries, then failed in the workflow's inline Python source-order contract at line 923. The check expected direct one-line DHCP release/stop calls, but the production code stores their results in `operation_status` and uses multiline arguments.
- Updated the exact source markers to the staged call expressions while preserving strict IPv6 → DHCP signal → DHCP stop → WAN daemon ordering. No production source changed. Exact-head rerun and XY-C1 #47970208227 are pending; firmware L3 is not verified, physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Align WAN DHCP source checker with staged errno capture

- Base main SHA: `7ff24c5da9098ff23697afc0b97a919a473d308a`; result: THIS COMMIT. Path: `scripts/check_lan_dhcp_deconfig.py`.
- Exact WAN DHCP callback #47969723545 on `42587e8` passed the GNU89 DHCP lease input and WAN NVRAM status policy binaries (including AddressSanitizer/UBSan execution), then failed at source-checker line 518. It expected the original one-line signal call `signal_services_with_pidfiles(udhcpc_pidfiles, ...)`; the errno-preserving `stop_wan_locked()` stages the return in `operation_status` and formats arguments on the next line. The bounded DHCP stop callback likewise uses a staged/multiline call. Updated both normalized markers while retaining the exact signal → bounded stop → WAN daemon order checks.
- No production source changed. Exact-head DHCP callback and XY-C1 reruns pending. WAN teardown stability #47969383669 on `ef746a3` passed; production L3 awaits successful Build XY-C1, TRX verification and artifact upload; physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Align modem WAN startup checker with staged declaration

- Base main SHA: `53bff866969eeb36203e0a373651186f487a1ae6`; result: THIS COMMIT. Path: `scripts/check_modem_wan_start_status.py`.
- XY-C1 #47968264025 on `76ca0d2` reached and passed the GNU89 modem-start policy binary, then failed at checker line 1125 because it expected `int modem_stop_status = stop_wan_usbnet();`. The errno-preserving WAN teardown intentionally declares the local first, clears errno, and then assigns `modem_stop_status = stop_wan_usbnet();`, preserving the call's errno before aggregation. The same stale assertion remains in current main's checker and would fail XY-C1 #47969509711/#47969592736. Updated the checker to assert the separate declaration, actual assignment, and route-before-modem order.
- No production source changed. Exact-head XY-C1 triggered after this commit is authoritative; previous runs were launched on pre-fix source. WAN teardown regression #47969383669 on `ef746a3` passed after the matching workflow marker correction. Firmware L3 NOT VERIFIED; physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Fix WAN teardown workflow's multiline DHCP gate marker

- Base main SHA: `66d9792966db82baaf8a32c2c06c1a16f7faf844`; result: THIS COMMIT. Paths: `.github/workflows/wan-teardown-stability.yml`, `SESSION_HANDOFF.md`, `dev_log.md`.
- Exact WAN run #47968614592 passed both GNU89 policy binaries (WAN/VIPTV DHCP stop and LAN IPv6 reload) but the Python source contract failed at line 99 with `ValueError: substring not found`. The contract's `dhcp_client_gate` expected a one-line `kill_services_with_pidfiles(NULL, ...)`; current `stop_wan_locked()` actually uses `operation_status = kill_services_with_pidfiles(` followed by a newline and the arguments. Updated the marker to the exact multiline source while retaining the intended DHCP-before-WAN-daemon-before-modem-before-interface-teardown ordering check.
- No production source changed in this follow-up. Exact-head WAN rerun pending; Process inventory and XY-C1 exact-head status must be checked independently. Firmware L3 remains NOT VERIFIED for the WAN source change; physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Align WAN source contract with modem stop status capture

- Base main SHA: `6effef6660e64f34912dba2241139bc8804d0f27`; result: THIS COMMIT. Path: `.github/workflows/wan-teardown-stability.yml`.
- Exact WAN teardown run #47968264058 compiled and ran the GNU89 policy binaries successfully, then failed in the Python source-contract stage because three existing source/order checks still required `stop_status = stop_wan_usbnet();`. The implementation stores that call in `modem_stop_status` before merging it with a prior stop status, so the static contract was stale rather than the regression binaries. Updated all three checks to inspect the actual temporary variable and retained the ordering checks.
- No production source changed in this follow-up. Exact-head WAN rerun pending. Parent XY-C1 #47968264025, Process inventory #47968264068 and NVRAM #47968264154 were still in progress at last poll; AI handoff #47968264564 passed. Main later advanced via RAETH page-lock commit `6effef6`. Physical-router L4 NOT VERIFIED.

---

## 2026-12-07 — Preserve status-precedence errno across WAN teardown recovery

- Base main SHA: `12242ea131c304cd5af5dd2927d355abddc0a46a`; result: THIS COMMIT. Paths: `trunk/user/rc/src/net_wan.c`, `wan_teardown_policy.h`, `tests/wan_teardown_policy.c`, and `.github/workflows/wan-teardown-stability.yml`.
- `stop_wan_locked()` ran compensating `notify_run_detect_internet(2)` after abort, so recovery could replace the initiating teardown errno before `run_wan_stop_under_vpn_lifecycle_lock()` captured it. Preserve errno using the same precedence as `wan_teardown_first_error_status()` (direct stop, protocol snapshot, interface shutdown, callback cleanup), retain the first failed ifdown errno while still attempting all distinct interfaces, and restore the primary errno after monitor resume and lock release. Positive errno statuses remain compatible; errno-less `-1` failures normalize to EIO.
- Added GNU89 policy regressions for multiple interface failures, selected-error precedence, abort/resume precedence and EIO fallback, plus static caller-order checks. No local compiler/runtime test is claimed in this connector-only session. Exact-head WAN/Process/AI and XY-C1 Build/TRX/artifact Actions are pending; physical-router L4 NOT VERIFIED.

---

## 2026-12-08 — Rebuild SQM serialized-lifecycle regression fixture

- Parent main: `9a1ff96bcc8be50bd4f75910fc6ff1e0c1a56761`; path: `trunk/user/sqm-qos/tests/run_lifecycle.sh`.
- Exact SQM lifecycle run #47965446132 on that parent passed the shell syntax gate and `run_status.sh`, then failed inside `run_lifecycle.sh`: malformed duplicated test fragments yielded `grep: Unmatched [` and an empty event count (`Illegal number`). Rebuilt the test as one ordered sequence and replaced fragile regex counting with exact-line `awk` helpers. Coverage includes symlink lock rejection, normal/duplicate/scoped startup, invalid requested/configured interfaces, start/stop lock contention, restart order, failed-stop rollback, and read-only status while locked.
- Local `sh -n /tmp/run_lifecycle.sh`: PASS. Full integration is pending exact-head Actions; no production source changed. On parent `9a1ff96`, AI handoff #47965446190, Process lifecycle inventory #47965446291, Process inventory/lifecycle #47965446172, and XY-C1 host validation #47965446158 passed; XY-C1 Build/TRX/artifact were skipped for test-only changes. SQM production source `1a3ba04` retains L3 Build/TRX/artifact PASS #47962816664; L4 NOT VERIFIED.

---

## 2026-12-08 — Rebuild malformed SQM stop test tail

- Base main SHA: `8d97dc7b6ffff72b07f5dd170741a77c24955712`; result: THIS COMMIT. Path: `trunk/user/sqm-qos/tests/stop_status.sh`.
- Exact SQM lifecycle run #47965186967 failed its shell syntax gate at line 162. The committed fixture still contained one split grep quote and a duplicated script-traversal block; this commit reconstructs the entire suffix after the IFACE status assertion, leaves exactly one complete SCRIPT traversal test, and checks both invalid paths for no shaper execution.
- No product source changed. Exact-head Actions pending after push. AI docs #47965186866 passed on parent; Process inventory #47965186974 was in progress. SQM product source SHA `1a3ba04` remains L3 VERIFIED by #47962816664 (Build/TRX/artifact PASS); L4 NOT VERIFIED.

---

## 2026-12-08 — Make SQM interface traversal assertion effective

- Base main SHA: `75fa52fdcf606c97cdd78107e957ba5b62f8426a`; result: THIS COMMIT. Path: `trunk/user/sqm-qos/tests/stop_status.sh`.
- Review of the fixture repair found that the negative IFACE case cleared its event log after running `stop-sqm`, so the subsequent no-shaper assertion could pass even if a shaper had run. Move the reset before invocation; now the assertion examines only events generated by the rejected path.
- Shell/functional Actions for parent #47965090742 and #47965090606 were still in progress when this follow-up was prepared. Exact-head validation for this commit is pending. No product source changed; production SQM source baseline `1a3ba04` retains L3 PASS #47962816664. L4 NOT VERIFIED.

---

## 2026-12-08 — Repair SQM stop and run regression fixtures

- Base main SHA: `27222ed1bc2e34c57622f2561ae11c448acff118`; result: THIS COMMIT. Paths: `trunk/user/sqm-qos/tests/stop_status.sh`, `trunk/user/sqm-qos/tests/run_status.sh`, `SESSION_HANDOFF.md`.
- Exact SQM push run #47963179607 failed shell syntax at `stop_status.sh:155`: the previous test-only correction left an unterminated `'^STOP` grep string and duplicated the traversal fixture. Rebuilt the negative IFACE/SCRIPT cases with isolated event logs and explicit no-shaper/no-source assertions.
- Exact Process inventory/lifecycle run #47963179381 passed preceding regressions but failed `run_status.sh`: the production coordinator now sources `${SQM_LIB_DIR}/functions.sh` for non-status lifecycle actions, while the test fixture omitted that library. The fixture now extracts the two real validation functions from production `functions.sh`, matching the runtime dependency without replacing production code with a fake no-op.
- No production source changed. Local checkout was unavailable, so no local shell test is claimed; exact-head Actions are pending after this commit. SQM production source baseline `1a3ba04` has L3 evidence from XY-C1 #47962816664 (Build, TRX verification and artifact upload PASS). Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Repair SQM stop regression shell syntax

- Concurrent commit `1a3ba0432a7d7fb811cec1438402ea2244936cb8` added SQM lifecycle status propagation and path-traversal regressions. Exact SQM workflow #47962816751 failed its shell syntax gate before running the regression because `stop_status.sh` split the literal `'^STOP$'` grep pattern across two lines, leaving an unterminated quoted string (line 140).
- Corrected the assertion to `! grep -q '^STOP$' "$EVENT_LOG"`; no production shell code changed. Exact SQM workflow rerun required.
- The concurrent source commit's Process inventory #47962816686 and firmware build #47962816664 were pending at last poll; L3 not claimed.

---

## 2026-12-07 — Make AliDDNS empty-cmdline source contract semantic

- Exact API transport run #47962066778 passed shell, CA and HMAC regressions but its source contract still failed: the first checker correction compared a multiline block without preserving the function body's leading tab indentation.
- Replaced that brittle literal block comparison with explicit checks for the empty-cmdline guard, stable-generation helper call and a following `return $?` in source order. This retains the invariant without depending on incidental whitespace.
- XY-C1 #47961420683 for source `28338e5b2a183472e70513b6809c773ed7d69ad6` was still in Build XY-C1 at the last poll; L3 remains pending.

---

## 2026-12-07 — Align AliDDNS keeper source contract with malformed-argv revalidation

- Concurrent source commit `28338e5b2a183472e70513b6809c773ed7d69ad6` hardened malformed/empty keeper cmdline handling: malformed samples are no longer treated as definite non-matches until UID and procfs start-time confirm the same PID generation. A regression injects PID reuse during malformed-byte sampling.
- Exact AliDDNS API transport run #47961420652 passed shell/preflight and HMAC regressions, then failed only the static source contract because it still required the prior bare `[ -n "$aliddns_process_args" ] || return 1`. The implementation correctly calls `aliddns_keeper_nonmatch_status()` in that empty-cmdline branch. This checker change now requires the complete revalidation call and return propagation.
- Process lifecycle inventory #47961420627, Process inventory/lifecycle #47961420590 and HTTPD security #47961420567 completed successfully. XY-C1 #47961420683 was still building at the last poll; exact AliDDNS validation is pending until the corrected API contract and firmware Build/TRX/artifact complete.

---

## 2026-12-07 — Correct DHCPv6 startup readiness source-contract boundaries

- Exact WAN DHCP callback run #47720266480 on `fed9ca408edae62aa60c668694d2e03575e739a6` passed the DHCPv6 callback-generation GNU89/ASan/UBSan regression and preceding source checks, then failed only the static start-readiness assertion. The checker selected the inner postcondition `if (start_status != 0)` as the outer recovery gate and searched the wrong interval for `client_stop_required = 1`.
- Corrected the checker to identify the nested readiness-failure branch, its stop-required assignment, and the subsequent outer recovery gate independently. No production C code changed; exact-head WAN DHCP rerun is required.
- The DHCPv6 daemon-readiness production source passed XY-C1 #47720266545 on `fed9ca408edae62aa60c668694d2e03575e739a6`. NFS production source `954c35bfd51099067c8f4f97dd43e7aa0d3a6e8d` has passed exact XY-C1 #47958256580, including Build XY-C1, TRX verification and artifact upload. NFS L3 is verified; physical-router L4 remains unverified.

---

## 2026-12-07 — Record exact-head NFS consumer checks and XY-C1 state

- Exact main `3da4c7557d6dd9becc126668d64573c48e2430e9`: NFS #47958536799, HTTPD #47958934769, USB storage #47958934980, AI handoff #47958934968, workflow-size #47958934858, storage syntax #47958935118, MiniUPnP UDP/NFQUEUE/select and 802.1x all passed.
- XY-C1 #47956529551 completed Build, TRX verification and artifact upload for source `e90a47a985f7c3e9250cf65115261c5d269c528d`; this verifies L3 for the Samba/Optware production tree.
- XY-C1 #47958256580 for NFS production source `954c35bfd51099067c8f4f97dd43e7aa0d3a6e8d` passed all host gates and was in Build XY-C1 at last poll. TRX/artifact remain pending; NFS L3 is not claimed. Physical L4 remains unverified.

---
## 2026-12-07 — Align NFS restart caller contracts with errno capture

- The NFS source change now stores `stop_nfsd_locked()` into `status` before branching, so it can snapshot the primary errno before log/unlock cleanup. Exact NFS run #47958536799 on `8a86791107dd08863dc1645a3f9d926d05f6e3e3` passed all shell, GNU89 IPv4/IPv6, service-wait and source-order checks.
- Two pre-existing caller-graph gates still searched for the former inline `if (stop_nfsd_locked() != 0)` spelling. The static assertions now anchor the captured-status assignment while preserving ordering; exact HTTPD #47958934769 and USB storage #47958934980 on `3da4c75` passed all steps.
- XY-C1 #47958256580 on exact NFS source SHA `954c35bfd51099067c8f4f97dd43e7aa0d3a6e8d` completed Build XY-C1, TRX verification and artifact upload successfully. L3 is verified for the NFS source fix. The earlier XY-C1 #47956529551 passed Build/TRX/artifact for the separate Samba/Optware source tree `e90a47a985f7c3e9250cf65115261c5d269c528d`.
- Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Preserve NFS operation errno across storage-lock cleanup

- Public NFS stop/start/reload/restart wrappers released the shared storage lock after failure without preserving operation errno. Lock-release cleanup and diagnostic logging could replace the actual NVRAM, exports, mount-inventory or daemon error returned to RC callers. The start/reload helpers also logged failed exports/daemon commands before restoring errno.
- Added a tested errno-normalization policy (EIO fallback), snapshots before diagnostics and storage-lock release, and restore-before-return handling for all four public wrappers and inner start/reload helpers. The NFS workflow enforces caller error-capture/log/unlock/restore ordering.
- Exact NFS run #47958256962 on `954c35bfd51099067c8f4f97dd43e7aa0d3a6e8d` passed the shell syntax/lifecycle, GNU89 IPv4/IPv6 export-policy and service-wait tests, then failed only the source-contract step with an `IndentationError` in the newly inserted Python assertion. This commit corrects that indentation; exact-head rerun is pending. XY-C1 #47956529551 on production source `e90a47a985f7c3e9250cf65115261c5d269c528d` has now completed Build, TRX verification and artifact upload successfully. That L3 result covers the Samba/Optware production tree, not the later NFS source change. No local compiler or physical-router L4 is claimed.

---

## 2026-12-07 — Refresh cross-session handoff after verified service fixes

- Refreshed the handoff checkpoint from stale main `547278c` to exact main `068f326cc65c77a9c18fcfccd134c2bf5287447b`. Added the verified ZeroTier, AdGuardHome, Samba and Optware slices and corrected exact-head host CI outcomes.
- Current-head 068f Actions: USB storage #47956780471, workflow-size #47956780378, storage syntax #47956780852, AI handoff #47956780269, HTTPD #47956780287, MiniUPnP UDP #47956780267, NFQUEUE #47956780409, select #47956780346 and 802.1x #47956780479 all SUCCESS.
- XY-C1 #47956529551 on production source `e90a47a985f7c3e9250cf65115261c5d269c528d`: Build XY-C1, TRX verification and artifact upload all completed SUCCESS; L3 is verified for that production tree (Samba/Optware), not for the later NFS source change.

---
## 2026-12-07 — Align storage caller graph with atomic Optware defaults

- Exact USB storage run #47955869486 on `78d7c4aba05ec26195b29e62b6fc78a828440158` passed the preceding storage checks, then the whole-caller-graph contract failed on two obsolete assertions requiring the removed pathname prechecks for `/opt/etc/profile` and `authorized_keys`.
- Replaced those assertions with checks for the exclusive staged default publisher, mode 0600 for `authorized_keys`, and absence of the old direct redirection/copy/chmod paths. Exact USB storage run #47956780471 on `068f326cc65c77a9c18fcfccd134c2bf5287447b` passed the entire job, including target BusyBox ash and whole caller-graph checks.

---

## 2026-12-07 — Correct Samba errno contract checker argument spelling

- Exact Samba run #47956529544 on `e90a47a985f7c3e9250cf65115261c5d269c528d` passed the GNU89 transaction regression and the earlier source gates, then the new first-error checker failed because its compact-call expectation omitted the underscore in `release_status`.
- Corrected only the checker token to match the production call. Samba run #47956731475 on validation descendant `ae5b833cc62612fd5acb698a987f498ad37c2dd2` passed all steps, including the GNU89/Werror transaction test and first-error source contract.

---

## 2026-12-07 — Preserve Samba operation errno across lock cleanup

- Source review found that a failed close of the Samba transaction-lock descriptor could overwrite an earlier WINS or full Samba startup error before the shared account-lock cleanup captured `errno`.
- Added a tested status-merging policy: an operation error wins over later cleanup errors; a lock-release error is returned only when the operation succeeded; missing errno values normalize to EIO. Both `start_wins()` and `run_samba()` now snapshot the operation errno at their cleanup boundary and restore the merged result after diagnostics and lock release.
- Added GNU89 regression cases for primary-error precedence, errno-less failures, cleanup-only failure and success. The Samba durability checker now requires both caller ordering contracts.
- Samba run #47956731475 passed all steps on validation descendant `ae5b833cc62612fd5acb698a987f498ad37c2dd2`; its GNU89/Werror test compiled and executed the errno-precedence cases. XY-C1 #47956529551 on production-source SHA `e90a47a985f7c3e9250cf65115261c5d269c528d` reached Build XY-C1 and remained in progress at last check, with TRX/artifact pending. No local compiler or physical-router L4 is claimed.

---

## 2026-12-07 — Align Optware lifecycle contract with the two new atomic defaults

- Exact Process run #47955869541 on `78d7c4aba05ec26195b29e62b6fc78a828440158` passed all Optware shell regressions, then the static contract failed because it still expected four `optware_lifecycle_create_default_file` callers.
- The profile and owner-only `authorized_keys` publishers added in the parent commit bring the real call-site count to six. Updated the checker count only; production code and runtime tests are unchanged.
- Exact-head Process rerun pending.

---

## 2026-12-07 — Publish Optware profile and SSH defaults without path-truncation races

- The root Optware mount script still validated `/opt/etc/profile` and then used `cat >` to create it, leaving a check-to-redirection race where a symlink swapped into the leaf could redirect a root write. The same caller validated `authorized_keys`, then used `cp -f` followed by a separate `chmod`, exposing a truncate-through-link window and a non-atomic publication.
- Both defaults now use `optware_lifecycle_create_default_file`, which stages on the Optware filesystem and publishes with exclusive no-overwrite semantics. The helper accepts mode 600 for SSH credentials; existing regular user files remain untouched and unsafe leaf types fail closed.
- Extended the helper regression to assert owner-only mode 600 and the content of a staged credential file. Extended the Optware security checker to reject the old direct profile redirection/authorized_keys copy patterns and require the hardened call sites.
- Parent main: `6322ff9a63a14824d48c538aa9243e8606976bc6`. Process inventory run #47956529559 and USB storage/BusyBox ash run #47956780471 passed the updated helper/caller regressions.

---

## 2026-12-07 — Preserve restrictive directory modes with pinned tar descriptors

- Review of the descriptor-pinned extractor found a compatibility edge: creating an archive directory directly with mode 000 and then opening it read-only can fail for an unprivileged tar caller before the inode is pinned.
- New directories are now created with temporary owner read/write/search access while the process umask is saved and restored. The extractor immediately opens the new entry with `O_DIRECTORY|O_NOFOLLOW`, then applies either the archive mode or the historical `mkdir(mode) & ~umask` effective mode through the pinned fd. Existing directories are not widened.
- Added an integration regression that extracts a mode-000 directory as the ordinary test user and verifies the final mode. The static checker pins the temporary access and umask restoration contract.
- No local compiler or BusyBox execution is available in this connector-only session. Exact-head tar, storage/MTD, HTTPD and XY-C1 checks must establish the result.
- Parent main: `547278c6f8d3a3a195c461872ba5cf9d941e4475`.

---

## 2026-12-08 — Restore roadmap below the handoff size limit

- AI handoff run #47954040550 on `547278c6f8d3a3a195c461872ba5cf9d941e4475` failed its size guard: `REFACTOR_ROADMAP.md` was 131305 bytes versus the 131072-byte hard limit, a 233-byte overrun. The documented source state remained intact; the BusyBox archive matrix row had grown during validation reconciliation.
- Shortened only that row while preserving descriptor-pinned extraction status and exact tar/MTD/HTTPD host evidence. No source code changed.
- HTTPD security #47954040301 and workflow file-size guard #47954040172 passed on `547278c`. AI docs must be rechecked on this exact correction commit.

---
## 2026-12-08 — Align HTTPD archive gate with descriptor-pinned extractor

- Exact-head HTTPD security run #47953667579 on parent `527c8da744cd5c40805210bfc5099854606b246b` reached the embedded Python source gate and failed with `ValueError: substring not found`: its BusyBox tar assertions still looked for the removed `bb_archive_path_has_unsafe_component`, pathname `link()` and `lstat` walk. This was a stale consumer contract, not a reported HTTPD runtime regression.
- Updated the HTTPD workflow gate to require the new pinned member/source parent descriptors, `openat`/`unlinkat`/`linkat`/`*at` metadata operations, `O_NOFOLLOW`, and the parent-swap/missing-parent regression cases. No product source changed.
- On the same lineage, MTD storage run #47953667500 and AI handoff #47953667422 passed after the MTD checker alignment. Exact tar #47953250629, USB storage #47953250724 and NVRAM #47953250699 passed on `0847e38`. HTTPD and AI exact-head runs for THIS commit remain to be checked; no L3/L4 claim.

---
## 2026-12-07 — Update MTD restore contract for pinned tar paths

- USB/MTD failure-injection run #47953250707 exposed a cross-module static contract still requiring the removed `bb_archive_path_has_unsafe_component` lstat helper. This is not an MTD runtime failure: all preceding MTD close, geometry, JFFS2, dump, unlock, and destructive-ioctl regressions passed; the checker failed when its archive guard assertion referenced the superseded API.
- Updated `scripts/check_mtd_storage_save.py` to require component-wise no-follow directory opens, anchored create/unlink/hardlink operations, and the new deterministic parent-swap and missing-parent unit tests. No MTD production code changed.
- Parent main: `0847e38a51b15fae4dace6fd01e7148ae04583af`.

---

## 2026-12-07 — Fix compiler-clean declarations in tar race test

- The exact-head tar Action #47953015417 now passes the production source-contract checker and reached the ASan/UBSan safe-extraction unit compile. It failed only because the new deterministic test used `rename()` without including `<stdio.h>` and retained one unused local `struct stat`, with `-Werror` enabled.
- Added the declaration header and removed the unused variable. No production code changed.
- Parent main: `8c2dc325c56931ded263c2e819eac3db9178c686`.

---

## 2026-12-07 — Align tar SELinux checker with the descriptor-based cleanup label

- The first exact-head BusyBox tar CI run #47952825181 passed the extended-header size regression but stopped in the static source checker before compiling the new extraction helper. Its SELinux cleanup assertion still searched for the old empty-statement spelling `ret: ;`; the refactored function retains the same reset path under a normal C label. Updated the checker to anchor on `ret:` without assuming the obsolete syntax.
- No production code changed in this follow-up. The exact-head host regression is expected to proceed to compilation and the pinned-parent race test on the next push.
- Parent main: `d3dc0f34807b898d3a72f677d1e29731a244aea3`.

---

## 2026-12-07 — Pin BusyBox tar extraction operations to directory descriptors

- Fixed a privileged archive-extraction TOCTOU: the previous `lstat` path walk allowed missing parents, then later used path-based `mkdir`, `unlink`, `open`, `link`, `symlink`, `mknod`, and metadata calls. A concurrently replaced parent could therefore redirect a root extractor through a symlink after validation.
- Replaced the check-then-use path walk with component-by-component `openat(O_DIRECTORY|O_NOFOLLOW)`. Missing leading directories are created with `mkdirat` and immediately reopened with no-follow flags. All member creation, overwrite, hardlink, and parent-relative metadata operations now use pinned directory descriptors; regular files and directories receive owner/mode/time updates through their open descriptors.
- Preserved root-directory metadata suppression, symlink-target validation, hardlink-to-symlink behavior, overwrite unlink semantics, quiet-extraction failure handling, SELinux creation-context reset, and RPM-style same-directory rename publication.
- Added deterministic race regression: open a member parent, rename it, replace its old path with a symlink to an outside victim directory, then prove unlink/create operations remain inside the pinned original directory. Also covers missing-parent creation, existing symlink/non-directory parents, symlink/hardlink overwrite behavior, dot-directory aliases, and target validation.
- Host unit compilation and full BusyBox/tar integration are delegated to `.github/workflows/busybox-tar-extended-header.yml`; target firmware build and exact-SHA Actions are pending. No local compiler, target build, or physical router test was run in this step.
- Parent main: `7bfbb3150a747b980eae6e9e573b98466c429c2f`.

---

## 2026-12-08 — Repair USB modeswitch bounds CI harness

- Exact-head USB modeswitch run #47952057676 on source SHA `bab63ed4eee5d06f552f7e17f302a6eccd6cee1f` failed before the regression compiled: the workflow emitted doubled shell continuation backslashes and the linker reported `cannot find \\`. The C policy regression had already passed locally under GNU89/ASan/UBSan; the Actions test itself did not execute.
- Correct the workflow to use single shell continuation characters and replace the Python source check's escaped-newline event parser with explicit event-section boundaries. Keep the original argument fix/test unchanged.
- The exact-head AI handoff check #47952057729, workflow-size guard #47952057672, HTTPD #47952057717 and Process inventory #47952057866 passed on the source SHA. NVRAM audit #47952057853 was still pending at this checkpoint. Full target build and hardware L4 remain unverified.

---
## 2026-12-08 — Restore required handoff section heading

- The exact-head AI handoff documentation rerun #47951374512 on `5acee14ef934c193302b5bf6fbe8c0fbaff37faf` found a second contract violation: `SESSION_HANDOFF.md` must contain the exact heading `## Current repository state`; it had been changed to `# Current repository state`. The previous case-sensitive `Before context exhaustion` repair is retained.
- Restore the required heading and update the handoff's first action to inspect this exact rerun. No product source changed.
- Local validator execution remains unavailable in this GitHub-only session. Exact-head AI documentation validation on THIS COMMIT is pending.

---

## 2026-12-08 — Restore the exact cross-session handoff contract token

- The exact-head AI handoff documentation run #47950576948 failed on main `c3e28830221f21e1e5780e4defd5a5fcd4e51c30`. The validator requires the case-sensitive phrase `Before context exhaustion`; the live handoff used lowercase `before context exhaustion`. The checkpoint itself and all other inspected contract wording were present.
- Restore the exact token and record the specific failed run as the first next-session gate. This is a focused governance/CI repair; no product source changed.
- No local checkout or local validator execution was available in this GitHub-only session. The exact-head AI handoff rerun triggered by THIS COMMIT is pending; hardware L3/L4 are not inferred.

---

## 2026-12-07 — Execute Entware bootstrap regression under firmware ash

- The HTTPS bootstrap policy regression was covered by the host-shell Process workflow, while the storage workflow built the exact firmware BusyBox 1.24.2 and exercised adjacent Optware lifecycle scripts without running the bootstrap helper itself under ash.
- Allow the test harness to receive a pre-created private temp directory (the target image intentionally lacks `mktemp`), then run syntax checks and the full bootstrap regression with the built BusyBox ash binary. Add both bootstrap source/test paths to the storage workflow's push and pull-request filters and pin the target-shell invocation in the static checker.
- This extends compatibility validation; it does not alter production behavior. Exact-head Process and storage-hotplug Actions pending; no local BusyBox build performed.

---

## 2026-12-07 — Pin the PID-specific Entware staging regression

- Corrected a test-generation quoting error from the initial stage-name fix: the generated case pattern and static-checker token had each collapsed `$$` to a single literal dollar. The production helper already emitted the intended process ID, but the regression would have rejected it and the checker would not have pinned it correctly.
- Preserve both dollar characters explicitly and have the static checker validate the regression pattern as well as the production candidate expression.
- Parent main: `f7144ebc70a45bd3da461494f473b5eddc185d68`. Exact-head Process and XY-C1 Actions pending.

---

## 2026-12-07 — Make Entware bootstrap staging unique per process

- Fixed a PID interpolation typo in the bounded private-stage allocator: every invocation previously contended for the same sixteen predictable `/tmp/entware-bootstrap.stage.$.<attempt>` names instead of getting a process-specific namespace. Concurrent bootstrap attempts could exhaust the shared candidate set even when each invocation needed only one directory.
- Include `$$` in each candidate name while retaining exclusive `mkdir`, mode 0700, the sixteen-attempt bound, and cleanup path restrictions.
- Extend the shell regression to require the allocated path to contain the current shell PID; extend the static checker to pin the implementation. Existing Process and XY-C1 workflow path filters already cover the helper/test/checker.
- Parent main: `97afba6672a34eab2b20935a1a34c6d8f097cea7`. No local target-shell test or firmware build performed in this step; exact-head Actions pending.

---

## 2026-12-07 — Bind ZeroTier checksum contract to the importer

- Exact-head ZeroTier run #47948038716 passed shell syntax and the full bounded lifecycle suite, including both new same-inode mutation regressions, but its static contract failed because the two MD5 source assertions were accidentally placed against the separate NVRAM payload publisher body instead of `zerotier_import_planet_file()`.
- Move those assertions to `planet_import_body`; this is a checker-only correction, not a source or regression change.
- Failed run: `e5d761fe26e7fb7c38ebe26749dfd5c579365b90`. New exact-head contract rerun pending. Firmware L3 remains separate.

---

## 2026-12-07 — Use BusyBox MD5SUM for sub-second ZeroTier upload race detection

- The first content-version fence used BusyBox `stat %y/%z`. Source review confirmed BusyBox 1.24's `human_time()` prints timestamps at whole-second precision, so an equal-size write in the same second could evade the check.
- The XY-C1 BusyBox configuration has `CONFIG_MD5SUM=y` and `CONFIG_CMP`/`CONFIG_CKSUM` disabled. Replace the coarse timestamp comparison with the configured `md5sum` applet while retaining device/inode/link-count/owner checks for leaf replacement.
- Tighten the copy-race regression to change `upload-content-v1` to equal-length `upload-content-v2`, exercising a same-size update without relying on timestamp granularity. Static checker now requires the target-available checksum path.
- Parent main: `ca88282f5722d17d2fd428a1824b82be336d22b1`. Exact-head ZeroTier and XY-C1 Actions pending; no local target run or firmware build was performed in this step.

---

## 2026-12-07 — Detect in-place ZeroTier planet writes across snapshot copy

- The prior upload fence compared only device/inode/link count/owner. That protected atomic leaf replacement, but a writer could modify the same inode while `cp` built the private snapshot; it could also write a newer same-inode upload after the snapshot and have privileged cleanup unlink it.
- Capture source size/mtime/ctime together with leaf identity. Recheck immediately after `cp` so mutation during copy aborts and rolls back. After a successful copy, continue importing the private snapshot, but compare the complete source version before cleanup and preserve any later same-inode write or replacement for the next import.
- Add caller regressions for mutation during copy (abort, retain upload, preserve last-good file/NVRAM) and mutation after snapshot (commit the captured version but preserve the newer source). Extend static workflow contract.
- Parent main: `f047aca00553be64920dc59f810816c5d07b8b81`. Exact-head ZeroTier Actions pending; no local shell tests or firmware build were run. Firmware L3 and hardware L4 remain unverified.

---

## 2026-12-08 — Publish NFS recovery-table resets without following aliases

- `func_start()` directly redirected into `etab`, `rmtab` and `xtab`. A pre-existing symlink could make privileged startup truncate an unrelated file; a hard link could truncate another pathname to the same inode.
- Stage each empty state file in a private sibling directory and atomically rename it into place using the firmware's BusyBox `mv -T` implementation. Reject symlink/non-regular leaves and hard-linked files, snapshot existing identity and recheck before publication. The previous state survives preflight or staging failures.
- Add caller regressions for symlink and hard-link aliases, verifying that the aliased sentinel stays intact and startup fails closed; extend the NFS Actions source contract.
- Parent main: `1eb772b3277e23868708174f9e5816dcc6287833`. NFS lifecycle Actions #47945571934 PASS on exact source SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`, including shell syntax, start/reload regression, export ACL and service-wait tests. Current XY-C1 #47945571375 is still building on that same source SHA; Build/TRX/artifact are not yet verified. No local tests/builds were run; physical-router L4 remains unverified.

---

## 2026-12-08 — Preserve replacement uploads during ZeroTier planet import

- `zerotier_import_planet_file()` staged an uploaded planet and committed matching file/NVRAM values, then unconditionally removed the original pathname. A newer upload that replaced that leaf during the flash commit could be deleted by privileged cleanup.
- Snapshot device/inode/link-count/owner identity, recheck after the private snapshot and before NVRAM commit, then check again immediately before unlink. A pre-commit replacement aborts and rolls back; a post-commit replacement is preserved for the next import. In-place content mutation continues to import only the private snapshot.
- Add caller regressions for a leaf replacement during Base64 snapshotting and a newer upload arriving during NVRAM commit. Check prior state/rollback in the first case and verify the replacement survives in the second.
- Parent main: `daedc71231f9c4e213502bfda0c6baadad221956`. ZeroTier lifecycle Actions #47944637220 PASS on exact source SHA `1eb772b3277e23868708174f9e5816dcc6287833`, including the two new upload-leaf race regressions. Firmware L3 awaits the later current-source run; physical-router L4 remains unverified. No local shell tests/builds were run.

---

## 2026-12-08 — Stage OpenVPN TLS Auth and TLS-Crypt v2 secret keys atomically

- `make_ta_tc2()` previously let OpenVPN write directly to the final `ta.key` / `stc2.key` path. A process termination or power loss during generation could leave a non-empty truncated key that later startups treat as a valid existing key.
- Generate each new static secret in an exclusive private sibling directory, require non-empty output, set mode 0600 before publication, revalidate the destination identity, and publish using target-only rename. A concurrently created destination is retained; failed/partial output is removed with the stage.
- Add caller-level regressions for partial generator output and a destination replacement during generation, asserting the raced file survives and no certificate staging directory leaks.
- Parent main: `176ed084630dbc512c89303c05976584b331fa5e`. OpenVPN certificate workflow #47943429362 PASS on exact validation SHA `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`, covering CSR identity, partial generator output and raced destination replacement. Current firmware L3 is being rechecked by XY-C1 #47945571375 on product-source SHA `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. No local tests/builds were run. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 — Preserve OpenVPN signing-request identity during certificate publication

- `sign_cert()` validated the caller-supplied CSR, ran OpenSSL, then unconditionally removed the original pathname. A CSR leaf replaced while signing could therefore be deleted by the privileged cleanup even though it was not the request that had been validated.
- Snapshot the request's device/inode/link-count/owner/mode/size/timestamp identity before signing. Recheck it after OpenSSL before publishing the generated certificate, and again immediately before unlink. A changed request aborts publication while preserving the last-good certificate; a later replacement is preserved and reported rather than removed.
- Add a caller-level fake-OpenSSL race that replaces the CSR during signing. The regression requires the replacement content to survive, the last-good certificate to remain unchanged, and the private stage to be cleaned.
- Parent main: `9a236446c818c470b82751755c774d19aab0743b`. Exact-head OpenVPN certificate Actions and XY-C1 firmware-input/build/TRX/artifact validation are pending for the resulting source SHA. No local shell tests or firmware build were run in this GitHub-only session. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 07:04 CST (UTC+8) — Align FRP checker with the caller-level directory-race regression

- Exact-head FRP run #47940362029 on `6a3c45e9ae765d56f1f89821e48b46a001f9b367` ran every shell syntax check and functional regression successfully, including `Run FRP managed crontab regression`. It then failed only in `scripts/check_frp_lifecycle.py`: the generic marker list required the literal phrase `target directory race`, while the strong exact marker `FRP crontab publisher rejects a directory race: PASS` and the production `mv -fT` assertion were already present.
- Remove the redundant generic phrase from the checker list; retain the exact caller-level PASS marker and exact `mv -fT "$frp_cron_tmp" "$frp_cron_file"` source contract. No production code or regression behavior changes in this checker-only repair.
- On parent SHA `6a3c45e9ae765d56f1f89821e48b46a001f9b367`: AI handoff #47940362035 PASS; Process inventory/lifecycle #47940362154 SUCCESS; FRP #47940362029 FAIL only at the stale checker marker above. XY-C1 #47940362230 remains IN_PROGRESS during cache setup; RWFS checks, Build, TRX verification and artifact upload are still pending. Exact-head FRP rerun and XY-C1 completion remain required; L3 is not claimed.
- This GitHub-only session did not execute shell tests locally. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 07:00 CST (UTC+8) — Reject FRP watchdog publication into a raced directory

- `frp_manage_watchdog_cron()` validated that the crontab leaf was absent or a safe regular file, but published its private staged entry with plain `mv -f`. A directory appearing at the leaf between validation and rename is treated as a destination container: the command can return success after moving `entry` inside the directory, leaving the watchdog absent at its configured path.
- Use BusyBox-compatible `mv -fT` for the final publication. Add a caller-level race regression that creates a directory at the crontab leaf inside the injected `mv` immediately before the real command; require failure, no nested `entry`, an empty surviving directory, and no leaked private stage. Pin both the exact target-only source invocation and the regression marker in `check_frp_lifecycle.py`.
- Parent main: `e31fc31243ee16069dddafebde8fa23dca96fcb0`. AI handoff #47939448753 passed on the parent. Storage hotplug #47939449015 completed SUCCESS after the entry timestamp; its exact-head Optware/BusyBox checks passed. XY-C1 #47938650432 remained in progress on product-source SHA `d00fd1c23afac201f87169f303d71e0ad11a7bba`; Build/TRX/artifact were not yet all confirmed. Exact-head FRP and XY-C1 actions for this source change are required.
- This GitHub-only session did not execute the shell regression locally. Do not claim an FRP test pass until the exact-head workflow completes. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:55 CST (UTC+8) — Repair Optware teardown contract and rotate the development log

- Base main: `d00fd1c23afac201f87169f303d71e0ad11a7bba`; resulting commit: THIS COMMIT (resolve on next recovery).
- The exact-head Storage hotplug run #47938650343 passed the Optware startup/teardown syntax and functional regressions, including the BusyBox 1.24.2 ash run, but its final whole-caller source contract failed with `ValueError: substring not found`: the workflow still searched for `rm -f "$localtime_link"`, while teardown now calls `optware_lifecycle_restore_host_localtime`. Update the workflow to assert atomic home-link restore ordering, backup-based localtime restoration, and the new preservation/retry regressions.
- Exact Process inventory/lifecycle #47938650435 completed SUCCESS on `d00fd1c23afac201f87169f303d71e0ad11a7bba`, including Optware and RWFS steps. XY-C1 #47938650432 is still IN_PROGRESS: RWFS integration passed; Build XY-C1 is running; TRX verification and artifact upload are pending. AI handoff #47938650285 failed solely because the root log reached 120 records; this commit archives the oldest 100 as part-067 and retains the newest 20.
- Product source is unchanged in this CI/governance repair. No local tests were run in this GitHub-only session. Storage and AI handoff exact-head reruns for this commit are required; L3 awaits Build, TRX and artifact success on the exact production-source SHA. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:49 CST (UTC+8) — Preserve the original host localtime across Optware lifecycle

- The host timezone path was atomically replaced with `/opt/etc/localtime`, but failed-setup rollback and normal teardown removed `/etc/localtime` instead of restoring its pre-mount file or symlink. When the Optware source was an Entware-managed symlink (which startup deliberately leaves alone), teardown still unconditionally deleted the untouched host path.
- Add a stable same-directory `.optware-backup` for an existing regular file/symlink and an exclusive `.optware-absent` marker for an originally missing path. Recover interrupted prior transactions before a new mount, restore the original entry on failed setup and only after confirmed unmount, and leave unmanaged localtime entries untouched when no Optware state exists. Backup paths remain in tmpfs `/etc` for the lifetime of the mount and are shared across separate mount/teardown processes.
- Add regressions for symlink-object preservation, initially absent paths, failed mount rollback, normal teardown, failed restore retry, and unmanaged localtime preservation. Static contracts pin the save/restore helpers and both caller paths.
- Parent main: `6e0624e17d19059f86cca2f3a462a7df1606f538`. Exact-head Storage hotplug #47937285239 had all Optware host and firmware BusyBox 1.24.2 ash steps PASS; its deferred child-result step was pending. Process inventory/lifecycle #47937285150 had its Optware shell/checker step PASS and RWFS checks pending. No local tests were run; exact-head CI is required for this transaction. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:44 CST (UTC+8) — Keep Optware rollback test doubles active

- Exact-head Storage #47936823281 and Process #47936823235 failed in `optware_lifecycle_startup.sh` after the prior home-link regression was added. The test re-sourced the production helper immediately before the new injected-rename case, overwriting its `optware_lifecycle_umount_opt()` stub; the test then invoked real `umount /opt` and failed because the fixture has no mounted `/opt`.
- Move the helper reload after the injected rollback case so the test retains its mocked swap/unmount/lock functions; reload still occurs before subsequent updater assertions. This corrects the regression harness, not production behavior.
- Exact SHA `752f0baa714a71aee38cc23138d249450c7dd448` has Process and Storage runs in progress, with XY-C1 at firmware Build when last checked. The `ln -sT` staging-race correction and this mock-order repair require fresh exact-head validation. No local test was run; L4 remains NOT VERIFIED.

---

## 2026-12-08 06:43 CST (UTC+8) — Reject directory races at the Optware host-link staging path

- The shared host-link publisher used plain `ln -s` for its predictable PID-scoped sibling stage. A directory created after the absence check could be treated as a destination container; the subsequent rename could publish that directory instead of the intended symlink.
- Switch stage creation to BusyBox-supported `ln -sT`, matching the existing service-hook publisher. Add a deterministic injected staging-directory race and pin the target-only invocation and regression marker in the static contract.
- Parent main: `d8fbae275b164683f21d368fb789102ef7cf58c9`. Its exact-head Process, Storage and XY-C1 runs had been dispatched but were queued/in progress at last inspection; no results are carried forward here. This GitHub-only session did not execute local tests. Exact-head regression and firmware validation are required; hardware L4 remains NOT VERIFIED.

---

## 2026-12-08 06:40 CST (UTC+8) — Publish Optware home link without destructive unlink

- `opt-mount.sh` removed `/home/admin` before creating its replacement and then used `ln -sf` without target-only semantics. A failed link operation could discard the previous host entry; a destination directory appearing between unlink and link could make BusyBox create the link inside that directory and falsely report success.
- Generalize the existing same-directory staged publisher as `optware_lifecycle_publish_host_link()`. Use it for initial `/home/admin -> /opt/home/admin` publication and for rollback to `/home/root`; set the changed flag only after successful publication. A failed rollback rename now preserves the existing link and reports rollback failure instead of unlinking it.
- Add startup regression coverage for directory-valued home targets and injected rollback rename failure; extend the semantic source contract to require atomic caller use and forbid remove-first replacement. Exact-head parent evidence: Storage hotplug #47936105880 PASS, including the firmware BusyBox 1.24.2 ash Optware startup/teardown regressions; Process lifecycle Optware step #47936106503 PASS (the broader Process workflow was still running). AI handoff #47936106114 PASS. XY-C1 #47936105929 is still IN_PROGRESS before Build, so no L3 claim.
- Parent main: `c1c9793974c1fd3a7813a958d5a0b10d78b6aaaa` (the intervening RWFS/UBI erase-safety commit is retained unchanged). This GitHub-only session did not execute local tests. Exact-head Process, Storage and XY-C1 Actions for this commit must be checked; L4 remains NOT VERIFIED.

---

## 2026-12-08 06:34 CST (UTC+8) — Scope Optware host localtime staging by process

- `optware_lifecycle_publish_localtime_link()` used the same literal `.optware-link.$` staging path for every invocation. A stale path or concurrent caller could block a later mount's timezone publication. Scope the sibling stage to the shell PID (`.$$`) to match the existing Optware host-link publisher convention.
- Extend the startup regression with a stale legacy-name sentinel, and verify rename-failure and raced-directory cleanup against the PID-scoped staging path. The static source contract pins the process-scoped name and regression marker.
- Parent main: `24ba334e73a76d191cf81d7b0d85d86c76e2380b`. No local checkout/test execution is available through this GitHub-only session. Exact-head Process lifecycle, Storage hotplug and XY-C1 push Actions must validate this commit; prior XY-C1 #47934652422 is still IN_PROGRESS at Build on the parent SHA and does not validate this correction. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Publish Optware host localtime link with atomic rename

- `opt-mount.sh` called `ln -sf /opt/etc/localtime /etc/localtime` directly. BusyBox `ln` can interpret an existing/raced destination directory as a container when `-T` is absent, and `-f` unlinks the previous destination before the symlink syscall succeeds. This leaves the host timezone path with weaker destination semantics than the already-hardened Optware service-link and teardown publishers.
- Added `optware_lifecycle_publish_localtime_link()`: create the symlink beside the destination, then publish using BusyBox `mv -fT`; a failed rename removes only its private stage and leaves the previous host timezone file intact. The mount caller now uses this helper only for a regular or legacy-missing Optware source; managed symlinks remain untouched.
- Added regression cases for successful replacement, injected rename failure preserving the last-good file, and a directory created at the destination between staging and rename. The static checker pins same-directory staging, `mv -fT` and production-caller use. Exact-head Process/Storage/XY CI for this commit remains pending; no L3 claim. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Make Optware checker helper slicing delimiter-independent

- Review of the checker-only commit `4e6bb05aa56e88aa635702615dda05fa628b62e9` caught that its Python string searched for a double-escaped newline delimiter; the next exact-head run was still in progress, so no result was assumed. Replaced that search with the stable following helper comment, preserving bounded extraction without newline-escape ambiguity.
- The previous exact-head 653 process job #47933380827 had all Optware shell regressions PASS, including the tri-state Entware timezone symlink cases, and failed only at the checker NameError from the undefined `function_body`. Exact-head Process run #47933931693 for the first checker repair is in progress at last poll; this commit triggers a fresh run that must be checked.
- XY-C1 #47933380884 for production SHA `65354b51161aea03c7a923e9f7760bc39ca76cef` remains IN_PROGRESS at Build stage; TRX/artifact pending. No L3 claim. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Repair Optware localtime source-contract checker

- Exact main `65354b51161aea03c7a923e9f7760bc39ca76cef`: Process lifecycle #47933380827 ran the Optware startup/teardown shell regressions successfully, including the Entware-managed symlink, external symlink, directory, regular-file and missing-file cases. It failed only after those tests because `scripts/check_optware_lifecycle_lock.py` called undefined `function_body` at line 119.
- Replaced that nonexistent extractor with a bounded slice around the named helper and retained assertions for its symlink status and delegated path validation. This follow-up changes only the checker and handoff/log records; a new exact-head run must still verify the repair.
- Exact 653 Storage hotplug #47933380763, AI handoff #47933380933, process inventory #47933380847, HTTPD #47933380919, 802.1x #47933380792 and MiniUPnP select/NFQUEUE/UDP #47933380910/#47933380744/#47933381092 PASS. XY-C1 #47933380884 remains IN_PROGRESS after host validation/input detection; Build, TRX and artifact upload pending. No L3 claim; backup branch unchanged and hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Preserve valid Entware localtime symlinks safely

- Review of the strict localtime guard in `f33f640` found a compatibility problem before claiming CI: Entware's generic installer intentionally creates `/opt/etc/localtime -> /etc/localtime`, and its timezone guide also documents links into `/opt/share/zoneinfo`. The firmware BusyBox config disables the `readlink` applet, so the shell cannot safely resolve arbitrary links.
- Replaced the all-symlink rejection with `optware_lifecycle_localtime_source_state()`: state 0 permits a regular or legacy-missing leaf to use the existing host-link behavior; state 2 preserves any Optware-managed symlink without changing host `/etc/localtime`; state 1 rejects invalid non-symlink leaves/parents. This avoids a host-to-Optware symlink loop and prevents an arbitrary removable-media link from becoming a host path.
- Added source-state regressions for the standard host back-reference, an external symlink, a directory leaf, a regular file and missing-file compatibility. Updated the caller contract to require host-link publication only for state 0. Exact-head Process lifecycle, Storage hotplug, AI handoff and XY-C1 runs for this correction are pending; no new CI/L3 result is claimed.
- The first Optware localtime-guard commit is `f33f6407d12add582dee5b6038b0aa1cfce6e658`; this follow-up supersedes its overly strict source guard. Keep the backup branch unchanged; hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Validate Optware localtime before exposing host link

- `opt-mount.sh` linked `/etc/localtime` directly to `/opt/etc/localtime` even when the removable-media leaf was a symlink. That could redirect host timezone readers outside the mounted tree. Validate the source as a regular file before publishing the host link; the existing helper rejects symlinks, directories and other non-regular leaves. Missing leaf remains allowed for compatibility with legacy layouts.
- Extended the helper regression with an external sentinel and directory leaf, and pinned check-before-link ordering in `check_optware_lifecycle_lock.py`. Exact-head Process lifecycle/Optware Actions are pending; no CI result is claimed in this record.
- FRP exact host checks #47931520050 and AI handoff #47931519876 on main `670b2a9b168c50450b9c482577e0a8ff9b9bce43` PASS. XY-C1 #47931159829 on unchanged FRP product-source SHA `d8457e6eee1298a6b1fc78628214395c4cee7c44` remains IN_PROGRESS after firmware-input detection/host validation; Build, TRX and artifact upload pending. Backup branch unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Synchronize FRP static contract with target-only rename

- Exact main `d8457e6eee1298a6b1fc78628214395c4cee7c44`: FRP #47931159905 passed the paired config destination-directory race regression and every shell/caller test, then failed only because `scripts/check_frp_lifecycle.py` still required `mv -f` while production correctly uses BusyBox `mv -fT`. Corrected that stale assertion; the new exact-head FRP run must confirm the checker and complete workflow.
- AI handoff #47931159738 PASS. XY-C1 #47931159829 remains IN_PROGRESS on the unchanged FRP product-source tree; L3 remains pending until Build, TRX verification and artifact upload finish successfully. Other exact-head host siblings (HTTPD, Process inventory, MiniUPnP and 802.1x) have passed or are recorded separately.
- This is a checker/handoff follow-up only; it does not alter firmware production sources. Backup branch remains frozen and hardware L4 remains NOT VERIFIED.

---

## 2026-12-07 — Reject FRP config publication into raced directories

- `frp_publish_staged_config()` and `frp_rollback_config_pair()` used plain `mv -f` after validating a configuration leaf. A directory created between validation and rename could be treated as a destination container; publication/rollback could falsely succeed with the config nested inside it and discard the last-good backup.
- Changed staged publication and both client/server backup restores to BusyBox-supported `mv -fT`. Extended `frp_config.sh` with a production-caller paired-publication race: inject a directory at the second target after preflight, require failure, restore the first target, preserve the second recovery backup, then complete recovery. The FRP source checker pins these guards.
- Parent main SHA: `77da88d68f314e2ec83ba56d17474e5645492eb1`. Its AI handoff workflow #47929844511 failed because the parent removed the required `## Current repository state` section; this checkpoint restores the heading and updates the exact ZeroTier firmware result. FRP lifecycle, AI handoff and XY-C1 checks for the commit containing this entry must be inspected on that exact HEAD. No L3 claim for the changed FRP source until XY-C1 Build, TRX and artifact upload all pass.

---

## 2026-12-07 — Verify procfs identity fixes, WAN teardown L3 and current XY-C1 boundary

- AdGuardHome's invalid `-s /proc/PID/cmdline` gate is removed; exact host checks passed after the live zero-size procfs fixture and checker synchronization. Exact production SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d` XY-C1 #47927196555 completed Build, TRX verification and artifact upload; artifact #16108761373 (12,964,448 bytes). L3 applies to e591.
- ZeroTier's equivalent `[ ! -s "$zt_match_cmdline" ]` gate is removed with a live procfs zero-size regression. Exact main `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`: lifecycle #47928330947 and Process inventory #47928331331 PASS; WAN route #47928330927, AI handoff #47928330931, 802.1x #47928330832, MiniUPnP select/UDP/NFQUEUE #47928331120/#47928331086/#47928331067 and HTTPD #47928331091 also PASS. XY-C1 #47928331409 remains IN_PROGRESS at Build XY-C1; TRX/artifact pending, so current-main L3 is not yet verified.
- WAN teardown's empty legacy management-name fix is no longer awaiting CI: exact WAN teardown #47686180522 PASS and exact-source XY-C1 #47686180396 passed Build, TRX and artifact upload on `822a448a0ee89b2614fefbae368eb6f7138180e0`. L3 for that source SHA; hardware L4 remains NOT VERIFIED.
- Main at this checkpoint: `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-07 — Remove ZeroTier procfs cmdline st_size gate

- `zerotier_process_matches()` incorrectly required `[ ! -s "$zt_match_cmdline" ]` to be false before reading argv. Linux procfs reports zero `st_size` for readable `/proc/<pid>/cmdline`, so the guard classified a real ZeroTier daemon as UNKNOWN.
- Removed only the size predicate; file/readability checks, exact NUL-delimited hexdump equality, empty/all-NUL handling, executable inode checks and pre/post start-time observations remain intact.
- Added a live procfs regression: obtain the test shell PID through the built-in `read` of `/proc/self/stat`, symlink the fixture cmdline to `/proc/<pid>/cmdline`, assert `st_size=0` and `-s` false, then require the production matcher to accept the expected argv via the test hexdump adapter. Updated the static checker to enforce absence of the invalid size gate and presence of the regression.
- Parent main: `296e8531ecc49a7049fbf93e40f5e74c5788d6e6`. Exact-head ZeroTier and XY-C1 validation is pending; no local full-suite or router result is claimed.

---

## 2026-12-07 — Align AdGuardHome config checker with actual DNS regression label

- Exact SHA `89e28900` passed the AdGuardHome process-identity workflow, including the corrected procfs zero-size fixture. The config-security workflow then failed in the source checker because its expected DNS regression marker omitted the `AdGuardHome` prefix and did not match the output emitted by the existing test.
- Updated only the static checker's expected marker to the actual test output. No production source or test behavior changed; exact-head config-security rerun required.

---

## 2026-12-07 — Correct AdGuardHome procfs regression fixture and align source checker

- Exact SHA `e591cf8d` revealed the new zero-size procfs test symlink target had lost one dollar sign during generated-text insertion, yielding `/proc/$/cmdline`; the test now gets its own PID using the shell builtin reading `/proc/self/stat`.
- The AdGuardHome config checker also retained an obsolete assumption that start-time parsing lived directly in `adg_read_process_start_time()`. It now checks that function's snapshot delegation and validates field 20 plus the procfs stat path in `adg_read_process_snapshot()`, while asserting that the invalid cmdline `-s` predicate remains absent.
- Exact e591 Actions: process identity #47927196405 failed at the malformed fixture; config-security #47927196524 failed at that stale source-contract assertion. The other sibling regressions passed. This correction has no product-source delta; exact-head Actions are required to close it.

---

## 2026-12-07 — Remove invalid procfs cmdline size check from AdGuardHome identity

- Linux `/proc/<pid>/cmdline` can be readable while its pseudo-file `st_size` remains zero. The production identity helper incorrectly required `[ -s ]` before running its existing exact NUL-delimited hexdump comparison, causing real AdGuardHome instances to be classified as UNKNOWN.
- Removed only the size test; readability, file-type, procfs disappearance handling and full argv comparison remain. Added a test fixture symlinked to live `/proc/$$/cmdline`, verifies `stat -L -c %s` is zero, and proves the identity helper accepts the expected byte stream without the invalid size gate.
- Parent main: `44d791baf029f32f99c66f45b8c55ff8cf54294c`. The test runs in the repository's AdGuardHome identity workflow; no local test result is claimed pending exact-SHA Actions.

---

## 2026-12-07 — Repair HTTPD FTP banner source-contract locator

- Exact SHA c2a6877a passed the Samba share-policy, FTP share-mode and passdb regressions, then HTTPD #47924704649 failed because the workflow searched for a standalone safety-predicate if statement.
- The production writer uses a combined NVRAM-status, unsafe-text and empty-value guard before emitting the banner. The workflow checker now validates that exact guard ordering and the final write within the existing FTP function slice.
- Workflow/checker-only change; production source is unchanged. Exact-head HTTPD validation required; no local or firmware result is claimed.

---

## 2026-12-07 — Normalize zerocd return assertions after tight() compaction

- On exact SHA `d181a880`, the shared checker advanced past the normalized usage-prefix assertion but USB modem, Firewall and Process runs then failed at `return EINVAL;`. The checker’s `tight()` helper removes all whitespace, including whitespace between tokens.
- Correct the source contract to require `returnEINVAL;` and reject `return0;`. The production C source is unchanged; earlier regression steps passed.
- Exact parent main: `f57d0a1c4cff9dd0e49ab70fd296c0c04a962da6`. Exact-SHA CI is required; no local test or firmware result is claimed.

---

## 2026-12-07 — Synchronize vsftpd transaction source contract in HTTPD workflow

- Exact SHA `b7709a70` exposed a stale assertion in `.github/workflows/httpd-security.yml`: the checker expected the older per-key `storage_read_integer_status()` call, while `write_vsftpd_conf()` already reads configuration from one NVRAM transaction via `storage_read_transaction_integer_status()`.
- Updated the workflow source contract to require the transaction-backed mode read and explicit transaction begin/end. The production source is unchanged; this is a checker-only repair.
- Exact-head HTTPD validation is required; no local run or firmware result is claimed.

---



## 2026-12-07 — DHCP option 249 precedence and checker alignment

Implemented option 249 handling as a classless route list between RFC3442 option 121 and legacy static-routes option 33. Updated LAN/WAN/IPTV lease callbacks, WAN/IPTV fast-renew route comparisons, and shared route reconciliation. Added an option-249 regression in the DHCP policy C tests and synchronized the WAN route, LAN gateway, WAN dltime and HTTPD source-contract checks. Initial Actions on `c45ab5aa3a575f3df8236dde9633aade12f9b599` passed the DHCP policy and LAN callback unit tests, then exposed two stale checker assumptions; follow-up checker commits corrected option ordering and compact-source expectations. Latest exact HEAD: `cbb7998b6ed813772e51cc1fc1732225baf9a2af`. Exact-HEAD Actions snapshot at this log update: AP/router mode checked-consumer regression: completed/success; NVRAM transaction boundary audit: in_progress; XY-C1 Firmware Validation: completed/success; WAN DHCP callback state stability regression: completed/failure; HTTPD Authentication and Security Regression: completed/success; Process lifecycle inventory - cbb7998b6ed813772e51cc1fc1732225baf9a2af: completed/success; WAN route operation status regression: completed/failure

Hardware validation was not performed. The next development slice is to verify non-default classless-route installation/cleanup through the `lanv_` ownership path with a focused regression test.
