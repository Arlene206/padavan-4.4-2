# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the Aliddns lifecycle-checker correction: `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`. The Process workflow exposed a formatting-sensitive helper assertion; this atomic main-only slice normalizes source whitespace and updates the exact verification boundary, firmware evidence and roadmap. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest confirmed PHY-valid firmware L3 is exact production SHA `fb7e875bb4496f1ce25a3c05655c0d304ba4784b`: XY-C1 run #52628349185 passed Build/TRX/artifact upload; artifact #18189144707 is 13,070,338 bytes with SHA-256 `6fca7fd0ce766acbe634af67a4a8df38bc29d006a3ddf6b5449872ae7b92924d`. Wireless DBDC #52628349283 passed both board builds/TRX checks. The subsequent EAPoL `auth.c` production change at `ca4475becc9a75be6e72e27806f7c2a02ce2708d` still awaits exact-source XY-C1 run #52711521771; the later a1e host-only run skipped Build/TRX/artifact. Physical-router L4 is NOT VERIFIED.

## Active task

Fix the Process lifecycle checker false positive in `scripts/check_process_lifecycle_integration.py` on parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`. The exact Process run #52711521744 failed at the Aliddns assertion because `aliddns_run_action()` splits `rc_service_eval_failure_errno(launch_status, launch_errno)` across lines. Production already normalizes status/errno correctly. Replace the brittle one-line assertion with whitespace-normalized, ordered checks for errno clear → eval → immediate capture → normalizer → errno restoration → return; retain wrapper dispatch assertions.

Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`

- AI handoff documentation #52712178171: **PASS**.
- USB storage hotplug #52712178119: **IN_PROGRESS** at last query; exact push head is a1e8. The preceding parent run #52711935849 on 148a was **CANCELLED** when main advanced.
- XY-C1 #52712178015: workflow **SUCCESS**, but the job was host-only; Build XY-C1, TRX verification and artifact upload were **SKIPPED**. It provides no new L3 evidence.
- MiniUPnP UDP/NFQUEUE/M-SEARCH/select/options/network/lease workflows #52712178258, #52712177979, #52712177949, #52712177981, #52712178256 and #52712178281; HTTPD #52712177982; and 802.1x #52712178178: **PASS** on exact a1e.

### Exact-head Actions — source parent `ca4475becc9a75be6e72e27806f7c2a02ce2708d`

- EAPoL configuration/credential workflow #52711521750: **PASS**, GNU89 and ASAN/UBSAN regression plus source contract.
- NVRAM transaction boundary audit #52711521760: **PASS**.
- Process lifecycle #52711521744: **FAIL**, job #163134729317, step `Verify shared-library and RC integration boundaries`, final failure at the Aliddns helper matcher in `scripts/check_process_lifecycle_integration.py`. All preceding inventory, procfs/identity, lifecycle and other source checks passed. The C helper invocation is line-wrapped; this is a checker formatting false positive, not a production errno-normalization defect.
- XY-C1 #52711521771 and Wireless DBDC #52711521851: **IN_PROGRESS** at last query. XY-C1 must complete Build, TRX verification and artifact upload before this EAPoL production source slice receives L3 proof.

### Confirmed PHY-valid firmware L3

- Exact production SHA `fb7e875bb4496f1ce25a3c05655c0d304ba4784b`: XY-C1 #52628349185 **PASS**, including Build XY-C1, TRX verification and artifact upload. Artifact #18189144707 (`XY-C1-firmware-fb7e875bb4496f1ce25a3c05655c0d304ba4784b`) is 13,070,338 bytes, SHA-256 `6fca7fd0ce766acbe634af67a4a8df38bc29d006a3ddf6b5449872ae7b92924d`.
- Wireless DBDC #52628349283 on the same exact SHA **PASS** for both JCG-836PRO and JCG-Q10Pro build/TRX jobs.
- This L3 evidence applies to fb7e's production tree. The later EAPoL production change at ca447 is not included; its exact-source firmware run remains pending. Physical-router L4 remains **NOT VERIFIED**.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, frozen backup ref, exact-head Actions, the verification boundary and the next concrete source/test task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, end the checkpoint without editing files or creating a commit. Never create a no-op commit.

## Exact first action for the next GPT

1. Resolve the new Process checker commit SHA from live `main`, then inspect the Process lifecycle `push` workflow for that exact SHA. Confirm the Aliddns helper matcher passes and investigate any next first failing assertion rather than assuming all remaining checks pass.
2. Check USB storage #52712178119 on parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`; it was still in progress. Its result is valid only for a1e. AI handoff #52712178171 passed on a1e.
3. Check XY-C1 #52711521771 and Wireless DBDC #52711521851 on exact product-source SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`. XY must finish Build/TRX/artifact before claiming L3 for EAPoL. The a1e XY run #52712178015 is host-only and skipped firmware steps.
4. Continue caller-backed RC/PID 1 lifecycle and rollback review from the roadmap P1 queue. The prior Aliddns failure was checker formatting only; do not change production helpers without a demonstrated caller defect.
5. Latest confirmed PHY-valid L3 is `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` (#52628349185, artifact #18189144707); its DBDC counterpart #52628349283 passed both targets. This does not include ca447's EAPoL production change. Physical-router L4 remains NOT VERIFIED.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
