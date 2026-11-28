# Session Handoff

## 2026-11-29 — RAETH QDMA idle timeout and validation checkpoint

- Repository `Arlene206/padavan-4.4-2`; develop only on `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- LAN production fix `f5f67d2dc299adb1bf532880aa0f6e8d79feb2c3` preserves syntax-valid last-known-good DNS/WINS/domain when malformed non-empty DHCP renewal options arrive. Missing/valid-empty remains withdrawal; corrupted previous values are cleared.
- Exact WAN DHCP regression run `#46194202250` on `6b2c218` is SUCCESS, including the GNU89 ASan/UBSan policy regression and LAN source checker.
- AI handoff correction landed in `6ffb1ac058fdcf652d8ef606448c4df04418945a`; exact-head AI handoff run `#46194466775` on that SHA is SUCCESS. Required checkpoint sentence and `one atomic main commit` wording remain mandatory.
- Process lifecycle run `#46194049649` on source SHA `f5f67d2` is SUCCESS; Process inventory run `#46194049706` is also recorded SUCCESS. The earlier `_eval()`/PID1 SIGCHLD race fix is `8327215fe4fce0a1f3ed8310c4ae7e5b4c9c24d7`.
- XY-C1 product run `#46194049713` on production SHA `f5f67d2` remained IN_PROGRESS at last observation. Docs-only XY run `#46194202225` on `6b2c218` skipped Build/TRX/artifact and is not L3 evidence. Require exact same-SHA Build, Verify TRX, artifact upload all SUCCESS before claiming L3.
- PR #1 is closed/unmerged; all non-document implementation/test/workflow/checker paths are represented on main, and PR-only docs are stale. Do not reopen it or repeat the inventory.
- No local checkout exists in this API-only session; no local compile is claimed. Physical-router behavior remains NOT VERIFIED.

## Current repository state

- Parent main SHA for the QDMA idle-timeout slice: `6ffb1ac058fdcf652d8ef606448c4df04418945a`; result: THIS COMMIT. Fetch live `main` before each subsequent write.
- Backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is frozen.
- The exact defect was `fe_qdma_wait_dma_idle()` in `raether_qdma.c`: `while (1)` continues forever if either `RX_DMA_BUSY` or `TX_DMA_BUSY` remains asserted. Both `ei_init_qtx_prx()` and `ei_init_qtx_qrx()` already propagate a nonzero wait result before RX allocation.
- This change caps QDMA startup polling at 1000 reads, checks both busy masks, logs the final GLO_CFG value and returns `-ETIMEDOUT`. A shared GNU89 policy and ASan/UBSan regression plus source checker are wired into Switch CLI stability; the XY-C1 path filter includes the new production policy header.

## Active task

- First inspect exact-SHA Switch CLI Actions for the new QDMA policy regression/source checker and XY-C1 Build/TRX/artifact. On FAIL inspect the first causal job log; on PENDING continue independent source work.
- The older product run `#46194049713` on `f5f67d2` was IN_PROGRESS at last observation. Do not wait on it or transfer its state to this commit.
- After this bounded-wait slice is verified, continue RAETH DMA/RX review. Next candidate: map QDMA TSO fragment `dma_map_page()` failure rollback and matching unmap/lifetime before editing; do not make speculative ownership changes.
- PR #1 preservation inventory is complete. Do not repeat USB storage/hotplug, LAN optional-field, PID1 SIGCHLD, or PR #1 audits without new evidence.

## Verification boundary

- L1: QDMA idle polling is now bounded by a 1000-read policy, checks RX/TX busy bits, and returns `-ETIMEDOUT`; both init callers stop before RX allocation on error. LAN DHCP optional-option recovery remains in place.
- L2: new GNU89 ASan/UBSan policy regression and source checker are included in Switch CLI Actions. Exact-SHA result for THIS COMMIT is pending.
- L3: NOT YET VERIFIED. The prior source SHA `f5f67d2` build run was still pending; the docs-only `6b2c218` XY run skipped Build/TRX/artifact. Require all three product steps to pass on one SHA.
- L4: physical-router QDMA busy-stuck recovery, throughput under load and LAN DHCP resolver behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and backup refs; inspect exact-head Switch CLI QDMA host regression/source checker and XY-C1 Build, Verify TRX, artifact upload. Claim L3 only if all three XY steps succeed for the same SHA.
2. AI handoff run `#46194466775` is SUCCESS on parent `6ffb1ac`. The older XY product run `#46194049713` on `f5f67d2` was IN_PROGRESS at last observation; do not infer L3 from `6b2c218` because its product steps were skipped.
3. Continue QDMA/PDMA RX/TX ownership review. Map QDMA TSO fragment `dma_map_page()` failure rollback and matching unmap lifecycle before attempting a separate fix. Preserve backup and use one complete tree plus expected-SHA non-forced main update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending. Verify the source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` using `force:false` and the expected parent SHA. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
