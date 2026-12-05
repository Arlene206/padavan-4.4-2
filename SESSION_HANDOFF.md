# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Current main before this slice: 21e7c497d440022946b81c77cefa27659cd39c6c. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched and read-only.
- Main-only workflow remains one complete Git tree/commit per logical task, then non-forced exact-parent SHA compare-and-swap. No branches, PRs or force-pushes.
- The latest parent 21e7c497d440022946b81c77cefa27659cd39c6c passed every fetched push Action except XY-C1, which was still building. LAN bridge #47575902136, wireless radio #47575902230, IPv6 service-type #47575902192, AI handoff docs #47575902042, process inventory #47575902039, process lifecycle #47575902047 and NVRAM transaction audit #47575902137 all completed SUCCESS.
- The ifconfig errno matcher correction descendant e1adc23622f5e20cd5903f57020e64319debebae passed Interface IRQ #47575671941, AI docs #47575671925 and workflow-size #47575672038. Exact XY-C1 for the prior ifconfig product SHA 31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24 remained #47575400914: detector PASS, Build in progress, TRX and artifact pending.
- Startup recovery was completed once for this continuous-development session. Fetch live main before every future write.

## Active task

- Bridge cleanup errno and bridge membership retry errno fixes remain committed in ancestors c194189617dd45dda94e1992ef70759da3a67193 and 5e708565afac5b994e4318e2872d1267b167051a; their focused Interface IRQ workflows #47574508742 and #47574790891 passed.
- The ifconfig positive-status errno fix is 31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24; its source-contract matcher was corrected in e1adc23622f5e20cd5903f57020e64319debebae. Exact Interface IRQ #47575671941, docs #47575671925 and workflow-size #47575672038 now all PASS.
- The iNIC tri-state probe correction is committed on 21e7c497d440022946b81c77cefa27659cd39c6c; exact LAN bridge #47575902136 and wireless radio #47575902230 PASS, including bridge-init policy compile/runtime and source checks. The IPv6 service-type workflow #47575902192 also passed on that parent.
- Current slice: all five lossy interface-existence checks in net6.c treated EACCES/EIO/errno-less probe errors as “not present”. The per-device IPv6 sysctl writer could report success without writing, the bridge neighbor gc sysctl could be silently skipped, and address/route/neighbor cleanup could return success without doing its work. The new code reuses wan6_interface_presence_status(): only ENODEV/ENXIO are a successful absence; other probe errors propagate. Exact IPv6 workflow validation for this child is pending.
- Exact XY-C1 run #47575902097 for production source 21e7c497d440022946b81c77cefa27659cd39c6c had passed its production-input detector and all host tests through the listed source validation; Build XY-C1 remained IN_PROGRESS, TRX and artifact upload PENDING at last poll. No L3 claim.

## Previous exact-head validation

- Baseline cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62 passed exact push validation, including XY-C1 Build/TRX/artifact #47573004735, Interface IRQ #47573004960, docs #47573004792 and workflow-size #47573004746.
- Bridge cleanup source c194189617dd45dda94e1992ef70759da3a67193 focused tests PASS #47574508742. Bridge membership retry source 5e708565afac5b994e4318e2872d1267b167051a focused tests PASS #47574790891.
- Handoff/process matcher correction a27e02b3a1986dbf011ab2c016c90824fa6fd98b: docs #47574984934, process lifecycle #47574984892 and workflow-size #47574984889 PASS.
- Ifconfig errno fix 31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24: compiled GNU89/ASan/UBSan policy test PASS; source matcher issue repaired in e1adc23622f5e20cd5903f57020e64319debebae, whose Interface IRQ #47575671941, docs #47575671925 and workflow-size #47575672038 all PASS.
- iNIC probe correction 21e7c497d440022946b81c77cefa27659cd39c6c: LAN bridge #47575902136, wireless radio #47575902230 and IPv6 service-type #47575902192 PASS; AI docs #47575902042, process inventory #47575902039, Process fail-closed #47575902047 and NVRAM audit #47575902137 PASS. XY-C1 #47575902097: detector PASS; Build still IN_PROGRESS; TRX and artifact upload PENDING.
- Physical router L4 remains NOT VERIFIED.

## Current source slice

- The IPv6 subsystem used legacy is_interface_exist() in write_ipv6_conf_operation(), the bridge neighbor gc_stale_time gate, and clear_if_addr6()/clear_if_route6()/clear_if_neigh6(). The boolean helper turns every get_interface_index() error into “absent”.
- This could silently skip per-interface IPv6 sysctl writes and still return success; skip the required bridge neighbor sysctl; or report successful teardown when an address/route/neighbor flush had never been attempted because the presence probe failed for EACCES/EIO.
- The new ipv6_interface_presence_read() calls get_interface_index() with a cleared errno and routes the result through existing tested wan6_interface_presence_status(). Only ENODEV/ENXIO are expected absence. Unknown/error states propagate as positive errno for sysctl setup and as -1 with errno preserved for the legacy clear helpers.
- Existing GNU89/ASan/UBSan wan6_teardown_policy.c tests already cover present, ENODEV/ENXIO absence, EACCES/EPERM/EIO, zero-index and missing-errno cases. The IPv6 source checker now pins the presence-probe → error gate → absent skip → operation order at all five callers. Exact-head validation pending.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Poll exact-head IPv6 service-type workflow for this child. Require the GNU89/ASan/UBSan WAN6 interface-presence test and new check_ipv6_service_type_status.py source-order assertions to pass.
2. Poll XY-C1 run #47575902097 for production source 21e7c497d440022946b81c77cefa27659cd39c6c; require Build XY-C1, TRX verification and artifact upload all PASS on that same SHA before claiming L3.
3. Continue with a distinct caller-backed router-state/configuration defect while unrelated Actions are pending; do not revert to lossy boolean existence probes in state-changing paths.

## Verification boundary

- Parent 21e7c497d440022946b81c77cefa27659cd39c6c has exact-head LAN bridge, wireless radio, IPv6 service-type, process, NVRAM and handoff validation PASS; its XY-C1 build had not completed at the last poll. The new IPv6 interface-probe correction is not validated until its exact-head run completes.
- Physical router runtime has not been performed; hardware L4 remains NOT VERIFIED.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Work main-only and make one atomic main commit per logical engineering slice. Build every changed blob and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For parent main 21e7c497d440022946b81c77cefa27659cd39c6c, every fetched push Action except XY-C1 completed SUCCESS: LAN bridge #47575902136, wireless radio #47575902230, IPv6 service-type #47575902192, AI docs #47575902042, process inventory #47575902039, Process fail-closed #47575902047 and NVRAM audit #47575902137 all passed. XY-C1 #47575902097 had detector PASS and Build IN_PROGRESS; TRX and artifact upload were PENDING. The IPv6 interface-probe correction described above is the current child and still requires exact-head validation.
