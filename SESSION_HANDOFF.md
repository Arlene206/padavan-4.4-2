## Current repository state

- Parent of the MAC parser correction: `25861037576e4ce3315349f818bfeaa0c6e6bbfa`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS tri-state presence fix is `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV is conclusive absence; EACCES/EIO and other probe errors remain unknown and propagate.
- Production RC link fix `7f689b47e9e8fe8726726706e4e87fe906d781a3`: `usb_modem.c` includes the static-inline `usb_modem_wan_policy.h`; exact USB modem, WAN, firewall, process, NVRAM, AP/router, HTTPD, DHCP callback, 802.1x, PPP, detect_link, MiniUPnP and AI docs host Actions PASS; exact XY-C1 #47673931116 Build/TRX/artifact PASS (L3 only for exact 7f).
- MAC sentinel bugfix first pass `25861037576e4ce3315349f818bfeaa0c6e6bbfa`: `mac_conv2()` now tests source before conversion. Its dedicated host workflow exposed that the policy still allowed incorrectly hyphenated text. Exact MAC workflow #47675230279 FAIL on `00-11-22-33-44-55`; the source gate failed earlier than the checker. Other exact-SHA Actions listed as successful in dev_log; several remained running/queued at last refresh. Exact XY-C1 #47675230276 had not yet reached target Build step 44, so no L3 for 258610.
- Current follow-up fixes the policy, test and source checker: enforce colon at positions 2/5/8/11/14, ASCII hex in the other 12 positions, then reject zero/broadcast sentinels. Exact follow-up SHA and Actions are to be recorded after commit/poll.
- Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify the strict MAC parser policy with GNU89 ASan/UBSan and the source checker on the follow-up exact SHA.
2. Refresh exact 258610 XY-C1 run #47675230276 and subsequent follow-up XY run. Record whether Build/TRX/artifact passed for each SHA; don't claim L3 unless all three pass for one exact SHA.
3. Continue independent caller-backed fixes; keep atomic main-only commits and frozen backup immutable.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: host regressions recorded above PASS; XY-C1 #47673931116 Build, TRX and artifact upload PASS; L3 only for 7f.
- Exact `25861037576e4ce3315349f818bfeaa0c6e6bbfa`: MAC workflow #47675230279 FAIL because a hyphen-delimited address passed length-only validation. Process inventory #47675230080, AI docs #47675230321, file-size guard #47675230127, MiniUPnP select #47675230101, USB modem #47675230086, PID1 mdev #47675230063, router-mode update #47675230112, crond #47675230116, EEPROM policy #47675230117, AP/router #47675230093, 802.1x #47675230106, WAN route #47675230130, WAN DHCP #47675230134, dnsmasq #47675230146 and MiniUPnP NFQUEUE #47675230172 PASS. Process lifecycle #47675230114, NVRAM audit #47675230255, USB storage #47675230266, watchdog #47675230073, MiniUPnP UDP #47675230261, firewall #47675230288, HTTPD #47675230281 were running/queued at last refresh. XY-C1 #47675230276 in progress before Build/TRX/artifact.
- Current strict MAC validation follow-up: pending exact-SHA Actions. Physical L4 unverified.

## Exact first action for the next GPT

Fetch live main SHA, then poll the strict MAC parser workflow and the current XY-C1 workflow exact to that SHA. Inspect any failures rather than only run conclusion. Confirm colon/hex validation, zero/broadcast sentinel handling, Build, TRX and artifact. Then continue another independent source-backed fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
