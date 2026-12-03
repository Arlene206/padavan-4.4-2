# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Use one atomic main commit per logical source/test slice: create the full Git tree and commit first, then update main with an expected-SHA, non-forced ref update. Never publish multi-file work as intermediate per-file commits. Inspect Actions for the exact pushed SHA and continue independent safe work before context exhaustion. Do not ask the user what to do next or repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; never create a no-op commit merely to refresh a SHA or timestamp.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development writes target main.
- Main at this checkpoint: 2835cb06b42e7507bb677e00e2e1dee28c3d0b6d.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable, never modify or delete.
- PR #1 is closed/unmerged and its old feature branch is not a workspace. Main contains the evolved AliDDNS HMAC helper and CA-bootstrap implementation.

## Active task

- GPIO startup wait checker correction passed exact run #47123088706; LAN bridge settle-wait exact run #47124853176; PID 1 emergency shutdown exact run #47126179799; telnetd readiness rollback #47126592973; SSHD readiness rollback #47126968684; HTTPD security #47127760440; PID1 queue rollback contract #47128696250.
- Telnetd/SSHD/HTTPD detached-daemon failure cleanup paths were tightened on 4d0b5b, 326551 and ff222d respectively; dependent HTTPD security contract was corrected on 04ea5926.
- PID1 queue's old modem restart gate was fixed on 47688d; queue SSHD timeout assertion was fixed and exact run #47128696250 passed on 7f3efb. The optional telnetd success-gate checker was corrected on 994cf, and the readiness rollback assertion was added on 7bca.
- Another agent serialized RStats lifecycle operations on 6f577f27: public start/stop/restart now acquire a cross-process lock and call lock-held implementations. Its RStats-specific exact workflow initially failed only on a stale source assertion; concurrent commit 2835cb06 corrected that assertion and latest RStats workflow #47130147714 passed.
- On exact 6f577f27, PID1 queue #47129857605 failed because its inline checker expected stop_status inside public restart_rstats(); process lifecycle #47129857837 failed because optional app checker expected NVRAM/PID identity reads inside public start_rstats(). This slice redirects both contracts to restart_rstats_unlocked()/start_rstats_unlocked(); exact reruns pending.
- Another agent's process inventory #47129857630 on 6f577f27 passed. That inventory is lexical, not AST/interprocedural.
- Exact XY-C1 build run #47129857615 on 6f577f27 is in progress; require Build XY-C1, TRX verification and artifact upload before claiming L3.
- Active source review has found a specific PPTP lifecycle gap in vpn_server.c: after eval('/usr/sbin/pptpd') returns an error or bounded detached-child readiness polling fails/times out, start_vpn_server_locked() returns without stopping/rescanning a possible late detached pptpd child. Existing VPN workflow verifies tri-state startup probes but does not assert rollback for these two failure branches. Next task is targeted pptpd-only stop + fresh process inventory reconciliation, with regression/source contract and exact VPN workflow.

## Verification boundary

- L1: reviewed lifecycle/wait fixes cover GPIO, Optware, USB storage, WAN shutdown, LAN bridge, PID1, telnetd, SSHD, HTTPD and related startup/rollback paths.
- L2: focused exact tests passed for GPIO #47123088706, LAN bridge #47124853176, PID1 emergency wait #47126179799, telnetd #47126592973, SSHD #47126968684, HTTPD security #47127760440, PID1 queue #47128696250 and VPN server on 6f577f27 (#47129857737). Contract reruns for RStats integration are pending.
- L3: XY-C1 #47129857615 on 6f577f27 was in progress. Do not infer success until exact Build, TRX validation and artifact upload all finish.
- L4: NOT VERIFIED. No physical-router flash/boot/runtime result or local MIPS build is available.

## Exact first action for the next GPT

Poll the PID1 queue and process-lifecycle exact-head reruns from the RStats checker fixes. Then implement the confirmed PPTP rollback gap in vpn_server.c using a PPTP-targeted stop and fresh process-inventory scan; preserve the primary launch/readiness errno and keep the L2TP path untouched. Extend the VPN lifecycle ASan/UBSan policy test and source contract for launcher, initial-wait, inventory and timeout failure recovery. Poll XY-C1 #47129857615 without waiting idle. Keep atomic main-only commits, expected-SHA non-forced ref updates, and the frozen backup untouched.
