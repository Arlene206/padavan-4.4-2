# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Active production code SHA: `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`. It contains the DHCP 6rd unicast-prefix validation fix plus restoration of the checked DHCP selector read and the derived SIT 6rd relay assignment.
- Current checker follow-up is based on that production source; this commit only changes `scripts/check_wan6_sixrd_relay.py`, `dev_log.md` and this handoff.
- Previous known-good production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` passed XY-C1 #48001210519 including Build, TRX verification and artifact upload.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify. PR #1 is closed and unmerged. Development remains on `main`.

## Active task

DHCP 6rd prefix poisoning: `store_ip6rd_from_dhcp_status()` now normalizes RFC 5969 host bits and checks usable IPv6 unicast before replacing the last-good address/size/relay NVRAM tuple. The shared `wan6_sixrd_prefix_normalize_usable()` helper is also used by WAN preflight and direct SIT 6rd startup. The C test covers multicast, IPv4-mapped and unspecified prefixes.

The initial implementation SHA `169fdd2ce028fb59de3901e8e3f35b8eb21a8591` passed the three C regression binaries and SIT identity rollback checker but its 6rd source checker failed: a new assertion inspected `POLICY` (the relay-list header) rather than the distinct 6rd prefix-policy header. The code integration was then corrected in `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`; this checker-only commit adds a separate `PREFIX_POLICY` binding. The 6cf source SHA's workflows are the authoritative validation for the product change.

## Verification boundary

- Prior production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`: WAN DHCP #48001210502 PASS; XY-C1 #48001210519 PASS including Build, TRX and artifact upload.
- Checker/docs baseline `e2752e04ba892c5d2cfb167a5735f14cf22237cb`: WAN route #48001521668, AI handoff #48001521723, HTTPD #48001521604, MiniUPnP NFQUEUE #48001521790, select #48001521766, UDP #48001521902 and 802.1x #48001521664 PASS.
- Initial 6rd SHA `169fdd2ce028fb59de3901e8e3f35b8eb21a8591`: C/ASan/UBSan host regressions and SIT rollback checker PASS; 6rd integration checker FAIL due to the wrong checker source variable. This SHA is not accepted as green.
- Corrected production SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`: 6rd run #48003961125, WAN route #48003961152, XY-C1 #48003961198 and dependent DHCPv6 workflows were IN_PROGRESS at last poll. The 6rd checker follow-up in this commit fixes the diagnosed path. Poll current exact-head run #s and verify their `head_sha`; do not infer PASS from the initial SHA.
- No local checkout/compiler available. No local build claim. L4 is NOT VERIFIED (no physical-router test).

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head push Actions for its SHA. Prioritize the corrected WAN 6rd relay regression, XY-C1, DHCPv6 IA retry, DHCPv6 client config durability, WAN route status and AI handoff docs.
2. For #48003961125, confirm compiled host tests, SIT rollback integration and the final production parser checker all pass. If it fails, inspect the first failing log. The checker must read `wan6_sixrd_prefix_policy.h` for the unicast normalizer and `wan6_sixrd_option_policy.h` for relay parsing.
3. Require Build, TRX verification and artifact upload on the `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` production SHA before marking L3 verified. A checker-only descendant does not alter firmware source; still match each run's exact `head_sha`.
4. Continue independent work while Actions remain pending; after this slice is green, resume the top unfinished source task in the live roadmap. L4 remains unverified.

## Verification boundary

- L1: static IPTV uninitialized gateway read fixed; DHCP 6rd invalid prefixes now fail closed before persistent publication in production source.
- L2: prior WAN DHCP and e275 route/docs/security exact-head checks passed; corrected 6cf 6rd and related Actions pending.
- L3: e31 firmware build/TRX/artifact passed. The current 6cf source requires its own exact-head L3 result.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update only when next-session-critical facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
