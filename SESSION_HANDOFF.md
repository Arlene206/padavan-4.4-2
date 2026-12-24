# Padavan 4.4 — Session Handoff

## Latest verified checkpoint — 2026-12-24

- Active repository: `Arlene206/padavan-4.4-2`; source/test checkpoint for this session is main SHA `657417a5728fa54bb2433d1bf7932e5d95e2e0bf`. This handoff refresh is a documentation-only update on top of that checkpoint; fetch live main to establish the current HEAD.
- Current main lineage for this session: production lifecycle fix `a7f18fd2ab7d6c803a4e583e60c437ebb89906fa` (direct parent `ad2669019c606d7936f38fbfc6658d6cb2f60452`), followed by focused ESRCH workflow/test-contract commits `8b63cc94c6f205c94b4cb006227f0504a382b3b6` and `657417a5728fa54bb2433d1bf7932e5d95e2e0bf`. The latter two are test/workflow-only follow-ups.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update it.
- PID-file missing-authority recovery: `5cb94c66b49f2b506125db6b20ff2a7976affffe` makes ENOENT inconclusive until a complete procfs scan confirms there is no matching process. Same-name process without PID-file authority returns UNKNOWN/EAGAIN. Exact-SHA workflow validation passed.
- Follow-up PID-file publication retry: `435b973d429c76ddbfa64505e1184ebf266d4b96` is in main.
- Shadowsocks process identity: `d7a874c84ce45ac2791a35778273e482d0b504e9` binds ss-monitor presence to the expected script; `c01fe187685c8f93cbe115260cd7c454b79f4f98` aligns aggregate fixtures. Their exact-SHA process/lifecycle checks passed.
- SCUT watchdog identity: `4e521aa31f79069b804439ded2ee5d555791e611` introduced interpreter-executable matching but its first SCUT run failed because the procfs self path was malformed. `ad2669019c606d7936f38fbfc6658d6cb2f60452` corrected it to `/proc/self/exe`; exact-SHA SCUT run `51533555298` and AI handoff run `51533555397` both PASS. BusyBox ash has the test builtin enabled and BusyBox test.c supports `-ef`.
- Service lifecycle ESRCH race: `a7f18fd2ab7d6c803a4e583e60c437ebb89906fa` fixes three production signal callbacks in `common_ex.c`, Inadyn in `services_ex.c`, and USB printer in `services_usb.c`. They previously converted `kill(2)` ESRCH into success, bypassing the policy's generation-aware post-ESRCH revalidation. The callbacks now return the raw `kill()` result; added integration assertions bind all three callbacks to the existing confirmed-absence, live-process, replacement-generation and UNKNOWN recheck tests.
- Exact-SHA process/lifecycle workflow for `a7f18fd`: run `51533654319` PASS; inventory `51533654515` PASS; Inadyn `51533654574` PASS; USB storage hotplug `51533654642` PASS; watchdog signal `51533654314` PASS; all other completed companions observed PASS. XY-C1 firmware build run `51533654241` was still IN_PROGRESS at the last check; do not claim its result.
- Focused production callback ESRCH workflow passed on `657417a`. The AI handoff contract passed on `657417a`; this handoff-document refresh triggers a fresh AI handoff run on its own commit, which was pending at the last check.
- Older verified baseline: MiniUPnP typed libnftnl string setters on `3ba69f608cd84a6755e4bae5bdf148f48d05c4eb` had passing config and both iptables/nftables daemon builds. BusyBox PID1 deferred-reap/signal-mask work on production-equivalent `3d7d83d95fc2ba1c5f502354ab43db8171e7bcb9` and helper correction `650f906e4d865e980a96c0d1243032c7b9387221` passed their exact-SHA regression. XY-C1 run `51525920587` established host firmware L3 for that older production input SHA only. No physical-router L4 result is claimed.
- `dev_log.md` currently has 29 root-level `##` headings; stay within the 20–119 heading rule and do not add a 120th without archive rotation.

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Complete every production slice as one atomic main commit, with regression tests and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits. Review exact-head Actions; update this file only when facts or the next task materially change.

## Current repository state

- Development branch: `main`; do not create feature branches for routine maintenance.
- Frozen backup remains read-only.
- MAP cleanup owns DNAT/filter only; PCP PEER teardown owns exact seven-field SNAT tuples and metadata.
- PR #1 remains closed and is not a development path. CA trust-store bootstrap and HMAC regression paths are on main.

## Active task

The PID-file missing-authority issue and the three production ESRCH callback gaps are implemented. Continue with a distinct caller-backed process/service lifecycle defect. Audit signal adapters and legacy process-control helpers not covered by the new three-callback contract; do not repeat the completed PID-file, Shadowsocks, SCUT, or ESRCH callback audits. Treat any race finding as a defect only when the caller and postcondition show a concrete failure mode; add a focused regression before changing production code.

## Verification boundary

- Exact SHA `a7f18fd` process/lifecycle regression and completed companion workflows listed above passed.
- Exact current-main focused ESRCH callback workflow and AI handoff contract passed on `657417a`.
- XY-C1 firmware validation `51533654241` was still pending/in progress at last inspection and belongs to production input `a7f18fd`; inspect its final status/log before relying on it.
- No physical-router L4 validation is claimed.

## Exact first action for the next GPT

Fetch live main and frozen-backup refs. Inspect the AI handoff contract run triggered by the latest documentation-only commit and the final status/log for XY-C1 run `51533654241`. The PID-file, SCUT interpreter and three-callback ESRCH source fixes are already verified; do not re-audit them. Then audit the remaining caller-backed daemon signal helpers for identity races and choose the next concrete, independently testable defect.

## Commit discipline

- Startup recovery has already been completed for this development thread; read `AI_DEVELOPMENT_PROTOCOL.md` only if a protocol detail is unclear.
- Fetch current main and its tree, create all changed blobs, create one complete tree, create one commit with main as its sole parent, then update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first with 20–119 root headings; archive before adding heading 120.
- Before context exhaustion, check live refs and exact-head Actions. Leave this handoff untouched when it remains accurate.
