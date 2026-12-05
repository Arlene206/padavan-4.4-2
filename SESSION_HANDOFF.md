# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the IPv4 address-lookup errno slice: `d9b0cd4721f69c4d13ad7bc83afa335e4301cfbe`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. All work stays on main: one atomic complete-tree commit per logical slice, followed by non-forced expected-parent CAS. No branches, PRs or force-push.
- Exact push validation on parent `d9b0cd4721f69c4d13ad7bc83afa335e4301cfbe` passed: Process inventory/lifecycle #47582640084, MiniUPnP select-FD #47582640076, MiniUPnP NFQUEUE SSDP framing #47582640114, 802.1x signal/descriptor safety #47582640108, MiniUPnP UDP receive framing #47582640085, and AI handoff docs #47582640110.
- SSHD checker/source slice is closed for host/source validation: SSHD #47582524459 passed on `95af78c`; exact Process lifecycle #47582640084 passed on `d9b0cd`. XY-C1 #47582411534 for SSHD product source `33efe93ce4835ff64a126f3cbc89ab7ce91495fd` was still IN_PROGRESS at last poll.
- Latest confirmed XY-C1 L3 result is #47581713569 on production SHA `9588b5351d808d41b33c4413066a32102b43041e`: Build, TRX verification and artifact upload all PASS. That evidence does not cover subsequent product-source changes. Physical-router L4 remains NOT VERIFIED.

## Active task

- Source defect: `get_interface_addr4()` handled `copy_ifname()` failure by closing the socket and then forcing `errno = EINVAL`. This discarded specific errors such as `ENAMETOOLONG`, and performed cleanup before preserving the primary error.
- The implementation now saves the original errno with an `EIO` fallback, closes the socket, and restores the primary error through `netutils_errno_after_close()`. The public `INADDR_ANY` sentinel and successful behavior remain unchanged.
- The same atomic slice extends `netutils_errno_cleanup_policy.c` with an `ENAMETOOLONG` preservation case and the interface errno workflow with production ordering assertions. Commit creation and exact-head validation are the next steps.

## Exact-head verification

- The interface IRQ/errno workflow must compile and run all GNU89/ASan/UBSan policy regressions and pass the updated production source-order contract on the exact commit.
- The XY-C1 workflow must run on the exact same product-source SHA; L3 requires its production-input detector, firmware build, TRX verification and artifact upload all to PASS.
- Also inspect exact-head AI handoff documentation, workflow-size, Process inventory and any other affected Actions. Do not treat host-only validation as MIPS firmware proof.

## Verification boundary

The checked policy helper test validates errno precedence, and the source contract verifies the production save → close → restore sequence. This does not establish router runtime behavior. Preserve the existing API sentinel/ABI and do not claim hardware L4 without a physical-router test.

## Exact first action for the next GPT

1. Fetch live `main` and verify the new commit SHA before interpreting any Actions.
2. Inspect the exact-head interface errno and XY-C1 runs; if any step fails, read its job log and correct the first concrete failure without weakening the behavior contract.
3. Confirm firmware Build, TRX and artifact states separately; retain NOT VERIFIED for any missing gate.
4. Continue another independent P1 stability/security slice from the whole-repository ledger.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. One atomic main commit is required for every multi-file slice. Never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
