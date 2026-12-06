## Current repository state

- Main parent for this checker correction: `020a0feeeb8d095000d904b40b02cb6513f9cbd0`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS interface-probe tri-state implementation is in `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV is conclusive absence; other probe failures preserve errno or normalize to EIO. The C policy regression covers present/down, ENODEV, EACCES, EIO, missing errno and invalid arguments.
- Exact b91 WAN interface teardown workflow #47672562242 PASS, including the tri-state policy regression and production cleanup ordering.
- Exact fc checker/docs commit restored the append-only root dev log (84 prior dated records plus its correction entry); AI handoff #47672790953 PASS. Its USB identity #47672791106, firewall #47672791037, process lifecycle #47672790944 and XY-C1 #47672791012 were blocked at the same source-contract assertion. The first string-normalization correction still mismatched spaces.
- Follow-up `020a0feeeb8d095000d904b40b02cb6513f9cbd0` attempted a raw-source regex but doubled backslashes in a Python raw string, so it still did not represent whitespace correctly. This atomic follow-up replaces that regex with all-whitespace removal on both NDIS function bodies.
- At last observation on exact 020a, firewall startup #47673090024 was IN_PROGRESS; process lifecycle #47673089850, AI handoff #47673089985, XY-C1 #47673089879 and USB identity #47673089958 were QUEUED. Their outcomes are unknown and must be refreshed.
- Older XY-C1 firmware L3 evidence remains limited to exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` run #47669807540 and exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53` run #47670948018. Physical router L4 is NOT VERIFIED.

## Active task

1. Inspect this checker correction's exact-head USB identity, firewall, process-lifecycle and AI-doc runs. Require the NDIS raw source matcher to pass for launch and stop, along with the GNU89 ASan/UBSan tri-state policy regression.
2. Refresh XY-C1 and distinguish host checks from actual Build/TRX/artifact execution. Do not claim L3 for this SHA unless all target steps pass.
3. Once this shared validation contract is stable, continue another independent source-backed reliability fix; keep the backup immutable.

## Verification boundary

- Exact `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: WAN interface teardown #47672562242 PASS; USB identity #47672562286, firewall #47672562352, process lifecycle #47672562367 and XY-C1 #47672562249 were stopped by the original source-checker mismatch; XY-C1 Build/TRX/artifact skipped.
- Exact `fc38032d41e59a608c95ef5a34ff8beb4f48be9f`: AI docs #47672790953 PASS; WAN route #47672791013 PASS; USB identity #47672791106, firewall #47672791037 and process lifecycle #47672790944 failed at the same checker assertion; XY-C1 #47672791012 failed at host step 28 and target Build/TRX/artifact were skipped.
- Exact `020a0feeeb8d095000d904b40b02cb6513f9cbd0`: firewall #47673090024 IN_PROGRESS; process #47673089850, AI docs #47673089985, XY-C1 #47673089879 and USB identity #47673089958 QUEUED at the last inspection. No outcome claimed.
- The current follow-up replaces the broken regex with normalized raw-source matching; all exact-head results remain pending until fetched.
- Exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: XY-C1 #47670948018 Build/TRX/artifact all PASS; firmware L3 for 25b only.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: XY-C1 #47669807540 Build/TRX/artifact all PASS; firmware L3 for 23dc only.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect exact-SHA USB modem identity, firewall startup, process lifecycle and AI handoff Actions for this whitespace-normalization correction. Confirm the call matcher passes both production function bodies and the tri-state C sanitizer test remains green. Then refresh XY-C1 and continue implementation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
