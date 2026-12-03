# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Main at this checkpoint: 4d0b5bfa75c84af89f35f392b5525722d9288160; detached telnetd readiness-timeout rollback has been committed and SSHD timeout rollback is the new active slice.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it.
- PR #1 is closed/unmerged and its old feature branch is not a workspace. Main contains the evolved AliDDNS HMAC helper and CA-bootstrap implementation.

## Active task

- GPIO startup wait checker correction passed exact run #47123088706 on 9e1ae76a2b49575019a0036800cf5f251a6ff576 (four GNU89 ASan/UBSan tests and source contract).
- Optware bounded shutdown waits and USB SCSI ZeroCD settle waits are in main; exact storage-hotplug run #47123730006 passed on b71e64869a805a92a93ac6e4705235a4eab7455d. Current L3 must be determined from the latest exact XY-C1 run.
- LAN bridge settle-wait slice passed exact run #47124853176 on e117d9268d192ee13d0cbbf0e42816dd4e66e3ff.
- PID 1 emergency shutdown grace wait passed exact run #47126179799 on e036c64d76f33d4160f5dfbbeef9c9dcd132594e.
- Telnetd startup readiness timeout was changed to invoke targeted rollback and fresh rescan on commit 4d0b5bfa75c84af89f35f392b5525722d9288160. Exact telnetd lifecycle run #47126592973 was queued at last poll; verify it after the new commit.
- New active slice: SSHD startup timeout had the same missed rollback path. `start_sshd_with_mode()` returned a failed ABSENT postcondition after the last probe instead of calling `sshd_start_failure_recover()`. The source change, focused checker and workflow are prepared for this commit; exact-head validation pending.
- Exact e036 checks passed for AI docs #47126179934, AP/router #47126179820, PID1 queue #47126179888, workflow size #47126179828, DNSMasq #47126179715, 802.1x #47126179772, DNS forwarder #47126179837, PID1 mdev #47126179737, MiniUPnP select/NFQUEUE/UDP #47126179801/#47126179716/#47126179977, RC timezone #47126179794, USB hotplug #47126179891, HTTPD auth #47126179797, process regression #47126180295 and process inventory #47126179854. NVRAM audit #47126179968 was cancelled, not passed.
- XY-C1 exact run #47126179714 was still in progress at the last poll (Build stage; TRX and artifact upload not yet confirmed).

## Verification boundary

- L1: source-reviewed wait/lifecycle changes cover GPIO, Optware, USB storage, WAN shutdown, LAN bridge, PID1 emergency grace, telnetd timeout rollback and SSHD timeout rollback.
- L2: GPIO #47123088706, LAN bridge #47124853176 and PID1 emergency #47126179799 passed. Telnetd #47126592973 and new SSHD workflow require exact-head checks.
- L3: XY-C1 #47126179714 was pending at last poll. Require Build XY-C1, TRX verification and artifact upload on the current source SHA before claiming L3.
- L4: NOT VERIFIED. No physical-router flash/boot/runtime result is available. No local target build is claimed.

## Exact first action for the next GPT

Inspect exact-head SSHD and telnetd startup-rollback Actions; correct any checker or build failure from its logs. Poll XY-C1 and determine whether exact-head Build, TRX and artifact upload all pass. Then inspect `start_httpd_locked()` launcher-failure handling and remaining first-party detached-daemon start routines for a concrete missing rollback path, without touching the frozen backup.
