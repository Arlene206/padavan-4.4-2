## Current repository state

- Wireless product-source baseline: `6c223a6838ba81e07127b8324f80383a7ac1c353`. This commit removed an obsolete unused local from `manual_change_guest_status()` and aligned the dedicated guest source contract with checked readback and `write_failure_errno`; production runtime semantics remain those already covered by the GNU89 policy regression.
- Exact-head Wireless push #47666057717 passed steps 3–15, including compile/runtime policy tests and the dedicated manual guest AP readback contract. It then failed at step 16 (GPIO Wi-Fi checked-toggle contract), whose duplicated guest marker list still asserted `return-saved_errno`. This commit updates that list to the current readback gate, explicit 2.4/5 GHz runtime assignments and original-error preservation, while retaining the six GPIO button-route assertions.
- On parent SHA `6c223a6`, AI handoff docs #47666057632 PASS; workflow-size guard #47666057644 PASS; iNIC #47666057568, watchdog #47666057600, and wireless restart-marker #47666057598 PASS. XY-C1 #47666057634 was in cross-build setup; Process inventory #47666057575, NVRAM audit #47666057561, Process regression #47666057592, USB modem #47666057608 and HTTPD #47666057569 were still running. Their final states must be checked against their exact head SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Legacy PR #1 is CLOSED but unmerged. Its head `ba48e22609e0c81ad757b06756fe91d05f39cbf6` is 17 commits ahead of merge base `9d5a5cb4ab574c0e610ed7a0815c0b1ad749da74`; 13 changed paths include AliDDNS CA-bootstrap and HMAC-SHA1 implementation/tests. Compare every changed path against main and preserve/port non-duplicated valid work directly to main; do not use its branch or reopen the PR.

## Active task

1. Inspect the exact-head Wireless push run for THIS COMMIT. Require step 16 and every downstream Wireless check to PASS; investigate any first causal failure rather than weakening the contract.
2. Inspect the exact-head XY-C1 Build, TRX and artifact stages, plus the still-running host checks recorded above.
3. Complete the mandatory PR #1 preservation review by checking its 13 paths against current main and porting only valid, non-duplicated AliDDNS work directly to main in atomic slices.
4. Resume the highest-priority caller-backed reliability task from the live roadmap.

## Verification boundary

- On parent `6c223a6838ba81e07127b8324f80383a7ac1c353`, Wireless steps 3–15 PASS; step 16 failed only on the obsolete `saved_errno` marker. The revised GPIO guest source contract is in THIS COMMIT; its exact-head Actions result is pending.
- Exact-parent AI docs #47666057632 and workflow-size guard #47666057644 PASS. iNIC #47666057568, watchdog #47666057600 and wireless restart-marker #47666057598 PASS. Remaining host workflows and XY-C1 #47666057634 were pending at inspection.
- Prior XY-C1 Build/TRX/artifact pass on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` applies only to that exact product-source tree. No later L3 pass is inferred here.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect THIS COMMIT's exact-head Wireless and AI docs push runs. In the Wireless job, confirm GPIO step 16 passes and inspect all downstream checks. Resolve the exact-head XY-C1 job to its Build, TRX and artifact outcomes. Then compare all 13 legacy PR #1 paths with current main and preserve valid, non-duplicated AliDDNS changes directly on main, followed by exact-SHA validation. Keep the frozen backup untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
At session end compare live main, branch inventory, source baseline, exact-head Actions, verification boundary and first next action against this file. Update this checkpoint only when those facts materially change; do not create a no-op handoff commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify the frozen backup, or use a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI state. Continue engineering rather than stopping at analysis or asking the user to choose the next task.
