# Cross-session execution mandate

## Current repository state

- Workflow indentation repair base SHA: f5cacbb906a49e6eb5969ff74efbf09aaf64b207; successor commit is THIS COMMIT. Resolve the new main SHA during next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve byte-for-byte and read-only.
- Continue only on main; no feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host CI is not target firmware or hardware validation.

## Active task

### Complete NAT/DMZ transactional snapshot validation

- Production commit 973d64f0a9d7044a39ae84ecf6af84c85bc1a825 snapshots wan_nat_x and conditional dmz_ip together under one NVRAM transaction.
- Firewall Startup run #53166976912 passed every step through the new NAT/DMZ ASan/UBSan regression and caller integration contract; it failed only at the final static checker still expecting the removed individual getter calls.
- Checker update f5cacbb906a49e6eb5969ff74efbf09aaf64b207 replaced stale assertions but its workflow run #53167201415 created zero jobs because the new Python block was not indented under the YAML run block. This commit fixes the embedded script indentation only; preserve the transactional contract.

## Verification boundary

- NAT/DMZ source regression and caller contract: PASS on exact source SHA 973d64f0a9d7044a39ae84ecf6af84c85bc1a825.
- Full Firewall Startup Stability on 973d64f0a9d7044a39ae84ecf6af84c85bc1a825: FAIL only at stale NAT/DMZ split-read source assertion; all steps through the new NAT/DMZ regression passed.
- Checker-only SHA f5cacbb906a49e6eb5969ff74efbf09aaf64b207: Actions run failed to load the workflow (0 jobs), caused by indentation in the embedded Python script; not a source/test failure.
- New indentation-corrected workflow is PENDING exact-head Actions.
- No target firmware build or hardware validation is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect Firewall Startup Stability Regression for this indentation-repair SHA. Confirm the workflow creates jobs, the NAT/DMZ final source contract passes, and all steps after it run through UPnP/firewall restart.
2. Continue P1 firewall configuration consistency review only after the full firewall workflow is green; next inspect WAN/MAN interface/IP/protocol and PPPoE-MAN selector dependencies.
3. Preserve the frozen backup and completed WAN/USB fixes. No branches, PRs, force pushes or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
