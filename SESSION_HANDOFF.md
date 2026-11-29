# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this vsftpd privilege-socket EINTR handling: `7efb604b50d0bc6e620c666c4b2b952b8f7f1cd5`; this source/test/CI/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Retry interrupted vsftpd privilege-socket descriptor transfers

- The previous hardening validated incoming SCM_RIGHTS messages, but both modern and legacy `vsf_sysutil_send_fd()`/`vsf_sysutil_recv_fd()` implementations still treated every negative `sendmsg()`/`recvmsg()` result as fatal. A signal interrupting a blocking one-byte local socket transfer could unnecessarily terminate an FTP worker or privileged process.
- Added an EINTR-only retry predicate and retry loops for both syscalls in both platform branches. The modern receive loop resets `msg_controllen`, `msg_flags` and the sentinel descriptor before each attempt; the legacy branch resets its descriptor and ancillary length. EAGAIN and other failures retain their existing fatal behavior.
- Added GNU89/Werror ASan/UBSan tests covering EINTR, EAGAIN, EIO, zero result/error, and successful one-byte results; extended the existing production source contract to require all four retry loops.
- Previous commit `7efb604b50d0bc6e620c666c4b2b952b8f7f1cd5`: vsftpd privilege-socket fixture and production contract run #46318752353 PASS; process inventory #46318752396 PASS; MiniUPnP bounds #46318752484 PASS; AI handoff #46318752350 PASS. NVRAM transaction audit #46318752452 was still auditing raw ioctl paths at last inspection.
- The older XY-C1 run #46318017092 remained at Build XY-C1 with TRX and artifact steps pending; no XY-C1 run was triggered by the pure vsftpd userland-only SHA 7ef. Do not infer firmware build evidence for this slice. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Verification boundary

- Privilege-socket descriptor validation on `7efb604b`: exact-head GNU89/Werror ASan/UBSan fixture printed PASS; source-contract and path-filter checks PASS.
- EINTR-only sendmsg/recvmsg retry fixture and source contract: pending exact-head Actions after THIS COMMIT. No local checkout/compile is available.
- XY-C1 Build, TRX verification and artifact upload are not triggered for the 7ef vsftpd-only change; the older 1d15 firmware run #46318017092 remained in progress at Build XY-C1. Physical privilege-separation runtime and hardware FTP L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head vsftpd stability workflow for THIS COMMIT; fix any compile, sanitizer or source-contract failure.
2. Check the prior XY-C1 run #46318017092 again, but retain its source-SHA boundary and do not equate it to this userland-only commit.
3. Continue another independent security/stability fix while NVRAM audit and other checks are pending; preserve the frozen backup and use expected-SHA fast-forward commits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.

