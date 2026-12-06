## Current repository state

- Parent main SHA: `6e0e8f9877d953c2641a437f9cfb6936d5294d75`. Wireless manual radio/guest NVRAM readback and runtime reconciliation code is already implemented and has passed the GNU89 policy/runtime regression.
- Exact parent Wireless #47665296351 on `6e0e8f9877d953c2641a437f9cfb6936d5294d75`: the source checker failed at Python line 323 with `ValueError: substring not found`, because its full guest readback call was formatted as one line while production intentionally wraps the call and argument over separate lines. THIS COMMIT now finds the function call and `&persisted_guest_on` separately and validates their ordering before the runtime gate. It does not change production behavior.
- Guest runtime dispatch ordering was repaired by the previous parent: explicit 2.4/5 GHz assignment into `operation_status`, then preserve `write_failure_errno`, then ordinary operation return.
- Exact parent AI docs check #47665296351 companion workflow (see push-run listing) and the handoff cross-session contract must pass on this updated handoff.
- Product-source XY-C1 #47663976954 on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` completed Build PASS, TRX PASS and artifact upload PASS; artifact #15994725034 (`XY-C1-firmware-d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, 12,956,260 bytes). Later commits only changed CI/docs, not firmware sources.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to exact live main and inspect the Wireless guest readback contract. Require GNU89 policy tests and all embedded source contracts to PASS.
2. Check the AI handoff documentation validation on this head; keep the cross-session mandate wording intact.
3. Continue the next caller-backed production reliability defect after the wireless checker is green. Preserve the frozen backup.

## Verification boundary

- Wireless policy/runtime C tests passed on parents `d93532d43a41e409b1987b59cfc32978d338ef21`, `18712a512adf600446c72e4754dca32a07ab3630` and `6e0e8f9877d953c2641a437f9cfb6936d5294d75`; full source-checker failures were false-positive stale contracts: old return variable, old ternary dispatch and single-line readback formatting. THIS COMMIT repairs the last contract only.
- AI handoff docs run passed on parent `18712a512adf600446c72e4754dca32a07ab3630`; exact-head current run pending.
- Product-source XY-C1 #47663976954 on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`: Build, TRX and artifact upload PASS. Artifact #15994725034 is present. Descendants after this product SHA changed no firmware source.
- Prior CheckPC LPRng #47660874787 PASS; IGMPproxy #47661584039 PASS; MTD storage #47663201248 PASS on their corresponding exact product source trees.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to full SHA and inspect exact-head Wireless and AI docs runs. Diagnose any remaining Python source-contract traceback by mapping the reported heredoc line to the corresponding workflow line and checking the actual C implementation, not by weakening the production behavior contract. Continue a new caller-backed reliability fix when these checks are green.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
