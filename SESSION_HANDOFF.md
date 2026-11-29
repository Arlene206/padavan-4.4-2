## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Code checkpoint SHA: `e3410dde017f0c7530524c173607b51aeb7666ed` (`fix(lprng): fail closed on negative auth stream reads`).
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory were completed once. Do not repeat startup audits or re-audit completed milestones.
- Earlier exact-host milestones: QMI bounded status-file I/O, MTD lock-directory owner validation, automount/spindown lock owner+hardlink checks. XY-C1 #46234532228 passed for product source `1e935140`; XY-C1 #46234068594 passed for product source `5d915648`. Those results apply only to those exact older SHAs.
- Source state at this checkpoint:
  - MDFile() requires true EOF and fails closed on I/O errors; both MD5 auth callers check its status.
  - MD5 key parsing reserves NUL, rejects overflow, uses the full receive buffer, and does not log raw shared keys.
  - md5_receive() aborts if its incoming spool tempfile cannot be opened.
  - MD5 read-loop coverage: send 0/2 guarded; receive 2/2 guarded.
  - PGP stream coverage: 3/3 read loops have negative-read guards; descriptor cleanup guards=false.
- Exact-head Actions returned for `e3410dde017f0c7530524c173607b51aeb7666ed`: XY-C1 Firmware Validation #46236406878: in_progress/pending; NVRAM transaction boundary audit #46236406871: in_progress/pending; LPRng authentication file I/O regression #46236406879: completed/failure; LPRng SIGCHLD reaper regression #46236406950: completed/success; AI handoff documentation contract #46236406936: completed/success; Process lifecycle inventory - e3410dde017f0c7530524c173607b51aeb7666ed #46236406889: completed/success

## Active task

- Continue LPRng authentication stream hardening. The first action is to inspect exact-head CI for SHA `e3410dde017f0c7530524c173607b51aeb7666ed`, especially the GNU89 sanitizer/source-contract workflow and XY-C1 target build.
- Do not wait for pending target jobs before pursuing another independent defect, but keep build evidence tied to its exact source SHA.

## Verification boundary

- Exact-head Actions status is limited to the list above; absent runs are not inferred PASS. PENDING jobs are not PASS.
- Prior QMI/MTD/automount XY results belong to their historical SHAs and do not validate later LPRng modifications.
- No local clone/build, current LPRng firmware artifact or physical device/L4 test is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect latest main and exact-head Actions for the active slice. Incorporate material PASS/FAIL/PENDING transitions. If the facts and first task remain accurate, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue concrete stability/security fixes across userland and kernel. Prefer bounded production changes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Inspect the exact-head LPRng authentication workflow and XY-C1 run for source SHA `e3410dde017f0c7530524c173607b51aeb7666ed`; diagnose any failed step from its first causal log.
2. Confirm every listed MD5/PGP stream read loop has a negative-read guard immediately after the loop, and that the source-contract assertions match the production structure.
3. Once host checks pass, move to another concrete stability/security defect outside this LPRng authentication slice rather than waiting for target firmware. No hardware/L4 claim without device evidence.

Do not fabricate commits, tests, firmware artifacts or hardware checks.
