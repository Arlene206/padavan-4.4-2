## Current repository state

- Parent of the current target-link correction: `32fb8effde2da623ef049a91bc8f581db4cd366c`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS interface-probe tri-state production code is in `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV proves absence; other ioctl errors remain UNKNOWN and are propagated. Its C policy tests cover present/down, ENODEV, EACCES, EIO, missing errno and invalid arguments.
- Checker/CI normalization is corrected on `32fb8effde2da623ef049a91bc8f581db4cd366c`: remove all whitespace from raw NDIS launch/stop bodies before checking the exact helper argument sequence. Exact USB identity #47673182863, firewall #47673182901, Process inventory/lifecycle #47673182876, WAN route #47673182861, WAN DHCP callback #47673182850, MiniUPnP NFQUEUE #47673182826, select #47673182880, UDP #47673182864, 802.1x #47673182883, HTTPD #47673182897 and AI docs #47673182837 all PASS.
- Exact 32fb XY-C1 #47673182818 FAIL at Build step 44 during RC link: undefined references to `usb_modem_wan_interface_presence_status` from the production `usb_modem.c` launch/stop functions. Root cause: that file used a helper defined `static inline` in `usb_modem_wan_policy.h` but omitted the include. Host policy tests included the header directly, so they passed; the firmware translation unit did not. TRX and artifact steps 45–46 were SKIPPED. The shared package's `HEADERS := $(shell ls *.h)` staging rule already installs the header; the production include is the required fix.
- Current source correction adds the missing include and adds a source-checker assertion that `usb_modem.c` includes it. Exact head CI must confirm both the host contract and MIPS target link/build.
- Earlier exact XY-C1 L3 evidence is limited to `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391` run #47669807540 and `25b081cc60dda8abb70548a2eeb7fc787fab9f53` run #47670948018. Neither is evidence for b91 or its descendants. Physical router L4 remains NOT VERIFIED.

## Active task

1. Inspect exact-SHA USB identity and Process/firewall/WAN/AI checks for the new production include assertion.
2. Re-run XY-C1 and require Build, TRX verification and artifact upload. The failure is at the RC link stage, so confirm the static-inline helper is now resolved from the staged shared header; do not claim L3 before all target steps pass.
3. After the production source link is repaired, continue the next distinct caller-backed network/service reliability defect, keeping atomic main-only commits and the frozen backup immutable.

## Verification boundary

- Exact `32fb8effde2da623ef049a91bc8f581db4cd366c`: host workflows listed above PASS; XY-C1 #47673182818 FAIL at RC link, TRX/artifact skipped.
- Exact `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: WAN interface teardown #47672562242 PASS; firmware L3 not verified.
- Exact `25b081cc60dda8abb70548a2eeb7fc787fab9f53`: XY-C1 #47670948018 Build/TRX/artifact PASS, L3 only for that SHA.
- Exact `23dc4bc4e915c15b4ed5a3c86a204eb87e0c2391`: XY-C1 #47669807540 Build/TRX/artifact PASS, L3 only for that SHA.
- New include correction: exact-SHA Actions pending. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Read the live main SHA, then inspect the exact-SHA USB modem identity source-contract run and XY-C1 firmware validation run for the missing `usb_modem_wan_policy.h` include correction. Confirm the production `rc` target links cleanly, followed by TRX validation and artifact upload. If target build passes, move on to the next independent source-backed issue rather than re-auditing completed startup work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
