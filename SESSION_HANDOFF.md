# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Current main: `e1adc23622f5e20cd5903f57020e64319debebae` (ifconfig errno matcher correction). Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged and read-only; all writes remain main-only, atomic, non-forced exact-SHA CAS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Active task

- Ifconfig status/errno fix is committed on `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24`; its host policy test passed. The source-order check originally failed only on an escaped-newline matcher, corrected on `e1adc23622f5e20cd5903f57020e64319debebae`.
- Exact-head Interface IRQ rerun #47575671941 and AI handoff docs #47575671925 on e1adc were in progress at last poll; workflow-size guard #47575672038 was also in progress. Earlier on 31d9, docs #47575400822, process inventory #47575400773 and workflow-size #47575400815 passed.
- Exact XY-C1 for product SHA `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` remains #47575400914: production-input detection passed; Build XY-C1 was in progress, TRX and artifact upload pending. This still does not meet L3.
- New caller-backed iNIC state defect: during runtime VLAN reconfiguration, `switch_config_vlan()` used boolean `is_interface_up(IFNAME_INIC_MAIN)`. That wrapper maps EACCES/EIO and other probe errors to false; the caller then skipped the checked `mlme_radio_rt` read and treated UNKNOWN as “down”, potentially clearing required isolation state. The new child replaces it with direct checked flags plus a status policy that accepts only successful probes or ENODEV/ENXIO absence.

## Previous exact-head validation

- Baseline `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62` passed exact push validation including XY-C1 Build/TRX/artifact (#47573004735), interface errno (#47573004960), docs (#47573004792) and workflow-size (#47573004746).
- Bridge cleanup source `c194189617dd45dda94e1992ef70759da3a67193` focused tests passed (#47574508742); bridge membership retry source `5e708565afac5b994e4318e2872d1267b167051a` focused tests passed (#47574790891).
- Handoff/process matcher correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: docs #47574984934, process lifecycle #47574984892 and workflow-size #47574984889 all **PASS**.
- Ifconfig source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24`: compiled helper test passed; source matcher initially failed (#47575400907) because it looked for a literal backslash-n before `err:`. Corrected in e1adc; exact recheck #47575671941 was pending. AI docs #47575400822, process inventory #47575400773 and workflow-size #47575400815 passed on 31d9.
- XY-C1 #47575400914 for 31d9 had production-input detector PASS and Build in progress, with TRX/upload pending at last poll. Hardware L4 remains NOT VERIFIED.

## Current source slice

- `switch_config_vlan()` must only treat the optional RT3352 iNIC main interface as down when the kernel positively reports absence (ENODEV/ENXIO) or the flags query succeeds with IFF_UP clear.
- The old boolean `is_interface_up()` collapsed every get-flags failure into false. Because the caller skipped the checked MLME radio read when false, transient EACCES/EIO could be misinterpreted as a safe-down state before deciding whether to clear switch isolation.
- The current child calls `get_interface_flags()` with a cleared errno, converts its negative result through `rc_bridge_init_inic_interface_probe_status()`, preserves non-absence errors and maps missing errno to EIO. Only after that gate does it read `mlme_radio_rt` and call the existing isolation-reset policy.
- Added GNU89/ASan/UBSan policy cases for successful-up/down, ENODEV/ENXIO optional absence, EACCES/EPERM/EIO and missing-errno behavior. The LAN bridge wait workflow already compiles this policy test and runs the source contract; exact-head validation is pending.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Poll the exact-head LAN bridge and wireless radio Actions for this iNIC tri-state child; require the new GNU89/ASan/UBSan policy cases and the updated `check_bridge_init_waits.py` source contract to pass.
2. Recheck Interface IRQ #47575671941 and AI handoff docs #47575671925 for the e1adc matcher correction. Poll XY-C1 #47575400914 for the prior `31d9...` source, and require Build/TRX/artifact success on the latest iNIC production SHA before claiming L3.
3. Continue with another independent caller-backed inconsistency while Actions are pending; do not regress to boolean “absent/down” state in bridge, VLAN or wireless transitions.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Work main-only and make one atomic main commit per logical engineering slice. Build every changed blob and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
