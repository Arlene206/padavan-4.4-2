# Current session handoff — 2026-12-05 UTC

## Current repository state

- Source/product baseline remains `c96e2e828c2890b7723b752b50ddd95d68596802`; live main before this checker correction is `b36230a5f939c639601304bbbf8d80546661f877`. The only changes from the source baseline through b362 are handoff/log/checker updates; no firmware production source changed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Development remains main-only, one complete Git tree/commit per logical task, followed by a non-forced exact-parent SHA compare-and-swap. Never create development branches, PRs, or force-push.
- IPv6 interface-presence changes in `net6.c` are already present on the product baseline. The standalone IPv6 service-type source contract #47576697017 passed on c96.
- Exact b362 push checks: Process inventory #47577155750 PASS; AI handoff docs #47577155794 PASS; Firewall Startup #47577155680, WAN DHCP callback #47577155694, USB modem #47577155845, 802.1x #47577155775 and MiniUPnP suites #47577155739/#47577155807/#47577155769 PASS.
- WAN route #47577155708 FAILED on exact b362 at inline source-contract line 291: the workflow still expected the removed `is_interface_exist()` check in the three IPv6 flush functions. Its preceding 62 steps, including all compiled regressions, passed. The cause is a stale duplicate workflow assertion, not a new production failure; this commit updates it.
- XY-C1 #47577155782 was IN_PROGRESS on exact b362 at the last check. No firmware Build/TRX/artifact success is inferred from that pending run.
- Hardware/router runtime L4 remains NOT VERIFIED. Fetch live main before every write.

## Active task

- Immediate validation repair: update the inline IPv6 cleanup contract in `.github/workflows/wan-route-status.yml` to match the already-committed checked tri-state interface reader. For each of `clear_if_addr6()`, `clear_if_route6()`, and `clear_if_neigh6()`, require presence probe → probe error/errno propagation → confirmed absence skip → argv-based `eval()`; reject `is_interface_exist()`.
- The next product-source engineering task remains OpenVPN TAP/TUN lifecycle: replace lossy `is_interface_exist()` calls in start/stop with a checked interface-index query. Only ENODEV/ENXIO are confirmed absence; EACCES/EIO/unknown must abort instead of causing duplicate `--mktun` or false-success stop.

## Previous exact-head validation

- Bridge cleanup errno fix `c194189617dd45dda94e1992ef70759da3a67193`: Interface IRQ focused workflow #47574508742 PASS.
- Bridge membership retry-errno fix `5e708565afac5b994e4318e2872d1267b167051a`: Interface IRQ focused workflow #47574790891 PASS.
- Handoff/process matcher correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: docs #47574984934, process lifecycle #47574984892, workflow size #47574984889 PASS.
- Ifconfig errno source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` plus matcher correction `e1adc23622f5e20cd5903f57020e64319debebae`: Interface IRQ #47575671941, docs #47575671925 and workflow size #47575672038 PASS.
- iNIC UNKNOWN-probe fix `21e7c497d440022946b81c77cefa27659cd39c6c`: LAN bridge #47575902136, wireless radio #47575902230, IPv6 service-type #47575902192, docs #47575902042, process inventory #47575902039, process fail-closed #47575902047, NVRAM audit #47575902137 and XY-C1 #47575902097 all PASS.
- IPv6 tri-state interface-presence fix `c96e2e828c2890b7723b752b50ddd95d68596802`: exact IPv6 service-type #47576697017 PASS; XY-C1 reached the checker mismatch above and skipped firmware build.

## Current source slice

- `net6.c` already uses `ipv6_interface_presence_read()` for per-interface IPv6 sysctl writes, bridge neighbor-GC sysctl, and address/route/neighbor flushes. Unknown probe failures propagate; only confirmed absence is skipped.
- `scripts/check_modem_wan_start_status.py` was brought into line with the tri-state global/concrete-interface writer contract in b362.
- The b362 WAN-route Actions run exposed a second, duplicated stale assertion inside the workflow's inline checker. This correction changes only the workflow contract and adds no production-code behavior.
- The next source task is OpenVPN TUN/TAP presence handling as specified above.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and verify exact-head Actions for this workflow-contract correction. WAN route regression must PASS; check AI docs and workflow-size checks; record the exact XY-C1 detector/build/TRX/artifact outcome without treating a host-only skip as L3.
2. Resume the OpenVPN TAP/TUN tri-state start/stop fix. Inspect all callers, add a GNU89/ASan/UBSan policy regression and source-order contract, then commit the smallest complete slice on main.
3. Keep the IPv6 product-source baseline distinguished from documentation/workflow-only descendants. A same-SHA XY-C1 Build, TRX verification and artifact upload are required before claiming L3 for any production source changes.

## Verification boundary

- Product source baseline c96e2e828c2890b7723b752b50ddd95d68596802: IPv6 focused workflow #47576697017 PASS; XY-C1 on c96 failed only at the stale startup checker. The checker update landed in b362; its XY-C1 run #47577155782 was still in progress.
- Exact b362: Process inventory #47577155750 and AI handoff docs #47577155794 PASS; WAN route #47577155708 failed only at the stale inline IPv6-flush assertion. This commit repairs that contract; new exact-head rerun pending.
- Earlier XY-C1 L3 success on 21e7c497d440022946b81c77cefa27659cd39c6c does not validate later source descendants.
- Physical router L4 remains NOT VERIFIED.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Make one atomic main commit per logical engineering task. Build all changed blobs and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare live main, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, conclude the checkpoint without creating a no-op documentation commit. Update this handoff only when a material fact changes.
