# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Parent main: `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62`. The last committed network-utility slice preserves primary errno across interface/VLAN operations. This new slice fixes the same failure mode in bridge membership and teardown helpers. Fetch live main before any future write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Previous exact-head validation

- Current parent `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62`: interface IRQ / shared errno cleanup #47573004960 **PASS**; the GNU89/ASan/UBSan host regression and production source contract both completed successfully.
- Exact-parent XY-C1 #47573004735 **PASS**: firmware-input detection, Build XY-C1, TRX verification and artifact upload all completed successfully on the same SHA. This is L3 evidence for the committed `cf42a7b` product source, not for this uncommitted child.
- AI handoff documentation #47573004792 and workflow-size guard #47573004746 also **PASS** on `cf42a7b`.
- All fetched `push` runs for the parent SHA completed successfully; physical-router L4 remains NOT VERIFIED.

## Current source slice

- `br_add_del_if_internal()` returned after an invalid member/bridge interface name without saving `copy_ifname()`'s errno; a failing socket close could replace the useful EINVAL.
- `br_del_all_ifs()` had the same issue for bridge-name validation and the initial complete-port-list ioctl. Its later detach/down/VLAN-removal loop could report only `-1` while a subsequent operation or close overwrote the first failure's errno.
- The implementation now saves/restores each early failure around close and retains the first errno from the cleanup loop. Existing successful/idempotent behavior and bridge membership policy are unchanged.
- The existing GNU89/ASan/UBSan errno helper regression remains in the focused workflow; the production source contract now checks both bridge mutators and first-error aggregation. The exact-head source workflow and XY-C1 build are required for this child.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup; inspect exact-head push Actions for this child SHA, especially the expanded network-utility errno source contract and XY-C1.
2. Resolve any real source-contract, host-test, or firmware failure at the first causal step. Require Build XY-C1, TRX verification and artifact upload all PASS on one exact production SHA before claiming L3.
3. Continue with another caller-backed network/wireless/router-state consistency defect; do not repeat completed interface IRQ, MTU/MAC, ifconfig IPv4 or VLAN errno slices without new failure evidence.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
