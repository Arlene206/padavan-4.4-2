# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the AliyunDrive storage-checker correction: `a5f1490e90436e0907d2e77a843b165ab2526c7b`. Exact USB storage run #52712178119 exposed another stale checker assumption: the restart wrapper delegates to `services_eval_script_action_status()`, not direct `eval()`. The production selector, protected-listener and normalized locked-restart path is correct. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest confirmed PHY-valid firmware L3 is exact production SHA `fb7e875bb4496f1ce25a3c05655c0d304ba4784b`: XY-C1 run #52628349185 passed Build/TRX/artifact upload; artifact #18189144707 is 13,070,338 bytes with SHA-256 `6fca7fd0ce766acbe634af67a4a8df38bc29d006a3ddf6b5449872ae7b92924d`. Wireless DBDC #52628349283 passed both board builds/TRX checks. The subsequent EAPoL `auth.c` production change at `ca4475becc9a75be6e72e27806f7c2a02ce2708d` still awaits exact-source XY-C1 run #52711521771; the later a1e host-only run skipped Build/TRX/artifact. Physical-router L4 is NOT VERIFIED.

## Active task

Fix the AliyunDrive false positive in `scripts/check_storage_safe_remove.py` on parent `a5f1490e90436e0907d2e77a843b165ab2526c7b`. USB storage run #52712178119 failed at `Verify checked storage eject and firmware persistence gates` after 66 earlier steps passed. The checker expects direct `eval("/usr/bin/aliyundrive-webdav.sh", "restart")`, but production correctly preflights the selector and protected listener, then calls `services_eval_script_action_status("AliyunDrive WebDAV", "/usr/bin/aliyundrive-webdav.sh", "restart")`. Update the assertion to the helper-owned errno-normalizing path; do not change correct production C.

Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — parent `a5f1490e90436e0907d2e77a843b165ab2526c7b`

- Process inventory/lifecycle #52712821582: **IN_PROGRESS** at last query; it is the exact `push` run for the Aliddns checker whitespace-normalization fix. The failure it supersedes is #52711521744 on ca447.
- AI handoff documentation #52712821494, Service lifecycle ESRCH #52712821493, LLTD lifecycle #52712821513, HTTPD #52712821469, MiniUPnP input/framing workflows #52712821495, #52712821550, #52712821526, #52712821616, #52712821578 and #52712821539, and 802.1x #52712821632: **IN_PROGRESS/QUEUED** at last query; no result inferred.

### Exact-head Actions — parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`

- AI handoff documentation #52712178171: **PASS**.
- USB storage hotplug #52712178119: **FAIL**, exact push head a1e8, job #163137057158, step `Verify checked storage eject and firmware persistence gates` (step 67). The preceding 66 checks passed. The final assertion incorrectly required direct `eval()` in `restart_aldriver()`; production uses the errno-normalizing shared action helper after selector and protected-listener preflight. Parent run #52711935849 on 148a was **CANCELLED** when main advanced.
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

1. Resolve the AliyunDrive storage-checker correction's exact SHA from live `main`; inspect its exact-head USB storage `push` run. Confirm the selector → protected-listener authorization → `services_eval_script_action_status()` contract passes; repair only the first new failure actually reported.
2. Check Process lifecycle #52712821582 on parent `a5f1490e90436e0907d2e77a843b165ab2526c7b`; it was in progress with Aliddns matcher correction queued. AI docs #52712821494, ESRCH #52712821493, LLTD #52712821513, HTTPD #52712821469, and the listed MiniUPnP/802.1x workflows were still pending/in progress.
3. Recheck ca447 XY-C1 #52711521771 and Wireless DBDC #52711521851 by exact head; NVRAM audit #52711521760 passed. The a1e XY workflow #52712178015 was host-only and skipped Build/TRX/artifact.
4. Continue caller-backed RC/PID 1 lifecycle and rollback review from roadmap P1. Aliddns and AliyunDrive failures identified so far are checker-only formatting/dispatch false positives; do not modify production helpers absent a demonstrated caller defect.
5. Latest confirmed PHY-valid L3 is `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` (#52628349185, artifact #18189144707); DBDC #52628349283 passed both targets. This does not include ca447's EAPoL production change. Physical-router L4 remains NOT VERIFIED.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
