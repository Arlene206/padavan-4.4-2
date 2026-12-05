# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the interface-flags errno slice: `bdd04db826ec5156c976896ff413da54bbe2dae4`. The IPv4 address and legacy MTU getter errno fixes are committed in `cefdf09cd434c2065fd9d647128bfc18fbbd072a` and `bdd04db826ec5156c976896ff413da54bbe2dae4`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. All development remains main-only, one complete-tree commit per logical task, non-forced expected-parent CAS; no branches or force-pushes.
- On exact source `bdd04db`, Interface IRQ errno #47583634257 PASS, workflow-size guard #47583634362 PASS, Process inventory #47583634300 PASS, and WAN route #47583634214 PASS. XY-C1 #47583634282 remained IN_PROGRESS at last poll.
- AI handoff docs #47583634240 failed only because the required literal `one atomic main commit` was capitalized in the handoff. This commit corrects the exact phrase and preserves the mandatory checkpoint and cross-session section. The prior `cefdf09` AI docs run #47583552377 failed for the same exact-string contract; source host regression #47583552312 PASS.
- The older SSHD checker/source validation remains closed: SSHD #47582524459 passed on `95af78c`; Process lifecycle #47582640084 passed on `d9b0cd`. XY-C1 #47582411534 on `33efe93` was still IN_PROGRESS at last poll.
- Latest fully confirmed XY-C1 L3 result is #47581713569 on product SHA `9588b5351d808d41b33c4413066a32102b43041e`, with Build, TRX and artifact all PASS. It does not cover later product sources. Physical-router L4 remains NOT VERIFIED.

## Active task

- `get_interface_flags()` previously returned `-1` but could leave errno unset if interface-name copying or `SIOCGIFFLAGS` failed without a supplied errno. State consumers use errno to distinguish known optional interface absence from UNKNOWN; the empty value is unsafe.
- The change normalizes missing errno to `EIO` and routes both copy and ioctl failure paths through `netutils_errno_after_close()`. Successful flag values and the legacy return convention are unchanged.
- The existing policy executable covers errno-less `EIO`; the interface workflow adds exact source-order checks for both failure paths. The same task corrects the AI handoff literal in response to the exact CI failure above.

## Exact-head verification

- Inspect the interface errno GNU89/ASan/UBSan policy run and production source-order assertions on the exact new SHA.
- Inspect AI handoff docs and workflow-size guard; the expected cross-session phrase is lowercase `one atomic main commit`.
- Inspect exact XY-C1; L3 requires production-input detection, Build, TRX verification and artifact upload all PASS on the same SHA.
- Inspect Process inventory, WAN route and every affected exact-head Action. Pending is not PASS; read logs and repair concrete failures without weakening product contracts.

## Verification boundary

The policy regression validates the shared errno precedence and EIO fallback; the workflow source contract verifies production ordering. Host tests do not prove MIPS router behavior. The previous getter fixes retain the INADDR_ANY sentinel and 1500-byte MTU fallback. No physical-router L4 claim is supported.

## Exact first action for the next GPT

1. Fetch live `main` and verify the exact new commit SHA.
2. Inspect exact-head interface errno, AI handoff, workflow-size and XY-C1 runs; read logs for any failure.
3. Confirm firmware Build, TRX and artifact independently; retain NOT VERIFIED for any incomplete gate.
4. Continue another independent P1 stability/security task from the repository ledger.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
