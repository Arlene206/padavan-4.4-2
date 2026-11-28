# Session Handoff

## 2026-11-28 — QDMA TSO DMA-map rollback and validation checkpoint

- Repository `Arlene206/padavan-4.4-2`; develop only on `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- LAN DHCP optional-value fix `f5f67d2` was verified by exact WAN DHCP regression `#46194202250` on `6b2c218` (PASS).
- QDMA idle-wait fix `9a89a0d` has complete exact-SHA validation: Switch CLI `#46195097208` PASS; AI handoff `#46195097224` PASS; Process inventory `#46195097227` PASS; NVRAM audit `#46195097332` PASS; XY-C1 `#46195097205` PASS. XY-C1 Build XY-C1, Verify TRX, artifact upload all succeeded on `9a89a0dd330593e611fe0a6086195bfd04d608bc`; artifact `XY-C1-firmware-9a89a0dd330593e611fe0a6086195bfd04d608bc` ID `15283731502`, non-expired (12,851,495 bytes). L3 is verified for that SHA only.
- PR #1 is closed/unmerged; all non-document implementation/test/workflow/checker files are represented on main. PR-only docs are stale. Do not reopen or repeat that inventory.
- No local checkout exists in this API-only session; no local compile is claimed. Physical-router verification remains NOT VERIFIED.

## Current repository state

- Parent main SHA for this TSO map-error slice: `9a89a0dd330593e611fe0a6086195bfd04d608bc`; result: THIS COMMIT. Fetch live `main` before every next write.
- Confirmed defect: `rt2880_qdma_eth_send_tso()` logged a failed `dma_map_page()` but continued to use the invalid DMA address and could publish an incomplete descriptor chain.
- The new failure path aborts before `QDMA_CTX_PTR` publication, unmaps only earlier successful fragment chunks, clears `skb_free` markers, restores the original ring free-list head/count and returns `-EIO`. The xmit wrapper drops/frees the skb once and updates the appropriate `tx_dropped` counter.
- A shared descriptor-ordinal policy, GNU89 ASan/UBSan test and source-contract checker are wired into Switch CLI. The new production helper header is added to XY-C1 path filtering.

## Active task

- Inspect this commit's exact-SHA Switch CLI regression/checker and XY-C1 Build/TRX/artifact. On FAIL read the first causal job log and repair; on PENDING continue independent work.
- Parent `9a89a0d` Switch CLI, AI handoff, Process inventory, NVRAM audit and XY-C1 are all SUCCESS. Do not transfer these results to THIS COMMIT.
- After this rollback slice passes, inspect the successful-path QDMA page mapping lifetime. Completion housekeeping frees the skb without an explicit `dma_unmap_page()`; inspect the supported MIPS DMA API/ops and completion contract before changing this path.
- Do not repeat LAN optional-option, QDMA idle-wait, USB storage/hotplug, PID1 SIGCHLD or PR #1 preservation work without new evidence.

## Verification boundary

- L1: source path now rejects a failed TSO page mapping, unwinds earlier successful maps, restores descriptors and prevents submission of an invalid chain.
- L2: GNU89 ASan/UBSan policy regression and static integration checker are added to Switch CLI; exact-SHA result for THIS COMMIT is pending.
- L3: verified for parent `9a89a0d` only. THIS COMMIT requires its own Build XY-C1, Verify TRX and artifact upload PASS on the exact same SHA.
- L4: physical-router TSO map failure, descriptor reuse and throughput under load NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and backup refs; inspect this commit's exact-head Switch CLI map-rollback regression and XY-C1 Build, Verify TRX, artifact upload. Claim L3 only when all product steps pass on the same SHA.
2. Inspect supported MIPS DMA mapping ops and QDMA TX completion lifecycle to establish whether successful page mappings are explicitly unmapped. Do not modify successful-path lifetime without proving the required DMA API behavior.
3. Preserve frozen backup; every multi-file task is one complete Git tree and one atomic main commit with non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending. Verify the source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` using `force:false` and the expected parent SHA. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
