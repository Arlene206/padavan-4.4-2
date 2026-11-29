# Active session handoff — Padavan userland stability

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Last verified main base for this atomic source slice: `9ba0d1135b900ca739c8c0efd975fa3ed9b18a99`; this commit publishes the bridge sysfs EINTR fix and its tests together.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not modify.
- Startup protocol, bootstrap, handoff, roadmap, newest development-log records, main ref, backup ref and legacy PR #1 were recovered once in this session. Do not repeat the completed recovery audit.
- No local checkout is available in this execution environment; source edits are made as one Git tree/commit directly on `main`.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Active engineering task

- PID 1 SIGCHLD reaping: signal-context `waitpid(-1, NULL, WNOHANG)` is bounded to eight consecutive EINTR retries. Exhaustion publishes a `sig_atomic_t` pending flag; the main loop performs the deferred drain outside signal context. The policy regression passed on the Process workflow before its source-contract formatting issue was corrected.
- Bridge-port sysfs reads: `trunk/user/shared/src/netutils.c:brport_get_param_int()` now uses the shared bounded EINTR open/read helpers instead of one-shot syscalls. `process_inventory.c` covers injected retry success, budget exhaustion, non-EINTR failure and invalid arguments; Process CI asserts the production integration.

## Verification boundary

- Previous LPRng checker repair is complete: exact main SHA `de775e77814724bc87714ea8b4cae1952405b883`, LPRng push run #46223590828 PASS and AI handoff run #46223590830 PASS.
- Earlier source SHA `1c04f74c90df4bbbefcc7d57c7e733e767acd962`: Process lifecycle #46223436825, Process inventory #46223436787, NVRAM audit #46223436768 and AI docs #46223436918 PASS. These historical results do not substitute for current exact-head checks.
- c12 exact-head runs #46224233474 (Process) and #46224233453 (AliyunDrive) both failed at the same `check_dev_init_boot.py` assertion: the C comparison is intentionally line-wrapped but the checker required one-line whitespace. PID1 clock, dev_init shell and AliyunDrive lifecycle tests passed before that contract failure.
- AI handoff run #46224233491 failed because the roadmap was 131,475 bytes, 403 above its 131,072-byte hard limit. This commit normalizes source whitespace in the checker and compacts the roadmap matrix.
- Exact c12 PASS: Process inventory #46224233500, PID1 mdev #46224233505, USB storage #46224233575, RC timezone #46224233597, DNS forwarder #46224233492, DNSMasq #46224233482, PID1 notifications #46224233514 and HTTPD security #46224233558.
- NVRAM audit #46224233557 PASS on c12. XY-C1 validation #46224233628 was still IN_PROGRESS at last check; its exact Build/TRX/artifact state must be confirmed before any L3 claim. Hardware L4 remains NOT VERIFIED.
- CI-correction SHA `9ba0d1135b900ca739c8c0efd975fa3ed9b18a99`: Process #46224540418 PASS and HTTPD #46224540429 PASS; AI handoff #46224540416 failed only because its handoff lacked the mandatory-checkpoint section, restored above.

## Exact first action for the next GPT

1. Fetch live `main` and inspect all push Actions by exact `head_sha` for this source commit; confirm Process and AI docs pass.
2. Confirm XY-C1 Build, TRX and artifact upload on the source SHA containing the PID1 and bridge sysfs fixes before claiming L3.
3. Continue with the unbounded exact-child wait EINTR loop in `trunk/user/shared/src/shutils.c`, preserving signal-mask restoration and exact-child ownership; add fault-injected regression and source contract.
4. Keep development on `main`, use one complete Git tree and one atomic commit per logical task, and update this handoff only when the active checkpoint changes.

Before context exhaustion, finish the current safe atomic slice and keep this live handoff exact. Do not create branches or PRs; do not modify the frozen backup.
