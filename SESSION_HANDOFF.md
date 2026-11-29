## Current continuation checkpoint

- Current main parent for this RAETH RX descriptor-length safety fix: d2dd50121df7d6bd7af264bfb0c61cb8a6fbe4f7.
- New defect found across all six receive paths (base PDMA, HW-LRO, RSS rings 0–3): descriptor-provided PLEN was passed to skb_put() without verifying that the packet length fit the buffer mapped for DMA or that it contained a complete Ethernet header.
- The new shared policy requires length >= ETH_HLEN and <= the exact mapped size (MAX_RX_LENGTH for base PDMA; per-ring map_size for HW-LRO/RSS). It runs before skb_put(). Invalid frames are freed, counted, and the already-staged replacement buffer is returned via the normal RX descriptor recycle path.
- Exact-head GNU89 ASan/UBSan policy tests and six-function source-contract workflow pending; XY-C1 must verify the new production header is a firmware trigger. No hardware result claimed.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development commits only on main.
- Parent source SHA: d2dd50121df7d6bd7af264bfb0c61cb8a6fbe4f7; includes base PDMA + RSS/HW-LRO GE2 fail-closed checks, HTTPD listener select descriptor guard and infosvr select descriptor guard.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. Prior compare was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Never update/delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was ported and verified. Do not repeat that audit.
- Startup and branch recovery completed once; do not repeat bootstrap.

## Exact-head CI evidence before this fix

For parent SHA d2dd50121df7d6bd7af264bfb0c61cb8a6fbe4f7:
- RAETH optional GE2 receive target workflow #46249680683: SUCCESS across all six receive backends (ASan/UBSan policy test and source checker).
- AI handoff #46249680656: SUCCESS.
- Switch CLI status #46249680702, MiniUPnP descriptor #46249680696, NVRAM transaction audit #46249680691: SUCCESS.
- XY-C1 Firmware Validation #46249680783: IN_PROGRESS at cross-build job; no Build/TRX/artifact result yet.
- Earlier base-PDMA check #46249385426: SUCCESS on parent f3324b76dbf2a416d0c3546fe7bcee8e1e2f4075; it does not cover the new HW-LRO/RSS/length extension.

## Active task

### RAETH RX descriptor mapped-length validation

- All six RX paths validate source-port target availability and now also validate packet length before skb_put().
- The length must be at least ETH_HLEN and at most the precise DMA mapping length. This prevents invalid PLEN from extending skb tail beyond the DMA buffer and blocks truncated Ethernet headers from reaching eth_type_trans().
- Invalid frames are freed and counted; the already mapped replacement buffer remains owned by the descriptor-recycle path.
- Dedicated host workflow builds two GNU89 ASan/UBSan policy binaries and runs a source-order contract across base PDMA, HW-LRO and RSS0–RSS3. XY-C1 input detection includes the new production header.

## Verification boundary
- L1: inspected DMA mapping size, PLEN construction, skb_put(), pseudo target gate and all six RX descriptor-recycle paths.
- L2: exact-head sanitizer/source Actions pending.
- L3: exact-head XY-C1 Build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no MIPS runtime or physical Ethernet traffic claim.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, conclude with no file change or no-op commit.

# Cross-session execution mandate

Continue the same authorized task across GPT conversations without asking the user what to do next. Before context exhaustion, finish a safe implementation slice, commit it atomically, verify the exact SHA, and leave the first next action clear. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create the complete Git tree and one commit before updating main with non-forced compare-and-swap against the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions to exact head_sha; pending jobs do not block independent work. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this SHA's RAETH mapped-length and GE2 target sanitizer/source contract. Fix only first-causal failures.
2. Check its matching XY-C1 run for production-input detection, Build XY-C1, TRX verification and artifact upload separately. Do not wait on pending jobs.
3. Continue broad userland/kernel reliability and security review outside already hardened RAETH RX, infosvr and HTTPD descriptor paths unless fresh evidence finds a regression.
