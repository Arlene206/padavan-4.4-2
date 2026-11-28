# Session Handoff

## 2026-11-29 — QDMA TSO rollback checker correction checkpoint

- Repository: Arlene206/padavan-4.4-2; development remains on main.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; it was read only and must remain untouched.
- LAN DHCP optional-value recovery is complete; WAN DHCP regression #46194202250 passed on 6b2c218.
- QDMA idle-wait change 9a89a0d has complete exact-SHA validation: Switch CLI #46195097208, AI handoff #46195097224, Process inventory #46195097227, NVRAM audit #46195097332, and XY-C1 #46195097205 all SUCCESS. XY-C1 Build, TRX verification and artifact upload all passed on that same SHA; artifact ID 15283731502. L3 is proven for 9a89a0d only.
- The TSO DMA-map failure fix is on main at 735783d; follow-up 15aaad4 corrected the descriptor rollback count and fixed the publication-order checker to identify the real QTX_CTX_PTR write. Do not use the original positional count formula.
- No local checkout exists in this API-only execution; local compile/test is NOT RUN. Physical-router behavior is NOT VERIFIED.

## Current repository state

- Current main SHA before this checkpoint: 66bfd4c039ddd9f476ae1e8e832b540e12175121; this checkpoint is based on that SHA. Re-fetch live main before every write.
- Switch CLI run #46196540844 on exact SHA 15aaad4 failed because the checker brace matcher counted braces inside C comments. The follow-up run #46196787568 on exact SHA 66bfd4 also FAILED: the new parser fixture called function_body before its definition, raising NameError before source checks. The GNU89 ASan/UBSan rollback policy executable and preceding RAETH checks passed in both runs; neither failure indicates a production compile/runtime regression.
- This correction defines the comment/literal-aware parser before executing its fixture, uses character codes for newline/backslash handling to avoid escaping mistakes, and keeps the fixture after the parser definition. Exact-SHA Switch CLI rerun is required.
- XY-C1 run #46196540846 on 15aaad4 remains IN_PROGRESS at Build XY-C1; TRX and artifact upload are pending. NVRAM audit #46196540894 on the same SHA completed SUCCESS. AI handoff run #46196787537 on 66bfd4 failed because this handoff used heading 'Active engineering task' instead of the required exact heading '## Active task'; that heading is corrected here. Exact 66bfd4 AI handoff did not pass.
- Rollback-count reasoning: TSO's first staged descriptor is the already allocated/published head; the rollback list starts at the next descriptor. For nonzero linear data, only linear_txd_num - 1 linear descriptors are followed by page descriptors; a zero-length linear head begins page mapping at ordinal zero. The corrected helper covers both cases.

## Active task

- Finish the exact-head Switch CLI checker failure first. Inspect its rerun and exact-SHA XY-C1 Build/TRX/artifact status.
- Then continue the established QDMA DMA lifetime investigation: successful TSO dma_map_page() calls are not currently paired with dma_unmap_page() in TX completion or teardown. MIPS dma_unmap_page() must be called as the counterpart to dma_map_page(), including the non-coherent cache/post-DMA and DMA-debug paths; do not substitute physical-address assumptions for the DMA API.
- QDMA completion housekeeping advances through NDP and frees the packet at the resulting ctx_offset. Any page-map metadata must be attached to the descriptor whose SDP/SDL was mapped and released exactly once when that descriptor is completed. Preserve the chip-specific length extension (txd_info4.SDL << 14) when reconstructing the map length.
- Teardown order observed in ei_close(): stop the TX queue, call ra2880stop(), disable interrupt/NAPI/workers, reset the frame engine with fe_reset(), then call ei_deinit_dma() and fe_qdma_tx_dma_deinit(). Validate the stop/reset contract before relying on it to unmap any still-live descriptors at deinit.
- Do not repeat prior LAN DHCP, QDMA idle-timeout, USB hotplug, PID1 SIGCHLD, or PR #1 preservation work without new evidence.

## Verification boundary

- L1: failed TSO page-map error now aborts before publishing the staged chain, unmaps earlier successful fragment maps, restores the descriptor free list/count, clears skb markers, and propagates -EIO. A follow-up corrected rollback descriptor ordinals.
- L2: GNU89 ASan/UBSan QDMA rollback-policy test PASSED on exact SHAs 15aaad4 and 66bfd4. Source-contract checker FAILED on 15aaad4 because of comment braces, then failed on 66bfd4 due to the parser fixture NameError. The corrected parser/fixture requires exact-head Switch CLI PASS.
- L3: verified only for parent 9a89a0dd330593e611fe0a6086195bfd04d608bc. No L3 claim for 735783d or 15aaad4 until Build XY-C1, Verify TRX and artifact upload all PASS on one identical SHA.
- L4: TSO map-failure recovery, descriptor reuse and sustained traffic on physical router NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-SHA Switch CLI rerun for this checker correction, plus XY-C1 run #46196540846 and NVRAM audit #46196540894; diagnose any first causal failure.
2. Once the current failed gate is green, finish the successful-path QDMA page DMA unmap lifecycle with per-descriptor mapping state, completion unmap, rollback unmap and teardown unmap; add GNU89 regression and source-order checks.
3. Keep all writes on main; create all blobs and one complete tree, then make one commit and update the main ref with force:false and the expected SHA. Preserve the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff before ending. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main using force:false and the expected parent SHA. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
