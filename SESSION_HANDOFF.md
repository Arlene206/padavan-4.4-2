# Cross-session execution mandate

## Current repository state

- Latest verified base before this atomic correction: `866014698aa5243d91b61bdf3a8640fe9a3fb2e9`; the new commit SHA must be read from live `main`.
- MAN route teardown implementation: `4330ed0d907a6adb02db930ffd3e5202622f0d99`; supporting snapshot initialization fix: `8e966b2af96b7b3262e2626f2ba4fa1abff32890`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Align WAN route snapshot selector assertions and restore the mandatory handoff checkpoint

- MAN teardown reads gateway/address/netmask/DNS and WAN protocol/modem/DNS selectors through one seven-read `wan_man_gateway_route_snapshot_read()` transaction.
- The WAN route workflow's source contract locates the split-line C function and updated teardown call, but its three selector assertions incorrectly used `snapshot.member`; production passes `snapshot->member`.
- This slice corrects all three source assertions to pointer-member syntax. The AI handoff validator also found that this handoff lacked its mandatory end-of-session accuracy checkpoint; the exact rule and conditional no-op gate are restored.
- These are workflow-contract/documentation failures, not evidence of a new production C defect.

## Verification boundary

- Exact base main SHA: `2b789f1918f33f6121e2334ee9995600dec8de50`.
- WAN route status run `#53174570306` failed in the embedded seven-field snapshot contract: it searched for `proto_name,snapshot.proto_text`, but production uses `proto_name,snapshot->proto_text`; modem and DNS selector destinations use the same pointer-member form.
- AI handoff documentation run `#53174570292` failed because this handoff had dropped the mandatory end-of-session checkpoint. This commit restores the exact checkpoint rule and conditional no-op gate.
- Other exact-head Actions on `2b789f1918f33f6121e2334ee9995600dec8de50` were still pending at the last poll; inspect each run by exact `head_sha` after this commit. The new main SHA is authoritative.
- This follow-up changes workflow and handoff artifacts, not product C. Local host tests were NOT RUN.
- L3 target firmware build and L4 router hardware validation remain NOT VERIFIED; no local target toolchain or router is available.

## Exact first action for the next GPT

1. Verify exact-head WAN route operation status and AI handoff documentation for this pointer-member/checkpoint correction; inspect all other triggered Actions on the new SHA and diagnose any FAIL from complete logs.
2. If both checks pass, continue the next unfinished stability item in `REFACTOR_ROADMAP.md`; do not reopen MAN teardown without new source evidence.
3. Preserve `backup/pre-plugin-overhaul-2026-11-14` unchanged. Do not claim unrun target build or hardware tests.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
