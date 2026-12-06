## Current repository state

- Main-only continuous development. Latest IGMPproxy fix stops startup/rescan when interface-detail ioctls fail instead of only logging and then consuming uninitialized/invalid ifreq output; committed in THIS COMMIT. Fetch live main to resolve the resulting full SHA before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent `e664626c862ae104938527298cab682e15158792`: LPRng CheckPC #47660294481 PASS; NVRAM transaction boundary #47660294451 PASS. CheckPC test extension #b7b28de504d3cefa55b11c87e6b50dc05b4c0bc2 added permission-denied, path-restoration and EEXIST-to-file race assertions; exact-head Actions pending at last poll.
- XY-C1 #47660294475 belongs to production-source SHA `e664626c862ae104938527298cab682e15158792`; it remained IN_PROGRESS at Build at last poll, with TRX verification and artifact upload pending. The CheckPC test-only commit does not validate a different firmware source tree.
- IGMPproxy finding: inventory-size checks did not protect subsequent SIOCGIFNETMASK/SIOCGIFFLAGS/SIOCGIFDSTADDR output. All six startup/rescan interface-detail calls now capture errno, stop and return on failure before reading output; GNU89 policy tests and a patch-level source contract cover the behavior.
- Physical router multicast, WAN interfaces and USB printer L4 remain NOT VERIFIED.

## Active task

1. Poll exact-head `igmpproxy-select-fd-stability.yml` for THIS COMMIT; require patch 103 to apply on top of 100–102, patched production sources to compile, GNU89 ASan/UBSan policy regression to pass, and all six ioctl error/output-order source contracts to pass.
2. Poll XY-C1 #47660294475 only for its production-source SHA `e664626c862ae104938527298cab682e15158792` through Build, TRX verification and artifact upload. Do not infer that patch 103 was compiled on that SHA or claim L3.
3. Continue independent source-backed work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent `e664626c862ae104938527298cab682e15158792`: LPRng CheckPC #47660294481 PASS; NVRAM transaction boundary #47660294451 PASS.
- CheckPC expanded race test commit `b7b28de504d3cefa55b11c87e6b50dc05b4c0bc2` is pending exact-head LPRng Actions at last poll; it is a host-test/doc update.
- XY-C1 #47660294475 remained IN_PROGRESS in Build for source SHA e664; TRX verification/artifact upload pending.
- New IGMPproxy ioctl policy and patch 103 are not yet validated by exact-head Actions. No L3 claim.
- Physical-router multicast/interface behavior and USB-printer hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup and resolve THIS COMMIT to its full SHA. Poll the IGMPproxy select/fd-stability workflow; diagnose patch-application, production compile, sanitizer or source-contract failure from exact job logs. Poll XY-C1 #47660294475 only for its own production-source SHA e664626c862ae104938527298cab682e15158792, requiring Build, TRX verification and artifact upload before claiming L3. Do not attribute parent run status to this patch 103 commit.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
