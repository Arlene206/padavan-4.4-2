# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Latest cross-protocol PPP route-lease gate and checker correction: 4e9b639737592af0196d7c321afed75a6d391c9b.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Do not repeat route-lease production implementation, secure-file hardening, or WAN source-contract migration.

## Active task

Reviewed the VPN route-lease crash/reboot and direct-start lifecycle. The lease is deliberately under /tmp (tmpfs), and the firmware resets paired per-boot VPN markers; a full reboot clears both the route snapshot and kernel routes, while process-only rc restarts preserve the journal. No stale reboot route-lease defect was found. A missing /tmp/vpnc parent is also now explicitly covered by the 3c7707f regression. Direct-start preflight blocks protocol switches unless both PPP ownership probes are ABSENT and the exact prior lease is cleaned.

A concrete lifecycle-stall defect remains in vpn_client_route_lease_file_read(): both read loops retried EINTR forever. The VPN route journal is read while VPN lifecycle ownership is held, so a sustained signal storm could indefinitely pin the shared lifecycle lock. This slice reuses the repository's bounded RC_IO_MAX_EINTR_RETRIES policy, resets the budget after successful read progress, and injects the read operation for deterministic regression coverage. The test covers retry-budget reset across data/EOF reads and exhaustion while proving the lease remains intact and retryable.

Exact parent 3c7707f061f2b7067f34738be62308b0ba1182eb passed VPN lifecycle #47112011324 and AI handoff #47112011390, plus AP/router #47112011442, MiniUPnP UDP #47112011365, NFQUEUE #47112011401, select #47112011350, 802.1x #47112011316 and process inventory #47112011366. NVRAM audit #47112011363 was still running at last poll. This bounded-read slice requires its own exact-SHA validation; no local host build or hardware result is claimed.

## Verification boundary

- Exact head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060 PASS; NFQUEUE #47110919200 PASS; select descriptor #47110919368 PASS; 802.1x #47110919114 PASS.
- Production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed SUCCESS: detector, Build XY-C1, TRX verification, and artifact upload all passed. Artifact #15720084422 (XY-C1-firmware-d9592822d682e686ee722eebfd972516b9f378ac, 12,918,189 bytes) is present and unexpired. This validates the d959 production-source baseline, not the later 720/4e source.
- XY-C1 run #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains IN_PROGRESS: detector passed, cross-build still running, TRX/artifact pending at last poll.
- No local host build or physical-router flash/boot/runtime test is claimed. L3 for the post-d959 production-source changes is pending the 720 production build/TRX/artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch live main and exact-head VPN lifecycle/AI handoff Actions for the bounded route-lease read change. Confirm the injected EINTR tests, missing-parent test, existing route-lease security regressions and NVRAM/DNS source contract all pass. Then continue reviewing route callback journal ownership and the read/verify/unlink lifecycle for concurrency or TOCTOU gaps. Do not repeat the already completed tmpfs reboot analysis or modify the frozen backup.
