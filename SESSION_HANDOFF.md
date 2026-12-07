# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `74331e5ae2cb4652ad4486fd48d739e2e0ac6a2d`; ZeroTier now compares complete procfs argv bytes and rejects extra empty trailing arguments. Exact-head lifecycle, AI handoff and process inventory Actions pass; XY-C1 production Build is currently running.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; its CA/HMAC behavior is superseded by newer current-main implementations.

## Active task

- Shadowsocks role-specific process identity uses a shared cmdline preflight before both shell-script argv matching and exact daemon-argument matching. The preflight rejected embedded LF but accepted an empty `/proc/PID/cmdline` or all-NUL data as a definite mismatch. For an executable-backed candidate this became ABSENT, although procfs metadata was incomplete; duplicate start decisions could therefore be authorized.
- The current fix requires a non-empty cmdline and a non-empty first argv record before either parser converts NUL delimiters to LF. Empty and all-NUL fixtures must return UNKNOWN (2), while an ordinary nonmatching argv remains ABSENT (1). The shared source checker now enforces both preconditions.
- ZeroTier bytewise argv matching and the hexdump-based execve race regression are committed at `74331e5...`; exact SHA lifecycle #47745252733 **PASS**, AI docs #47745252741 **PASS**, process inventory #47745252726 **PASS**. XY-C1 #47745252763 was still in progress at last poll: all host regressions and production-input detection passed; `Build XY-C1` was running, TRX/artifact not yet reported.
- Parent main SHA for the Shadowsocks slice: `74331e5ae2cb4652ad4486fd48d739e2e0ac6a2d`. Exact-head Shadowsocks lifecycle, AI docs, process inventory and XY-C1 checks are required. No local shell run or physical-router L4 is claimed.
## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e...`.
- AdGuardHome exact NUL-byte argv matching uses enabled BusyBox hexdump and rejects embedded-newline impersonation. Source commit `3392a3e...`; corrected chmod/argv test fixtures and restored dashboard `AUDITING` marker in `5e54be9...`. Exact-head config-security #47744575891, process-identity #47744575787 and AI docs #47744575785 **PASS**.
- Earlier AdGuardHome production build `56097e7...` passed XY-C1 Build/TRX/artifact upload. XY-C1 #47744575755 on `5e54be9...` was HOST-ONLY SUCCESS; firmware Build/TRX/artifact steps were skipped because no production inputs changed.
- ZeroTier process identity now compares initial and final cmdline bytes with target-enabled BusyBox hexdump; trailing-empty argv and three execve mutation races are covered. Exact SHA `74331e5...`: lifecycle #47745252733, AI docs #47745252741 and process inventory #47745252726 **PASS**.
- Wireless radio state suite #47693984313 **PASS** and XY-C1 #47693984348 **PASS** on `2c33f393...`; AliyunDrive lifecycle #47730423145 and XY-C1 #47730423126 **PASS**; AliDDNS regression #47733391480 and XY-C1 #47730887886 **PASS** on their recorded SHAs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Verification boundary

- AdGuardHome exact `5e54be9...`: config security #47744575891 **PASS**; process identity #47744575787 **PASS**; AI docs #47744575785 **PASS**. XY-C1 #47744575755 completed HOST-ONLY SUCCESS; Build/TRX/artifact were skipped because no firmware production inputs changed. Full L3 Build/TRX/artifact evidence remains `56097e7...`.
- ZeroTier exact `74331e5ae2cb4652ad4486fd48d739e2e0ac6a2d`: lifecycle #47745252733 **PASS** (syntax, bounded regression, RC integration and WAN-up propagation); AI docs #47745252741 **PASS**; process lifecycle inventory #47745252726 **PASS**. XY-C1 #47745252763 was **IN_PROGRESS** at last poll; host regression steps and production-input detection passed, Build XY-C1 was running, TRX/artifact pending.
- Shadowsocks empty/all-NUL cmdline tri-state correction is prepared against parent `74331e...`; exact-head CI remains pending. No local shell test, local firmware build for the current parent, or physical-router boot/flash was performed. Hardware L4 remains NOT VERIFIED.
# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task before ending. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify live `main` and frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check exact-head Shadowsocks lifecycle, AI docs, process inventory and XY-C1 Actions for the empty/all-NUL cmdline UNKNOWN regression; inspect every failure log and record Build/TRX/artifact separately.
3. Continue process-lifecycle audit only for concrete caller-backed identity ambiguities. Preserve exact argv boundaries, UNKNOWN semantics and existing executable/start_time revalidation.
4. Preserve one complete tree/commit per multi-file slice, non-forced expected-SHA main updates and the read-only backup.
