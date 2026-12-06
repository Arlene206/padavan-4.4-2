## Current repository state

- Parent main SHA: `dc2d61df47371e4d4f0c7734b53afb7c94ce5b10`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Exact parent MTD storage workflow #47663201248 PASS on production source `ae1e573395472925ce58d8070106d9ba42367c2e`, including restore archive/extraction cleanup fault injection and the full save/load/backup regression. Process inventory #47663201203, AI handoff documentation #47663201214, HTTPD #47663201355, USB storage #47663201270, GPIO button #47663201337, MiniUPnP NFQUEUE #47663201190, UDP #47663201229 and select #47663201236 also PASS on that parent SHA.
- Parent XY-C1 run #47663201213 targets `ae1e573395472925ce58d8070106d9ba42367c2e`; Build XY-C1 was still in progress, with TRX verification and artifact upload pending at the last poll. It does not validate descendants.
- THIS COMMIT addresses ambiguous NVRAM setter failures in manual radio and guest-AP controls: a fresh checked readback must confirm the requested flag before runtime reconciliation proceeds; the original setter errno remains the primary returned error.

## Active task

1. Resolve THIS COMMIT to the exact main SHA. Inspect its Wireless radio workflow for the GNU89 policy regression and source contracts covering both radio and guest-AP readback paths; require Process inventory and AI handoff documentation checks to PASS.
2. Inspect XY-C1 Build, TRX verification and artifact upload for THIS exact firmware SHA. Do not claim L3 unless all three pass on that same SHA.
3. While checks are pending, continue an independent caller-backed stability/security fix; do not re-audit completed MTD work or modify the frozen backup.

## Verification boundary

- Parent MTD save/load/backup and restore-cleanup tests: exact workflow #47663201248 SUCCESS on `ae1e573395472925ce58d8070106d9ba42367c2e`.
- New wireless NVRAM write/readback policy, regression and source contracts: committed in THIS COMMIT; exact-head Actions pending. No local compile is claimed.
- Parent Process inventory #47663201203 and AI documentation #47663201214: SUCCESS on the parent SHA.
- Parent XY-C1 #47663201213: Build in progress, TRX verification and artifact upload pending at last poll; no L3 claim.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to its full SHA, then inspect its Wireless radio GNU89 regression/source-contract run, Process inventory and AI handoff runs. Check the matching XY-C1 run through Build, TRX verification and artifact upload; diagnose any exact-SHA failure and continue an independent fix while workflows are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
