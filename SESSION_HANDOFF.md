# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main parent before this host-regression slice: `94ba719fc6838da5e0f0c58ae967b636f537eae6`.
- Current source baseline includes DHCP 6rd prefix pre-publication validation and 2000::/3 global-unicast policy in `08f2d49f7b953457385ef7ef835126270e415097`.
- Concurrent main commit `94ba719fc6838da5e0f0c58ae967b636f537eae6` adds bounded USB modeswitch embedded configuration parsing; exact USB regression #48005555645 PASS.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. PR #1 remains closed and unmerged. Continue development on `main` only.

## Active task

Close the 6rd prefix-validation regression boundary: the production helper must clear RFC 5969 host bits, require the provider Global Unicast /3 range, and require all IPv4 suffix bits to fit after the delegated IPv6 prefix. This host-only slice adds:
- Mapping arithmetic boundary cases: /0 IPv4 mask with IPv6 /96 accepted and /97 rejected; /24 with /120 accepted and /121 rejected; /31 with /128 rejected; invalid mask/prefix bounds rejected.
- Global-unicast first/last /3 accepted prefix boundaries (2000::/3 and 3fff::/3 after host-bit clearing) and immediate outside prefixes (1fff:: and 4000::) rejected.
The focused 6rd workflow already includes the C test and checker.

## Verification boundary

- Static IPTV production source `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`: WAN DHCP #48001210502 PASS; XY-C1 #48001210519 PASS including Build, TRX verification and artifact upload.
- 6rd production source `08f2d49f7b953457385ef7ef835126270e415097`: 6rd #48004769853, WAN DHCP #48004769838, WAN route #48004769801, NVRAM #48004769845, process lifecycle #48004769776, HTTPD #48004769972, MiniUPnP NFQUEUE #48004769775, select #48004769809, UDP #48004769827, 802.1x #48004769815 and AI docs #48004769841 PASS on exact SHA. XY-C1 #48004769967 was IN_PROGRESS at Build XY-C1 when last checked; TRX/artifact pending.
- Concurrent USB production source commit `94ba719fc6838da5e0f0c58ae967b636f537eae6`: USB modeswitch regression #48005555645 PASS; NVRAM #48005555613 IN_PROGRESS. No exact-head XY-C1 run was present in the first Actions inventory; verify whether the path-filtered firmware workflow runs for USB modeswitch.
- The current commit changes only host tests, source checker and documentation; no product firmware source. It still needs exact-head WAN 6rd and AI-doc Actions. No local checkout/compiler; no local test claim.
- Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`; verify exact-head Actions for this commit. Confirm 6rd C/ASan/UBSan passes the new mapping arithmetic and global /3 boundary cases; inspect the first failing log if not.
2. Check if XY-C1 #48004769967 completed for production SHA 08f2 and whether a matching XY-C1 workflow ran for concurrent USB commit 94ba. Require Build, TRX verification and artifact upload on the exact firmware-input SHA; if USB source is included in the production tree, it must be validated too.
3. Poll NVRAM audit #48005555613 for commit 94ba and preserve exact `head_sha` when reading its result.
4. After these checks, continue a distinct P1 caller-backed network/service defect from the live roadmap; do not re-audit completed DHCPv6 IA or lifecycle paths. L4 remains NOT VERIFIED.

## Verification boundary

- L1: static IPTV uninitialized gateway read fixed; DHCP 6rd invalid prefixes now fail closed before NVRAM publication and require normalized global-unicast space.
- L2: 08f focused 6rd/DHCP/WAN route/NVRAM/process/HTTPD/MiniUPnP/802.1x/AI docs PASS; new boundary-only 6rd test commit awaits exact-head run.
- L3: e31 XY-C1 Build/TRX/artifact PASS. 08f XY-C1 still pending at last inspection; 94ba USB source needs firmware L3 determination.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update only when a next-session-critical fact materially changes; otherwise leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
