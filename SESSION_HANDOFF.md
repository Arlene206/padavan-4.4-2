# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `3c8c67b9b8a855c3268b2484f336a6ca39db0132`; Shadowsocks cmdline completeness guard and empty/all-NUL tests are present, but exact-head CI caught doubled backslashes in the NUL conversion and all-NUL fixture. This correction restores true NUL escapes and makes the source checker enforce them.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; its CA/HMAC behavior is superseded by newer current-main implementations.

## Active task

- Shadowsocks role-specific process identity uses a shared cmdline preflight before both shell-script argv matching and exact daemon-argument matching. Empty cmdline and empty argv[0] must remain UNKNOWN, never confirmed ABSENT.
- Commit `3c8c67...` added non-empty cmdline/argv0 checks and the two regressions, but exact-head Shadowsocks workflow #47745835391 **FAIL** exposed a generation error: the new source line contained two literal backslashes in `tr '\\000' '\\n'`, and the test wrote textual `\\000\\000` rather than NUL bytes. The correction uses single-backslash `tr '\000' '\n'` and `printf '\000\000'`; the source checker now verifies this byte-translation contract.
- ZeroTier bytewise argv matching and the hexdump-based execve race regression are committed at `74331e5...`; exact lifecycle #47745252733 **PASS**, AI handoff #47745252741 **PASS**, process inventory #47745252726 **PASS**. XY-C1 #47745252763 and exact-head XY-C1 #47745835373 were still in progress at last poll; Build/TRX/artifact must be recorded only after completion.
- Parent main SHA for this Shadowsocks correction: `3c8c67b9b8a855c3268b2484f336a6ca39db0132`. Re-run Shadowsocks lifecycle, AI docs, process inventory and XY-C1. No local shell run or physical-router L4 is claimed.
## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e...`.
- AdGuardHome exact NUL-byte argv matching uses enabled BusyBox hexdump and rejects embedded-newline impersonation. Source commit `3392a3e...`; corrected chmod/argv test fixtures and restored dashboard `AUDITING` marker in `5e54be9...`. Exact-head config-security #47744575891, process-identity #47744575787 and AI docs #47744575785 **PASS**.
- Earlier AdGuardHome production build `56097e7...` passed XY-C1 Build/TRX/artifact upload. XY-C1 #47744575755 on `5e54be9...` was HOST-ONLY SUCCESS; firmware Build/TRX/artifact steps were skipped because no production inputs changed.
- ZeroTier process identity now compares initial and final cmdline bytes with target-enabled BusyBox hexdump; trailing-empty argv and three execve mutation races are covered. Exact SHA `74331e5...`: lifecycle #47745252733, AI docs #47745252741 and process inventory #47745252726 **PASS**.
- Wireless radio state suite #47693984313 **PASS** and XY-C1 #47693984348 **PASS** on `2c33f393...`; AliyunDrive lifecycle #47730423145 and XY-C1 #47730423126 **PASS**; AliDDNS regression #47733391480 and XY-C1 #47730887886 **PASS** on their recorded SHAs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Verification boundary

- AdGuardHome exact `5e54be9...`: config-security #47744575891, process-identity #47744575787 and AI docs #47744575785 **PASS**. XY-C1 #47744575755 was HOST-ONLY SUCCESS; firmware Build/TRX/artifact were skipped because no production inputs changed. Full production L3 Build/TRX/artifact evidence remains `56097e7...`.
- ZeroTier exact `74331e5...`: lifecycle #47745252733, AI docs #47745252741 and process inventory #47745252726 **PASS**. XY-C1 #47745252763 was still IN_PROGRESS at last poll; production-input detection passed and Build XY-C1 was running.
- Shadowsocks exact `3c8c67b9b8a855c3268b2484f336a6ca39db0132`: shell syntax/startup/DNSMasq tests **PASS**; process lifecycle #47745835391 **FAIL** at the all-NUL case because the fixture contained literal backslash text, revealing the doubled-backslash error in `tr`. AI docs #47745835360 and process inventory initial scan #47745835369 passed, but inventory #47745835619 failed at its dependent Shadowsocks gate and skipped later checks. XY-C1 #47745835373 was IN_PROGRESS at last poll.
- Current Shadowsocks correction is uncommitted against parent `3c8c67...`; exact-head CI remains mandatory. No local shell test, local firmware build for this SHA or physical-router boot/flash was performed. Hardware L4 remains NOT VERIFIED.
# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task before ending. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify live `main` and frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check exact-head Shadowsocks lifecycle, AI docs, process inventory and XY-C1 after the corrected single-backslash NUL conversion; inspect every failure log and distinguish host-only from Build/TRX/artifact success.
3. Continue the process-lifecycle audit only for concrete caller-backed identity ambiguities; preserve UNKNOWN for incomplete procfs data.
4. Preserve one complete tree/commit per multi-file slice, non-forced expected-SHA main updates and the read-only backup.
