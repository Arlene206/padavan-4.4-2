# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Live main parent before this source slice: `3038c4565ab0d047e68f5803d34f355a0e965f0c`.
- Current production 6rd implementation baseline: `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` (DHCP prefix pre-publication validation, restored selector read and checked relay assignment).
- Checker follow-up `3038c4565ab0d047e68f5803d34f355a0e965f0c` fixes the prefix-policy binding. Its WAN 6rd regression #48004173302 PASS; HTTPD #48004173428, MiniUPnP NFQUEUE #48004173458, AI docs #48004173495, MiniUPnP select #48004173224, 802.1x #48004173271 and MiniUPnP UDP #48004173277 also PASS, all on exact SHA 3038.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. PR #1 closed and unmerged. Continue on `main` only.

## Active task

The 6rd DHCP prefix snapshot previously accepted any generic unicast IPv6 prefix. The shared endpoint predicate intentionally permits ULA and link-local addresses for direct peers, but RFC 5969 6rd uses the service provider's normally allocated global IPv6 address space (Section 11). This source slice adds a dedicated 2000::/3 global-unicast test after RFC 5969 host-bit normalization and before the existing generic usable-unicast check. Generic IPv6 interface/next-hop validation remains unchanged.

New GNU89 address-policy cases reject ULA, link-local and the well-known NAT64 prefix as 6rd prefixes, while retaining the RFC 5969 2001:db8 example. The existing 6rd workflow already watches the changed helper, C test and source checker.

## Verification boundary

- Static IPTV source fix `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`: WAN DHCP #48001210502 PASS; XY-C1 #48001210519 PASS including Build, TRX verification and artifact upload.
- Checker/docs baseline `e2752e04ba892c5d2cfb167a5735f14cf22237cb`: WAN route #48001521668, AI handoff #48001521723, HTTPD #48001521604, MiniUPnP NFQUEUE #48001521790, select #48001521766, UDP #48001521902 and 802.1x #48001521664 PASS.
- Corrected 6rd source SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`: 6rd #48003961125 failed only in its stale source checker after all three C/ASan/UBSan tests and SIT rollback integration passed. Checker-only descendant 3038 fixed the header binding; exact 6rd #48004173302 and all six other listed exact-head runs passed.
- XY-C1 #48003961198 for production source SHA 6cf was IN_PROGRESS at Build XY-C1 when last inspected; TRX and artifact pending. The current new source SHA needs its own exact-head 6rd and XY-C1 runs. Do not transfer firmware evidence from a different product SHA.
- No local checkout/compiler; no local C compile claim. L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head push Actions for the new SHA, especially WAN 6rd and XY-C1. Require matching `head_sha`.
2. Confirm the 6rd C/ASan/UBSan regression accepts the RFC 5969 global-prefix fixture and rejects ULA, link-local, NAT64 and existing multicast/embedded/unspecified cases. If it fails, inspect the first causal log.
3. Require Build XY-C1, TRX verification and artifact upload on the exact current production SHA before marking L3 verified. Poll the preceding 6cf XY-C1 #48003961198 only to close its historical status; it cannot validate this new source commit.
4. After this prefix-scope slice is green, continue P1 caller-backed review from the live roadmap. Do not repeat completed startup recovery, IPv4/6rd checker corrections or prior PID1/service-lifecycle audits. L4 remains unverified.

## Verification boundary

- L1: static IPTV uninitialized gateway read fixed; DHCP 6rd prefixes now require normalized, usable global-unicast space before persistent publication.
- L2: exact 3038 6rd and six other focused Actions PASS. New global-prefix source change requires exact-head retest.
- L3: e31 firmware Build/TRX/artifact PASS; 6cf XY-C1 was still building at last poll; new product SHA must pass its own Build/TRX/artifact run.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update only when a next-session-critical fact materially changes; otherwise leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
