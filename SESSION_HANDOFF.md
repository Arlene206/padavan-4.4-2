## Current continuation checkpoint

- Current main parent for the cross-backend RAETH optional-GE2 receive guard: f3324b76dbf2a416d0c3546fe7bcee8e1e2f4075. This follow-up covers the matching HW-LRO and RSS paths after the base PDMA path was hardened.
- Confirmed defect across all six receive functions: base PDMA, HW-LRO, and RSS rings 0–3 each may receive GE2 source-port frames even though pseudo-netdev registration is optional. The base path now guards/drops these packets; the just-inspected HW-LRO/RSS functions shared the same unchecked prologue pointer and uninitialized-skb-device fallback.
- All six paths now use the shared target policy, snapshot the optional pseudo netdev, drop missing-target GE2 skbs before NAT/stack delivery, count primary drops, and recycle the descriptor through the existing mapped-buffer path. Allocation/map error paths derive pseudo private data only when the pointer is non-NULL.
- The policy ASan/UBSan boundary test passed locally and in the dedicated parent Action; cross-backend extension now requires exact-head rerun.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development commits only on main.
- Parent main SHA: f3324b76dbf2a416d0c3546fe7bcee8e1e2f4075; it includes the base-PDMA GE2 fail-closed fix, infosvr select-FD guard and HTTPD listener select-FD guard.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. Prior compare was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Never update/delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup and branch recovery have been performed once already; do not repeat the bootstrap audit.

## Exact-head CI evidence before this follow-up

For parent SHA f3324b76dbf2a416d0c3546fe7bcee8e1e2f4075:
- RAETH base-PDMA optional GE2 receive regression #46249385426: SUCCESS (GNU89 ASan/UBSan policy binary and its source checker both passed).
- AI handoff #46249385358, MiniUPnP descriptor #46249385359, Process lifecycle/inventory #46249385392: still in progress on last poll.
- NVRAM transaction audit #46249385442 and Switch CLI ioctl status #46249385452: still in progress.
- XY-C1 Firmware Validation #46249385434: in progress in cross-build job; Build, TRX and artifact upload not yet proven.
- HTTPD listener descriptor / umbrella checks from parent d5eefef7b0b6cfc6e1897b0726ff8f542c6b217c: SUCCESS.
- Earlier infosvr focused test #46248386809 on c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97: SUCCESS. No earlier XY-C1 L3 is transferred to current main.

## Active task

### RAETH optional GE2 receive target — all backends
- raeth_pdma_rx_target_valid() requires a live pseudo netdev for source port 2 and allows GE1/other source ports without one.
- Applied to rt2880_eth_recv, fe_hw_lro_recv, and fe_rss0_recv through fe_rss3_recv.
- Each missing-target path frees the skb before any protocol, NAT, or stack delivery, counts the drop on the primary netdev, and recycles the newly DMA-mapped buffer through the normal descriptor path.
- Each allocation/map failure stats path checks pseudo_dev before netdev_priv.
- Dedicated workflow checks six source functions and runs the GNU89 ASan/UBSan policy regression; XY-C1 trigger tests cover raether.c, raether_hwlro.c, raether_rss.c and the shared production policy header.

## Verification boundary
- L1: inspected optional pseudo registration failure handling and all base-PDMA/HW-LRO/RSS GE2 source-port receive paths.
- L2: local policy test PASS on parent; exact-head all-backend test/source Action pending.
- L3: exact-head XY-C1 build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no actual GE2 packet, DMA hardware or physical-router test is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude this check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Maintain cross-conversation continuity for this same authorized development task.

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create all blobs, one complete Git tree and one commit before updating main with non-forced compare-and-swap tied to the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions results to exact head_sha; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this SHA's exact-head RAETH optional-GE2 workflow: confirm the policy sanitizer, six-function source contract, AI handoff and XY-C1 input detection; fix only first-causal failures.
2. Check matching XY-C1 Action for production-input detection, Build XY-C1, TRX verification and artifact upload individually; do not wait if still pending.
3. Continue broad reliability/security review outside RAETH RX, QDMA reclaim/queue mapping, PDMA TSO rollback, infosvr and HTTPD slices unless new exact-SHA evidence finds a regression.
