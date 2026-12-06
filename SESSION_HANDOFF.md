## Current repository state

- Main-only continuous development. Latest source fix closes the UDPXY listener socket whenever its descriptor is present, including fd 0, and preserves the socket/bind/listen errno across logging/cleanup. This change is committed in THIS COMMIT; verify live main before any follow-up write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `4101508cba62a6c01eeb81622ddb8e787fdb87ba`: networkmap #47659519599 PASS (all GNU89 ASan/UBSan policy tests and source checker); AI handoff #47659519558 PASS; HTTPD #47659519621 PASS; 802.1x #47659519565 PASS; MiniUPnP select #47659519623 PASS; UDP #47659519635 PASS; NFQUEUE #47659519644 PASS.
- Parent source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525`: NVRAM transaction audit #47659373373 PASS; Process lifecycle inventory #47659373360 PASS. XY-C1 firmware validation #47659373398 remains IN_PROGRESS at `Build XY-C1`; all host-side regressions and input detection completed successfully, but TRX output verification and artifact upload are still pending.
- UDPXY defect: `netop.c:setup_listener()` tested its owned listener fd with truthiness, leaking fd 0 and attempting `close(-1)` after socket creation failure. It now uses the existing descriptor presence policy and preserves errno around cleanup. Existing fd-zero regression test plus new source contract cover it.
- Physical router/USB-printer L4 remains NOT VERIFIED.

## Active task

1. Poll the exact-head `udpxy-select-fd-stability.yml` run for THIS COMMIT; require fd-zero GNU89 ASan/UBSan regression and source checker PASS.
2. Poll XY-C1 #47659373398 for production-source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525` through Build, TRX verification and artifact upload. Do not claim L3 until each is successful.
3. Continue independent source-backed work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `4101508cba62a6c01eeb81622ddb8e787fdb87ba`: networkmap #47659519599 PASS; AI handoff #47659519558 PASS; HTTPD #47659519621 PASS; 802.1x #47659519565 PASS; MiniUPnP select/UDP/NFQUEUE #47659519623/#47659519635/#47659519644 PASS.
- Parent source `b3a0f26e3d63a86db5340461f28a263f82f8a525`: NVRAM audit #47659373373 PASS and process inventory #47659373360 PASS.
- XY-C1 #47659373398 is still in production Build; TRX verification and artifact upload have not been verified. No firmware L3 claim.
- UDPXY fd-zero regression and source checker for THIS COMMIT are pending at publication.
- Physical router/USB-printer hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and backup branch and resolve THIS COMMIT to its full SHA. Poll the UDPXY select/fd-presence workflow for this exact commit. Inspect failures from the exact job log; the new source contract should reject both a truthiness guard and an errno-clobbering cleanup. Also poll XY-C1 #47659373398 for source SHA `b3a0f26e3d63a86db5340461f28a263f82f8a525` through Build, TRX verification and artifact upload before claiming L3.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.