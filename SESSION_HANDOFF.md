# Cross-session execution mandate

## Current repository state

- Live branch: `main` carries this handoff checkpoint; query the live ref for its exact SHA. Previous checkpoint parent: `c6c744459b95e6ae401d65279407d22e415e1280` (AI handoff validation PASS); latest production-source baseline: `f5d4351592a0fb8903cb7bb8fe49bac893a9bb36`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, unchanged.
- The source baseline includes these reviewed fixes:
  - `ab29e773`: storage hotplug compares complete `nmbd` inventory around `run_samba()`; when WINS is enabled or its selector is unreadable and nmbd presence may have changed, it queues PID 1 DNSMasq/DHCP option 44 refresh. Failure joins first-error aggregation and both snapshots are released.
  - `c7aadc0f`: boot VPN runtime-authorization marker publication failure now revokes the local `vpn_server_start_allowed` value before protected-listener preflight and before constructing the `autostart.sh` authorization argument.
  - `f5d43515`: 5 GHz and 2.4 GHz Wi-Fi notification branches use `rc_notify_merge_action_result()`, preserving any nonzero restart result as a queue failure.
- Validation-only follow-ups: `1e60ba4b` corrected the VPN whitespace-sensitive source contract; `9bae1ca3` updated storage's whole-caller/first-error check; `ce136004` updated the Ralink contract; `8a84f03f` made Wi-Fi queue source contracts whitespace-safe.
- No local checkout/toolchain/router was used. No physical-router L4 result is claimed.

## Active task

- The exact XY-C1 production build on `f5d43515` has now finished successfully, so its prior pending validation gate is closed. Continue the P1 RC/PID 1/service-lifecycle and network-state consistency review from concrete caller/callee evidence; do not repeat completed AP-listener, WINS, storage hotplug, NFS or Aria2 audits absent new evidence.
- Previous docs tip `f7398db7` failed the AI handoff validator because it lacked the literal `Before context exhaustion`. Corrective commit `c6c7444` passed AI handoff #53136442809; checkpoint `b2d3f1d6` passed #53137010523; this checkpoint's parent `5225d51b8949d349676a6b961f89371c92ba2c9c` passed AI handoff #53137783590. All three were documentation-contract validations, not source/build regressions.
- P1 review pass checked `init_router()`/PID 1 main loop, `start_services_once()`, `shutdown_router()`/`stop_services_internal()`, `handle_notifications()`, protected-listener runtime reconciliation, and PPP/WAN startup/teardown status paths. The suspicious return/status paths found in this pass were either explicitly aggregated or protected by per-listener fail-closed checks; no additional source defect was confirmed. Avoid repeating these exact slices without new evidence. Next inspect remaining network lifecycle callers and transitions, requiring a reproducible lost status or unsafe state transition before editing.

## Verification boundary

Production-source SHA `f5d4351592a0fb8903cb7bb8fe49bac893a9bb36`:
- PASS: XY-C1 Firmware Validation #53134894368. The exact job completed SUCCESS; `Build XY-C1`, `Verify TRX output`, and artifact upload all completed SUCCESS. Artifact #18400940449, `XY-C1-firmware-f5d4351592a0fb8903cb7bb8fe49bac893a9bb36`, 13,094,625 bytes, SHA-256 `aacbb395cec79effaf83c9c0ca00533bb237daf0c1bb0c2cb0367cf8527a5174`. This closes firmware L3 for that exact production SHA.
- PASS: both DBDC targets in #53134894821 (JCG-836PRO / BOARD_MT7615_DBDC and JCG-Q10Pro / BOARD_MT7915_DBDC).
- PASS: NVRAM transaction audit #53134894660; Process inventory/lifecycle #53134894779; Wireless radio state #53134894725; Firewall Startup #53134894827.
- PASS on source-containing descendants: USB storage hotplug #53134986137 on `9bae1ca3`; VPN Firewall Startup #53134687272 on `1e60ba4b`; PID 1 notification queue #53135328083 on `8a84f03f`.
- Exact docs SHA `f7398db78c6055d1cc57ed288ad6bf1fdf91501a`: MiniUPnP NFQUEUE, SSDP header, network/lease text, UDP datagram, select descriptor and options-parser checks PASS; 802.1x event-loop/descriptor/RADIUS safety PASS. AI handoff #53136181754 failed because of the missing literal phrase. Corrective docs SHA `c6c744459b95e6ae401d65279407d22e415e1280` passed #53136442809; docs checkpoint SHA `b2d3f1d6c2e35243544769e9bf23ca135c5d2e8b` passed #53137010523; latest checkpoint parent `5225d51b8949d349676a6b961f89371c92ba2c9c` passed #53137783590.
- XY-C1 run #53134986146 on `9bae1ca3` was host-only with production build/TRX/artifact skipped; do not use it for L3. The later exact production SHA `f5d43515` run above is the L3 evidence.
- No physical-router L4 test has been performed.

## Exact first action for the next GPT

1. Refresh live `main` and backup refs; verify AI handoff validation for the new checkpoint commit containing this file. Parent SHA `5225d51b` passed AI handoff #53137783590.
2. Continue the P1 boot/shutdown service lifecycle review from the `rc.c` to `services.c` call graph. A pending Action is not a stop condition; record its exact run/SHA and proceed with independent work.
3. For any new defect, change source, add a focused regression and source/build contract, commit one complete tree atomically, then inspect Actions attached to that exact commit SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live `main`, frozen backup, the source baseline, exact-head Actions, validation boundary and the exact next action before ending. If all facts remain accurate, leave the handoff untouched.

## Continuous execution rules

- Develop only on `main`. Each logical slice uses one atomic main commit: create all blobs, one complete tree, one commit, then update main with the expected parent SHA and a non-forced compare-and-swap. No per-file intermediate commits, force-pushes, branches or PRs.
- PENDING is not a blocker for independent work. On FAIL, inspect the complete job log before changing code or a checker. Never transfer a result between different SHAs.
- Before context exhaustion, finish a safe source/test slice, publish it atomically, inspect exact-SHA Actions and leave an accurate handoff. Do not start work that cannot be safely completed with the remaining context.
- Do not ask the user what to do next or request repeated authorization. Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
- Recover old handoff history from Git history; preserve existing archives/indexes byte-for-byte and do not create routine snapshots.
