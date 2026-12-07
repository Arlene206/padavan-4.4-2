# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: THIS COMMIT, parent `0be704de7840081b42c9a8dee3015fa386282955`. The current slice hardens AliDDNS keeper identification against trailing empty argv records that shell command substitution previously erased.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local firmware checkout/compiler or physical router is available. Local target build and hardware L4 are NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task — AliDDNS exact argv boundary

- `aliddns_keeper_pid_matches()` previously translated NUL to LF, then used shell command substitution. POSIX command substitution strips trailing LF bytes, so a cmdline ending `scriptfilepath\0keep\0\0` (an extra empty final argument) collapsed into the same string as the valid keeper argv and could be accepted as `... keep`.
- The matcher now translates NUL to SOH, rejects literal SOH in raw argv to keep the delimiter unique, requires non-empty procfs cmdline to retain its final separator, and only accepts `scriptfilepath` followed by final `keep`. Empty cmdline remains ABSENT because it is normal for kernel threads; embedded LF rejection and UID/start-time double-read protections remain.
- Updated the PID-reuse test's `tr` shim to intercept NUL→SOH translation. Added fixture PID 111 with argv `sh, scriptfilepath, keep, ""` and PID 112 with empty cmdline; the test requires both to be definite non-matches and PID 101 to remain the sole keeper.
- Exact-head source SHA `4f859e7a7cac5e58f565052cbadfe0cc85337882`: AliDDNS API transport #47751658241 **PASS**; Process lifecycle #47751658265 was **IN_PROGRESS** at the last poll, running `Exercise AliDDNS keeper status and lifecycle regression`; AI handoff #47751658255 **FAILED** only because the explicit end-of-session checkpoint sentence was missing, corrected in this documentation commit; XY-C1 #47751658180 had `Build XY-C1` **IN_PROGRESS**. Re-poll the source-sha Process and XY runs; this docs-only child does not change production source. No local firmware or hardware test is claimed.

## Previous exact-SHA verification

- `0be704de7840081b42c9a8dee3015fa386282955`: Process lifecycle regression job #146402379221 completed **SUCCESS**, including the GNU89 all-target service lifecycle compile/regression and fail-closed shared shell process lifecycle step. Process inventory #47750626739 **SUCCESS**. NVRAM transaction audit #47750626703 **SUCCESS**. AI handoff #47750626802 **SUCCESS**. Other host workflows in that exact-head run list (MiniUPnP NFQUEUE, 802.1x, watchdog, LLTD, Crond, MiniUPnP UDP/bounds, AP/router checked-consumer, Inadyn and HTTPD) completed **SUCCESS**.
- XY-C1 #47750626663 for `0be704...` was still **IN_PROGRESS** at the last poll: production-input detection passed, Build XY-C1 running, TRX verification and artifact upload pending. Re-poll that exact run; do not claim L3 until Build, TRX and artifact all PASS on the same SHA.
- `9c40aabc626ad118e1aa88dde43d54f2cfb6d42d`: host contracts listed in prior records all PASS. XY-C1 was host-only success because no firmware production input changed; Build/TRX/artifact were skipped (not L3).
- `676158f07f64c09472e335691104244f6ae8586e`: XY-C1 Build, TRX verification and artifact upload all PASS; artifact ID `16027994133`, 12,960,861 bytes. This L3 evidence applies only to that SHA.
- Service-stop errno preservation: `40a73d556c5dcc846d64587b10303583b353e063`, `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`, and checker/log alignment `9c40aabc626ad118e1aa88dde43d54f2cfb6d42d`.
- Deterministic lifecycle `EAGAIN`/`ETIMEDOUT` mapping and regressions: `0be704de7840081b42c9a8dee3015fa386282955`; exact Process workflow passed.
- Earlier Shadowsocks `a832177...`, ZeroTier `74331e5...` and AdGuardHome `5e54be9...` host validations passed on their respective SHAs only.

## Verification boundary

- THIS COMMIT: source, shell regression, Python source contract, log and handoff are one atomic commit; exact-head Actions are pending. No local shell test, current-SHA firmware Build/TRX/artifact or hardware L4 is claimed.
- The frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Never transfer CI or firmware evidence across SHAs. Physical-router L4 remains NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue an independent task. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Confirm main and frozen backup heads; inspect THIS COMMIT's AliDDNS API transport and Process keeper regressions, AI handoff and XY-C1.
2. Fetch exact failing job logs if any; ensure fixture PID 111 is rejected, empty PID 112 remains ABSENT, valid PID 101 remains the sole keeper, and the PID-reuse race still returns UNKNOWN.
3. Re-poll the previous `0be704...` XY-C1 run #47750626663 if useful, but keep its evidence bound to that SHA.
4. If all host tests pass and XY-C1 is pending, continue another source-backed independent service/lifecycle defect.
5. Keep backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only; use complete-tree commits with non-forced expected-SHA updates only.
