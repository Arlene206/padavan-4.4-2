## Current repository state

- Main parent for this checker correction: `fc38032d41e59a608c95ef5a34ff8beb4f48be9f`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS interface-probe tri-state implementation is in `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV is conclusive absence; other probe failures preserve errno or normalize to EIO. The policy regression covers present/down, ENODEV, EACCES, EIO, missing errno and invalid arguments.
- Exact b91 WAN interface teardown workflow #47672562242 PASS. Its tri-state policy test and production teardown ordering passed.
- Checker/doc correction `fc38032d41e59a608c95ef5a34ff8beb4f48be9f` restored the full append-only `dev_log.md` (84 dated root entries now retained) and corrected the AI docs regression; exact AI handoff workflow #47672790953 PASS. Its first checker-normalization attempt was incomplete: `compact()` collapses whitespace to one space, so the whitespace-free literal still failed.
- Strict DUID CLI validation `25b081cc60dda8abb70548a2eeb7fc787fab9f53` plus correction `00db2b76b3cf0047c2f345936b742b40762d891d`: DHCPv6 durability #47671360769 PASS, udhcpc #47671360641 PASS, Process inventory #47671360670, NVRAM #47671360741, USB hotplug #47671360691, HTTPD #47671360795 and AI docs #47671360687 PASS. XY-C1 #47670948018 Build/TRX/artifact all PASS; firmware L3 verified for exactly 25b; physical L4 NOT VERIFIED.
- On exact fc380, AI handoff #47672790953 PASS and WAN route status #47672791013 PASS. USB identity #47672791106, firewall startup #47672791037 and process lifecycle #47672790944 all failed at the shared `check_modem_wan_start_status.py` literal assertion after preceding C regressions passed. XY-C1 #47672791012 failed at host step 28 for the same assertion; Build/TRX/artifact steps 44–46 were SKIPPED. A whitespace-tolerant raw-source regex now replaces that matcher; exact-head Actions are pending.
- Older firmware L3 evidence remains limited to exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` XY-C1 #47669807540 and exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53` XY-C1 #47670948018. Do not infer L3 for b91 or later commits. Physical router L4 is NOT VERIFIED.

## Active task

1. Validate the whitespace-tolerant regex against both raw NDIS launch and stop function bodies through exact-head USB modem identity, firewall startup and process lifecycle workflows.
2. Confirm the GNU89 ASan/UBSan tri-state policy regression and source ordering checks pass, then refresh XY-C1; claim firmware L3 only if Build, TRX and artifact upload pass for the exact product SHA.
3. After these shared-checker failures are resolved, continue another independent source-backed reliability fix. Keep the frozen backup immutable.

## Verification boundary

- Exact `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: WAN interface teardown #47672562242 PASS; USB identity #47672562286, firewall startup #47672562352, process lifecycle #47672562367 and XY-C1 #47672562249 were blocked by the original shared checker contract; XY Build/TRX/artifact skipped.
- Exact `fc38032d41e59a608c95ef5a34ff8beb4f48be9f`: AI handoff #47672790953 PASS; WAN route #47672791013 PASS; USB identity #47672791106, firewall #47672791037 and process lifecycle #47672790944 FAIL at the same checker literal assertion; XY-C1 #47672791012 FAIL at host step 28, so target Build/TRX/artifact were skipped.
- The new regex correction is committed in this follow-up; inspect its exact-SHA runs before marking any previously failing workflow PASS.
- Exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: XY-C1 #47670948018 Build, TRX and artifact upload all PASS; firmware L3 for 25b only.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: XY-C1 #47669807540 Build, TRX and artifact upload all PASS; firmware L3 for 23dc only.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect this follow-up commit's exact-SHA USB modem identity, firewall startup, process lifecycle and AI handoff Actions. Confirm the regex matches formatting with newlines/tabs in both NDIS function calls, and ensure the C tri-state regression remains green. Then refresh XY-C1 and continue with an independent source-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
