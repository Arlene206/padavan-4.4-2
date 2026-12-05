# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the bridge errno-normalization slice: b2e971cc806bec64b836c57729e200a70f15daea. The preceding checker correction is b2e971cc806bec64b836c57729e200a70f15daea; the interface flags source change it validates is 78e204785b3bec5292d548478aa70993ed29e32a.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched/read-only. Main-only complete-tree atomic commits and non-forced expected-parent CAS; no branches or force-pushes.
- On 78e2047, Interface IRQ errno #47583793306 PASS; AI handoff docs #47583793292 PASS; workflow-size guard #47583793373 PASS; Process inventory #47583793262 PASS; Ethernet/MTU/IPv4/HW-address, interface flags, AP/router, IPv6 prefix/service, 802.1x, WAN sysfs, USB modem and MiniUPnP select/datagram checks passed.
- WAN route #47583793223 failed only at the checker’s stale direct-errno matcher after 43 preceding steps passed. The matcher correction was committed in b2e971c; its exact-head WAN route and AI docs runs were still PENDING/IN_PROGRESS at last poll.
- XY-C1 #47583793249 on 78e2047 and several other independent checks were still running at last poll. Latest confirmed XY-C1 L3 is #47581713569 for older product SHA 9588b5351d808d41b33c4413066a32102b43041e (Build/TRX/artifact PASS only for that SHA). Physical-router L4 remains NOT VERIFIED.

## Active task

- Harden bridge syscall error reporting: bridge create/delete and empty-inventory ioctls previously returned an unset errno if the syscall failed without one; two bridge-name copy paths overwrote the specific copy error; and the membership snapshot failure branch could return -1 with errno zero.
- The source now preserves precise copy errors, uses EIO only for errno-less failures, and restores ioctl failures after close through the common errno helper. Bridge ownership, fail-closed inventory handling and idempotent race policy are unchanged.
- The focused Interface IRQ/errno workflow source contract now checks bridge create/delete, bridge-empty inventory, bridge_has_ifindex() name validation and the membership query error/cleanup order. Exact-head tests and XY-C1 are next.

## Exact-head verification

- Inspect Interface IRQ/errno GNU89/ASan/UBSan policy and source-contract run on the exact bridge-fix SHA.
- Inspect WAN route rerun after the stale checker correction in b2e971c; fix any remaining contract failure without relaxing production invariants.
- Inspect exact AI handoff, workflow-size, Process inventory and XY-C1 workflows. L3 requires input detection, Build, TRX and artifact on the same product-source SHA.

## Verification boundary

These changes preserve errno and known failure semantics; they do not change bridge ownership or kernel topology rules. Host policy/source tests do not prove MIPS runtime or physical-router behavior. Do not claim L3 unless exact same-SHA Build/TRX/artifact all PASS; hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the new bridge-fix SHA.
2. Inspect the exact-head interface errno and WAN route checker runs, then AI docs and XY-C1; read all failed job logs.
3. Confirm Build, TRX and artifact separately; retain NOT VERIFIED where any gate is missing.
4. Continue another independent P1 network/service defect while unrelated PENDING Actions run.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update main with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
