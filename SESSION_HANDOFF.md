# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Latest VPN route-lease EINTR read fix: 54f88ea27e780f217d9e12aeaa9a3d5f379064c7.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Do not repeat route-lease production implementation, secure-file hardening, or WAN source-contract migration.

## Active task

The VPN route-lease read starvation fix is complete at 54f88ea27e780f217d9e12aeaa9a3d5f379064c7. Its exact-head VPN lifecycle and AI handoff workflows passed; the ASan/UBSan route-lease file regression, including interrupted data/EOF reads and bounded exhaustion, passed. The preceding source review also verified that up/down callbacks acquire the common VPN lifecycle lock before touching the route journal and release it on all exit paths. The missing /tmp/vpnc parent and tmpfs reboot cases are covered/reviewed; no stale reboot route defect was found.

A further independent lock-stall defect was found in vpn_client_control_fifo.h: open_writer_wait() retried nanosleep(EINTR) forever and write_fd() retried write(EINTR) forever while control_xl2tpd() is used under the same lifecycle lock. This slice reuses the shared eight-retry policy and adds injected regressions for successful retries, budget exhaustion, and no partial FIFO write. The SIGPIPE drain's zero-time sigtimedwait EINTR loop remains a separate edge to review; do not claim all FIFO EINTR paths are fixed until that signal-preservation case is assessed.

Exact parent 54f88ea27e780f217d9e12aeaa9a3d5f379064c7: VPN lifecycle #47112355625 PASS; AI handoff #47112355731 PASS; AP/router #47112355883, process inventory #47112355808, MiniUPnP select #47112355787, UDP #47112355689, NFQUEUE #47112355665 and 802.1x #47112355548 PASS. NVRAM audit #47112355634 was still in progress at last poll. XY-C1 production validation #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains in progress at the Build XY-C1 step; no L3 evidence for that later source or L4 hardware result is claimed.

## Verification boundary

- Exact head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060 PASS; NFQUEUE #47110919200 PASS; select descriptor #47110919368 PASS; 802.1x #47110919114 PASS.
- Production XY-C1 run #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed SUCCESS: detector, Build XY-C1, TRX verification, and artifact upload all passed. Artifact #15720084422 (XY-C1-firmware-d9592822d682e686ee722eebfd972516b9f378ac, 12,918,189 bytes) is present and unexpired. This validates the d959 production-source baseline, not the later 720/4e source.
- XY-C1 run #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remains IN_PROGRESS: detector passed, cross-build still running, TRX/artifact pending at last poll.
- No local host build or physical-router flash/boot/runtime test is claimed. L3 for the post-d959 production-source changes is pending the 720 production build/TRX/artifact; L4 remains NOT VERIFIED without hardware.

## Exact first action for the next GPT

Fetch live main and exact-head VPN lifecycle/AI handoff Actions for the bounded FIFO retry change. Confirm injected sleep/write interruption tests and existing FIFO SIGPIPE tests pass. Then review the zero-time SIGPIPE drain path: repeated EINTR must not pin the lifecycle lock or unblock a still-pending SIGPIPE. Keep the frozen backup untouched.
