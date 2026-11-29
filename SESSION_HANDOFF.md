# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent main SHA for this checkpoint correction: `b977cbde97c16fcb952bc0558544138e561138ae`; this handoff/log correction is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live `main`; do not repeat completed audits.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer concrete source fixes and focused regression tests over planning or re-summarization. Use one complete Git tree and one atomic main commit per logical task; update `main` with non-forced compare-and-swap (`force:false`, `expected_sha`). Never force-push, create working branches or open PRs. Validate each landed source SHA against its exact-head Actions. PASS continues; FAIL is diagnosed and fixed; PENDING permits independent work. Before context exhaustion, finish a safe slice and leave the next GPT a precise first action, commit SHA and verification boundary.

## Active task

### WSD discovery datagram truncation hardening

- Commit `b977cbde97c16fcb952bc0558544138e561138ae` changes only the UDP receive path in `trunk/user/wsdd2/src/wsd.c::wsd_recv()` from `recvfrom()` to `recvmsg()`. It checks `MSG_TRUNC` and reported length against payload capacity before NUL termination or parser dispatch. Oversized peer datagrams are dropped with `EMSGSIZE`; TCP/HTTP receive handling is unchanged.
- Added `wsd_datagram_receive_policy.h` and `tests/wsd_datagram_receive_policy_test.c` covering exact capacity, over-capacity length, truncation flags, receive-error preservation and a real oversized AF_UNIX datagram. The shared runner compiles/runs it with GNU99, `-Wall -Wextra -Werror`, ASan and UBSan.
- On exact SHA `b977cbde97c16fcb952bc0558544138e561138ae`: WSD XML/reflection regression #46315117437 PASS; WSD TCP stream send #46315117450 PASS; bounded HTTP framing #46315117499 PASS; MiniUPnP select descriptor #46315117449 PASS; Process lifecycle inventory #46315117426 PASS.
- The AI handoff validator #46315117485 FAILED solely because this handoff was missing the required literal heading `# Cross-session execution mandate`. This commit restores the required governance wording and current exact-head status. The validator run for this correction is PENDING.

### Previous LED publication fixes

- Front LED: `59002f4de4d8a409fe5e4120ba38a1201c49d656` gates `detect_link` SIGHUP on successful `led_front_t` NVRAM publication and propagates failure through RC. Exact detect-link regression #46314259911 PASS.
- Ethernet LED: `445d7233446951bf5d6b95cbda05b37f5b6bf2fa` gates `update_ether_leds()` on successful `led_ether_t` publication and propagates failure through RC. Exact detect-link workflow #46314607085 PASS, including GNU89 Werror and ASan/UBSan regressions.
- Preserve both completed fixes; do not re-audit absent new failure evidence.

### Previous networkmap PID startup gate

- `0bc55045d2aee93f309b24ff1881bd3a2091775c` makes networkmap exit nonzero and release resources before scan initialization when mandatory PID-file publication fails.
- Exact-head Networkmap lifecycle #46313510372 PASS; AI docs #46313510343 PASS; MiniUPnP #46313510336 PASS; Process inventory #46313510350 PASS; NVRAM transaction boundary #46313510382 PASS.

### Earlier SmartDNS and stability slices

- Product-source baseline `f5a1a24c91ce636e93a547880c2c13abe054d375` fixes SmartDNS coredump argv handling with a discrete optional `-S` token and startup rollback. Four argv variants passed in DNSMasq #46312438186.
- SmartDNS checker follow-ups `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e`, `80249bd189bcc1889575eaa54f4a2f03bb79b73b` and `8714bceb9dcb90f15a12abfcf801220ff7e2fd34`; DNSMasq #46313145368 and MiniUPnP #46313145383 PASS on 8714; AI docs #46313353323 and MiniUPnP #46313353333 PASS on descendant `5490dea8e99b6f188dbbb7ed72520a64a4beb3c9`.
- TRGMII retry ceiling: `5831010b551db91095dcfeace685385eaba08a26`; RAETH regression #46310931104 PASS. U2EC FIFO notification production `b8b4447eae27cc04c82f1cff434b690a7103fb0c`, checker `c450b1ce03a42568af1bd54e84163a2d4148892a`, exact U2EC #46309875512 PASS. iNIC startup and RC timezone work passed their exact-head checks on the recorded earlier SHAs; U2EC FIFO path, U2EC PID-file and p910nd lock/PID validations are complete.

## Verification boundary

- WSD datagram truncation L2: exact WSD XML/reflection #46315117437 PASS; WSD TCP send #46315117450 PASS; bounded HTTP #46315117499 PASS. MiniUPnP and Process inventory also PASS on `b977cbde97c16fcb952bc0558544138e561138ae`.
- AI handoff docs #46315117485: FAIL due missing literal cross-session heading; correction is THIS COMMIT, exact rerun pending.
- NVRAM transaction boundary #46315117492: PASS on `b977cbde97c16fcb952bc0558544138e561138ae`.
- XY-C1 workflow #46315117424 is pinned to `b977cbde97c16fcb952bc0558544138e561138ae`: Build XY-C1 was IN_PROGRESS at last poll; TRX verification and artifact upload were PENDING. Re-check all three exact-SHA steps; do not claim L3 until all PASS.
- XY-C1 #46312438205 completed Build, TRX verification and artifact upload on the older product-source SHA `f5a1a24c91ce636e93a547880c2c13abe054d375`; that L3 evidence applies only to f5a1. Hardware/L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the AI handoff documentation Actions created by THIS commit; confirm the required checkpoint contract passes. If it fails, diagnose only the first failing validator assertion.
2. Re-check XY-C1 Build, TRX verification and artifact upload for product SHA `b977cbde97c16fcb952bc0558544138e561138ae` (the WSD source commit); record each exact-head result separately.
3. Continue another concrete, independent stability/security source fix while unrelated checks are pending. Do not repeat WSD, LED, networkmap, SmartDNS, iNIC, timezone, U2EC FIFO, p910nd or TRGMII work without new failing evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect live repository state before ending and compare the meaningful source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers and exact first action against this file. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this file when those facts materially change; if it remains accurate, explicitly conclude that the checkpoint is accurate and do not create a no-op commit. This required accuracy check is not a requirement to edit or commit documentation every session. The meaningful product-source baseline may predate live `main` when later commits only change tests or documentation.

