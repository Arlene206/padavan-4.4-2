## Current repository state

- Live main source slice `b912884a8e3af89de40248523147c1b45363f424` added tri-state PPP/L2TP WAN status handling and a neutral UNKNOWN display. WDS1–WDS3 selector remains L3 VERIFIED on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, XY-C1 #47632605309, artifact #15980399215 (12,953,769 bytes; SHA-256 `be6d4dccbff6e1b931722034f85d6a211df9f9d89eedbbe20cfb1a61a9a03d1e`).
- The seven-VIF Wireless aggregate checker correction is PASS on exact main in Wireless #47634299283. The MLME display/LED production fix is L3 VERIFIED on SHA `7a56680cef167907a6422c32f5e811c8c7427e41` by XY-C1 #47633450798 (Build, TRX verification and artifact upload all PASS).
- The PPP status source and UI change is in `b912884a8e3af89de40248523147c1b45363f424`; its GNU89 regression compiled and ran PASS in HTTPD #47636229161, but the following static contract failed at the policy UNKNOWN assertion. This correction explicitly handles `PROCESS_PRESENCE_UNKNOWN` and removes incorrectly escaped path-filter delimiters. Current commit: THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and read-only. Development remains main-only; no branch/PR/force-push.

## Active task

1. PPP/L2TP WAN status now uses `pids_presence()` rather than the legacy fail-closed `pids()` adapter; RUNNING→state 6, ABSENT→state 7, UNKNOWN/invalid→state 10. The device-map renders state 10 as neutral “Unknown”.
2. Exact HTTPD run #47636229161 on source SHA `b912884a8e3af89de40248523147c1b45363f424` compiled and ran the new GNU89 C regression successfully, then failed the Python source contract because it required an explicit `PROCESS_PRESENCE_UNKNOWN` branch and the workflow section parser used double-escaped newlines. This follow-up makes both checks explicit and robust.
3. Validate THIS COMMIT on exact-head Actions. Maintain Linux 4.4, MIPS, uClibc and GNU89 compatibility; do not infer firmware L3 from a host-only workflow.

## Verification boundary

- WDS selector: exact XY-C1 #47632605309 on `e1c9598829175dd731116ad6b4f8bf076d00b4fc` completed Build, TRX verification and artifact upload PASS.
- MLME display/LED: exact XY-C1 #47633450798 on `7a56680cef167907a6422c32f5e811c8c7427e41` completed Build, TRX verification and artifact upload PASS.
- Seven-VIF aggregate regression and corrected contract: exact main Wireless #47634299283 PASS.
- PPP status initial host C test on `b912884a8e3af89de40248523147c1b45363f424`: GNU89 compile/runtime PASS. HTTPD #47636229161 FAILED only in the newly added Python source contract at the missing explicit UNKNOWN enum check; correction is THIS COMMIT. AI handoff #47636229239 and workflow-size #47636229197 PASS on `b912884a8e3af89de40248523147c1b45363f424`. XY-C1 #47636229227 is/was validating that production source; inspect latest step state but do not treat the failed HTTPD run as PASS.
- Hardware/router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact push-triggered Actions for THIS COMMIT. Inspect the focused PPP WAN step, the full HTTPD job, AI handoff, workflow-size guard and XY-C1. Diagnose and repair any new failure; claim PPP WAN L3 only if Build XY-C1, TRX verification and artifact upload pass for the same source SHA. Then inspect one remaining caller-backed WAN/HTTPD status projection without reopening the completed Wireless work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

One continuous engineering effort across conversations. Recover once, then implement. Use complete Git blobs/tree and one atomic main commit per task, followed by non-forced expected-SHA update. Do not alter backup, ask what to do next, or rewrite history.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
