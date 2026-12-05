# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the legacy MTU lookup errno slice: `cefdf09cd434c2065fd9d647128bfc18fbbd072a`. The prior IPv4 address-lookup fix is committed as `cefdf09cd434c2065fd9d647128bfc18fbbd072a`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. All work is main-only, one complete-tree atomic commit per logical slice, non-forced expected-parent CAS; no branches, PRs or force-push.
- On `cefdf09`, workflow-size guard #47583552374 PASS. Interface errno #47583552312 had its job running; XY-C1 #47583552232 and several independent regressions were queued/in progress at last poll. The exact-head push set contained 19 runs.
- The older SSHD checker/source validation remains closed: SSHD #47582524459 passed on `95af78c`; Process lifecycle #47582640084 passed on `d9b0cd`. XY-C1 #47582411534 on `33efe93` was still IN_PROGRESS at last poll.
- Latest confirmed XY-C1 L3 result remains #47581713569 on product source `9588b5351d808d41b33c4413066a32102b43041e`, with Build, TRX and artifact all PASS. It does not cover later product sources. Physical-router L4 remains NOT VERIFIED.

## Active task

- Follow-up source defect: `get_interface_mtu()` returned its legacy `INADDR_ANY` sentinel after `copy_ifname()` failure but did not preserve the specific errno across `close(sockfd)`. This allowed descriptor cleanup to overwrite the interface-name error.
- The change saves errno (using `EIO` only if unset), closes the descriptor, then restores the saved error with `netutils_errno_after_close()`. It deliberately retains the existing 1500-byte ioctl-failure fallback and sentinel ABI.
- The focused interface errno workflow now statically checks both the previous IPv4 address getter and this legacy MTU getter. Commit creation and exact-head Actions remain the next steps.

## Exact-head verification

- Inspect the interface errno workflow's GNU89/ASan/UBSan runs and both production source-order assertions on the exact new SHA.
- Inspect exact XY-C1; L3 requires production-input detection, firmware Build, TRX verification and artifact upload all PASS on that same SHA.
- Inspect workflow-size, Process inventory, WAN route, NVRAM and other affected exact-head Actions. Pending work is not a pass; use the logs and repair concrete failures.

## Verification boundary

The existing policy executable tests errno precedence; the source contract pins production save → close → restore ordering. This proves host policy/source invariants only, not physical router behavior. Preserve the legacy MTU return fallback and do not claim hardware L4 without device testing.

## Exact first action for the next GPT

1. Fetch live `main` and verify the exact new commit SHA.
2. Inspect the exact-head interface errno and XY-C1 workflow runs and read logs for any failures.
3. Confirm Build, TRX and artifact outcomes independently; retain NOT VERIFIED if any gate is missing.
4. Continue an independent P1 stability/security task from the repository ledger.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. One atomic main commit is required for every multi-file slice. Never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
