## Current repository state

- Main parent for this atomic correction: `25b081cc60dda8abb70548a2eeb7fc787fab9f53`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- AliyunDrive final no-image PID-generation fix is in `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`. Exact lifecycle #47669807559, Process inventory #47669807489, AI docs #47669807471, MiniUPnP NFQUEUE #47669807472, select #47669807452, UDP #47669807554, HTTPD #47669807499 and 802.1x #47669807528 all PASS.
- XY-C1 #47669807540 for product SHA `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` has now completed SUCCESS. Exact job steps Build XY-C1, TRX verification and artifact upload all PASS; this qualifies firmware L3 for that precise SHA only. Physical-router L4 remains NOT VERIFIED.
- DUID CLI strict parser implementation landed in parent `25b081cc60dda8abb70548a2eeb7fc787fab9f53`. Its DHCPv6 durability workflow #47670948156 FAILED because the new test uses `NULL` without including `<stddef.h>`; fixed by adding that include.
- Same parent’s udhcpc workflow #47670948101 FAILED at a stale Python source assertion expecting inline `saved_errno = errno ? errno : EIO;`. Production had already moved to tested `udhcp_socket_operation_errno(result, saved_errno)` normalization and the C regression itself passed. Updated the checker to assert the actual policy call and added a unit test for preserving nonzero errno, converting missing errno to EIO, and leaving success errno-neutral.
- Local GNU89 ASan/UBSan executions for the DUID type parser and socket errno policy passed after these corrections. Exact GitHub Actions for this correction commit are pending.
- Exact parent `25b081cc` other observed results: XY-C1 #47670948018 IN_PROGRESS with staged-header contract PASS and Build running; NVRAM #47670948032 SUCCESS; USB hotplug #47670948005 SUCCESS; DHCPv6 IA publication #47670948266 SUCCESS; WAN DHCP callback #47670947988 SUCCESS; HTTPD security #47670948068 SUCCESS; process inventory #47670948016 SUCCESS; AP/router mode #47670947984 SUCCESS; MiniUPnP UDP #47670948040 SUCCESS; NFQUEUE #47670948063 SUCCESS; select #47670948097 SUCCESS; 802.1x #47670948035 SUCCESS; BusyBox DHCPv6 script retry #47670948152 SUCCESS; workflow-size guard #47670948195 SUCCESS. udhcpc #47670948101 and DHCPv6 config #47670948156 are the failures corrected in this follow-up.
- AliDDNS XY-C1 #47667866384 passed Build/TRX/artifact for `ae68adcf725df08ef18308fc9a492b960291e317`; physical router L4 NOT VERIFIED.

## Active task

1. Check exact-head DHCPv6 durability and udhcpc source-contract workflows for this correction commit. Require both to PASS.
2. Check exact-head XY-C1 #47670948018 Build/TRX/artifact; do not infer it from the successful older 23dc image.
3. Continue independent source-backed reliability work and resolve any new exact-head CI failures. Keep the frozen backup immutable.

## Verification boundary

- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: AliyunDrive lifecycle/Process inventory and related host checks listed above PASS; XY-C1 #47669807540 SUCCESS with Build, TRX and upload PASS. Firmware L3 verified for this SHA; L4 NOT VERIFIED.
- Exact parent `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: DUID parser policy logic passed local GNU89 ASan/UBSan, but Actions #47670948156 exposed missing test include `<stddef.h>`. udhcpc policy test passed, but #47670948101 exposed stale checker expectations; both are corrected in current commit.
- Exact parent `25b081cc` XY-C1 #47670948018 remained IN_PROGRESS; DHCPv6 staged-header contract PASS, Build running, TRX and artifact pending.
- The current correction commit's exact-head test and CI results must be fetched; do not claim PASS based solely on local tests.

## Exact first action for the next GPT

Fetch live main, then inspect the correction commit's exact-head DHCPv6 config and udhcpc Actions logs. Confirm the NULL-header compile and errno source-contract regression pass; then check the correction commit's XY-C1 Build/TRX/artifact result before another unrelated code slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
