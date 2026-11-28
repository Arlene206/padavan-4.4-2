# Session Handoff

## 2026-11-28 — RAETH RX buffer ownership and DMA length correction

- Repository: `Arlene206/padavan-4.4-2`; development remains on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- The previous source baseline is `41dea95a2dee32760ef283f029d1a97f248b8781`. This atomic main commit adds the PDMA/RSS/HW-LRO RX ownership fix and six-path regression; its resulting SHA is the live main head and must be fetched, not copied into this file.
- The SmartDNS fixed-temp symlink fix remains at `d461fea5d5a20100853f583858b59ffa9bbeab1f`; DNSMasq lifecycle #46199009260 PASS. AdGuardHome procfs inventory and fixture correction at `5c46f3af6d08cb0f044e45a55e658244692543ec`; Process inventory #46199009303 PASS.
- The prior docs-retention failure on d461 was repaired by `41dea95a2dee32760ef283f029d1a97f248b8781`: all 73 previous root log entries were restored, plus SmartDNS and repair records. Exact-SHA AI handoff #46199178856 PASS. Process lifecycle #46199009275 and USB storage #46199009263 also PASS.
- XY-C1 on d461 (#46199009417) was still in progress at Build XY-C1 on its last observation; TRX/artifact steps had not completed. The last fully proven L3 checkpoint remains `9a89a0dd330593e611fe0a6086195bfd04d608bc`, with same-SHA Build, TRX verification and artifact upload (artifact `15283731502`). Do not transfer L3 to d461 or later.
- No local checkout, local kernel build, physical-router test or L4 data-path verification is available in this API-only session.

## Current repository state

- The RX data path has one generic PDMA/QDMA receive routine, four RSS receive routines and one HW-LRO receive routine in:
  - `trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether.c`
  - `trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_rss.c`
  - `trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_hwlro.c`
- Confirmed defect: each path mapped a new replacement buffer, then called `raeth_build_skb(rx_data, ...)`. On metadata-allocation failure, old code `put_page(virt_to_head_page(rx_data))` released the old RX ring buffer even though `skb_err` re-armed the same descriptor with its still-active DMA address. The same branch leaked the new replacement mapping/buffer.
- Correction: on build failure, unmap and release only the staged replacement; preserve the original buffer and DMA mapping so the descriptor can safely be re-armed. On successful receive, call `dma_unmap_single()` with `MAX_RX_LENGTH` or `map_size`, exactly matching the earlier map length rather than the packet's reported length.
- `scripts/check_raeth_rx_ring_cleanup.py` now validates all six paths, ownership-preserving rollback, staged replacement cleanup and exact map/unmap sizes. The existing Switch CLI workflow already covers these source and checker paths; the XY-C1 workflow already includes the production RAETH RX files in its firmware-input filter.
- The RAETH dashboard entry in `REFACTOR_ROADMAP.md` reflects this finding. Root `dev_log.md` retains 75 prior entries plus this milestone (76 total); no archive rotation is due.

## Active task

- Validate this exact source SHA through the Switch CLI ioctl regression, AI handoff documentation contract and XY-C1 Firmware Validation. Use exact `head_sha` and `push` runs only.
- If Switch CLI fails, inspect the failing regression/source-check step and fix the causal mismatch without weakening the assertions.
- If AI handoff fails, diagnose the specific doc contract. Preserve the complete root log and indexed archives.
- If XY-C1 Build/TRX/artifact are pending, continue independent work; do not claim L3 until all three pass on one SHA.
- After the RAETH slice validates, continue the next open high-priority stability/security item outside the recently completed SmartDNS, AdGuardHome, process caller-PID, LAN DHCP and QDMA idle-wait slices.

## Verification boundary

- L1: the source correction and six-path source regression are committed here; exact-SHA Switch CLI / AI / XY-C1 results must be fetched for this commit.
- L2: previous exact-source gates are recorded above; no new test result may be inferred from earlier SHAs.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has same-SHA Build + TRX + artifact PASS. The current RAETH source SHA needs its own exact-SHA XY-C1 validation.
- L4: physical router RX behavior, load, DMA cache coherency on the target and hardware error injection remain NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for the RAETH ownership/DMA-length commit. Inspect Switch CLI, AI handoff and XY-C1 job conclusions.
2. Diagnose and fix any actual FAIL from its job logs; do not treat a PENDING XY-C1 run as a blocker for independent work.
3. Continue the next distinct high-priority source stability/security defect and leave a truthful exact-SHA handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
