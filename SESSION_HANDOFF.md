## Current repository state

- Main-only continuous development. Current parent before this CI correction: `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`; this single atomic workflow/test/doc correction is committed in THIS COMMIT. Concurrent sessions may move main; every next session must fetch live main first.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. No branches, PRs or force-push.
- Storage errno work in sequence: `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383` safe-remove swapoff first errno; `3a7af8c1f8756e3542d3fcef2f57032d88283e50` physical-eject swapoff/stop/hook/unmount first errno; `2e80077c41b64f1ce0775be90756d92ffb946996` per-disk unmount first errno; `2872b83a8e8402d5139849c34ca017802e026edd` snapshots errno before public eject unlock/retry; `91203969c54a8c43c69c39735405db40a439c5f4` normalizes safe-remove mount inventory errors; `8201f145020e1e0b1f4bf44c93ca6643d3fb1744` normalizes physical-eject swap/partition/mount inventory errors (parse→EINVAL, allocation→ENOMEM, read/close errno capture, deterministic EIO fallback).
- The 2872 wrapper fix was followed by stale duplicate assertions in `.github/workflows/storage-hotplug-stability.yml` and `.github/workflows/httpd-security.yml`: both required lock release before the first `if (result != 0)`, contradicting the save-before-unlock behavior. Exact 9120 storage #47638998915 failed at Python line 217 and HTTPD #47638999014 at line 73. This commit updates both assertions to require errno snapshot → unlock → retry → restore. It changes workflow/test/docs only.
- WAN IPoE APCLI recovery: source `8448cac09fc1e2304a167394cc3e5d3826078fbe`, WAN route #47637685714, WAN IPv4 #47637685485 and AI #47637685546 PASS. Checker count 57 update in `07ed92287e1036cb1abccb52f73c658e697b1dba`; exact XY-C1 L3 for that WAN source still requires checking.
- PPP/L2TP process UNKNOWN and PDNSD status hooks are L3 VERIFIED on `9e0898800a92bb920ac9ffa326271b0581752456`, XY-C1 #47636643426 Build/TRX/artifact PASS. WDS selector L3 on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, XY-C1 #47632605309 PASS; MLME display L3 on `7a56680cef167907a6422c32f5e811c8c7427e41`, XY-C1 #47633450798 PASS. Seven-VIF regression #47634299283 PASS.

## Active task

1. Inspect exact push Actions for THIS COMMIT. Verify USB storage hotplug and HTTPD source-order contracts now accept snapshot → unlock → retry → restore; confirm GNU89 storage errno regressions pass.
2. Check exact SHA XY-C1 Build, TRX and artifact upload. Do not claim L3 unless all three stages PASS on the same production source SHA.
3. While unrelated Actions are pending, move to an independent caller-backed P1 item. Avoid repeating the storage inventory normalization just committed by `8201f145`.

## Verification boundary

- Exact SHA `91203969c54a8c43c69c39735405db40a439c5f4`: USB storage hotplug #47638998915 FAIL and HTTPD #47638999014 FAIL, both because their duplicated workflows expected obsolete unlock-before-result-check ordering. The workflow contract fix is THIS COMMIT.
- Parent `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`: USB storage hotplug #47639227032 IN_PROGRESS, HTTPD #47639227074 IN_PROGRESS, XY-C1 #47639227121 IN_PROGRESS; process umbrella #47639227087 and NVRAM audit #47639227064 IN_PROGRESS. Exact completed PASS: AP/router #47639227028, VSFTPD #47639227177, libdisk #47639227018, IPv6 #47639227027, Samba #47639227130, MiniDLNA #47639227045, USB modem #47639227097, Firewall #47639227002, Storage enable #47639227192, NFS #47639227022, Firefly #47639227035, and process-lifecycle inventory #47639227134.
- This CI correction needs its own exact-head reruns. MIPS/uClibc runtime and physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head push Actions. Inspect USB storage hotplug and HTTPD reruns for the corrected source-order contract, and XY-C1 Build/TRX/artifact gates. If relevant runs are pending, continue one independent source-backed issue, not another pass over storage-inventory work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

One logical task = one atomic main commit. Create all blobs, one complete tree, one commit parented to the immediately inspected main SHA, then non-forced expected-SHA update. Never split the task into per-file commits, never force-push, never modify the backup.
