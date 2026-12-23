# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on main only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Parent before this checker correction: 0d6b4f934972bb34aeb1c3eaa5d545380c73dc12.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve permanently; never use as a workspace.
- Other historical work/* refs may exist; active execution is main-only.

## Active task

MiniUPnP UPnP permission rule parsing hardening.

- Caller: options.c routes allow / deny configuration directives through read_permission_line() and increments num_upnpperm only when the parser accepts the line.
- Policy helper upnppermissions_parse_policy.h validates bounded decimal ports and CIDR prefixes, exact token boundaries, numeric/dotted IPv4 fields and trailing data before publishing a temporary struct upnpperm. The production wrapper in upnppermissions.c uses this helper.
- Regression: tests/upnppermissions_parse_test.c runs with GNU89, -Werror, ASan and UBSan. scripts/check_upnppermissions_parser.py verifies the production wrapper/caller contract and workflow path filters.
- Exact-head run #51446018024 on 0d6b4f934972bb34aeb1c3eaa5d545380c73dc12: config compile/runtime/source checks and permission parser compile/runtime passed. The final permission source/caller checker failed because the prior commit's double-escaped comment-removal regex did not remove the "atoi(" string in the policy helper comment. This commit removes that explanatory token and eliminates the regex rather than adding a fragile comment parser. Fresh exact-head CI is required.

## Completed related slices

- MiniUPnP config stream: 661b8930a58af0d74b275ef485b1fb66387f4102 rejects embedded NUL and overlong physical lines with byte-wise reading and stream draining. The stale newline-stripped test expectation was corrected in 0b8669d156a309e3fcadbf77a2dae002fbc8b166.
- MiniUPnP config allocation/read failures: accumulated options, permission rules and DSCP state are discarded if a realloc(), stream read or close fails.
- MiniUPnP LAN address parsing: malformed external IPv4 tokens, invalid CIDR syntax, trailing tokens and high-bit ctype values are rejected; NAT-PMP does not report an unset external address as success.
- PCP: MAP response keeps the selected external port; lifetime-zero MAP deletion is idempotent for absent mappings; PEER lifetime zero cannot delete mappings; unsupported protocol/wildcard requests fail closed; already-absent IPv6 pinholes are handled without masking backend failures.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots, disabled IPv6 cleanup runs through startup callers, and SIT endpoint routes remain installed until old-tunnel deletion succeeds.

## Verification boundary

- The permission parser compile and runtime regression passed on 0d6b4f934972bb34aeb1c3eaa5d545380c73dc12's ancestor run #51446018024, but the checker failed; no exact-head complete PASS exists yet.
- On source SHA 79768899f8642659d850a67385af1a2a91360673, HTTPD, UDP datagram, select descriptor, network/lease input, NFQUEUE SSDP, SSDP M-SEARCH, process lifecycle, 802.1x and AI handoff checks completed successfully. XY-C1 firmware #51445337806 had the cross-build job running; NVRAM transaction #51445337907 completed all listed checks on 0445e64ad327952e1ba5975c4532ba7fdbef0dc3. These are ancestor-source results, not validation of this commit.
- No physical-router test is asserted. XY-C1 firmware/build status must be verified on exact source SHA, including Build/TRX/artifact steps.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head MiniUPnP options parser workflow. Confirm config compile/run, permission parser compile/run, and the permission source/caller checker separately; inspect logs and repair any failure.
2. Re-fetch XY-C1 firmware and other still-relevant validations for the current source SHA; report only matching job conclusions.
3. Continue with a distinct caller-backed service/network lifecycle defect while unrelated Actions are PENDING. Do not repeat completed config-line or permission-parser reviews without new evidence.
4. Keep each source slice and its regression/checker/workflow integration in one complete Git tree and one atomic main commit. Update main with force:false and expected_sha equal to the fetched parent. Never force-push.
5. Before context exhaustion, finish a safe implementation slice, record exact source SHA and Actions state, and update SESSION_HANDOFF.md and dev_log.md when the checkpoint materially changes. No no-op document commit.
