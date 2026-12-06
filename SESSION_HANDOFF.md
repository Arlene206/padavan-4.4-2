## Current repository state

- Main-only continuous development; concurrent sessions may move main, so fetch live ref and exact-head Actions at every start. Parent before retry-lock reader path-expansion correction: `356d419c95acfff8a11b11e24e53b8d1fa7ecd0b`; the reader now expands parent/basename parameters correctly before applying symlink and metadata checks.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage code sequence: safe-remove swapoff errno `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383`; physical eject failure errno `3a7af8c1f8756e3542d3fcef2f57032d88283e50`; per-disk errno `2e80077c41b64f1ce0775be90756d92ffb946996`; wrapper errno across unlock/retry `2872b83a8e8402d5139849c34ca017802e026edd`; safe-remove inventory normalization `91203969c54a8c43c69c39735405db40a439c5f4`; physical-eject swap/partition/mount inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`.
- CI order: exact 9120 storage #47638998915 and HTTPD #47638999014 failed due old assertion requiring unlock before first result test; `2be53aeb` replaced assertion but its embedded Python block had bad YAML indentation, making HTTPD #47639365212 and storage #47639364146 immediately fail with zero jobs. This follow-up replaces the entire region with uniformly YAML-indented Python lines (10 spaces); no source code changed.
- WAN IPoE APCLI fix `8448cac09fc1e2304a167394cc3e5d3826078fbe` host checks WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. PPP/L2TP UNKNOWN + PDNSD source `9e0898800a92bb920ac9ffa326271b0581752456` L3 VERIFIED by XY-C1 #47636643426. Wireless WDS `e1c9598829175dd731116ad6b4f8bf076d00b4fc` and MLME `7a56680cef167907a6422c32f5e811c8c7427e41` L3 VERIFIED.

## Active task

1. Verify exact-head AliDDNS transport after the reader path-expansion fix and checker-order correction in this commit: lifecycle symlink secrecy, malformed/oversized countdown checks, valid 19, and the source contract must all pass.
2. Check XY-C1 Build/TRX/artifact for the production-source SHA containing the AliDDNS changes; require all three stages PASS on the same SHA before claiming L3.
3. Once the retry-lock source/checker gates are green, fix the AliyunDrive `/proc` inventory so kernel threads and zombies are skipped before executable lookup; add procfs regression fixtures. Do not touch the frozen backup.

## Verification boundary

- Exact `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`: AliDDNS #47640600750 PASS; HTTPD #47640600809 PASS; AI handoff #47640600654 PASS; process inventory #47640600629 PASS; 802.1x #47640600700 PASS; MiniUPnP UDP #47640600688 PASS; NFQUEUE #47640600775 PASS; select bounds #47640600726 PASS. XY-C1 #47640600702 passed Build, TRX verification and artifact upload on that exact source SHA.
- Exact `d64b302d`: AliDDNS run #47641236934 failed due double-escaped printf formats in newly added dispatch tests; fixed in b010, whose exact AliDDNS #47641358664 PASS.
- Exact `b010b6dc887c23e451ddae16892c7c614e46fce8`: AliDDNS #47641358664 PASS; HTTPD #47641358660 PASS; AI #47641358669 PASS; process inventory #47641358655 PASS; process lifecycle #47641358607 PASS; 802.1x #47641358672 PASS; MiniUPnP UDP #47641358640 PASS; NFQUEUE #47641358662 PASS; select #47641358735 PASS.
- Exact `356d419c95acfff8a11b11e24e53b8d1fa7ecd0b`: AI handoff #47641844125 PASS; AliDDNS #47641844191 FAILED at the new symlink-lock assertion because escaped parameter expansions prevented the reader from resolving its parent directory. Production fix landed in `4a498130`; its exact AliDDNS #47642051513, XY-C1 #47642051642, process inventory #47642051554, process lifecycle #47642051661 and other targeted runs were IN_PROGRESS at the last read. The source-contract script on 4a also has a Python ordering defect: it uses `lock_reader` before assigning it; this checker-only commit fixes that and guards the parameter expansions.
- This correction's exact-head Actions are pending. MIPS/uClibc runtime and physical router L4 NOT VERIFIED. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Verify AliDDNS lifecycle plus the corrected source checker; the preceding production path-expansion fix is `4a498130`. Inspect XY-C1 Build/TRX/artifact on one exact production-source SHA. Then take the first independent task: skip PF_KTHREAD/zombie entries in AliyunDrive procfs inventory before checking `/proc/PID/exe`, with lifecycle regressions. Do not touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
