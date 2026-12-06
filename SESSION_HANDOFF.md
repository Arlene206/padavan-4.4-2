## Current repository state

- Main-only continuous development. Current MTD work is parented to main SHA 397a7b5a35c08a47ec029d9e342e222428892063; fetch live main and exact-head Actions before any next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- The first MTD source slice adds four bounded EINTR retries to read-only MEMGETINFO and MEMGETBADBLOCK probes. Exact Flash MTD host workflow #47653871105 PASS, including GNU89 ASan/UBSan tests and source contract; EEPROM MTD #47653871099 PASS.
- This follow-up adds bounded EINTR retry for /dev/mtdN open using existing process_io_open_with_retry(), adds missing errno-less ioctl EIO coverage and open-retry fault injection, and repairs workflow pull_request path coverage. Its exact-head host and XY-C1 validations are pending at commit time.
- Parent 397a process umbrella #47653871055 was IN_PROGRESS; AI handoff #47653871037 PASS; workflow size #47653871135 PASS; MiniUPnP UDP #47653871162, HTTPD #47653871033, 802.1x #47653871021, AP/router #47653871190, NVRAM #47653871076, MiniUPnP select #47653871113, NFQUEUE #47653870992 were queued or running at last inspection.
- Parent XY-C1 #47653870975 was at early setup/ccache and does not validate this follow-up's MTD open change. Require a fresh exact-source XY-C1 Build, TRX verification and artifact upload PASS before L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head Flash MTD workflow host tests and source contract, including process open EINTR budget and pull_request workflow trigger coverage.
2. Verify exact-head XY-C1 Build, TRX verification and artifact upload for the MTD source.
3. Inspect any failing Actions logs and repair actual failures; continue other independent source-backed tasks while runs are pending. Keep frozen backup read-only.

## Verification boundary

- Exact parent SHA 397a7b5a35c08a47ec029d9e342e222428892063: Flash MTD host/source contract #47653871105 PASS; EEPROM MTD #47653871099 PASS. Those results cover the read-only ioctl wrapper, but not the additional mtd_dev_open() retry from this follow-up.
- Local read-only ioctl regression was compiled/run with GNU89, -Wall -Wextra -Werror, ASan and UBSan before the first commit. The additional errno-less and open-path tests in this follow-up await exact-head Actions.
- Parent XY-C1 #47653870975 was still running before this follow-up; do not use it as evidence for the current open-path change. Firmware L3 requires the new exact-head Build/TRX/artifact gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and verify the frozen backup ref. Poll the exact-head Flash MTD ioctl errno cleanup regression for all GNU89/ASan/UBSan tests and the source contract, and poll exact-head XY-C1 through Build, TRX verification and artifact upload. Inspect failures from exact-head job logs. Do not treat the parent 397a host pass or parent XY-C1 run as proof for the additional mtd_dev_open() change. Continue independent work while other checks remain pending.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.