# Cross-session execution mandate

Continue autonomous development on `main`. Use one atomic main commit per logical source/test/checker slice. Recover the repository once per handoff, then execute. Before context exhaustion, finish the current safe slice and leave an accurate checkpoint. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent/main SHA for this checkpoint: `a603c05b572e943270e50931c6b203f5a75820f6`. Latest product-source SHA: `fb7e875bb4496f1ce25a3c05655c0d304ba4784b`; all commits after fb are workflow-only. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Do not force-push, create a development branch/PR, or alter the backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 is closed/unmerged; its CA trust-store fix is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Confirmed stale-WAN-state defect in `trunk/user/rc/src/detect_link.c`: after a previously successful PHY read, a later failed WAN sample could still drive WAN callbacks, WAN NVRAM/LED publication, AP-mode LAN aggregation, and mode-3 composite LAN LED refresh from the old cached value.
- Product fix chain: `3bb0fd4a4b46877d06f03e62180bcea23ba2750e` gates WAN-side effects on a valid current sample; `caf9f0c2e302ea8bcae814592942ce123b6e65ed` prevents stale WAN aggregation in AP mode; `a0a45a6ed4367548714816d348bd6307cdf28a8e` defers composite LAN LED changes until the WAN sample is valid; `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` persists the latest sample-validity state across SIGHUP LED refreshes and forces a fresh sample after AP/router mode changes.
- Regression coverage adds failed-refresh stale-cache cases and mode-1/mode-3 LAN LED gating. The detect-link Actions job on exact product SHA fb passed (#52628349328). Standalone GNU89/Werror/ASan/UBSan scratch harnesses for both pure policy helpers also passed; they are not a substitute for firmware build evidence.
- The RC LED workflow originally failed on fb (#52628349201) because its source checker still expected `dl_handle_link_lan(void)` and looked for the detect-link regression in the wrong test file. The workflow now reads the owning helper/test files and the exact a603 regression run passes (#52628951769).
- Other exact-fb checks PASS: HTTPD #52628349146, USB storage #52628349236, NVRAM transaction #52628349230, process inventory #52628349148, WAN IPv4 #52628349225 and AP/router mode #52628349235. Later workflow-only main SHA a603 passes RC LED #52628951769, workflow-size guard #52628951729, AI handoff #52628951876 and HTTPD #52628951813.
- Exact product SHA fb XY-C1 firmware validation #52628349185 and Wireless DBDC cross-build #52628349283 were still in progress at the last check. Until XY-C1 Build, TRX verification and artifact upload all complete on that same product SHA, L3 is PENDING/NOT VERIFIED. Physical-router L4 is NOT VERIFIED.

## Verification boundary

- Latest product-source tree: `fb7e875bb4496f1ce25a3c05655c0d304ba4784b`. Exact-head detect-link host regression passed (#52628349328); the exact-head XY-C1 run #52628349185 and wireless DBDC cross-build #52628349283 remained in progress at last observation.
- Current main `a603c05b572e943270e50931c6b203f5a75820f6` differs from fb only in `.github/workflows/rc-led-nvram.yml` checker fixes; no production C source changed after fb. Exact a603 workflow-size guard #52628951729, RC LED #52628951769, AI handoff #52628951876 and HTTPD #52628951813 all PASS.
- L3 firmware validation: PENDING for product SHA fb until same-SHA XY-C1 Build, TRX verification and artifact upload all pass. Prior f136 L3 evidence does not validate these later product changes. Physical-router L4 remains NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at the previously recorded SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.

## Audit note

- Confirmed `switch_status_link_refresh_required()` forces a new sample on switch-notification errors and keeps failed samples pending. The PID 1 synchronous recovery-shell wait helper retains bounded WNOHANG polling, and the signal-policy regression explicitly covers the interactive-console reap/restart path. No new defect established in those reviewed paths; do not reopen them without new evidence.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this roadmap-size repair. Require AI handoff documentatio## Exact first action for the next GPT

1. Recheck exact product SHA `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` runs #52628349185 (XY-C1) and #52628349283 (Wireless DBDC). Diagnose any failure from job logs; do not claim L3 until XY-C1 Build, TRX verification and artifact upload all pass on fb.
2. Continue the P1 RC/PID 1 startup-result propagation queue with one caller-backed slice in `trunk/user/rc/src/init.c` / service startup. Preserve session identity, first-error semantics, fail-closed signal-mask/reaper behavior, and the interactive recovery-shell path. Add a regression before committing.
3. Keep using one complete tree/commit per logical task and a non-forced expected-SHA update to `main`. Do not repeat startup recovery or backup audit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, exact-head Actions, validation boundaries, blockers, and the first concrete next task before ending.

## Required execution rules

- One logical source/test/checker slice per commit; create all blobs and one complete tree before the commit.
- Use non-forced expected-SHA update to main. Never create partial per-file commits, force-push, or modify the immutable backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Keep `SESSION_HANDOFF.md` complete and `dev_log.md` within repository guard limits.
