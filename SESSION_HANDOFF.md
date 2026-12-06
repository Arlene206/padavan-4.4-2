## Current repository state

- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- USB NDIS tri-state presence fix `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`: only ENODEV means absent, other probe failures remain UNKNOWN and propagate. Production include fix `7f689b47e9e8fe8726726706e4e87fe906d781a3` passed exact XY-C1 #47673931116 Build/TRX/artifact; L3 applies only to that SHA.
- MAC converters are fixed end-to-end: compact `mac_conv()` and colon-form `mac_conv2()` validate raw input before formatting. Exact MAC #47675817187 on `1ee420a80e01dfab9fe6e04c12499b25c4fca767` passed GNU89 ASan/UBSan and production source checker.
- HTTPD NVRAM manual-commit preflight fix on `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: replaced unchecked `nvram_get_int("nvram_manual")` with checked status and fail-closed read-error handling; manual mode stays deferred and missing-key default stays auto-commit. Exact HTTPD auth/security #47676347673 and XY #47676347518 were in progress at last poll. AI docs #47676347637 and HTTPD shared-file safety #47676347520 PASS; Process inventory #47676347525 and NVRAM #47676347656 were in progress.
- This commit hardens Samba passdb cleanup. Direct `unlink()` in backup staging and first-run rollback aborted immediately on EINTR. New eight-interruption-bounded helper treats ENOENT as success, retries EINTR, and preserves other errors. Test seam covers EINTR recovery in backup snapshot staging and rollback, exhausted budget, and EACCES propagation. Exact Samba workflow required.
- Physical router L4 NOT VERIFIED.

## Active task

1. Inspect exact-head Samba host regression/source contract and exact-head XY-C1.
2. Poll parent 1e7 HTTPD #47676347673, NVRAM #47676347656 and XY #47676347518; do not carry their results over to newer SHAs.
3. Continue distinct caller-backed reliability work while firmware build runs.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for 7f.
- Exact `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS; Process inventory #47675817270, HTTPD #47675817237, Firewall #47675817190, WAN DHCP #47675817484, USB modem #47675817329, AP/router #47675817406, AI docs #47675817295, 802.1x #47675817229 and MiniUPnP select/UDP/NFQUEUE #47675817433/#47675817265/#47675817252 PASS. XY #47675817200 remained at Build; NVRAM audit #47675818261 cancelled and retry job #146166355472 was triggered.
- Exact `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: AI handoff #47676347637 and HTTPD shared-file #47676347520 PASS; HTTPD authentication #47676347673, Process #47676347525, NVRAM #47676347656 and XY #47676347518 were pending/in progress at last poll. XY Build/TRX/artifact not yet complete; no L3 claim.
- Current Samba passdb unlink retry: exact-head Actions pending. Physical L4 NOT VERIFIED.

## Exact first action for the next GPT

Read live main and inspect the exact Samba share-stability workflow for this SHA. Require the injected sanitizer regression and checker to pass, including transient EINTR, exhausted retry budget and non-EINTR error preservation. Poll the same SHA's XY-C1 Build/TRX/artifact; also refresh parent 1e7 HTTPD/NVRAM/XY runs without transferring results to newer code.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
