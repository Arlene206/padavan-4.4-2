# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and the recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development and validation target `main`.
- Current source/checkpoint parent before the handoff update: `ed36bc14d0229329c82194efab99a76e088c6e4e`.
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable.
- Publish changes as a complete Git tree and one commit, then update `main` non-forcibly with `expected_sha` equal to the parent SHA. Re-fetch `main` before each write.
- Preserve GNU89, uClibc/MIPS, existing ABI, and runtime ordering. Source-contract checks supplement runtime regressions.
- No local firmware compile, firmware artifact, or physical-router validation was performed in this work segment.

## Active development and latest fix

- Latest source fix: `ed36bc14d0229329c82194efab99a76e088c6e4e` — `net.c` `clear_if_route4()` now clears errno before `eval("ip", "route", "flush", ...)`, captures the raw wait result, and returns `rc_service_eval_failure_errno(command_status, errno)`.
- Caller-backed defect: LAN restart in `net_lan.c` passes `clear_if_route4()` result into `lan_restart_stop_errno()`, whose positive-status path assumes an errno-domain status. A positive `eval()` child wait status is not errno; the new normalization returns the captured syscall errno or EIO instead.
- Updated `scripts/check_ipv6_service_type_status.py` to enforce errno clearing → eval → shared normalization ordering for this route cleanup callback. The shared helper's existing C regression already covers zero, positive wait statuses, captured errno and syscall failure.
- Earlier related eval/errno fixes: PPP/RPL2TP `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c`; WAN6/SIT/native-route/DHCPv6 `b25887835197c2af4dc6ed802d78f6407b00276e`; LAN IPv6 address reload `e54a16a6a465a34462721f2a017c312b75cf2e5d`; IPv6 interface cleanup `38f6ab6ad22e323383d9ee9d07f18fffc6636151`.
- Optware/PID 1 work includes SIGCHLD mask restoration fallbacks (`d8046e6713b62c9db1f0b157f04f7308cc55fa09`, `453704673561110eaab2c8a3fc5110b8c990299f)), retry-deadline handling (`b43757f4ba640fe8d1d5f1270f99908be65c7d57)), and checker follow-ups through `78c7ed8b461a9a1523cc5368c05520acb9f0bfc7`.

## Validation boundary

- The route4 source contract is committed, but exact-SHA Actions for `ed36bc14d0229329c82194efab99a76e088c6e4e` are not yet verified to completion.
- Two Actions run IDs associated with this source head were observed failed: `52670825737` and `52670825724`. Their first causal failing steps/logs were not established in this handoff; do not assume the failures are related to the route4 change. Inspect them first and fix only confirmed regressions.
- Earlier Actions on previous heads include several successful WAN route, HTTPD, XY-C1, firewall, USB and process checks, but those results do not substitute for exact-head validation.
- No firmware build, image artifact, or hardware result is claimed.

## Exact first action for the next GPT

1. Re-fetch live `main` and inspect the exact-head Actions for the current checkpoint. Open failed run IDs `52670825737` and `52670825724`, identify their first causal failed step and log, and correct any confirmed regression with a targeted test.
2. Continue the bounded caller-backed audit in `trunk/user/rc/src/net.c` and `trunk/user/rc/src/net_lan.c`. In particular trace all callers of `flush_route_caches()` before deciding whether its raw `eval()` result crosses into an errno/status helper; do not change it without caller-backed evidence.
3. Continue source → targeted regression → one atomic commit → exact-SHA Actions. PENDING does not block independent work.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, compare the source baseline with this file, and recheck relevant exact-head Actions. Verify the active task, validation boundary, blockers and exact first action for the next GPT.

If a next-session-critical fact is missing, stale or changed, update this file and commit the correction. Record relevant Actions that move from PENDING to PASS/FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude no file change and no commit. Do not manufacture a documentation-only commit.

## Mandatory execution rules

- Recover once per handoff, then implement; do not repeat completed audits or replace source fixes with documentation.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection.
- One logical task, one atomic commit. Never create per-file half-commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
