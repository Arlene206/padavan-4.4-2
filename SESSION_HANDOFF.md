# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main for the active source slice: `e2752e04ba892c5d2cfb167a5735f14cf22237cb`; this commit adds DHCP 6rd prefix validation and regression coverage.
- Latest previously validated production source: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`; XY-C1 #48001210519 passed Build, TRX verification and artifact upload on that exact SHA.
- Checker/docs baseline: `e2752e04ba892c5d2cfb167a5735f14cf22237cb`; WAN route #48001521668, AI handoff #48001521723 and HTTPD security #48001521604 passed on this exact SHA.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed and unmerged. Development stays on `main`.

## Active task

A DHCP-provided IPv6 6rd prefix could poison a previously valid tuple. `store_ip6rd_from_dhcp_status()` checked IPv6 syntax, mapping lengths and host-bit normalization, but published the parsed prefix without applying the shared usable-unicast policy. Later `start_sit_tunnel()` did apply that check, so multicast, IPv4-embedded, loopback or unspecified prefixes could be saved and then prevent a WAN restart.

This slice adds `wan6_sixrd_prefix_normalize_usable()`, which clears RFC 5969 host bits and checks the shared IPv6 unicast policy. The DHCP parser calls it before NVRAM publication; WAN preflight and direct 6rd startup use the same helper. The GNU89 address regression and source checker cover the combined rule and validation-before-publication ordering.

## Verification boundary

- Static IPTV source fix `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`: WAN DHCP #48001210502 PASS; XY-C1 #48001210519 PASS including host tests, Build XY-C1, TRX verification and artifact upload.
- Checker/docs baseline `e2752e04ba892c5d2cfb167a5735f14cf22237cb`: WAN route #48001521668 PASS; AI handoff #48001521723 PASS; HTTPD security #48001521604 PASS; MiniUPnP NFQUEUE #48001521790, select #48001521766, UDP #48001521902 and 802.1x #48001521664 PASS.
- The active 6rd fix changes production C code. Its exact new main SHA needs the `wan6-sixrd-relay-stability` C/ASan/UBSan and integration workflow plus a fresh exact-head XY-C1 Build/TRX/artifact run. Do not transfer the earlier e31 L3 result to this production SHA.
- No local checkout/compiler was available; do not claim local C tests. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`; inspect push-triggered Actions only for that exact SHA, especially `WAN 6rd multiple border-relay stability regression` and `XY-C1 Firmware Validation`. Confirm both runs' `head_sha` matches.
2. If the 6rd regression fails, inspect the first failing step/log. Expected order: parse prefix → clear host bits and validate usable unicast → check DHCP selector → publish tuple. Invalid prefixes must leave the prior NVRAM tuple untouched.
3. If XY-C1 runs, require Build, TRX verification and artifact upload all PASS on the same production SHA before marking L3 verified. Continue independent work while a run is pending; L4 remains unverified.
4. After this slice is green, continue the highest-priority unfinished source task in the live roadmap. Do not repeat repository startup recovery, DHCP classless-route precedence, strict WAN/LAN IPv4 endpoint validation or the completed static IPTV gateway repair.

## Verification boundary

- L1: the static IPTV uninitialized gateway read is fixed; this source slice adds fail-closed validation for DHCP-provided 6rd prefixes before persistent publication.
- L2: e31 WAN DHCP PASS; e275 WAN route, AI docs, HTTPD and listed focused workflows PASS. New 6rd exact-head workflow pending.
- L3: e31 firmware Build/TRX/artifact PASS; new DHCP 6rd production SHA must pass its own exact-head Build/TRX/artifact run before L3 can be claimed for this slice.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live repository state, source baseline, exact-head Actions, verification boundary, blockers and first next action against this record. Update only when a next-session-critical fact materially changes. If all facts and the exact first action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute the unfinished task. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main with a non-forced compare-and-swap and the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
