# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the workflow indentation correction: c8453732469fb022413d29d17dd84b476eb00042. Bridge errno hardening is in 81e2108d340d9aa60a7de7cceb756555da1f8837; its source-contract updates are in c8453732469fb022413d29d17dd84b476eb00042.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched/read-only. Main-only full-tree atomic commits, non-forced expected-parent CAS; no branches or force-pushes.
- On 81e2108, the Interface IRQ sanitizer policy executable passed, but the source-order step failed because ifconfig and bridge-mutator contract assertions had stale raw-errno matchers. WAN route #47584107553 PASS; AI handoff #47584107437 PASS; Process inventory #47584107590 PASS; most independent MiniUPnP, PPP/WAN, USB, wireless, and IPv6 checks passed. XY-C1 #47584107484 was still IN_PROGRESS at last poll.
- The c845373 workflow update matched the normalized EIO source but a continuation line escaped the YAML block indentation, creating run #47584242655 with zero jobs. This follow-up repairs only the indentation. The previous WAN-route stale matcher was corrected and passed on b2e971c (#47583970123).
- Latest fully confirmed XY-C1 L3 is #47581713569 on older product SHA 9588b5351d808d41b33c4413066a32102b43041e (Build/TRX/artifact PASS for that SHA only). Physical-router L4 remains NOT VERIFIED.

## Active task

- Restore valid YAML/Python indentation in the Interface IRQ workflow after the source-contract matcher updates. The matcher checks the already-existing EIO fallbacks in ifconfig and br_add_del_if_internal, plus the new bridge error paths. No product code is changed in this correction.
- Verify the next workflow run creates a real job and executes the full GNU89/ASan/UBSan policy binaries and production source contract.

## Exact-head verification

- Inspect the Interface IRQ workflow run and job list on the new exact SHA; a workflow run with zero jobs is not a pass.
- Verify the source-order contract completes, including get_interface_flags, get_interface_addr4, get_interface_mtu, bridge create/delete, bridge-empty inventory and membership query cleanup.
- Inspect WAN route, AI handoff, workflow-size and XY-C1 runs; XY-C1 L3 requires input detection, firmware Build, TRX verification and artifact upload on the same SHA.

## Verification boundary

The compiled sanitizer policy binary passed on 81e2108; the production source-order check failed on a stale matcher. c845373 corrected the matcher but did not execute because of invalid YAML block indentation. This commit repairs that formatting only. Do not claim source-order PASS until exact-head Actions execute successfully. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and verify the new workflow correction SHA.
2. Inspect Interface IRQ workflow/job logs; confirm the job exists and all policy/source steps pass.
3. Inspect WAN route and same-SHA XY-C1 Build/TRX/artifact, plus AI handoff and workflow-size.
4. Continue independent P1 stability/security work while any unrelated checks are pending.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update main with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, tests and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
