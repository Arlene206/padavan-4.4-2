# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the bridge member-name errno fallback is 6494705cf465d07c0041a12342f739f4f5598940. The bridge hardening source slice is 81e2108d340d9aa60a7de7cceb756555da1f8837; checker corrections and workflow indentation are c8453732469fb022413d29d17dd84b476eb00042 and 6494705cf465d07c0041a12342f739f4f5598940.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched/read-only. Main-only full-tree commits and non-forced expected-parent CAS; no branches or force-pushes.
- On exact source 6494705, sanitizer policy executable in Interface IRQ #47584396149 PASS; its source-order step FAILED at bridge member-name validation because the first copy branch still used raw saved errno while the checker correctly requires the EIO fallback. This commit closes that final production gap. Workflow-size guard #47584396241 PASS; 802.1x #47584396247, MiniUPnP NFQUEUE #47584396268, datagram #47584396294 and select #47584396312 PASS.
- AI handoff docs #47584396257 failed only because REFACTOR_ROADMAP.md was 132,002 bytes, 930 bytes above the 131,072-byte hard limit. This commit consolidates redundant recent errno entries while retaining the current network/bridge status.
- Older exact-head WAN route checker correction #47583970123 PASS on b2e971c; AI handoff #47583970070 PASS on b2e971c. Process inventory #47584107590 PASS on 81e2108. Other exact-head test results are tracked on their individual SHAs; do not transfer them to this new SHA without rerun.
- The latest previously confirmed XY-C1 L3 evidence is still #47581713569 on older product SHA 9588b5351d808d41b33c4413066a32102b43041e, where Build/TRX/artifact passed. It does not cover subsequent product changes. Physical-router L4 remains NOT VERIFIED.

## Active task

- Finish bridge errno normalization. In br_add_del_if_internal(), the ifname copy failure branch did not convert errno-less failures to EIO. Normalize it before close and retain the common errno-after-close restoration, matching the bridge-name and inventory branches.
- Compact redundant recent roadmap records to restore the documented 128 KiB limit; detailed individual changes remain in dev_log.md and the module dashboard.

## Exact-head verification

- Inspect the exact new Interface IRQ run: GNU89/ASan/UBSan policy binaries and every source-order assertion must pass.
- Inspect exact new AI handoff documentation and workflow-size checks; roadmap must remain ≤131,072 bytes and the exact handoff literals remain intact.
- Inspect WAN route and XY-C1 if triggered. L3 requires firmware-input detection, Build, TRX verification and artifact upload on the same product-source SHA.

## Verification boundary

The prior sanitizer binary passed but the source-order contract failed on the remaining errno-less member-name copy branch. No claim of full bridge source-contract PASS until exact-head workflow succeeds. The roadmap compaction is documentation-only. Host tests do not prove MIPS runtime or physical-router behavior; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the new commit SHA.
2. Inspect exact-head Interface IRQ and AI docs jobs and logs; ensure real jobs ran and all steps passed.
3. Check same-SHA XY-C1 Build, TRX and artifact independently if triggered; retain NOT VERIFIED where any gate is missing.
4. Continue another P1 stability/security task without waiting on unrelated PENDING Actions.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update main with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, tests and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
