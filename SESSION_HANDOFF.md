# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before this Process checker correction: b6e205eb759aef0d29766941a1ba28fc45678a0d. Bridge errno hardening is in b6e205eb759aef0d29766941a1ba28fc45678a0d.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched/read-only. Main-only full-tree atomic commits, non-forced expected-parent CAS; no branches or force-pushes.
- Exact b6 Actions: Interface IRQ errno #47584561233 PASS; AI handoff docs #47584561194 PASS; all triggered MiniUPnP, Ethernet, 802.1x, WAN route, WAN DHCP, NVRAM and USB modem regressions PASS. Process inventory umbrella #47584561191 PASS.
- Process lifecycle inventory/fail-closed #47584561239 FAILED at stale source matcher lines 3027–3032 in process-lifecycle-regression.yml: its bridge checker expected raw saved_errno and old direct errno restoration. Sanitizer steps before this source contract had passed. This commit updates the source contract only; exact Process rerun required.
- XY-C1 #47584561283 on b6 was IN_PROGRESS in Build XY-C1; production input detector PASS, Build underway, TRX and artifact pending. No L3 claim until same-SHA Build/TRX/artifact all pass.
- Roadmap is below the 128 KiB documentation guard (125,074 characters at last read). Physical-router L4 remains NOT VERIFIED.

## Active task

- Correct process-lifecycle regression's stale bridge errno source assertions to match the hardened production implementation. The updated matcher verifies EIO fallback and save → close → restore for bridge creation, member/bridge name copies, interface-index lookup, membership inventory and final add/delete ioctl.
- No product source behavior changes in this checker correction. Re-run exact-head Process and interface errno tests; check whether XY-C1 completes on the product SHA.

## Exact-head verification

- Inspect Process lifecycle run and source-contract logs on the new SHA; confirm the full GNU89/ASan/UBSan and source validation steps pass.
- Inspect Interface IRQ errno and AI handoff docs; verify roadmap remains below 131,072 bytes.
- Inspect XY-C1 Build, TRX verification and artifact upload independently on the same exact product SHA; retain NOT VERIFIED if any gate is pending or skipped.

## Verification boundary

The bridge product change passed its focused Interface IRQ source+sanitizer workflow on b6 (#47584561233), but Process lifecycle's independent legacy matcher failed. This commit updates only that matcher. Exact Process pass and same-SHA firmware L3 are not yet claimed; no physical-router L4 has been performed.

## Exact first action for the next GPT

1. Fetch live main and verify the new Process checker commit SHA.
2. Inspect exact Process and Interface IRQ jobs and logs; repair any remaining stale contract or genuine test failure.
3. Confirm same-SHA XY-C1 Build, TRX and artifact independently.
4. Continue another P1 source defect only after resolving the current exact-head gate results.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update main with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
