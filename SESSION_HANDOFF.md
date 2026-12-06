# Session handoff — 2026-12-06 UTC

## Current repository state

- Live `main` at the start of this checkpoint: `e5653738213fc193eb249e8d1351e02794f37dd0`. This checkpoint will be committed as one atomic documentation update; the next takeover must fetch live `main` rather than assume this parent is still the tip.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Sole development branch remains `main`. All code changes described below are committed.

## Active task

- Fix guest AP enable failure handling when interface state is UNKNOWN. In `trunk/user/rc/src/net_wifi.c`, both `control_guest_wl()` and `control_guest_rt()` now set `rollback_on_unknown` when an enable attempt cannot verify either the main AP or guest VIF state. A recorded failure then invokes the existing fail-closed AP rollback (request down, detach possible bridge memberships, and independently verify down) even when the AP was not previously confirmed down.
- Policy helper: `wireless_guest_activation_unknown_requires_rollback()` in `trunk/user/rc/src/wireless_guest_isolation_policy.h`. Regression: `test_guest_activation_unknown_link_state_requires_rollback()` in `trunk/user/rc/src/tests/wireless_guest_isolation_policy.c`. The source contract is `scripts/check_guest_lan_isolation_status.py`; a duplicate assertion in `.github/workflows/wireless-radio-state.yml` was updated too.
- Production change: `78ed13fdb7fdaad35122102f6c20f9556b64d49a`. Its first exact-head Wireless Action #47590986473 failed because the static contract still expected the old literal guard. That checker was corrected in `fdeaeaac4fe0c941f0c8a0f80f5fdf635f241e5f`, and the workflow's duplicate inline guard was corrected in `e5653738213fc193eb249e8d1351e02794f37dd0`. Neither checker repair weakens the runtime regression.
- Earlier production fix `8cb7a2c11c9c4c9c62bcf00eff1f29c66a2e93a0` also remains in history: static MAN MTU ioctl failures now set `man_err = 1`, ensuring `wanx_err` reflects failure while independent address/route setup continues. Its exact WAN route run #47589212830 and XY-C1 firmware run #47589213043 passed.

## Verification boundary

- Exact-head Actions for `e5653738213fc193eb249e8d1351e02794f37dd0` were newly queued: Wireless radio state #47591253125, HTTPD security #47591253123, XY-C1 firmware #47591253097, workflow-size guard #47591253093, and AI handoff documentation #47591253191. Their results were not yet known at this checkpoint; inspect the live exact-SHA run states before claiming validation.
- On the earlier source commit #47590986576 XY-C1, watchdog lifecycle, process lifecycle inventory, USB modem, iNIC lifecycle, wireless restart marker, and AP/router checked-consumer Actions completed successfully; the Wireless run failed only on the stale static assertion described above. Other independent runs were still pending at last inspection.
- No physical router test has been performed. Hardware validation remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-head Actions for the handoff commit and the active guest-rollback slice, starting with Wireless radio state and XY-C1. If either is FAILED, inspect the first causal log line and fix the actual test/source issue in a new atomic `main` commit. If PENDING, continue independent source work rather than waiting. Do not declare the guest-rollback slice validated until its exact-head compile, sanitizer regression, and source contract pass.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and update the handoff only when checkpoint facts materially change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all of these facts remain accurate, explicitly conclude the checkpoint with no file change and no no-op commit. Record a changed relevant exact-head Action result when it changes the active validation gate or next action.
