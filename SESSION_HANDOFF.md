## Current repository state

- Main-only continuous development. The latest source slice retries interrupted ASUS IBOX-info and NBNS UDP discovery requests and is committed in THIS COMMIT; resolve its actual full SHA from live main before more writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `3434742e9e779cb342ba2bb9c3be9b11b6f7c21b`: networkmap signal-stability #47658929721 PASS after the previous checker assertion was repaired; AI handoff #47658929795 PASS; HTTPD #47658929836 PASS; 802.1x #47658929838 PASS; MiniUPnP select #47658929793 PASS; MiniUPnP UDP #47658929762 PASS; MiniUPnP NFQUEUE #47658929767 PASS.
- New change: the ASUS IBOX-info and NBNS UDP request paths used single-shot `sendto()`; transient EINTR caused a local probe failure. `networkmap_socket_sendto_exact_with()` now retries up to eight interruptions, accepts only a full datagram, converts short positive sends to EIO, and preserves other errors. Both production request paths use the wrapper. AF_UNIX datagram tests cover retry, exact delivery, exhaustion, no delivery, short sends, error preservation and invalid arguments.
- XY-C1 firmware run #47658753297 is attached to the production-source commit `e0f27b83d8146787c1c912adc691f79924f788fc`. At last poll all 47 host validation/source-contract steps had passed; production Build was still IN_PROGRESS, and TRX output verification/artifact upload had not run. The intervening checker-only commit did not modify firmware production inputs. Physical router/USB printer L4 NOT VERIFIED.

## Active task

1. Poll the exact-head networkmap signal-stability run for THIS COMMIT; require the socket-timeout/UDP-send GNU89 ASan/UBSan test and complete source checker to PASS.
2. Poll XY-C1 #47658753297 for unchanged production-source SHA `e0f27b83d8146787c1c912adc691f79924f788fc` through Build, TRX verification and artifact upload; do not claim L3 until all three pass.
3. Continue independent source-backed reliability work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `3434742e9e779cb342ba2bb9c3be9b11b6f7c21b`: exact-head networkmap #47658929721 PASS; AI handoff #47658929795 PASS; HTTPD #47658929836 PASS; 802.1x #47658929838 PASS; MiniUPnP select/UDP/NFQUEUE #47658929793/#47658929762/#47658929767 PASS.
- Exact-head validation for this UDP request-send change is pending at publication.
- XY-C1 #47658753297 was still at production Build; TRX verification and upload were not verified. No L3 claim is made.
- Physical router and USB printer hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup; resolve THIS COMMIT to its complete SHA. Poll the networkmap workflow for this exact commit and diagnose any compile, sanitizer or source-contract failure from its logs. Poll XY-C1 #47658753297 for production input SHA `e0f27b83d8146787c1c912adc691f79924f788fc`; require Build, TRX output verification and artifact upload all complete successfully before reporting firmware L3. Keep physical hardware L4 marked NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.