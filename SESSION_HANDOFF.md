# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on main only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Parent main immediately before this source/test slice: a9ba1a7412ccf7ef8077fc222d49ed03c4833ff2.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve permanently; never use as a workspace.
- Other historical work/* refs may exist; this repository's active execution contract is main-only.

## Active task

MiniUPnP UPnP permission rule parsing hardening.

- Caller: options.c routes each allow / deny configuration directive through read_permission_line() and increments num_upnpperm only when that parser accepts the line.
- Defect: read_permission_line() previously relied on atoi() for ports and CIDR prefix lengths, did not enforce numeric overflow or complete token consumption, did not reject an empty prefix, and used ctype on potentially negative signed-char inputs. A malformed permission line could be accepted with wrapped ports or an unintended prefix mask.
- New source policy helper upnppermissions_parse_policy.h validates decimal bounds, token boundaries, ranges, addresses, CIDR / dotted masks and trailing data before publishing the temporary parse result. upnppermissions.c is the production caller/wrapper.
- Added tests/upnppermissions_parse_test.c and scripts/check_upnppermissions_parser.py; the existing MiniUPnP config workflow now builds/runs the GNU89 ASan/UBSan regression and verifies the production callsite plus push/PR filters.
- No source test or CI success is asserted yet. The tree must be committed atomically before exact-head Actions can run.

## Completed related slices

- MiniUPnP config stream: 661b8930a58af0d74b275ef485b1fb66387f4102 rejects embedded NUL and overlong physical lines with byte-wise reading and stream draining.
- MiniUPnP config allocation/read failures: accumulated options, permission rules and DSCP state are discarded if a realloc(), stream read or close fails.
- MiniUPnP LAN address parsing: malformed external IPv4 tokens, invalid CIDR syntax, trailing tokens and high-bit ctype values are rejected; NAT-PMP does not report an unset external address as success.
- PCP: MAP response keeps the selected external port; lifetime-zero MAP deletion is idempotent for absent mappings; PEER lifetime zero cannot delete mappings; unsupported protocol/wildcard requests fail closed; already-absent IPv6 pinholes are handled without masking backend failures.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots, disabled IPv6 cleanup runs through startup callers, and SIT endpoint routes remain installed until old-tunnel deletion succeeds.

## Verification boundary

- Parent source SHA: a9ba1a7412ccf7ef8077fc222d49ed03c4833ff2. The permission parser regression and source checker are new in the current pending tree; they require exact-head Actions.
- The config-line regression follow-up 0b8669d156a309e3fcadbf77a2dae002fbc8b166 corrected the stale expectation that a newline-stripped line retains a newline. Its exact config workflow #51443974789 on docs head 408cab16ec74894f956ce952adda6aa7908ce0bc passed compile, execution and source-trigger contract steps.
- No physical-router test is asserted. Any firmware status must be tied to the exact source SHA and its Build/TRX/artifact steps, not inherited from ancestor runs.

## Exact first action for the next GPT

1. Fetch live main, read this handoff once, and inspect the exact-head MiniUPnP config workflow. Confirm the permission parser compile, runtime tests and source/caller contract checker individually; inspect logs and repair any failure.
2. Re-fetch the exact-head XY-C1 firmware, NVRAM transaction, HTTPD and process-inventory runs for the new source SHA. Report each job's exact conclusion; do not inherit older-source results.
3. Continue with a distinct, caller-backed service/network lifecycle defect while unrelated Actions are PENDING. Do not repeat the already completed MiniUPnP config-line or current permission-parser review without new evidence.
4. Keep each source slice and its regression/checker/workflow integration in one complete Git tree and one atomic main commit. Update the ref with force:false and expected_sha equal to the fetched main parent. Never force-push.
5. Before context exhaustion, finish a safe implementation slice, record the exact source SHA and Actions state, and update SESSION_HANDOFF.md and dev_log.md when the checkpoint materially changes. No no-op document commit.
