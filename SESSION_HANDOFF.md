# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

Restore this project once per session. Inspect the current main and frozen backup refs, then inspect Actions for exact commit SHAs. Do not repeat completed audits or rebuild summaries that are already recorded. Continue with source fixes, regression tests, atomic commits and exact-SHA CI verification.

## Repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Source checkpoint immediately before this handoff-document commit: `74a2ce138549bb957b44ee9caacc960408515c4d`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Multi-file work uses all blobs → one complete tree → one commit with the observed main as sole parent → non-force `update_ref` with `expected_sha`. Never force-push.
- The handoff commit is created directly on top of the source checkpoint above. Fetch live refs next session rather than assuming a document SHA.

## Completed in the recent development stream

Previously completed and not to be re-audited without new evidence:

1. `c4881a8bb2de1041cea8fbc8addc25fe4b302b42` — serialized PPPD UUCP stale-device lock removal/publication with a validated persistent sidecar flock.
2. `e3196cf38ff9da20dd903f67f3b643b9012c1d0b` — rp-l2tp now terminates and reaps the exact pppd child if event-loop exit registration fails. `33ccfa88a9a43ac0d0808d26acd21be36ce69f95` fixed the associated checker expectation.
3. `9144a3ce37f7da074193dd1412d13835dd3b968b` — ebtables modprobe waits for the exact child, checks status and uses `_exit(127)` on exec failure.
4. `1d9b62a033e8bea8a14260beccf0e0a4e890c768` and `ae0db079d67282e9855968df23be513cbdcd25c6` — added the packaged static ebtables build/run check and restored the required Ethernet declaration include after the first build failure.

New work in this conversation:

5. `aec822646c1c9a2972a9b983a5f07d87c6affbd4` — the shared detect_link/detect_internet daemon readiness wait now retries `PROCESS_PRESENCE_UNKNOWN/EAGAIN` within its existing bounded polling window. The process may be alive while its PID file is being published. Other UNKNOWN errors remain fail-closed. Tests cover transient recovery, the post-stability-probe race, and persistent EAGAIN timeout.
6. `0f15f0831047ec93b84b3afd9e3b32d1a28dd025` — corrected the new readiness test fixture to expect `detect_internet` in its specific case. The first `aec8226` Actions attempt failed only on this fixture mismatch (`EINVAL`); it was not a production-code failure. Exact-SHA detect_link run `51572939681` and detect_internet run `51572939809` both PASS after the fixture correction.
7. `74a2ce138549bb957b44ee9caacc960408515c4d` — shared detached-daemon startup postcondition now retries only `UNKNOWN/EAGAIN`, emitted when procfs argv/stat identity changes during a process snapshot. This helper only observes and waits, so the bounded retry performs no signal or relaunch. Other UNKNOWN errors remain immediately fail-closed. Regression cases cover transient EAGAIN recovery and bounded timeout.

## Exact-SHA verification state

For `0f15f0831047ec93b84b3afd9e3b32d1a28dd025`:
- detect_link signal lifecycle stability regression `51572939681`: PASS.
- detect_internet signal lifecycle stability regression `51572939809`: PASS.
- AP/router checked-consumer regression `51572939665`: PASS.
- process lifecycle inventory `51572939732`: PASS.

For `74a2ce138549bb957b44ee9caacc960408515c4d` (latest source checkpoint):
- process lifecycle inventory `51573522962`: PASS; artifact `17763212021` records the exact checkpoint tree.
- watchdog signal regression `51573522944`, AP/router checked-consumer `51573522968`, HTTPD security `51573522864`, VPN server lifecycle `51573522967`, WAN route `51573522927`, and WAN DHCP callback stability `51573522972`: PASS.
- process lifecycle regression `51573522979`: PENDING at last inspection; job `159397761659` was still on step 3, “Inventory all tracked process lifecycle consumers.” The detached-daemon policy compile/run test appears later in this workflow and had not yet executed at that inspection. Check this exact run first; if it fails, inspect its job log and correct the cause.
- NVRAM transaction audit `51573522898` and XY-C1 firmware validation `51573522952`: PENDING at last inspection. Do not wait on them; continue independent work and recheck later.
- No final-SHA firmware build or physical-router/hardware validation is claimed.

The readiness regression fixture correction is verified by the exact detect_link/detect_internet Actions above. The new generic detached-daemon EAGAIN regression has been committed but its exact-SHA CI execution is still pending; do not report it as PASS until `51573522979` completes.

## Exact first action for the next GPT

Check exact-SHA run `51573522979` for commit `74a2ce138549bb957b44ee9caacc960408515c4d`. If it failed, inspect job `159397761659` logs, fix and test the failure. If it passed, continue from the process lifecycle inventory artifact `17763212021` and the next unreviewed active process-control path. Check NVRAM run `51573522898` and XY-C1 run `51573522952` opportunistically; do not wait on PENDING. Do not repeat PPPD lock, rp-l2tp, ebtables, LPRng, vsftpd ptrace/wait, Lua nixio or 802.1x audits already recorded above.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the backup branch read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Continue independent work while CI is PENDING. Before a context handoff, verify live refs and leave the first concrete action here.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Do not ask the user what to do next.
