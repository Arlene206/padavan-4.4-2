# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `2fa69be3cb2de51892eae555ee5faf73bb997db8` (`ci: build dogcom package in firmware validation`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Dogcom CLI argument patch is applied to pinned upstream v1.6.2-pdv in `trunk/user/dogcom/dogcom-cli-argument-safety.patch`. Exact 457 host workflow #52171229394 PASS: package built without `main.c` uninitialized/address warnings and four CLI invalid/missing-path tests passed.
- Exact 2fa commit added `trunk/user/dogcom/**` to XY-C1 push and DBDC push/PR path filters; this triggered full MIPS validation on exact 2fa SHA. XY-C1 #52171523675 and DBDC #52171523639 are still in progress at last poll. Firmware validation must include Build, TRX/RC verification and artifact upload for each target.
- Inspection of exact 80f DBDC build logs uncovered two additional upstream warnings in `configparse.c` (`read_d_config` and `read_p_config`): `value` may be used uninitialized. Root cause is `strlen(key = strtok(...))` dereferencing NULL on blank/whitespace lines and leaving `value` uninitialized when key token is absent; a keyed line without value also reaches strcmp/strcpy/strtok with NULL. This follow-up patches both parsers to skip empty lines and reject missing values before use, and adds a C regression harness for DHCP and PPPoE config files with blank/whitespace lines, comments and value-less entries.
- Dogcom workflow now rejects uninitialized/address warnings from both `main.c` and `configparse.c`, and compiles the parser regression with `-Werror=uninitialized -Werror=maybe-uninitialized`.
- PVID/errno path audit remains clear: read errors are normalized and precedence/restart behavior tested; first service error retained; notification marker's sticky nonzero merge is intentional and tested.
- No physical router L4 validation is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Exact SHA 457 dogcom CLI regression PASS; exact SHA 2fa XY-C1 and DBDC MIPS production builds were still IN_PROGRESS at last poll.
- This follow-up parser patch and harness are not yet tested until the new exact-head dogcom workflow runs.
- No local firmware build or physical router validation is claimed; Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Verify exact-head dogcom host regression for the config parser patch: build must have no uninitialized/address warnings, and DHCP+PPPoE parser harness tests must pass blank lines, whitespace lines, comments and value-less entries under sanitizers/werror.
2. Inspect exact 2fa XY-C1 and both DBDC MIPS runs, including dogcom patch application, Build, TRX/RC checks and artifact upload. This follow-up's changed dogcom package path will trigger those builds again on its own SHA.
3. Continue from any first causal build/runtime defect found. Keep atomic main-only commits, non-forced expected-SHA ref updates and immutable backup.
