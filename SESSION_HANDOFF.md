## Current repository state

- Main-only continuous development. The networkmap UDP request retry change is in parent `b3a0f26e3d63a86db5340461f28a263f82f8a525`; its runtime regression passed. This follow-up updates the stale checker output string only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `3434742e9e779cb342ba2bb9c3be9b11b6f7c21b`: networkmap #47658929721 PASS, AI handoff #47658929795 PASS, HTTPD #47658929836 PASS, 802.1x #47658929838 PASS, MiniUPnP select #47658929793 PASS, UDP #47658929762 PASS, NFQUEUE #47658929767 PASS.
- Parent `b3a0f26e3d63a86db5340461f28a263f82f8a525`: networkmap #47659373423 FAILED only in source checker on the old socket-policy PASS output label. All 13 runtime regressions, including new UDP send EINTR/atomicity regression, passed; networkmap signal-deferral/lifecycle contract printed PASS before the stale output-label assertion. AI handoff #47659373393 PASS; MiniUPnP NFQUEUE #47659373372 PASS. NVRAM, HTTPD, 802.1x, MiniUPnP select/UDP and process inventory were still pending at last poll.
- XY-C1 firmware validation #47659373398 is attached to the same production-source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525`. It was still in early checkout/setup at last poll. Physical router/USB-printer L4 NOT VERIFIED.

## Active task

1. Poll the exact-head networkmap source-contract workflow for THIS checker-fix commit; require all GNU89 ASan/UBSan regressions and all checker assertions to PASS.
2. Poll XY-C1 #47659373398 on production source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525` through Build, TRX output verification and artifact upload.
3. Continue independent source-backed work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `b3a0f26e3d63a86db5340461f28a263f82f8a525`: networkmap run #47659373423 failed only because checker line 928 still expected `networkmap discovery socket timeouts, bounded TCP connect and complete HTTP writes: PASS`. The test itself printed the updated exact-UDP-request PASS label and exited successfully. The stale expectation is updated in THIS commit.
- Parent AI handoff #47659373393 PASS and MiniUPnP NFQUEUE #47659373372 PASS. Other exact-head workflows were pending at last poll.
- XY-C1 #47659373398 was in early workflow setup; build/TRX/artifact states not verified.
- Physical router and USB-printer L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup and resolve THIS checker-fix commit to its actual SHA. Poll its exact-head networkmap workflow, ensuring the stale output-label assertion is gone and all tests/checks pass. Poll XY-C1 #47659373398 for source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525` through Build, TRX verification and artifact upload. Diagnose failures from exact job logs before continuing.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.