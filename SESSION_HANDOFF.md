## Current repository state

- Parent of the current HTTPD commit gate fix: `1ee420a80e01dfab9fe6e04c12499b25c4fca767`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- USB NDIS tri-state presence fix `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV proves absence, other interface probe errors remain UNKNOWN and propagate.
- Production RC NDIS header include fix `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for exact 7f.
- MAC parser series:
  - `25861037576e4ce3315349f818bfeaa0c6e6bbfa` initially failed the MAC test for hyphen-separated input.
  - `20bd6c350f65528ffea2c1ce672dbe8c6edfd8e6` fixed colon/ASCII hex validation; exact MAC #47675424526 PASS.
  - `c7d2d400e00ee389f903e8f6ad3318412bcda351` added compact raw validation but the source-checker failed because the production mac_conv() call was not yet wired.
  - `1ee420a80e01dfab9fe6e04c12499b25c4fca767` wired `mac_conv()` and the exact MAC test #47675817187 PASS. Its host USB/process/firewall/HTTPD/etc. validations are recorded in dev_log; XY-C1 #47675817200 was still before Build step 44 at last poll.
- New caller-backed HTTPD defect: `nvram_commit_safe()` had used unchecked `nvram_get_int("nvram_manual")`. Backend read error collapses to zero and could trigger a persistent flash commit even when manual commit mode cannot be determined. The current patch switches to checked `httpd_nvram_get_int_status`, fails closed on read errors, and preserves deferred status for manual mode. Added a dedicated policy regression and inline workflow source assertions. Exact new SHA/Actions pending.
- Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify HTTPD NVRAM commit sanitizer/host regression and source contract on the new exact SHA.
2. Inspect exact-head HTTPD, NVRAM, Process and XY-C1 runs. Require Build/TRX/artifact on one exact production SHA before L3.
3. Continue independent, caller-backed startup/service/storage defects. Keep main-only atomic commits; do not touch backup.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for 7f.
- Exact `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; AI docs #47675817295, Process inventory #47675817270, 802.1x #47675817229, watchdog #47675817199, MiniUPnP UDP #47675817265, select #47675817433, NFQUEUE #47675817252, DNSMasq #47675817346, USB modem #47675817329, crond #47675817248, Router-mode #47675817235, AP/router #47675817406, PID1 mdev #47675817510, HTTPD #47675817237, EEPROM #47675817312, WAN DHCP #47675817484 and WAN route #47675817215 all PASS. Process umbrella #47675817443, USB storage #47675817448, NVRAM audit #47675818261 and XY-C1 #47675817200 were still running/queued at last poll. XY-C1 was before Build step 44, so no L3.
- Current HTTPD commit-mode preflight correction: exact-head HTTPD and XY-C1 pending. No new L3 claim.
- Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main SHA. Inspect the exact current-head HTTPD NVRAM commit workflow and XY-C1 Build/TRX/artifact run. Confirm backend read error in `nvram_manual` cannot invoke flash commit, manual mode remains deferred, and missing key retains default auto-commit behavior. Then continue another distinct source-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
