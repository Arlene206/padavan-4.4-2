# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Latest VPN FIFO retry and SIGPIPE drain fixes: current main commit to be checked by exact-head Actions.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Do not repeat route-lease production implementation, secure-file hardening, or WAN source-contract migration.

## Active task

The VPN control FIFO and SIGPIPE fixes are now green at 6d669f5a9e841956cc59ded9d2413e6d8425672b: exact-head VPN lifecycle #47115046779 PASS (bounded open/write retry, SIGPIPE drain retry/exhaustion, preexisting signal preservation, route lease and all remaining lifecycle regressions); AI handoff #47115046679, 802.1x #47115046846, MiniUPnP select #47115046647, NFQUEUE #47115046672 and UDP #47115046869 PASS. The previous compile failure and stale source-checker failure are both corrected and verified.

A separate unbounded readiness wait was found in net_wan.c: detect_wan_startup_wait() retried sleep() on EINTR forever. It is not under the VPN lock, but it runs during the WAN gateway ARP monitor startup postcondition and can pin rc startup under repeated signals. The repository already has service_wait_policy.h with an eight-interruption bound and deterministic sleep-injection tests, also used by network daemon startup. This slice routes the WAN callback through that shared tested policy and extends the existing source/CI contract to guard its production call path.

## Verification boundary

- Exact head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060 PASS; NFQUEUE #47110919200 PASS; select descriptor #47110919368 PASS; 802.1x #47110919114 PASS.
- Production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed SUCCESS: detector, Build XY-C1, TRX verification, and artifact upload all passed. Artifact #15720084422 (XY-C1-firmware-d9592822d682e686ee722eebfd972516b9f378ac, 12,918,189 bytes) is present and unexpired. This validates the d959 production-source baseline, not the later 720/4e source.
- XY-C1 run #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains IN_PROGRESS: detector passed, cross-build still running, TRX/artifact pending at last poll.
- No local host build or physical-router flash/boot/runtime test is claimed. L3 for the post-d959 production-source changes is pending the 720 production build/TRX/artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch exact-head Actions for the WAN startup wait integration and verify the existing ASan/UBSan service-wait EINTR tests plus the extended source contract pass. Continue searching remaining rc startup/lifecycle code for sleep/EINTR loops that bypass shared service_wait_policy, then close any clear gaps in atomic commits. Keep the frozen backup untouched.
