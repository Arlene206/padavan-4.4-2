# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `407a55cec225193bfa74810bd4a13aefe8415220` is the parent SHA for this atomic repair; verify the resulting main HEAD before continuing.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available; local shell tests are NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; its CA/HMAC behavior is superseded by newer current-main implementations.

## Active task

- AdGuardHome process identity binds PID start_time, executable identity and the exact NUL-delimited `-c/-w/-v` argv before and after the final executable observation.
- The `407a55c` implementation was not target-compatible: `CONFIG_OD` is disabled, so its `od -An -v -tx1` command could not run on firmware. Its expected-argv `printf` also contained doubled backslashes and emitted literal `\\000` text instead of NUL bytes. Exact config-security #47743219607 and process-identity #47743219509 therefore failed: valid managed daemons were misclassified as absent. AI handoff #47743219603 also failed because the execution mandate lacked the exact `one atomic main commit` contract phrase.
- The repair uses the already-enabled BusyBox `hexdump -v -e '1/1 "%02x"'` applet for lossless byte encoding, fixes the `printf` NUL escapes, and corrects the embedded-newline fixture. Host tests use an `od`-backed hexdump adapter while asserting target `CONFIG_HEXDUMP=y` and `# CONFIG_OD is not set`.
- XY-C1 #47743219586 on `407a55c` was in progress at repair start. The current repair requires exact-head config-security, process-identity, AI docs and XY-C1 verification; no local checkout or physical router test is available.
## Completed engineering slices

- ZeroTier Moon endpoint validation rejects loopback `127/8`; exact lifecycle #47737928673 **PASS** on `39e156e...`.
- AdGuardHome same-inode execve argv revalidation and cmdline read-error handling: config-security #47741861264 and AI handoff #47741861154 **PASS** on `3b41632...`; process identity #47741332568 **PASS** on `56097e7...`; XY-C1 #47741332607 **PASS** on `56097e...` through Build/TRX/artifact upload.
- Wireless radio state suite #47693984313 **PASS** and XY-C1 #47693984348 **PASS** on `2c33f393...`; AliyunDrive lifecycle #47730423145 and XY-C1 #47730423126 **PASS**; AliDDNS regression #47733391480 and XY-C1 #47730887886 **PASS** on their recorded source/checker SHAs.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Verification boundary

- Parent `407a55cec225193bfa74810bd4a13aefe8415220`: AdGuardHome config-security #47743219607 **FAIL** (duplicate start treated as absent); process identity #47743219509 **FAIL** (valid argv rejected); AI handoff #47743219603 **FAIL** (missing exact atomic-commit wording). Their logs identify the unusable `od` dependency/doubled NUL escapes and the missing contract phrase.
- XY-C1 #47743219586 was **IN_PROGRESS** on `407a55c` when this repair was prepared. The previous production build on `56097e7...` passed Build/TRX/artifact but predates this NUL-safe argv implementation.
- This repair's tests and target-available hexdump contract require exact-head CI. No local shell run, local firmware build or physical-router boot/flash was performed. Hardware L4 remains NOT VERIFIED.
# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task before ending. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status.

## Exact first action for the next GPT

1. Verify live `main` and frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check exact-head AdGuardHome config-security, process-identity, AI handoff and XY-C1 Actions for the target-compatible hexdump repair; inspect each failed job log and confirm XY-C1 Build, TRX and artifact.
3. Once this repair is verified, inspect other service procfs identity helpers for proven NUL-to-newline ambiguity and continue with a caller-backed regression; do not make speculative broad changes.
4. Preserve atomic main commits, non-forced expected-SHA updates and the read-only backup.
