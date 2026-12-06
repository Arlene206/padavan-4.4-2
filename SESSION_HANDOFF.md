## Current repository state

- Main-only continuous development; concurrent sessions may move main, so fetch live ref and exact-head Actions at every start. Current `main` is `b7972ae102e682c26b6516011d83cae1ad6590e1`; latest firmware product source is `ac7341e170d9b2d64233517ecb2876d915e1337f` (checker/docs descendant only). AliyunDrive procfs kernel-thread/zombie inventory fix is in `a67b4cb`; AliDDNS retry-lock reader/test fixes are in `4a498130` and `de57648`; DHCPv6 DUID cleanup hardening is in `ac7341e1`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage code sequence: safe-remove swapoff errno `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383`; physical eject failure errno `3a7af8c1f8756e3542d3fcef2f57032d88283e50`; per-disk errno `2e80077c41b64f1ce0775be90756d92ffb946996`; wrapper errno across unlock/retry `2872b83a8e8402d5139849c34ca017802e026edd`; safe-remove inventory normalization `91203969c54a8c43c69c39735405db40a439c5f4`; physical-eject swap/partition/mount inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`.
- CI order: exact 9120 storage #47638998915 and HTTPD #47638999014 failed due old assertion requiring unlock before first result test; `2be53aeb` replaced assertion but its embedded Python block had bad YAML indentation, making HTTPD #47639365212 and storage #47639364146 immediately fail with zero jobs. This follow-up replaces the entire region with uniformly YAML-indented Python lines (10 spaces); no source code changed.
- WAN IPoE APCLI fix `8448cac09fc1e2304a167394cc3e5d3826078fbe` host checks WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. PPP/L2TP UNKNOWN + PDNSD source `9e0898800a92bb920ac9ffa326271b0581752456` L3 VERIFIED by XY-C1 #47636643426. Wireless WDS `e1c9598829175dd731116ad6b4f8bf076d00b4fc` and MLME `7a56680cef167907a6422c32f5e811c8c7427e41` L3 VERIFIED.

## Active task

1. Validate the AliDDNS hostname-default persistence hardening in this commit: all three `www` defaults must use the checked writer; backend write failures remain nonfatal for the current in-memory default but are logged and covered by lifecycle/source-contract tests.
2. Inspect the exact-head AliDDNS workflow and the current main SHA; continue another independent source-backed reliability task if checks are pending.
3. Keep the frozen backup read-only and do not claim router hardware L4 without an actual device test.

## Verification boundary

- Exact current `b7972ae102e682c26b6516011d83cae1ad6590e1`: DHCPv6 durability #47643385826, workflow-size guard #47643385456, AI handoff #47643385412, 802.1x #47643385425, MiniUPnP select #47643385506, NFQUEUE #47643385328, UDP framing #47643385365 and HTTPD security #47643385330 PASS.
- Exact production source `ac7341e170d9b2d64233517ecb2876d915e1337f`: DHCPv6 publication #47643303139, AP/router #47643303172, WAN route #47643303193, static DNS #47643303206, DHCPv6 IA #47643303359, AI #47643303239, native route rollback #47643303264, select #47643303254, file-size guard #47643303169, NVRAM audit #47643303112, 802.1x #47643303120, NFQUEUE #47643303125, IPv6 service-type #47643303147, WAN DHCP callback #47643303153 and process inventory #47643303175 PASS. XY-C1 #47643303124 PASS: Build, TRX verification and artifact upload all succeeded on the same SHA. HTTPD #47643303171 was CANCELLED (not a failure); current-main HTTPD #47643385330 PASS.
- Exact firmware product source `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`: XY-C1 #47642662373 PASS (Build/TRX/artifact); AliyunDrive QEMU/lifecycle/source+RC #47642662402 PASS; process inventory #47642662399 PASS; AI #47642662403 PASS; HTTPD #47642662407 PASS; 802.1x #47642662408 PASS; MiniUPnP NFQUEUE #47642662362, select #47642662386 and UDP #47642662392 PASS.
- Exact `de57648de059d86511c421155b3a868c172c0265`: AliDDNS #47642372114 PASS; process inventory/lifecycle #47642372179 PASS; process lifecycle #47642372092 PASS; AI #47642372310 PASS.

- Exact `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`: AliyunDrive lifecycle #47642662402 PASS (MIPSel daemon QEMU, lifecycle regression and source/RC integration contracts); process lifecycle inventory #47642662399 PASS; AI handoff #47642662403 PASS; HTTPD #47642662407 PASS; 802.1x #47642662408 PASS; MiniUPnP NFQUEUE #47642662362 PASS, select bounds #47642662386 PASS and UDP framing #47642662392 PASS. XY-C1 #47642662373 was still IN_PROGRESS at Build; TRX and artifact upload pending. AliDDNS exact `de57648de059d86511c421155b3a868c172c0265` #47642372114 PASS and process inventory/lifecycle #47642372179 PASS.

- Exact `de57648de059d86511c421155b3a868c172c0265`: process lifecycle inventory #47642372092 PASS and AI handoff #47642372310 PASS; AliDDNS #47642372114 and process inventory/lifecycle #47642372179 were still IN_PROGRESS at last read. XY-C1 #47642051642 on production source `4a498130` remained IN_PROGRESS at Build, with TRX/artifact pending.

- Exact `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`: AliDDNS #47640600750 PASS; HTTPD #47640600809 PASS; AI handoff #47640600654 PASS; process inventory #47640600629 PASS; 802.1x #47640600700 PASS; MiniUPnP UDP #47640600688 PASS; NFQUEUE #47640600775 PASS; select bounds #47640600726 PASS. XY-C1 #47640600702 passed Build, TRX verification and artifact upload on that exact source SHA.
- Exact `d64b302d`: AliDDNS run #47641236934 failed due double-escaped printf formats in newly added dispatch tests; fixed in b010, whose exact AliDDNS #47641358664 PASS.
- Exact `b010b6dc887c23e451ddae16892c7c614e46fce8`: AliDDNS #47641358664 PASS; HTTPD #47641358660 PASS; AI #47641358669 PASS; process inventory #47641358655 PASS; process lifecycle #47641358607 PASS; 802.1x #47641358672 PASS; MiniUPnP UDP #47641358640 PASS; NFQUEUE #47641358662 PASS; select #47641358735 PASS.
- Exact `356d419c95acfff8a11b11e24e53b8d1fa7ecd0b`: AI handoff #47641844125 PASS; AliDDNS #47641844191 FAILED at the symlink-lock assertion because escaped parameter expansions prevented parent-path resolution. Production fix landed in `4a498130`.
- Exact `4a4981304c91fabb089464f6bdc49ec6b3a7b787`: AliDDNS #47642051513 FAILED only after the existing symlink/oversized/multiline/valid-19 tests passed; the new-lock test incorrectly expected a `cat` call even though a missing lock is intentionally returned as MISSING without reading it. Process lifecycle/inventory #47642051554 also failed at that AliDDNS subtest. XY-C1 #47642051642 was still in progress at firmware build; TRX/artifact pending.
- Checker-only correction `fb69c7985ce0c5225b385ff108b8230a0cc4c3e3` moves `lock_reader` extraction before first use and asserts both path expansions are live shell parameter expansions, not backslash-literals. This commit corrects the new-lock test to require zero reads before creation and relies on the final contents check to verify the complete spaced pathname. Exact-head AliDDNS validation is pending.
- The next DHCPv6 DUID cleanup change's exact-head Actions are pending. AliyunDrive's bundled MIPSel daemon passed QEMU on `a67b4cb`; broader MIPS/uClibc runtime and physical router L4 remain NOT VERIFIED. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Verify the AliDDNS `www` hostname defaults use checked persistence with nonfatal in-memory fallback, and inspect the lifecycle/source-contract workflow results. Firmware L3 is verified on `a67b4cb` and `ac7341e1` (Build/TRX/artifact PASS); physical-router L4 remains NOT VERIFIED. Then continue another independent caller-backed reliability slice; never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
