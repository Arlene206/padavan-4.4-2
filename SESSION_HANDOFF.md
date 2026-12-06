## Current repository state

- Parent of the current compact-MAC validation change: `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state presence implementation `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV concludes interface absence, while all other probe errors remain UNKNOWN and propagate.
- Production RC include fix `7f689b47e9e8fe8726726706e4e87fe906d781a3`: `usb_modem.c` includes shared static-inline NDIS policy. Exact XY-C1 #47673931116 Build/TRX/artifact PASS (L3 only for exact 7f); associated USB, WAN, firewall, process, NVRAM, AP/router, DHCP, HTTPD, PPP, 802.1x, MiniUPnP and AI regressions passed.
- Colon-form MAC fix and strict parser follow-up are `25861037576e4ce3315349f818bfeaa0c6e6bbfa` and `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6`. First exact MAC run #47675230279 FAIL showed hyphen separators were accepted by a length-only guard; next patch validates colon separators and ASCII hex. Exact MAC run #47675424526 on 20bd PASS, including source contract.
- Exact 20bd XY-C1 #47675424610 was still in progress before Build step 44 at last poll; NVRAM audit #47675424534 was in progress. Other exact 20bd Actions: 802.1x #47675424513, MAC #47675424526, AI docs #47675424553, MiniUPnP select #47675424692, UDP #47675424602, AP/router #47675424539, NFQUEUE #47675424577, HTTPD #47675424520, and Process inventory #47675424574 PASS.
- Current patch extends the same source validation to compact raw MACs in sibling `mac_conv()`, rejecting malformed 12-char inputs and zero/broadcast sentinels before conversion. Exact SHA/Actions must be checked after commit. Physical router L4 NOT VERIFIED.

## Active task

1. Validate both `mac_conv()` and `mac_conv2()` input policies with exact GNU89 ASan/UBSan and source-contract checks.
2. Poll exact 20bd XY-C1 #47675424610 and exact current-head XY-C1. L3 requires Build, TRX and artifact on one exact production SHA.
3. Continue with a different source-backed issue only after these validations; main-only atomic commits, backup immutable.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only on exact 7f.
- `25861037576e4ce3315349f818bfeaa0c6e6bbfa`: first MAC regression #47675230279 FAIL for hyphen-delimited text; all listed independent host checks PASS. XY #47675230276 remained in progress before Build at last poll.
- `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6`: MAC #47675424526 PASS; 802.1x #47675424513, AI docs #47675424553, MiniUPnP select #47675424692, UDP #47675424602, AP/router #47675424539, NFQUEUE #47675424577, HTTPD #47675424520 and Process inventory #47675424574 PASS. XY #47675424610 and NVRAM #47675424534 in progress at last poll.
- Current compact-MAC formatter extension: pending exact-SHA MAC, NVRAM/process and XY host/firmware Actions. No new L3 claim until Build/TRX/artifact PASS on exact SHA.
- Physical L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Read live main SHA; poll exact current head's MAC address conversion, XY-C1, NVRAM audit and Process runs. Inspect failed job logs. Confirm raw and colon-form MAC parsers both reject malformed data and sentinel values before conversion, then require same-SHA XY-C1 Build/TRX/artifact before claiming L3.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
