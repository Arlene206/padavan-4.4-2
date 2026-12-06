## Current repository state

- Main parent for the current atomic DHCPv6 CLI validation task: `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is unchanged and read-only.
- AliyunDrive final no-image PID-generation fix is in `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`. Exact lifecycle #47669807559, process inventory #47669807489, AI docs #47669807471, MiniUPnP NFQUEUE #47669807472, select #47669807452, UDP #47669807554, HTTPD #47669807499 and 802.1x #47669807528 all completed SUCCESS. The lifecycle job passed shell syntax, MIPSel CLI, full lifecycle suite, early private-lock and Python source/RC contract, including third-snapshot same-starttime reuse tests for both pidof and procfs paths.
- XY-C1 run #47669807540 was IN_PROGRESS on exact product SHA `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`; Build XY-C1 was running; DHCPv6 staged-header validation and all preceding host regressions completed SUCCESS. TRX verification and artifact upload were PENDING. Do not claim firmware L3 until the same SHA's Build, TRX and artifact upload all pass.
- AliDDNS exact-host checks on `3c93b86a4bdd5004347ef8d30c79496f586d7011` passed. AliDDNS product SHA `ae68adcf725df08ef18308fc9a492b960291e317` passed XY-C1 #47667866384 Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.
- New source-backed issue found in BusyBox DHCPv6 CLI: documented `-D LL|LLT` silently ignored any other explicit argument and left default DUID-LLT active. A typo could therefore silently select a different stable client identifier rather than rejecting invalid configuration. The current commit extracts a strict shared parser, rejects unsupported `-D` values, and adds GNU89 sanitizer plus staged-header/source-contract coverage.
- The current feature commit SHA is the live `main` head (fetch it rather than inferring it from the parent); its Actions must be checked on that exact SHA.

## Active task

1. Fetch live main and inspect the exact-head DHCPv6 DUID CLI regression, DUID staging checker and XY-C1 run. Require the GNU89 sanitizer test and source contract to pass.
2. Refresh the older XY-C1 run #47669807540; it validates product SHA `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` only, not the new CLI change.
3. If those pass, continue another independent source-backed reliability issue. Keep the frozen backup immutable.

## Verification boundary

- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: AliyunDrive lifecycle #47669807559 SUCCESS; Process lifecycle inventory #47669807489 SUCCESS; AI docs #47669807471 SUCCESS; MiniUPnP NFQUEUE #47669807472 SUCCESS; select #47669807452 SUCCESS; UDP #47669807554 SUCCESS; HTTPD #47669807499 SUCCESS; 802.1x #47669807528 SUCCESS.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` XY-C1 #47669807540 remained IN_PROGRESS at last poll; Build XY-C1 running, TRX and upload pending. Its DHCPv6 staged-header contract was PASS but did not cover the new DUID type parser.
- AliDDNS XY-C1 #47667866384 SUCCESS on `ae68adcf725df08ef18308fc9a492b960291e317`; physical L4 NOT VERIFIED.
- Current strict DUID CLI commit's workflow results must be checked on its exact SHA.

## Exact first action for the next GPT

Fetch main, then inspect the new DHCPv6 DUID type sanitizer job and staged-header checker on that exact commit. Check matching XY-C1 Build/TRX/artifact status, then select a separate source-backed defect without revisiting the already-passing AliyunDrive fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
