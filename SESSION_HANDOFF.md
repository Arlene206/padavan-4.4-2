## Current continuation checkpoint

- Current main parent for the RAETH PDMA optional-GE2 receive fix: d5eefef7b0b6cfc6e1897b0726ff8f542c6b217c. This is a new atomic source/test/workflow slice.
- Confirmed defect: rt2880_eth_recv() ran despite GE2 pseudo-netdev registration being optional. It derived p_ad from netdev_priv(NULL), left the incoming skb without a valid skb->dev when a GE2 packet arrived with no pseudo interface, then proceeded toward receive delivery and unguarded stats access. The RX allocation-failure path also used the same invalid pointer.
- New logic requires a registered pseudo-netdev before a GE2 skb is assigned/delivered; otherwise it frees the skb, increments primary-interface drop stats and recycles the newly mapped RX buffer. The allocation/map error accounting checks the pseudo pointer before deriving private data.
- Exact-head dedicated sanitizer/source-contract and XY-C1 Build/TRX/artifact Actions are pending.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development commits belong on main only.
- Parent source SHA: d5eefef7b0b6cfc6e1897b0726ff8f542c6b217c; contains the previous infosvr descriptor guard and HTTPD listener descriptor guard.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14, last confirmed 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. Prior comparison was diverged (main 5,829 ahead, backup 1 ahead; merge base f6239a74b3feb03a056f937630e3f020e0445ec6). Never update or delete it.
- Legacy PR #1 remains closed/unmerged; CA trust-store and AliDDNS HMAC work was already ported and verified. Do not repeat that audit.
- Startup and branch recovery have already been completed once. Do not restart the bootstrap audit.

## Exact-head CI evidence before this commit

For parent SHA d5eefef7b0b6cfc6e1897b0726ff8f542c6b217c:
- HTTPD listener descriptor regression #46248844964: SUCCESS.
- HTTPD authentication/security umbrella #46248844968: SUCCESS.
- Process inventory #46248844960 and Process lifecycle #46248845062: SUCCESS.
- MiniUPnP descriptor regression #46248844962: SUCCESS.
- AI handoff documentation #46248844952: SUCCESS.
- NVRAM transaction audit #46248845061: IN_PROGRESS at the last poll.
- XY-C1 Firmware Validation #46248844931: IN_PROGRESS in the cross-build job. Build, TRX verification and artifact upload had not yet been confirmed; no L3 claim.

Earlier infosvr source gate #46248386809 and AI docs #46248386722 were SUCCESS on SHA c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97; Process, inventory, MiniUPnP and HTTPD checks for the c0f7 source were also SUCCESS. The c0f7 XY-C1 run was still in progress; older source L3 must not be transferred to current main.

## Active task

### RAETH PDMA optional GE2 receive target
- New policy raeth_pdma_rx_target_valid() allows GE1/other sources without a pseudo device but requires pseudo_dev_present for source port 2.
- rt2880_eth_recv() checks that condition before assigning skb->dev, running NAT/stack delivery, or touching GE2 statistics. Missing GE2 target drops the frame, increments primary RX drops and proceeds through RX descriptor recycle.
- skb_err accounting now only uses netdev_priv(pseudo_dev) when the pseudo pointer is non-NULL; otherwise counts the drop on the primary netdev.
- Dedicated workflow compiles/runs the GNU89 ASan/UBSan target-policy test and checks source order; XY-C1 production filter covers the new header.

## Verification boundary
- L1: source/call path inspected from optional GE2 registration through PDMA NAPI receive and both normal/error statistics.
- L2: local sanitizer regression and exact-head dedicated Actions pending.
- L3: exact-head XY-C1 Build, TRX verification and artifact upload pending.
- L4: NOT VERIFIED; no physical GE2 traffic, DMA hardware behavior or router testing is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live main and compare it with this checkpoint before ending or handing off. Verify product-source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information and must be reflected when it changes the active gate or next action. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude this check with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Maintain cross-conversation continuity for this same authorized development task.

Continue the same authorized development task across GPT conversations without asking the user what to do next. For each logical source fix, inspect callers/error paths, add regression coverage, run tests, then publish one atomic main commit. Create all blobs, one complete Git tree and one commit before updating main with non-forced compare-and-swap tied to the exact fetched parent SHA. Never force-push, create a development branch or alter the frozen backup. Match Actions results to exact head_sha; pending checks do not block independent work. Before context exhaustion, finish the safe slice and leave this handoff accurate. Never claim unrun tests, firmware artifacts or hardware checks.

## Exact first action for the next GPT

1. Inspect this commit's exact-head RAETH PDMA optional-GE2 target sanitizer/source contract and AI handoff contract; fix only first-causal failures.
2. Check the exact-head XY-C1 run for production-input detection, Build XY-C1, TRX verification and artifact upload separately. Check pending NVRAM audit only when useful; do not wait.
3. Continue broader userland/kernel reliability and security review. The infosvr and HTTPD descriptor fixes are exact-head host PASS; do not repeat them unless a later result reveals a regression.
