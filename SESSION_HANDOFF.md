# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on main only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Parent main immediately before this correction: 78d13d6839db899b266f13f329337db40eb45cf7.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve permanently; never use as a workspace.
- Other historical work/* refs may exist; this repository's active execution contract is main-only.

## Active task

MiniUPnP UPnP permission rule parsing hardening.

- Caller: options.c routes allow / deny configuration directives through read_permission_line() and increments num_upnpperm only when that parser accepts the line.
- Production behavior: upnppermissions_parse_policy.h validates bounded decimal ports and CIDR prefixes, exact token boundaries, dotted/numeric IPv4 fields and trailing data before publishing a temporary struct upnpperm. The production wrapper in upnppermissions.c calls this helper.
- Regression: tests/upnppermissions_parse_test.c runs under GNU89, -Werror, ASan and UBSan. scripts/check_upnppermissions_parser.py verifies the production wrapper/caller contract and workflow path filters.
- Exact-head run #51444965211 on source commit 78d13d6839db899b266f13f329337db40eb45cf7: config whitespace compile/run and its source checker passed; permission parser compile failed only on enum-vs-int sign comparison in the test harness. Permission runtime and source-checker steps were skipped. The correction in this commit changes the comparison to an explicit int cast and strengthens unchanged-output checks; it is awaiting fresh Actions.
- The previous commit a9ba1a7412ccf7ef8077fc222d49ed03c4833ff2 introduced a parallel direct-source parser test runner. This correction consolidates the permission tests into one harness/checker/workflow path and removes the now-obsolete duplicate scripts.

## Completed related slices

- MiniUPnP config stream: 661b8930a58af0d74b275ef485b1fb66387f4102 rejects embedded NUL and overlong physical lines with byte-wise reading and stream draining.
- MiniUPnP config allocation/read failures: accumulated options, permission rules and DSCP state are discarded if a realloc(), stream read or close fails.
- MiniUPnP LAN address parsing: malformed external IPv4 tokens, invalid CIDR syntax, trailing tokens and high-bit ctype values are rejected; NAT-PMP does not report an unset external address as success.
- PCP: MAP response keeps the selected external port; lifetime-zero MAP deletion is idempotent for absent mappings; PEER lifetime zero cannot delete mappings; unsupported protocol/wildcard requests fail closed; already-absent IPv6 pinholes are handled without masking backend failures.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots, disabled IPv6 cleanup runs through startup callers, and SIT endpoint routes remain installed until old-tunnel deletion succeeds.

## Verification boundary

- Correction parent: 78d13d6839db899b266f13f329337db40eb45cf7. The new ASan/UBSan permission parser run has not yet executed successfully on this SHA.
- Config-line regression run #51443974789 on docs/source ancestor 408cab16ec74894f956ce952adda6aa7908ce0bc passed its config compile, runtime and source-trigger steps.
- No physical-router test is asserted. Any firmware status must be tied to the exact source SHA and its Build/TRX/artifact steps, not inherited from ancestor runs.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head MiniUPnP options parser workflow. Confirm config compile/run, permission compile/run, and the permission source/caller checker separately; inspect logs and repair any failure.
2. Re-fetch XY-C1 firmware, NVRAM transaction, HTTPD and process-inventory Actions for the correction commit's exact SHA. Report job conclusions only from those runs; do not inherit ancestor results.
3. Continue with a distinct caller-backed service/network lifecycle defect while unrelated Actions are PENDING. Do not repeat already completed MiniUPnP config-line or permission-parser reviews without new evidence.
4. Keep each source slice and its regression/checker/workflow integration in one complete Git tree and one atomic main commit. Update main with force:false and expected_sha equal to the fetched parent. Never force-push.
5. Before context exhaustion, finish a safe implementation slice, record exact source SHA and Actions state, and update SESSION_HANDOFF.md and dev_log.md when the checkpoint materially changes. No no-op document commit.
