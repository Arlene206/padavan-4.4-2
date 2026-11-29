# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this vsftpd privilege-socket descriptor validation: `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`; this source/test/CI/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Validate vsftpd privilege-separation file-descriptor messages

- `vsf_sysutil_recv_fd()` trusted the first ancillary header without checking `MSG_CTRUNC`, `cmsg_level`, `cmsg_type`, or exact `cmsg_len`, and ignored additional control messages. This is on the privilege-separation socket boundary; malformed or unexpected ancillary data must not be interpreted as an fd.
- Added a strict policy that accepts exactly one `SOL_SOCKET/SCM_RIGHTS` header carrying one integer descriptor, rejects truncation and extra headers, checks the one-byte protocol marker, and requests `MSG_CMSG_CLOEXEC` where supported to prevent descriptor inheritance across exec.
- Added GNU89/Werror ASan/UBSan tests for valid one-fd messages, missing/wrong control data, truncated messages, malformed lengths and additional ancillary headers. The existing vsftpd workflow now compiles the fixture and asserts the production receive path and push/PR path filters.
- Previous LPD listener commit `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`: process lifecycle/inventory #46318017105 and #46318017087 PASS; LPRng child reaper #46318017107 PASS; NVRAM #46318017160 PASS; MiniUPnP #46318017126 PASS; AI handoff #46318017133 PASS. XY-C1 #46318017092 was still building: Build XY-C1 in progress, TRX verification and artifact upload pending.
- Previous p910nd #46317457799 and RAETH #46317370262 exact-head regressions PASS. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Verification boundary

- vsftpd privilege-socket descriptor fixture and production source contract: pending exact-head Actions after THIS COMMIT. No local checkout/compile is available.
- XY-C1 Build, TRX verification and artifact upload remain unverified for LPD SHA `1d15c3c` and are newly triggered for THIS source SHA; do not infer completion from the prior in-progress build.
- LPD, p910nd and RAETH host policy checks are exact-SHA PASS. Physical FTP transfer and privilege-separation interoperability on the router remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the exact-head vsftpd stability workflow on THIS COMMIT; fix any compile, sanitizer or production source-contract failure.
2. Inspect exact-head XY-C1 Build, Verify TRX output and artifact upload separately for THIS SHA.
3. Continue another independent security/stability source fix while unrelated Actions are pending. Preserve the frozen backup and use one complete tree/commit with expected-SHA fast-forward.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.

