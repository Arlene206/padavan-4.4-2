# Cross-session execution mandate

## Current repository state

- Current `main` base before this workflow-only correction: `40f462963012c5adcab1de60bf2491b1a81b21ff`.
- Product change `40f462963012c5adcab1de60bf2491b1a81b21ff` normalizes AP selector values at protected-listener service boot/runtime integration boundaries.
- Exact-head AI handoff documentation run `#53176435371` PASS. AP/router mode checked-consumer `#53176435954` PASS. Workflow-size guard, HTTPD, 802.1X, WAN route and completed peer checks also PASS.
- Firewall Startup Stability run `#53176436044` FAIL at its embedded source-contract check: the newly added boot-setter extractor used a double-escaped newline, so Python searched for literal backslash-n instead of the actual C declaration line break. The GNU89 firewall policy compile/regression step #9 had already PASSed.
- XY-C1 `#53176435877`, Wireless DBDC `#53176435925`, and process inventory/lifecycle regression `#53176435977` were IN_PROGRESS at last poll; recheck exact-head results.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Correct the Firewall Startup source-contract newline escaping

- Production policy/test/service code is unchanged from `40f462963012c5adcab1de60bf2491b1a81b21ff`.
- The exact-head Firewall Startup job passed all steps through GNU89 policy regression and then failed with `IndexError: list index out of range` at the added boot-setter source extraction. The Python literal had two backslashes before `n`, causing it to search for a literal `\n` rather than a newline.
- Correct the extractor and closing-brace split literals to use a single Python `\n` escape. Keep the selector-normalization and AP-promotion assertions intact.

## Verification boundary

- Base `40f462963012c5adcab1de60bf2491b1a81b21ff`: AI handoff docs PASS, AP/router checked-consumer PASS, and the GNU89 firewall policy regression (step 9) PASS. Firewall Startup fails only at source-contract step 14 due to the embedded Python escape; full log confirms the error at the new boot-policy extractor.
- This correction changes workflow expectations only, no product code. Host tests are not run locally because no checkout is available.
- Exact-head push workflows for the resulting SHA must be inspected. L3 XY-C1 and L4 physical-router validation are separate; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Check exact-head Firewall Startup Stability, AI handoff, XY-C1, Wireless DBDC and process lifecycle Actions for the resulting SHA. Any failure must be traced to its first failing step and full log.
2. If the Firewall Startup source-contract check passes, continue the next unfinished P1 lifecycle or network-state item in `REFACTOR_ROADMAP.md`.
3. Keep `backup/pre-plugin-overhaul-2026-11-14` unchanged and do not claim local build or hardware validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
