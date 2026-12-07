# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `40a73d556c5dcc846d64587b10303583b353e063`; AliDDNS keeper identity is under exact-byte and same-PID execve verification.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available. Local C compilation/execution is NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task

- AliDDNS keeper matching uses target-enabled BusyBox hexdump for the byte-exact `scriptfilepath\0keep\0` suffix. Empty/all-NUL cmdline remains UNKNOWN; trailing empty argv must be rejected.
- Same-PID `execve()` retains PID and start_time, so keeper identity re-reads raw cmdline after the final UID/start_time bracket and returns UNKNOWN if the bytes changed. The host regression mutates PID 109 from `keep` to `stop` without changing the fake stat identity.
- Source/test/checker state: BYTEWISE BASE PATCH MISSING ({"bytewise":false,"finalRead":false,"finalCompare":false,"trailingEmptyTest":false,"malformedTest":false,"execveTest":false,"checkerFinal":false,"checkerExecve":false}).
- Exact current-head Actions: XY-C1 Firmware Validation #47748397325: in_progress/pending; AI handoff documentation contract #47748397382: completed/success; Process lifecycle inventory - 40a73d556c5dcc846d64587b10303583b353e063 #47748397315: completed/success
- Next: fix any failing exact-head job, then verify XY-C1 firmware Build/TRX/artifact separately. Hardware L4 remains NOT VERIFIED.
## Completed engineering slices in this development session

- Empty procfs argv identity hardening: commit `676158f07f64c09472e335691104244f6ae8586e` makes matching-comm empty `/proc/PID/cmdline` and empty argv[0] UNKNOWN/EPROTO, while nonmatching comm remains ABSENT. Two injected GNU89 regressions were added.
- The first broad Process workflow on `676158f...` passed the GNU89/ASan/UBSan production compile and scanner C regressions but exposed a Python source-contract bug: a substring boundary used a literal escaped newline and raised ValueError. Commit `3f6dacbe1931f81a3d9bf97f875ff563ea95034d` changed the source boundary to brace/function matching.
- Exact `3f6dac...` Process lifecycle umbrella #47747623529 **PASS** (141 steps, zero failed/skipped), AI handoff #47747623496 **PASS**, workflow-size guard #47747623457 **PASS**. MiniUPnP, HTTPD auth/security and 802.1x validation workflows on the same checker-fix SHA also **PASS**.
- Exact XY-C1 for the product-source commit `676158f...`, run #47747249534/job #146391775078: input detection and prerequisites passed; at the last poll Build XY-C1 was IN_PROGRESS and TRX/artifact steps were PENDING. Re-poll this run before stating its final result. It is NOT L3 until Build, TRX and artifact all pass on the same source SHA.
- Shadowsocks procfs completeness guard at `a832177c57532bed2a44c047866f58573b944dbb`: exact-head lifecycle #47746074028, AI #47746074030 and Process inventory #47746074072 **PASS**.
- ZeroTier exact-byte argv matching and hexdump execve race coverage: lifecycle #47745252733, AI #47745252741 and Process inventory #47745252726 **PASS**.
- AdGuardHome exact NUL-byte argv matching and embedded-newline rejection: config-security #47744575891, process identity #47744575787 and AI #47744575785 **PASS**.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Verification boundary

- Previously confirmed: AdGuardHome exact `5e54be9...` config-security #47744575891, process-identity #47744575787 and AI docs #47744575785 PASS; ZeroTier exact `74331e5...` lifecycle #47745252733, AI docs #47745252741 and inventory #47745252726 PASS; Shadowsocks exact `a832177...` lifecycle #47746074028, AI docs #47746074030, inventory #47746074072, aggregate #47746074061 and XY-C1 #47746074134 firmware Build/TRX/artifact SUCCESS.
- AliDDNS current head `40a73d556c5dcc846d64587b10303583b353e063`: XY-C1 Firmware Validation #47748397325: in_progress/pending; AI handoff documentation contract #47748397382: completed/success; Process lifecycle inventory - 40a73d556c5dcc846d64587b10303583b353e063 #47748397315: completed/success
- No local shell run, local firmware build for the current AliDDNS SHA, or physical-router boot/flash has been performed.
# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Verify live main `40a73d556c5dcc846d64587b10303583b353e063` and frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head AliDDNS lifecycle/API, AI/docs, process-inventory and XY-C1 Actions; fix failures and distinguish host-only success from firmware Build/TRX/artifact.
3. Continue only concrete caller-backed process identity defects, preserving UNKNOWN semantics and exact argv byte boundaries.
4. Use one complete Git tree and one parented commit per logical multi-file change; update main non-forced with expected SHA; leave backup read-only.
