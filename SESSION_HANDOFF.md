## Current repository state

- Previous main parent for the active source fix: `7f689b47e9e8fe8726726706e4e87fe906d781a3`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS interface-probe tri-state implementation `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV proves absence; other ioctl errors remain UNKNOWN and propagate. Its C policy tests cover present/down, ENODEV, EACCES, EIO, missing errno and invalid arguments.
- The production RC include fix is `7f689b47e9e8fe8726726706e4e87fe906d781a3`: `usb_modem.c` now includes the shared `usb_modem_wan_policy.h` static-inline helper, and the source checker enforces that include. Exact 7f USB NDIS identity #47673930885, WAN teardown #47673930871, firewall #47673930922, process inventory #47673931037 and lifecycle #47673930942, WAN route #47673930867, WAN DHCP callback #47673931065, AP/router status #47673930948, NVRAM transaction audit #47673930902, HTTPD auth #47673930875, 802.1x #47673930894, PPP options #47673930958, detect_link #47673930906, MiniUPnP NFQUEUE/select/UDP #47673930913/#47673930869/#47673930923, and AI docs #47673931024 all PASS.
- Exact 7f XY-C1 #47673931116 PASS: target Build step 44, TRX verification step 45 and artifact upload step 46 completed successfully. Firmware L3 is verified for exactly 7f; physical router L4 remains NOT VERIFIED.
- New source defect fixed from parent 7f: `mac_conv2()` tested the zero/broadcast sentinels against its still-empty output buffer before copying from the input. A small policy now validates the source MAC and the converter leaves sentinel inputs empty. The GNU89 ASan/UBSan test and source-contract checker are added with a dedicated workflow. Exact-head validation for the new SHA is pending.

## Active task

1. Fetch live main and inspect exact-SHA `mac-address-conversion` regression. Confirm the sentinel tests and source contract PASS.
2. Inspect the exact-SHA XY-C1 workflow; because `common_ex.c` and the policy header are production inputs, require Build, TRX and artifact upload before claiming L3 for the new SHA.
3. Continue with another clearly source-backed reliability defect only after these checks; keep atomic commits and the frozen backup immutable.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: all host workflows enumerated above PASS; XY-C1 #47673931116 Build/TRX/artifact all PASS. Firmware L3 only for this exact SHA.
- Exact `32fb8effde2da623ef049a91bc8f581db4cd366c`: host modem/firewall/process/WAN/MiniUPnP/HTTPD/AI regressions PASS; XY-C1 #47673182818 failed at RC link because `usb_modem.c` omitted the static-inline policy header; target steps passed only after the 7f include fix.
- Exact `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: WAN interface teardown #47672562242 PASS; no firmware L3 claim.
- Exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: XY-C1 #47670948018 Build/TRX/artifact PASS, L3 only for that SHA.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: XY-C1 #47669807540 Build/TRX/artifact PASS, L3 only for that SHA.
- Current mac_conv2 sentinel-filtering commit: exact-head MAC regression and XY-C1 Actions pending. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Read live main and refresh exact-SHA `mac-address-conversion` and XY-C1 runs. Confirm the sentinel regression passes, then ensure the XY-C1 build, TRX and artifact all pass for the same SHA. Continue only after that with a distinct caller-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
