# Current handoff — 2026-11-30

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; live main at this checkpoint parent: `14d7442a0d3a42bf381fd97d8e94827c91485bab` (`test(rc): accept captured NAT helper status in source contract`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it read-only.
- Startup recovery and bootstrap/protocol/handoff reading were completed once in this continuing project. Do not repeat those completed audits.
- The netfilter conntrack gate is implemented in `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`; `6f053e714e7c6e62b23c2854afeb4ad0af920200` repaired the notification path list, router-mode source contract and initial handoff structure. `c99668e` updated the stale NAT-helper call-count contract.

## Active task
- The production conntrack gate and NAT-helper status checker correction are committed. On checker-fix SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`, Firewall Startup, USB modem identity, Process inventory and WAN route checks all PASS.
- The active handoff phrase correction is committed in `14d7442a0d3a42bf381fd97d8e94827c91485bab`; exact AI handoff run #46552957489 PASS. The cross-session mandate explicitly requires one atomic main commit.
- DDNSTO lifecycle #46552026058 first failed at the initial-start postcondition, but attempt 2 reran only that failed job on identical source SHA `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48` and PASSed. No source/test change was made; treat the first result as transient unless it recurs.
- XY-C1 #46552794858 for product/checker SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2` remains IN_PROGRESS. Do not claim Build/TRX/artifact PASS yet.

## Verification boundary
- On `6f053e714e7c6e62b23c2854afeb4ad0af920200`: PID 1 notification #46552362699, AI handoff #46552362378 and Router-mode update #46552362479 PASS. MiniUPnP select #46552362519, NFQUEUE/SSDP #46552362681, UDP #46552362414 and 802.1x #46552362604 PASS. Firewall #46552362475, USB modem #46552362481, Process inventory #46552362372 and XY-C1 #46552362493 failed on one stale shared NAT-helper source assertion; earlier C/runtime tests passed, while XY Build/TRX/artifact were skipped.
- On checker-fix SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: Firewall Startup #46552794746, USB modem identity #46552794824, Process inventory #46552794691 and WAN route #46552794984 PASS. MiniUPnP UDP #46552794874, NFQUEUE/SSDP #46552794802, select #46552794734 and 802.1x #46552794758 PASS. XY-C1 #46552794858 remains IN_PROGRESS; no Build/TRX/artifact result is claimed.
- On current docs descendant `14d7442a0d3a42bf381fd97d8e94827c91485bab`: AI handoff #46552957489, MiniUPnP UDP #46552957548, NFQUEUE/SSDP #46552957559, select #46552957483 and 802.1x #46552957544 PASS. The descendant changes only handoff/dev-log text; XY-C1 #46552794858 remains validation for unchanged product SHA `c99668e`.
- DDNSTO #46552026058 attempt 1 failed the initial-start postcondition; attempt 2 reran the same failed job on identical source SHA and PASSed. This alone does not establish a product defect or justify a DDNSTO code change.
- No local checkout, local C compilation or local firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Refresh live main and poll exact-source XY-C1 run #46552794858. Confirm Build, TRX verification and artifact upload all PASS before claiming firmware L3; verify artifact metadata and source SHA.
2. Check newly triggered current-head Actions for unexpected failures. DDNSTO attempt 2 passed on the same SHA, so investigate further only if its bounded lifecycle test fails again.
3. Continue with the next concrete userland stability/security defect, add focused regression coverage, and publish one atomic main commit. Pending unrelated Actions do not block independent work.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Do not modify the frozen backup branch.
- Do not force-push, publish partial multi-file commits or infer PASS from PENDING/CANCELLED runs.
- Prefer source fixes and regression tests over repeated analysis, audits or documentation-only churn.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For each logical source/test/workflow slice, publish one atomic main commit after creating all blobs, one complete Git tree and one commit parented to live main; update main with `force:false` and `expected_sha`. Before context exhaustion, finish the safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
