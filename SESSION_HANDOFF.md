# Cross-session execution mandate

## Current repository state

- Active branch: `main` at `8a84f03cfefc8adae21071dc45ac6a1e77d65ca0` (latest commit: whitespace-safe RC notification source-contract checks).
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, unchanged.
- Source fixes retained on main:
  - `ab29e773`: storage hotplug compares complete `nmbd` inventory around `run_samba()` and queues PID 1 DNSMasq/DHCP option 44 refresh after presence changes when WINS is enabled/unknown. Refresh failure is part of first-error aggregation; both snapshots are released.
  - `c7aadc0f`: if VPN runtime authorization marker publication fails during boot, clear the local `vpn_server_start_allowed` value before protected-listener preflight and before passing the flag to `autostart.sh`. The persistent boot grant remains separately governed by runtime re-authorization.
  - `f5d43515`: Wi-Fi band-restart notification results now flow through `rc_notify_merge_action_result()`, retaining the queue marker for any nonzero failure result. Added the positive-status policy regression.
- Checker/validation follow-ups: `1e60ba4` fixes VPN source-contract whitespace; `9bae1ca` aligns storage safe-remove audit with the ninth first-error merge and WINS refresh; `ce136004` updates the Ralink audit for the Wi-Fi dispatch contract; current `8a84f03` makes both notification contracts whitespace-safe.
- No local checkout or MIPS toolchain/router was available. Do not claim local build or hardware L4.

## Exact-SHA verification

- `ab29e773`: Samba share configuration stability #53133342729 PASS. The first USB source-check failure was a checker count/whitespace problem; after correction, USB storage hotplug #53134986137 PASS on `9bae1ca3`.
- `c7aadc0f` VPN autostart authorization source: its follow-up containing the same source plus the corrected compact source contract, `1e60ba4b`, passed Firewall Startup #53134687272.
- `f5d43515` Wi-Fi notification result change: its follow-up containing the same source plus corrected whitespace-safe source checks, `8a84f03f`, passed PID 1 notification queue #53135328083.
- Current exact head `8a84f03f`: AI handoff #53135328087 PASS; workflow file-size guard #53135328296 PASS; HTTPD authentication/security #53135328089 PASS; PID 1 notification queue #53135328083 PASS.
- Exact source SHA `f5d43515`: NVRAM transaction audit #53134894660 PASS; Process inventory/lifecycle #53134894779 PASS; Wireless radio state #53134894725 PASS; Firewall Startup #53134894827 PASS; both DBDC builds (JCG-836PRO / BOARD_MT7615_DBDC and JCG-Q10Pro / BOARD_MT7915_DBDC) completed SUCCESS in #53134894821.
- Still PENDING at last poll: XY-C1 Build/TRX/artifact workflow #53134894368 on `f5d43515`; its Build XY-C1 step was in progress, TRX and artifact steps pending. Do not mark L3 until all three pass on this exact production SHA.
- XY-C1 run #53134986146 on `9bae1ca3` was host-only: Build XY-C1, TRX verification and artifact upload were skipped by the production-input detector. It is not L3 evidence.
- No L4 router test has been performed.

## Exact first task for the next GPT

1. Poll XY-C1 run #53134894368 for SHA `f5d4351592a0fb8903cb7bb8fe49bac893a9bb36`. Confirm the Build XY-C1, TRX verification and artifact upload steps individually; read the full failed-job log if any step fails.
2. Keep PENDING checks independent of new work. The DBDC pair on that same SHA already passed.
3. Continue P1 RC/service-lifecycle and network-state consistency review from caller-backed evidence. Do not reopen closed NFS, Aria2, AP listener, WINS startup or storage hotplug slices absent new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, compare the live `main`, backup ref, source baseline, exact-SHA Actions and remaining validation boundary. Keep the first next task actionable and evidence-backed.

## Continuous execution rules

- Develop only on `main`. Each logical slice must use one atomic main commit: create all blobs and one complete tree, create one commit, then update the ref with expected SHA and non-forced compare-and-swap. Never create per-file half-commits, force-push, branch or PR.
- PENDING does not block independent work. For FAIL, inspect the complete job log and fix the actual cause. Do not report tests, commits, firmware builds or hardware results that were not verified.
- Finish a safe slice, regression, commit and exact-SHA check before context exhaustion. Do not ask the user what to do next or request repeat authorization.
- Recover old handoff history from Git history; existing archives/indexes stay read-only. No routine snapshots.
