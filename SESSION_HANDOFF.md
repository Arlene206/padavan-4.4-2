# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Only write branch: `main`. This handoff update is based on parent `7f30ce770f064bd80d1a78a991659d05ee7d320c`; fetch the live ref before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol, handoff and branch states were recovered once in this development session. Startup recovery is complete; do not repeat full audits.
- PR #1 is closed/unmerged and stale; it is not a development path. Do not use, advance or delete legacy `work/*` refs. Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Development-log rotation is current: `docs/dev-log/2026/12/part-096.md` preserves the oldest 103 records from the pre-rotation root blob `150fe8b6264ba9f6037e9ef09cefb6bcd9651d68`, verbatim and chronologically. The newest 20 complete records remain at `dev_log.md`; the rotation checkpoint makes 21 dated headings. `docs/dev-log/INDEX.md` includes the archive SHA/byte-count entry. Do not re-archive unless the 120-record guard is reached again.
- The roadmap's `## Whole-repository module status` is the canonical inventory. Keep the dashboard unchanged unless implementation/status materially changes.

## Active task

The latest implemented source slice hardens LAN DHCP error propagation and guest-isolation startup status:

1. LAN DHCP BOUND transaction and deconfig paths now preserve the first operation's errno across compensating callbacks and diagnostic logging. The callback contract accepts positive errno statuses as authoritative, captures fresh errno for raw negative APIs and uses EIO when a negative status has no errno. C regression cases cover rollback overwriting errno, positive-status precedence and missing-errno fallback. Source checker expectations were corrected to match the whitespace-compacted implementation.
2. LAN bridge startup now normalizes `restart_guest_lan_isolation()`'s `-EIO` aggregate sentinel using the detailed first errno carried in `errno` before recording the bridge startup failure. It retains the raw nonzero aggregate for fail-closed guest AP rollback. GNU89 regression covers errno preservation, fallback and status precedence.

Relevant main commits:
- `b13765b3b10f8afd51ec35477771525fe80e64dd` — preserve primary LAN DHCP BOUND errno through rollback/logging.
- `3c255b37a5c1499842ca78abc3850c18baaa59e3` — preserve LAN DHCP deconfig errno and normalize status/errno.
- `69bf6ddc43c0d6212fb3d278506c9da6490f92f2`, `a4581bc037bf5c96293bfa2ca89cd9c28cdd7116`, `0e105bcb2af124e00592f4aaa69135dbb555a48e`, `82823fe3e85702860dcae0bbaa1dfc224e0e23a1` — exact-source checker corrections; do not revert them.
- `c5abc18b3cd73fb931ff46f34a74f36403be4c93` — preserve guest isolation errno in bridge initialization and add C regression.
- `96ea89a8905e9b7005fab92e4232979aba490533` — align guest-isolation checker with normalized production call.
- `7f30ce770f064bd80d1a78a991659d05ee7d320c` — lossless dev-log rolling archive part-096.

## Verification boundary

Exact-head Actions observed:
- WAN DHCP callback on `82823fe3e85702860dcae0bbaa1dfc224e0e23a1`, run #52722570251: **PASS**. This includes the BOUND/deconfig C regression and source-contract corrections.
- LAN bridge and wireless settle on `c5abc18b3cd73fb931ff46f34a74f36403be4c93`, run #52722419788: **PASS**, including bridge-init GNU89/Werror/ASan/UBSan regression.
- Wireless radio state on `96ea89a8905e9b7005fab92e4232979aba490533`, run #52722776219: **PASS**; the guest-isolation aggregate errno regression and updated source checker passed.
- Process inventory on `96ea89a8905e9b7005fab92e4232979aba490533`, run #52722776287: **PASS**.
- AI handoff docs on 96ea, run #52722776291: **FAIL** solely because root `dev_log.md` had 123 records. The 103-record archive rotation is commit `7f30ce770f064bd80d1a78a991659d05ee7d320c`; its exact-head AI handoff run #52723375642 was **IN_PROGRESS** at last poll.
- XY-C1 firmware validation on `c5abc18b3cd73fb931ff46f34a74f36403be4c93`, run #52722419763: **IN_PROGRESS** at last poll. Wireless DBDC production cross-build on the same SHA, run #52722419949: **IN_PROGRESS**. No L3 firmware result is inferred from queued/in-progress jobs.
- Earlier checker failures were repaired in descendants above; their production regression binaries had passed before the checker failed. The corrected exact-head WAN DHCP and bridge/wireless Actions listed above are the passing gates.
- No local compiler/full firmware build was available in this environment. No physical-router L4 validation is claimed.

## Exact first action for the next GPT

Fetch the live `main` ref and recheck exact SHA Actions first: AI handoff docs #52723375642 on `7f30ce770f064bd80d1a78a991659d05ee7d320c`, XY-C1 #52722419763 and Wireless DBDC #52722419949 on `c5abc18b3cd73fb931ff46f34a74f36403be4c93`. For any failure, inspect the failing job and logs before changing code; do not wait on pending work. Then take the first still-open source-backed item from the roadmap/dashboard and implement a bounded production fix plus regression, atomic commit and exact-SHA verification.

## Mandatory handoff checkpoint — end-of-session accuracy

Every session MUST perform a handoff checkpoint before ending. Recheck live refs and relevant exact-head Actions, including PENDING-to-PASS/FAIL changes, and write down the first exact action for the next GPT. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not manufacture documentation churn or no-op commits.

## Before context exhaustion

Finish the current safe slice, commit and verify it. Update this file and `dev_log.md` with the exact next task, parent/commit SHA, test commands and Actions states. Do not claim tests, firmware artifacts or hardware validation that were not observed.

## Execution constraints

- Read-only recovery by default. Do not commit merely because a GPT has taken over; make source/test progress or record a material, accurate handoff change.
- Small logical commits only. For multi-file changes create every blob and a complete Git tree before the one commit; use `expected_sha` on non-forced `main` ref update. Never force push or update the frozen backup.
- If an exact-SHA Action is PENDING, continue independent work. If it FAILS, obtain job logs, fix the cause, retest and commit.
- Keep regression tests GNU89-compatible and do not change architecture, compatibility, security or lifecycle guarantees to satisfy a checker.
- No speculative checker rewrites: follow the production function/caller and make the source assertion reflect its actual contract.
