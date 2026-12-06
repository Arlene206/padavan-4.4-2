## Current repository state

- Main-only continuous development. Current main is `465b255deea8320207ccdfd69071881ce91cd27d`; MTD read-only ioctl/open retries are exact-head host validated and XY-C1 is still building. Current AliDDNS slice adds a target-BusyBox `mv -T` source contract, not a production change.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- The first MTD source slice adds four bounded EINTR retries to read-only MEMGETINFO and MEMGETBADBLOCK probes. Exact Flash MTD host workflow #47653871105 PASS, including GNU89 ASan/UBSan tests and source contract; EEPROM MTD #47653871099 PASS.
- This follow-up adds bounded EINTR retry for /dev/mtdN open using existing process_io_open_with_retry(), adds missing errno-less ioctl EIO coverage and open-retry fault injection, and repairs workflow pull_request path coverage. Its exact-head host and XY-C1 validations are pending at commit time.
- Parent 397a process umbrella #47653871055 was IN_PROGRESS; AI handoff #47653871037 PASS; workflow size #47653871135 PASS; MiniUPnP UDP #47653871162, HTTPD #47653871033, 802.1x #47653871021, AP/router #47653871190, NVRAM #47653871076, MiniUPnP select #47653871113, NFQUEUE #47653870992 were queued or running at last inspection.
- Parent XY-C1 #47653870975 was at early setup/ccache and does not validate this follow-up's MTD open change. Require a fresh exact-source XY-C1 Build, TRX verification and artifact upload PASS before L3.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the new exact-head AliDDNS signed API transport workflow for the BusyBox 1.24 `mv -T` target compatibility contract.
2. Continue polling XY-C1 #47654110988 for production tree `465b255deea8320207ccdfd69071881ce91cd27d`; Build XY-C1 is still running, so require TRX verification and artifact upload PASS before MTD L3.
3. NVRAM audit #47654110915 and process lifecycle #47654110987 are PASS; continue independent source-backed work while any remaining Actions run. Keep the frozen backup read-only.

## Verification boundary

- Exact main SHA `465b255deea8320207ccdfd69071881ce91cd27d`: Flash MTD #47654110960 PASS; EEPROM MTD #47654110949 PASS; NVRAM transaction audit #47654110915 PASS; process lifecycle #47654110987 PASS; process inventory #47654111000 PASS; HTTPD #47654110910 PASS; 802.1x #47654111109 PASS; AP/router #47654111007 PASS; MiniUPnP UDP #47654111048, select #47654110963 and NFQUEUE #47654111100 PASS; AI handoff #47654111002 PASS. XY-C1 #47654110988 remains IN_PROGRESS at Build XY-C1; TRX/artifact pending.
- Local read-only ioctl regression was compiled/run with GNU89, -Wall -Wextra -Werror, ASan and UBSan before the first commit. The additional errno-less and open-path tests in this follow-up await exact-head Actions.
- Parent XY-C1 #47653870975 was still running before this follow-up; do not use it as evidence for the current open-path change. Firmware L3 requires the new exact-head Build/TRX/artifact gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and confirm backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Check the new AliDDNS exact-head workflow for the BusyBox 1.24 `mv -T` flag/rename semantics contract. Poll XY-C1 #47654110988 for exact MTD tree `465b255deea8320207ccdfd69071881ce91cd27d`; Build was running, require TRX and artifact PASS before L3. NVRAM and process PASS are recorded; physical-router L4 NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.