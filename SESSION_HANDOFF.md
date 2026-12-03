# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Latest main: b9509f08ad8ff5cdf1d2a3b6ebc8b3ff52a0c20c; OpenVPN startup/stop waits now use shared bounded EINTR policy (exact-head Actions pending).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Do not repeat route-lease production implementation, secure-file hardening, or WAN source-contract migration.

## Active task

The WAN gateway readiness wait fix from b80c6ae201daf302610b7dc5bc8cacefbf6e125e is fully validated at 8f58810f02c31fe48b0e1c30c1fa328fe2be86f8: WAN route status #47116043098 PASS, Network daemon startup wait #47116043164 PASS, AI handoff #47116043000 PASS and workflow size guard #47116043031 PASS. The VPN control FIFO and SIGPIPE fixes remain green at 6d669f5a9e841956cc59ded9d2413e6d8425672b.

Parent b9509f08ad8ff5cdf1d2a3b6ebc8b3ff52a0c20c added OpenVPN startup/stop wait conversions to service_wait_seconds(); its exact-head VPN/OpenVPN, AI, workflow-size and other actions were in progress at the last poll.

A further startup-readiness issue was found in start_gpio_btn(): the initial one-second daemonization grace period and retry intervals used raw sleep(1). SIGCHLD or another handled signal could shorten these intervals and make process-inventory checks run too early, falsely reporting a detached GPIO button daemon absent. This change routes each delay through shared service_wait_seconds() and propagates timeout/interruption errors instead of treating an interrupted wait as complete. The new policy wrapper is unit-tested for success, EINTR propagation, missing errno and invalid arguments; the shared service-wait suite covers bounded repeated EINTR and remaining-time preservation. The existing GPIO workflow already compiles the policy test under ASan/UBSan and checks production call sites.

## Verification boundary

- Exact head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060 PASS; NFQUEUE #47110919200 PASS; select descriptor #47110919368 PASS; 802.1x #47110919114 PASS.
- Production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed SUCCESS: detector, Build XY-C1, TRX verification, and artifact upload all passed. Artifact #15720084422 (XY-C1-firmware-d9592822d682e686ee722eebfd972516b9f378ac, 12,918,189 bytes) is present and unexpired. This validates the d959 production-source baseline, not the later 720/4e source.
- XY-C1 run #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains IN_PROGRESS: detector passed, cross-build still running, TRX/artifact pending at last poll.
- No local host build or physical-router flash/boot/runtime test is claimed. L3 for the post-d959 production-source changes is pending the 720 production build/TRX/artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch exact-head GPIO button lifecycle and VPN/OpenVPN Actions for this commit. Confirm the new startup-wait error propagation regression, shared bounded EINTR tests, OpenVPN wait tests and production source contracts pass. Then continue scanning detached-daemon startup postconditions for raw sleep calls that can be shortened by signal delivery. Keep the frozen backup untouched.
