## Current repository state

- Parent main SHA: `d93532d43a41e409b1987b59cfc32978d338ef21`. The wireless manual radio/guest NVRAM readback implementation and roadmap-size/first indentation repairs are already committed.
- Exact parent Wireless #47664436697 on `d93532d43a41e409b1987b59cfc32978d338ef21`: C policy/runtime regression and preceding source contracts passed; the final embedded Python contract failed at line 244 because two compact guest assertions still expected `return-saved_errno`, while `manual_change_guest_status()` uses `return-write_failure_errno`. THIS COMMIT updates only those stale guest assertion/order strings.
- Exact parent AI handoff run #47664436612 completed SUCCESS on `d93532d43a41e409b1987b59cfc32978d338ef21`.
- Exact parent XY-C1 #47664436620 returned workflow SUCCESS, but its Build XY-C1, TRX verification and artifact upload steps were SKIPPED because the commit changed CI/docs only. It is not an L3 firmware build. Product-source run #47663976954 on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` must be checked against its own SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to live main and inspect exact-head Wireless C tests and Python source contracts. All must PASS.
2. Check product-source XY-C1 #47663976954 against its own source SHA, including Build, TRX and artifact outcome. Never interpret a skipped descendant run as L3.
3. Continue a distinct caller-backed reliability fix after the wireless false-positive closes. Preserve the frozen backup.

## Verification boundary

- Wireless production policy/runtime C tests passed on parent `d93532d43a41e409b1987b59cfc32978d338ef21`; final source checker failed because its compact guest contract referenced the wrong local variable name. This follow-up corrects the test expectation only.
- AI handoff exact-head #47664436612 PASS; roadmap size guard cleared.
- XY-C1 #47664436620 on `d93532d43a41e409b1987b59cfc32978d338ef21`: workflow conclusion SUCCESS but Build, TRX and artifact upload SKIPPED. No L3 claim from this run.
- CheckPC LPRng exact #47660874787 PASS; IGMPproxy exact #47661584039 PASS; MTD exact #47663201248 PASS on their respective product-source commits.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to its exact SHA, and inspect exact Wireless run. Require every source-contract and C test step to PASS. In parallel inspect #47663976954 only against its own production-source SHA and verify Build/TRX/artifact; record the actual result. Then continue the next caller-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
