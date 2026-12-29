# Cross-session execution mandate

Continue autonomous development on `main`. Use one atomic main commit per logical source/test/checker slice. Recover the repository once per handoff, then execute. Keep working until the current safe slice is complete and leave an accurate checkpoint before ending. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent/main SHA for this checkpoint: `f16ad7e169515a28581093591fa07c23b4a0c826`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Do not force-push, create a development branch/PR, or alter the backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 is closed/unmerged; its CA trust-store fix is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- The previous documentation checkpoint `f16ad7e169515a28581093591fa07c23b4a0c826` correctly recorded the current firmware/CI result, but AI handoff run #52624523005 failed its documented size guard: `REFACTOR_ROADMAP.md` was 132,556 bytes against a 131,072-byte maximum. This follow-up compacts three old, already-completed dated roadmap summaries without creating routine snapshot archives; product code and tests remain unchanged.
- Exact f16 Actions: AI handoff #52624523005 FAIL only at the roadmap size guard; MiniUPnP SSDP #52624522978, select #52624522909, UDP #52624522941, NFQUEUE #52624522967, options #52624523093, 802.1x #52624523078 and network/lease #52624523036 PASS.
- Latest product source tree is `f136062044c0036fb9c47c73511f474293c11923`. It includes the IPv6 LAN snapshot-before-global-flush fix (`427451dd978f811feeb4530c4e04b98cf59d290a`) and whole-disk storage restore fix (`829844baef69806bf786dd87caf06c915cb2f96c`). The IPv6 service-type GNU89/Werror/ASan/UBSan suite passed on descendant `debc7b940bda81ab3761264a52476971739e4d48` (#52620670124).
- XY-C1 run #52621553025 on f136 SUCCESS: Build XY-C1, TRX verification and artifact upload passed. Artifact #18187921158, `XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923`, 13,070,264 bytes, not expired, digest `sha256:eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`.
- Current main before this docs repair (`870824e58fc564b4aa91f738094b1a521f78154f`) is three commits ahead of f136. The compare showed only `SESSION_HANDOFF.md`, `dev_log.md`, `REFACTOR_ROADMAP.md` and `scripts/check_wireless_radio_control_error.py`; no product source changed after the successful firmware build.

## Verification boundary

- Exact product tree f136: XY-C1 #52621553025 SUCCESS (Build, TRX verification, artifact upload). L3 firmware build/package evidence is VERIFIED for this source tree. Physical-router boot/runtime L4 is NOT VERIFIED.
- Exact main SHA 870: 10/10 push workflows completed SUCCESS: Wireless radio state #52622285280; AI handoff #52622285358; HTTPD #52622285331; 802.1x #52622285371; MiniUPnP network/lease #52622285334, UDP #52622285336, select #52622285270, SSDP #52622285379, NFQUEUE #52622285475 and options #52622285496.
- Exact f16 documentation commit: the seven listed regression workflows PASS; AI handoff #52624523005 failed only because roadmap bytes exceeded its hard limit. The next commit must rerun the AI handoff checker to PASS.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it has not been modified.

## Audit note

- Read the remaining `detect_internet_main()` signal-dispatch path and policy regressions. Managed signals are blocked during dispatch, handlers only record `sig_atomic_t` state, termination takes priority, and probe-time unblocking is bounded. No concrete defect was established; no speculative code change was made.
- The WAN teardown pause-notification concern is not a defect: `detect_internet_operation_result()` returns normalized positive errno and restores `errno`, so the first-error accumulator receives a meaningful status.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this roadmap-size repair. Require AI handoff documentation to PASS and confirm any concurrent workflow-size/802.1x runs reach terminal state.
2. Continue a bounded source slice in network/service lifecycle code and implement only a demonstrated defect with a regression test. Do not reopen closed IPv6 snapshot ordering, storage restore, or wireless M2U/APCLI checker work without new evidence.
3. Preserve f136 L3 evidence while product sources remain unchanged. Any later product C/config/build-input change requires a new exact-source XY-C1 Build/TRX/artifact. Physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, exact-head Actions, validation boundaries, blockers, and the first concrete next task before ending.

## Required execution rules

- One logical source/test/checker slice per commit; create all blobs and one complete tree before the commit.
- Use non-forced expected-SHA update to main. Never create partial per-file commits, force-push, or modify the immutable backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Keep `SESSION_HANDOFF.md` complete and `dev_log.md` within repository guard limits.
