# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main for this source correction: `169fdd2ce028fb59de3901e8e3f35b8eb21a8591`; correction restores the NVRAM selector call and 6rd relay assignment in the new prefix-validation slice.
- Previous known-good production SHA: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`; XY-C1 #48001210519 passed Build, TRX and artifact upload on that exact source.
- Checker/docs baseline `e2752e04ba892c5d2cfb167a5735f14cf22237cb`: WAN route #48001521668, AI handoff #48001521723 and HTTPD #48001521604 passed, along with the recorded MiniUPnP and 802.1x checks.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is closed and unmerged. Development is on `main`.

## Active task

Fix DHCP 6rd prefix poisoning: `store_ip6rd_from_dhcp_status()` must normalize the RFC 5969 host bits and check usable IPv6 unicast before writing the new tuple. The shared `wan6_sixrd_prefix_normalize_usable()` helper performs this, and is used by the DHCP parser, WAN preflight and direct 6rd startup. C address regressions and the source checker cover the combined rule and validation-before-publication order.

The initial implementation SHA `169fdd2ce028fb59de3901e8e3f35b8eb21a8591` had two mechanical diff errors: the DHCP selector call lost its function-name prefix and the 6rd direct startup lost its checked relay assignment. The current correction restores both and moves the checker PASS print after all assertions. Do not treat the initial implementation as validated; inspect its own Actions only as evidence of the failure diagnosis.

## Verification boundary

- Prior production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`: WAN DHCP #48001210502 PASS and XY-C1 #48001210519 PASS including Build, TRX verification and artifact upload.
- Checker/docs SHA `e2752e04ba892c5d2cfb167a5735f14cf22237cb`: WAN route #48001521668, AI handoff #48001521723, HTTPD #48001521604, MiniUPnP NFQUEUE #48001521790, select #48001521766, UDP #48001521902 and 802.1x #48001521664 PASS.
- Initial 6rd fix SHA `169fdd2ce028fb59de3901e8e3f35b8eb21a8591` had 18 exact-head push Actions queued/in progress at last poll; it was not validated. This correction changes production C and must have fresh exact-head 6rd, DHCPv6, WAN route, and XY-C1 Build/TRX/artifact Actions.
- No local checkout/compiler. Do not claim local compilation. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head push Actions for the current SHA. Prioritize WAN 6rd relay, DHCPv6 IA publication/delegated-prefix retry, DHCPv6 client config durability, WAN route status and XY-C1.
2. Check the previous SHA `169fdd2ce028fb59de3901e8e3f35b8eb21a8591` results for the anticipated compile/checker failures, but never borrow a PASS from it to validate the corrected SHA.
3. If a current exact-head run fails, inspect its first causal log. Keep the intended order: decode prefix → clear host bits and validate unicast → check DHCP option selector → publish tuple. An invalid option must leave the last-good NVRAM tuple unchanged.
4. Mark L3 only if Build, TRX verification and artifact upload pass on the current production SHA. Continue independent work while Actions are pending; L4 remains unverified.

## Verification boundary

- L1: the original static IPTV uninitialized gateway read is fixed; current task adds fail-closed validation of DHCP 6rd prefixes before persistent publication.
- L2: prior exact-head WAN DHCP and e275 route/docs/security checks passed; current 6rd and downstream integration Actions pending.
- L3: prior e31 production source passed Build/TRX/artifact; corrected 6rd source requires its own exact-head L3 result.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update this file only when a next-session-critical fact materially changes; otherwise do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
