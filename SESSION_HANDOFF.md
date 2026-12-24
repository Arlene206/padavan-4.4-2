# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — SkipDBv2 daemon readiness

- Main branch at checkpoint start: `688fce8f09011b541be56192c1281d166dbb759c`.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SkipDBv2 source readiness handshake present on main: **yes**.
- Source task commit: `not found in reachable commit search`.
- Source task exact-SHA SkipDBv2 Actions: **NOT FOUND** (run IDs: none returned).
- CI/workflow checker follow-up commit: `not found in reachable commit search`; exact-SHA SkipDBv2 Actions: **NOT FOUND** (run IDs: none returned).
- No full firmware build or physical-device validation is claimed for this SkipDBv2 change.

The change changes daemon startup from parent-immediate success to a bidirectional socketpair readiness handshake. The child reports success only after setsid/chdir/stdio setup and libev post-fork reinitialization; the parent publishes the PID file only after receiving that readiness message and exits successfully only after the child acknowledges the PID-file publication. Startup failures return to the existing process cleanup path, and parent-side failure reaps the exact child. A GNU C regression exercises partial I/O, EINTR, protocol validation, and premature EOF; the workflow runs the regression and a source-order checker.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Main before this handoff correction: `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe`.
- Latest source checkpoint: `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Multi-file work uses all blobs → one complete tree → one commit with the observed main as sole parent → non-force `update_ref` with `expected_sha`. Never force-push.

## Active task

The active maintenance stream is process lifecycle and PID-file identity hardening. Completed source slices:

1. `c4881a8bb2de1041cea8fbc8addc25fe4b302b42` — serialized PPPD UUCP stale-device lock removal/publication with a validated persistent sidecar flock.
2. `e3196cf38ff9da20dd903f67f3b643b9012c1d0b` — rp-l2tp terminates and reaps the exact pppd child when event-loop exit registration fails. `33ccfa88a9a43ac0d0808d26acd21be36ce69f95` corrected the associated checker expectation.
3. `9144a3ce37f7da074193dd1412d13835dd3b968b` — ebtables waits for its exact modprobe child, checks exit status, and uses `_exit(127)` on exec failure.
4. `1d9b62a033e8bea8a14260beccf0e0a4e890c768` and `ae0db079d67282e9855968df23be513cbdcd25c6` — add a packaged ebtables static build/run check and restore the required Ethernet declaration include after the first build failure.
5. `aec822646c1c9a2972a9b983a5f07d87c6affbd4` — detect_link/detect_internet bounded readiness wait retries only transient `UNKNOWN/EAGAIN` while PID identity is being published.
6. `0f15f0831047ec93b84b3afd9e3b32d1a28dd025` — repairs the detect_internet readiness test fixture; the exact detect_link/detect_internet runs then passed.
7. `74a2ce138549bb957b44ee9caacc960408515c4d` — shared detached-daemon startup postcondition retries only transient procfs identity `UNKNOWN/EAGAIN` inside its bounded wait. The helper only scans and waits; it sends no signal and does not relaunch. Other UNKNOWN errors remain fail-closed.
8. `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe` — XUPnPD now binds its PID file to both PID and Linux proc-stat start time. Publication is exclusive; stale cleanup/restart requires the exact process generation, preventing a reused numeric PID from authorizing removal or restart.

Do not repeat completed PPPD, rp-l2tp, ebtables, LPRng, vsftpd ptrace/wait, Lua nixio, or 802.1x reviews without new evidence. The next potential source investigation is the installed SkipDBv2 `skipd` daemonization path; inspect the startup/cleanup contract further before making changes. Its socket-instance flock is acquired before daemonizing, and `skipd.c` restores the database and persisted timers before PID publication.

## Verification boundary

For source SHA `0f15f0831047ec93b84b3afd9e3b32d1a28dd025`:
- detect_link signal lifecycle stability `51572939681`: PASS.
- detect_internet signal lifecycle stability `51572939809`: PASS.
- AP/router checked-consumer `51572939665` and process inventory `51572939732`: PASS.

For source SHA `74a2ce138549bb957b44ee9caacc960408515c4d`:
- process inventory `51573522962`: PASS; artifact `17763212021` captures this exact tree.
- process lifecycle regression `51573522979`: PASS, including step 36, “Compile and run detached-daemon startup rollback regression.”
- NVRAM transaction audit `51573522898`: PASS.
- watchdog signal `51573522944`, AP/router consumers `51573522968`, HTTPD security `51573522864`, VPN lifecycle `51573522967`, WAN route `51573522927`, and WAN DHCP callback `51573522972`: PASS.

For latest source SHA `2e70cb8f92bd50f23e3083d969b8bd9b31b046fe`:
- XUPnPD restart PID generation regression `51574361953`: PASS.
- process lifecycle inventory `51574361889`: PASS.
- workflow file-size guard `51574361886` and HTTPD security `51574361994`: PASS.
- process lifecycle regression `51574361918`, NVRAM transaction audit `51574361812`, and XY-C1 firmware validation `51574361841`: PENDING at last inspection. The XY-C1 workflow was in its build step; do not wait on it.
- AI handoff documentation contract `51574361853`: FAIL because the handoff rewrite omitted the validator's mandatory end-of-session accuracy-checkpoint wording and required section headings. This correction restores those exact contract strings; check the new exact-head docs run before calling the docs green.

No latest-SHA firmware completion or physical-router validation is claimed.

## Exact first action for the next GPT

Fetch the live `main` and frozen-backup refs; verify the exact-head Actions for the latest main commit and confirm whether the SkipDBv2 readiness and checker follow-up runs are complete. If any relevant run is still pending, continue an independent, unreviewed source task rather than waiting. Do not repeat the completed PPPD lock, rp-l2tp, ebtables, xl2tpd, XUPnPD, or SkipDBv2 daemon-readiness reviews. Continue process-control and resource-lifetime review only where a concrete defect and deterministic regression can be established.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
