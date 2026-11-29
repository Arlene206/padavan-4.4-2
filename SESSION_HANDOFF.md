# Cross-session execution mandate

Continue the same repository development across GPT conversations. Recover once, then execute; do not repeat completed audits or wait on pending independent CI. Complete one safe source slice, test it, create all changed blobs and one complete Git tree, create one commit, then update `main` with non-forced compare-and-swap against the exact parent SHA. Never modify the frozen backup or fabricate results. Before context exhaustion, inspect live exact-SHA Actions and leave the next precise task here.

# Session Handoff

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Source commit under validation: `bd3b88adb872d5e46802ac3f303fe41aa90c31fe`; this documentation correction is its direct child. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Startup protocol and historical handoff were recovered once; do not repeat the recovery/audit.
- Implemented this session: bounded EINTR on USB printer exec-pipe read/write; common shared RC retry helper used by Samba/Optware/XUPnP/persisted-time callers; watchdog process-cmdline and firewall rp_filter procfs reads; LAN authentication private credential writer; RWFS Optware waitpid/process-group reap/result-pipe read and three child result writes.
- Exact source SHA `bd3b88a`: Storage #46215951907 PASS (including RWFS `common_ex.c` caller graph and bounded retry regression); Samba #46215951954 PASS; EAPOL #46215951915 PASS; Process lifecycle #46215951846 PASS; Process inventory #46215951896 PASS; Watchdog #46215951972 PASS; Firewall #46215951862 PASS; USB modem #46215951869 PASS; WAN DHCP #46215951946 PASS; DNSMasq #46215951839 PASS; Crond #46215951930 PASS; HTTPD #46215951859 PASS; WAN route #46215951838 PASS; Router NVRAM update #46215951858 PASS.
- Parent AI handoff #46215951881 failed only because `REFACTOR_ROADMAP.md` was 131,638 bytes, 566 bytes over the 131,072-byte cap. This correction removes six duplicated/superseded EINTR entries in the Priority queue and keeps a single current follow-through item. Earlier handoff compaction brought `SESSION_HANDOFF.md` to 4,083 characters.
- NVRAM audit #46215951919 and XY-C1 Firmware Validation #46215951921 were still in progress on `bd3b88a` at last poll. Same-SHA Build/TRX/artifact result is not yet confirmed.

## Active task

1. Complete the exact-source verification boundary for `bd3b88a`: poll NVRAM #46215951919 and XY-C1 #46215951921 through Build, TRX verification and artifact upload.
2. Verify the AI handoff documentation job for this documentation-correction commit; both root handoff and roadmap must remain within hard byte limits.
3. After exact gates are closed, continue the RC userland stability/security scan for another independent concrete defect, with a regression and atomic commit.

## Verification boundary

- Shared `rc_io_retry_policy.c` passed local host GNU89/Werror/ASan/UBSan execution: `RC bounded EINTR retry policy: PASS`.
- Production integration is validated by exact-SHA Storage #46215951907, Samba #46215951954 and EAPOL #46215951915 PASS. No complete XY-C1 Build/TRX/artifact or NVRAM audit result has yet been established for `bd3b88a`.
- Do not claim firmware L3 until Build, TRX verification and artifact upload all pass on the same source SHA. No physical-router or hotplug L4 validation is claimed.

## Exact first action for the next GPT

1. Fetch the live main SHA and exact-head AI handoff run created by this documentation correction. Require PASS; if it fails, read the first causal log and fix the true size/integrity problem without weakening the checker.
2. Poll `bd3b88adb872d5e46802ac3f303fe41aa90c31fe` NVRAM #46215951919 and XY-C1 #46215951921. Require XY Build, TRX and artifact upload PASS on that same source SHA.
3. Continue a fresh source scan for remaining unbounded blocking/retry loops or other stability/security issues. Do not modify the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Mandatory cross-session checkpoint

Before context exhaustion, finish a safe source slice, commit atomically, inspect exact-SHA Actions and leave the exact first task and verification boundary here.

## Cross-session execution mandate

One atomic main commit per logical task. Publish all blobs, one complete Git tree and one commit, then update main non-forced against its exact expected parent SHA. Before context exhaustion, record exact SHA, test results, CI status, firmware boundary and next action.
