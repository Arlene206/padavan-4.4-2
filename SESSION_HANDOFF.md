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

On 4e9b639737592af0196d7c321afed75a6d391c9b, the full VPN lifecycle suite and the AI handoff, MiniUPnP UDP, NFQUEUE, select, and 802.1x workflows passed. The exact-head startup gate reconciles both PPTP pppd PID ownership and L2TP endpoint ownership before disabled-client return, OpenVPN dispatch, or PPP startup. Its tri-state policy and start ordering regressions passed.

Reviewed fresh-boot behavior for the transient /tmp/vpnc/route.lease: vpn_client_route_lease_file_read() calls the parent-directory readiness helper, which safely creates a missing /tmp/vpnc directory as owner-only (0700), then treats the absent lease file as no saved route. The previous file tests covered a missing file only after the parent already existed. This commit adds a dedicated regression that starts with a missing parent directory, confirms read returns success with present == 0, verifies the recreated parent is owned by the effective uid and exactly 0700, and confirms no lease file was fabricated. The NVRAM checker explicitly requires this test to remain wired into the file regression.

## Verification boundary

- Exact head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060 PASS; NFQUEUE #47110919200 PASS; select descriptor #47110919368 PASS; 802.1x #47110919114 PASS.
- Production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed SUCCESS: detector, Build XY-C1, TRX verification, and artifact upload all passed. Artifact #15720084422 (XY-C1-firmware-d9592822d682e686ee722eebfd972516b9f378ac, 12,918,189 bytes) is present and unexpired. This validates the d959 production-source baseline, not the later 720/4e source.
- XY-C1 run #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains IN_PROGRESS: detector passed, cross-build still running, TRX/artifact pending at last poll.
- No local host build or physical-router flash/boot/runtime test is claimed. L3 for the post-d959 production-source changes is pending the 720 production build/TRX/artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch live main and exact-head Actions for the missing-parent regression commit. Confirm the ASan/UBSan route-lease file test and VPN lifecycle source contract pass. Re-poll XY-C1 run #47110608369; if complete, inspect Build XY-C1, TRX verification, and artifact. Then continue auditing process-only restart and route-lease cleanup interactions, especially whether stale L2TP state can be cleared safely when configuration has switched protocols. Keep the frozen backup untouched.