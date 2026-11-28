# Session Handoff

## 2026-11-29 — Pair QDMA TSO page mappings with descriptor lifetime

- Repository: Arlene206/padavan-4.4-2; development remains on main.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; it was read only and must remain untouched.
- LAN DHCP optional-value recovery is complete; WAN DHCP regression #46194202250 passed on 6b2c218.
- QDMA idle-wait change 9a89a0d has complete exact-SHA validation: Switch CLI #46195097208, AI handoff #46195097224, Process inventory #46195097227, NVRAM audit #46195097332, and XY-C1 #46195097205 all SUCCESS. XY-C1 Build, TRX verification and artifact upload all passed on that same SHA; artifact ID 15283731502. L3 is proven for 9a89a0d only.
- The TSO DMA-map failure fix is on main at 735783d; follow-up 15aaad4 corrected the descriptor rollback count and fixed the publication-order checker to identify the real QTX_CTX_PTR write. Do not use the original positional count formula.
- No local checkout exists in this API-only execution; local compile/test is NOT RUN. Physical-router behavior is NOT VERIFIED.

## Current repository state

- Current main SHA before this checkpoint: 4cce4e33d2330a4c9a048c3601a756ea6a9e1691; this source slice is based on that SHA. Re-fetch live main before every write.
- Switch CLI #46196540844 on 15aaad4 failed because its parser counted braces inside comments; run #46196787568 on 66bfd4 failed because the fixture called function_body before its definition. Both were repaired in 4cce4e3; exact-head Switch CLI #46196910083 is IN_PROGRESS. AI handoff #46196787537 on 66bfd4 failed because the handoff heading did not match `## Active task`; corrected heading is on 4cce4e3 and exact-head docs run #46196910192 is IN_PROGRESS.
- XY-C1 run #46196540846 on 15aaad4 was IN_PROGRESS at Build XY-C1 with TRX/artifact pending at last observation. NVRAM audit #46196540894 on the same SHA completed SUCCESS. Neither applies to 4cce4e3.
- Rollback-count reasoning: TSO's first staged descriptor is the already allocated/published head; the rollback list starts at the next descriptor. For nonzero linear data, only linear_txd_num - 1 linear descriptors are followed by page descriptors; a zero-length linear head begins page mapping at ordinal zero. The corrected helper covers both cases.

## Active task

- Pair every successful QDMA TSO `dma_map_page()` with exactly one `dma_unmap_page()` on descriptor completion or post-reset teardown; keep exact DMA address/length metadata per TX descriptor instead of reconstructing it from packed descriptor fields.
- Completion housekeeping must take and clear metadata for the descriptor reached through NDP before skb cleanup and before that descriptor can re-enter the free list. Teardown must drain remaining records after frame-engine reset and before freeing the TXD ring or skbs.
- Use the same per-descriptor metadata for rollback so error unwind, normal completion and teardown share one owner model.
- Add host regression coverage for take-once/reuse and source-order assertions; make XY-C1 path filters include `raether.h` for the new END_DEVICE field.
- In parallel, inspect exact-head Switch CLI #46196910083 and AI handoff #46196910192 on 4cce4e3; PENDING does not block independent implementation.
- Do not repeat prior LAN DHCP, QDMA idle-timeout, USB hotplug, PID1 SIGCHLD, or PR #1 preservation work without new evidence.

## Verification boundary

- L1: failed TSO page-map error now aborts before publishing the staged chain, unmaps earlier successful fragment maps, restores the descriptor free list/count, clears skb markers, and propagates -EIO. A follow-up corrected rollback descriptor ordinals.
- L2: GNU89 ASan/UBSan QDMA rollback-policy executable passed on 15aaad4 and 66bfd4. Source-checker and AI docs failures on 66bfd4 were repaired on 4cce4e3; exact-head reruns are pending. This source slice adds per-descriptor map metadata tests and rollback/completion/teardown ordering assertions.
- L3: verified only for parent 9a89a0dd330593e611fe0a6086195bfd04d608bc. No L3 claim for TSO rollback/lifetime commits until Build XY-C1, Verify TRX and artifact upload all PASS on one identical SHA.
- L4: TSO map-failure recovery, successful fragment unmapping, descriptor reuse and sustained traffic on physical router NOT VERIFIED.

## Exact first action for the next GPT

1. Check exact-head Switch CLI and AI handoff Actions for this mapping-lifetime commit; diagnose any failed host regression/source contract. Check XY-C1 Build, TRX and artifact on the exact same SHA before any L3 claim.
2. If the map-lifetime tests pass, resume broad stability work in the next unaudited subsystem; do not repeat familiar RAETH review without new evidence.
3. Keep all writes on main; create all blobs and one complete tree, then make one commit and update the main ref with force:false and the expected SHA. Preserve the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff before ending. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main using force:false and the expected parent SHA. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
