## Current repository state

- Main parent for the current source slice: `00db2b76b3cf0047c2f345936b742b40762d891d`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- AliyunDrive final no-image PID-generation fix `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: lifecycle #47669807559, Process inventory #47669807489, AI docs #47669807471, NFQUEUE #47669807472, select #47669807452, UDP #47669807554, HTTPD #47669807499 and 802.1x #47669807528 PASS. Exact XY-C1 #47669807540 SUCCESS with Build, TRX and artifact upload PASS. Firmware L3 only for 23dc; physical L4 NOT VERIFIED.
- DUID CLI strict parser `25b081cc60dda8abb70548a2eeb7fc787fab9f53` and checker/test correction `00db2b76b3cf0047c2f345936b742b40762d891d`: exact 00db DHCPv6 durability #47671360769 PASS; udhcpc #47671360641 PASS; process inventory #47671360670, NVRAM audit #47671360741, USB hotplug #47671360691, HTTPD #47671360795 and AI docs #47671360687 PASS. XY-C1 #47671360743 was host-only success; Build/TRX/artifact steps SKIPPED.
- XY-C1 #47670948018 for exact product SHA `25b081cc60dda8abb70548a2eeb7fc787fab9f53` has now completed SUCCESS. Inspect per-step results before claiming L3.
- New source defect: `stop_wan_usbnet()` used `is_interface_exist()`, which collapses every interface-probe failure into false. EACCES/EIO thus looked like an absent NDIS interface, skipped modem control-session teardown and ifdown, then returned success. This commit replaces the boolean with a tri-state status: present, conclusively absent (ENODEV), or unknown/error. The same explicit status handling is added to launch so unknown state is surfaced rather than mislabeled as unavailable metadata.
- Regression tests cover a valid down interface, ENODEV absence, EACCES/EIO, missing errno, and invalid arguments. `check_modem_wan_start_status.py` now enforces both production call sites and test execution. This source change's commit SHA and Actions remain pending.

## Active task

1. Inspect exact-head USB modem identity stability and WAN status checker workflows for the new tri-state change.
2. Verify that teardown returns unknown-probe errno rather than falsely reporting success, and startup also distinguishes unknown from absent.
3. Confirm Build/TRX/artifact steps for XY-C1 #47670948018 before recording its firmware level.
4. Continue with another independent defect if exact-head checks pass. Keep backup immutable.

## Verification boundary

- Exact `00db2b76b3cf0047c2f345936b742b40762d891d`: DHCPv6 parser #47671360769 PASS; udhcpc #47671360641 PASS; Process inventory #47671360670 PASS; NVRAM #47671360741 PASS; USB hotplug #47671360691 PASS; HTTPD #47671360795 PASS; AI docs #47671360687 PASS. XY-C1 #47671360743 host-only success with firmware Build/TRX/artifact SKIPPED.
- Exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: XY-C1 #47670948018 completed SUCCESS; inspect Build/TRX/artifact job steps before claiming L3.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: XY-C1 #47669807540 Build/TRX/artifact PASS; firmware L3 verified for 23dc only; L4 NOT VERIFIED.
- Current tri-state USB modem changes have not yet been committed or tested by Actions.

## Exact first action for the next GPT

Fetch live main and inspect this commit's USB modem identity stability and WAN status checker runs. Require the GNU89 ASan/UBSan policy regression and source contract to PASS. Then confirm the older 25b XY-C1 job's Build/TRX/artifact status and move to another source-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
