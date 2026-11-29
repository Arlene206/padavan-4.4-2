# Cross-session execution mandate

Continue the same engineering stream on `main`; resume the active task rather than repeating recovery or completed audits. One logical source/test/workflow slice is one atomic main commit. Before context exhaustion, finish the current safe slice, record exact-SHA test and Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main SHA at this checkpoint: `3409133d7faad6f5c3c7e984fe69eaa6d8df8068`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged. Only `main` and this backup branch exist.
- No local checkout is mounted; no local full firmware build or hardware L4 result is claimed.
- Legacy PR #1 remains closed/unmerged. Preserve GPT Session Rotator.

## Active task

The most recent production-source slice is commit `746a3978d90982f308fe18527bbccca806746159` (`fix(networkmap): send complete HTTP discovery requests`). The HTTP probe had a 14-byte output buffer for a request whose request line itself is 14 bytes; snprintf therefore truncated the request and omitted the Host header. It now formats into a bounded 128-byte buffer, rejects truncation before any socket write, and sends the verified exact length. GNU89/Werror ASan/UBSan tests cover the complete request, short-buffer rejection/no partial output, and invalid inputs.

The following later main commit `d2c620c00c5c1febe6bba5b470b2ada9f6c91960` adds HTTPD receive/send idle-timeout installation before queueing accepted sockets; commit `3409133d7faad6f5c3c7e984fe69eaa6d8df8068` corrects its source-checker lookup to inspect the owning `httpd_body_timeout_policy.h`. These commits are already on main; do not reapply them.

## Verification boundary

- Networkmap workflow #46301226138: PASS on exact SHA `746a3978d90982f308fe18527bbccca806746159`. All included GNU89/Werror ASan/UBSan policy binaries and the Python source-contract check passed.
- Process inventory #46301226064: PASS on exact SHA `746a3978...`; MiniUPnP select descriptor bounds #46301226134: PASS on exact SHA `746a3978...`.
- HTTPD auth/security #46301346265 on `d2c620c0` initially failed only because the checker searched the request-line policy header for a helper declared in the body-timeout policy header. The checker correction is commit `3409133d`; rerun #46301479544 PASS on exact SHA `3409133d7faad6f5c3c7e984fe69eaa6d8df8068`. HTTPD select descriptor #46301346256 and Process inventory #46301346298 PASS on `d2c620c0`.
- AI handoff docs #46301226107 failed on SHA `746a3978` because the roadmap was 131,599 bytes, above the 131,072-byte limit. This commit trims only superseded post-matrix historical checkpoint notes; active dashboard sections and indexed historical snapshots remain. Verify the new exact-head AI docs run.
- NVRAM audit #46301226067 was cancelled on `746a3978`; newer audit #46301346289 on `d2c620c0` was IN_PROGRESS at last poll.
- XY-C1 run #46301346243 on product-source SHA `d2c620c00c5c1febe6bba5b470b2ada9f6c91960` was still in Build XY-C1 at last poll; TRX verification and artifact upload were pending. L3 is not established until Build, TRX and artifact upload all pass on the same production-source SHA.
- No physical router or hardware L4 test is claimed.

## Exact first action for the next GPT

1. Check the AI handoff documentation workflow triggered by this roadmap/handoff correction; confirm the exact current SHA passes the 128 KiB roadmap limit and all archive-index integrity checks.
2. Poll XY-C1 #46301346243 and NVRAM #46301346289. Inspect failures by job logs; do not claim L3 until Build, TRX and artifact upload pass on one production-source SHA.
3. Continue from the current DHCPv6 packet-info slice in `trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_socket.c`, `dhcp6c_pktinfo_policy.h` and its integrated regression. Find its exact-head `dhcp6c-ia-publication-stability` validation, verify it rather than repeating source audits, and fix any concrete test or production defect found. Hardware interoperability remains unverified.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live source baseline, active task, exact-head Actions, validation boundary, blockers and the exact first action against this file. The checkpoint is mandatory; a document edit is conditional. If these facts remain accurate, do not create a no-op handoff commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed or a conversation is ending. Correct actual validator/governance blockers or materially stale handoff facts only when they would misdirect the next GPT.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with exact parent and non-forced `update_ref` using `expected_sha`.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
