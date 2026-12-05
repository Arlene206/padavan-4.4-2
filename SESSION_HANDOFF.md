# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the WAN VLAN checker correction: `78e204785b3bec5292d548478aa70993ed29e32a`. The interface errno normalization product fix is `78e204785b3bec5292d548478aa70993ed29e32a`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. Main-only complete-tree commits, non-forced expected-parent CAS; no branches or force-pushes.
- On exact source `78e2047`: Interface IRQ errno #47583793306 PASS; AI handoff docs #47583793292 PASS; workflow-size guard #47583793373 PASS; Ethernet parser #47583793321 PASS; MTU query #47583793251 PASS; IPv4 input #47583793311 PASS; hardware address query #47583793240 PASS; signed flags #47583793349 PASS; AP/router checked consumers #47583793341 PASS; IPv6 prefix/type #47583793221/#47583793241 PASS; 802.1x #47583793357, WAN sysfs #47583793332, USB modem #47583793236 and MiniUPnP select #47583793356 PASS.
- WAN route #47583793223 failed only at `scripts/check_wan_vlan_setup.py`: it expected the old literal `errno = saved_errno` in `get_interface_flags()`, while the new source correctly uses `netutils_errno_after_close()` and EIO normalization. All prior 43 steps passed. This checker-only correction updates the expected production source ordering; exact rerun is next.
- XY-C1 #47583793249 and Process inventory #47583793262 were IN_PROGRESS at last poll; MiniUPnP datagram #47583793404, wireless radio #47583793216 and NVRAM audit #47583793213 also remained IN_PROGRESS.
- Latest confirmed XY-C1 L3 result still belongs to production SHA `9588b5351d808d41b33c4413066a32102b43041e` (#47581713569), where Build, TRX and artifact passed. It does not cover newer product sources. Physical-router L4 remains NOT VERIFIED.

## Active task

- Repair the WAN VLAN checker’s stale `get_interface_flags()` source matcher. The old matcher expected direct errno restoration; the shared helper now saves a nonzero primary errno (EIO fallback), closes the socket, then restores errno with `netutils_errno_after_close()`.
- The updated checker verifies source-order for both interface-name copy failure and SIOCGIFFLAGS failure. No production source or functional assertion was relaxed; run the WAN route workflow again on the new exact SHA.

## Exact-head verification

- Inspect exact-head WAN route job: `scripts/check_wan_vlan_setup.py` must pass after its matcher update, while all existing runtime and topology regressions remain enabled.
- Inspect Interface IRQ errno and AI handoff docs on the new head, plus workflow-size guard and affected independent Actions.
- Inspect exact XY-C1 and Process inventory runs. L3 requires production-input detection, Build, TRX and artifact upload all PASS on the same product SHA.

## Verification boundary

This correction updates a static source contract only. Earlier Interface IRQ policy runtime and source contract passed on `78e2047`, but the WAN checker rerun has not yet passed. Host policy regressions do not prove physical-router behavior; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and verify the new checker commit SHA.
2. Inspect exact-head WAN route, Interface IRQ, AI handoff and XY-C1 runs; read and fix any concrete failed step.
3. Confirm Build, TRX and artifact status independently; do not infer L3 from a generic completed status.
4. Continue the next concrete P1 networking/service defect without waiting on independent PENDING Actions.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
