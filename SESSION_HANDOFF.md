# Current session handoff — 2026-12-05 UTC

## Current repository state

- Parent main: `c96e2e828c2890b7723b752b50ddd95d68596802`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Development remains main-only, one complete Git tree/commit per logical task, followed by a non-forced exact-parent SHA compare-and-swap. Never create development branches, PRs, or force-push.
- The bridge errno, ifconfig errno, iNIC tri-state, and IPv6 interface-presence changes are committed in main ancestors and their focused host/source checks passed.
- IPv6 service-type workflow #47576697017 passed for parent `c96e2e828c2890b7723b752b50ddd95d68596802`.
- XY-C1 for `c96e2e828c2890b7723b752b50ddd95d68596802` failed at `scripts/check_modem_wan_start_status.py:923`, a stale assertion that expected the old IPv6 sysctl-writer implementation. The compiled RC LAN/WAN and NVRAM tests before it passed. This commit updates the checker; rerun is required.
- XY-C1 on earlier production SHA `21e7c497d440022946b81c77cefa27659cd39c6c` completed SUCCESS in #47575902097, including input detection, Build XY-C1, TRX verification and artifact upload. That does not verify later descendants.
- Hardware/router runtime L4 remains NOT VERIFIED. Fetch live main before every write.

## Active task

- The current diff only updates the legacy checker contract to match the already-committed checked IPv6 presence reader. It expects global `all/default` sysctl names to bypass per-device probes, and concrete interface names to pass through probe/error/absence/write gates.
- Next engineering task is to replace the lossy `is_interface_exist()` calls in OpenVPN TAP/TUN start/stop paths with a checked tri-state interface-index query. Only ENODEV/ENXIO should mean confirmed absence; EACCES/EIO/unknown must abort instead of triggering duplicate `--mktun` or false-success stop.

## Previous exact-head validation

- Bridge cleanup errno fix `c194189617dd45dda94e1992ef70759da3a67193`: Interface IRQ focused workflow #47574508742 PASS.
- Bridge membership retry-errno fix `5e708565afac5b994e4318e2872d1267b167051a`: Interface IRQ focused workflow #47574790891 PASS.
- Handoff/process matcher correction `a27e02b3a1986dbf011ab2c016c90824fa6fd98b`: docs #47574984934, process lifecycle #47574984892, workflow size #47574984889 PASS.
- Ifconfig errno source `31d9dcff3b70b864d1535c9f65b69c5f9e0f2d24` plus matcher correction `e1adc23622f5e20cd5903f57020e64319debebae`: Interface IRQ #47575671941, docs #47575671925 and workflow size #47575672038 PASS.
- iNIC UNKNOWN-probe fix `21e7c497d440022946b81c77cefa27659cd39c6c`: LAN bridge #47575902136, wireless radio #47575902230, IPv6 service-type #47575902192, docs #47575902042, process inventory #47575902039, process fail-closed #47575902047, NVRAM audit #47575902137 and XY-C1 #47575902097 all PASS.
- IPv6 tri-state interface-presence fix `c96e2e828c2890b7723b752b50ddd95d68596802`: exact IPv6 service-type #47576697017 PASS; XY-C1 reached the checker mismatch above and skipped firmware build.

## Current source slice

- `net6.c` no longer collapses interface-index errors into “absent” for the sysctl writer, bridge neighbor-GC sysctl, and IPv6 address/route/neighbor flushes. It reuses tested WAN6 presence semantics.
- The immediately following XY-C1 run exposed the old checker contract that no longer matches this behavior; it is fixed in the current commit, pending exact rerun.
- The OpenVPN TUN/TAP tri-state probe is the next source task.

## Exact first action for the next GPT

1. Verify exact-head Actions for this checker repair; require the WAN-start / RC restart regression to pass and docs/workflow-size checks to finish.
2. Implement the OpenVPN checked TUN/TAP presence helper, compiled GNU89/ASan/UBSan policy tests, and lifecycle source-order assertions. Start only creates after confirmed absence; stop skips only on confirmed absence.
3. Re-run XY-C1 for the IPv6 descendant after the stale checker fix. Require Build XY-C1, TRX and artifact upload on the same exact production SHA before claiming L3.

## Verification boundary

- Parent `c96e2e828c2890b7723b752b50ddd95d68596802`: IPv6 focused workflow PASS; XY-C1 failed only at stale checker line 923; this commit repairs that checker, but rerun is pending.
- XY-C1 completed L3 only on earlier SHA `21e7c497d440022946b81c77cefa27659cd39c6c`.
- Physical router L4 remains NOT VERIFIED.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Make one atomic main commit per logical engineering task. Build all changed blobs and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare live main, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, conclude the checkpoint without creating a no-op documentation commit. Update this handoff only when a material fact changes.
