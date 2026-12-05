# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Parent main: `ed4dab1d163b959a8dface18d4318573c864bba8`. The bridge membership/teardown errno slice is committed on `c194189617dd45dda94e1992ef70759da3a67193`; this new child fixes retry-scan errno precedence after an idempotent bridge mutation race. Fetch live main before any future write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Previous exact-head validation

- Current parent `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62`: interface IRQ / shared errno cleanup #47573004960 **PASS**; the GNU89/ASan/UBSan host regression and production source contract both completed successfully.
- Exact-parent XY-C1 #47573004735 **PASS**: firmware-input detection, Build XY-C1, TRX verification and artifact upload all completed successfully on the same SHA. This is L3 evidence for the committed `cf42a7b` product source, not for this uncommitted child.
- AI handoff documentation #47573004792 and workflow-size guard #47573004746 also **PASS** on `cf42a7b`.
- On bridge source SHA `c194189617dd45dda94e1992ef70759da3a67193`, Interface IRQ errno workflow #47574508742 passed; the AI docs run #47574508655 first failed because the live handoff omitted the mandatory conditional-edit sentence. A docs-only contract correction is committed on `ed4dab1d163b959a8dface18d4318573c864bba8`; its AI docs run #47574609289 was in progress at last poll. XY-C1 #47574508596 was also still running after host validation; exact Build/TRX/artifact completion remains to be confirmed. Hardware L4 remains NOT VERIFIED.

## Current source slice

- `br_add_del_if_internal()` returned after invalid member/bridge interface names without preserving `copy_ifname()` errno across `close()`; `br_del_all_ifs()` had matching early-return and first-cleanup-errno defects.
- Commit `c194189617dd45dda94e1992ef70759da3a67193` applies the fix and extends the source contract. Its exact Interface IRQ workflow passed host compile/runtime and source-order assertions (#47574508742); exact XY-C1 #47574508596 and AI docs follow-up #47574609289 must be polled.
- New confirmed race: after an add/delete ioctl returns the kernel's idempotent-race errno (EBUSY/EINVAL), `br_add_del_if_internal()` rechecks bridge membership. If that inventory ioctl fails (for example EACCES/EIO), the code previously restored the original EBUSY/EINVAL, masking the failed recheck and losing the actionable cause.
- The current child adds `bridge_membership_retry_errno()`: a failed recheck preserves its errno (or EIO fallback); a successful but unsatisfied recheck keeps the original operation errno; a satisfied recheck remains success. Added policy regressions for both sides and wired GNU89/ASan/UBSan execution plus production source assertions into the focused workflow.
- This new child is not yet committed or validated. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Poll exact-head Actions for `c194189617dd45dda94e1992ef70759da3a67193` (XY-C1 #47574508596) and docs correction `ed4dab1d163b959a8dface18d4318573c864bba8` (AI docs #47574609289); diagnose any failure before treating the earlier bridge slice as closed.
2. Validate the current bridge retry-errno child on its exact SHA, including the new compiled policy regression and source contract. Require Build XY-C1, TRX verification and artifact upload all PASS on one exact production SHA before claiming L3.
3. Continue with another distinct caller-backed network/wireless/router-state defect while independent checks are pending; do not repeat already-covered IRQ, MTU/MAC, ifconfig IPv4, VLAN, or bridge cleanup errno work without new evidence.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
