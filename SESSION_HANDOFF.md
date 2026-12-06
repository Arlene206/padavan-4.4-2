## Current repository state

- Main-only continuous development. Current parent before this slice: `2e80077c41b64f1ce0775be90756d92ffb946996`; the current physical-eject wrapper fix is committed in THIS COMMIT. Do not assume later main is unchanged: fetch live main and exact-head push Actions first.
- Storage safe-remove / physical-eject errno sequence: `1ab8d64921ad7ddeac7e985c7627c3ce0fd45383` preserves the first swapoff errno during safe removal; `3a7af8c1f8756e3542d3fcef2f57032d88283e50` extends first-error preservation through physical eject (swapoff, service stop, Optware hook and umount); `1f8c204422597dd36e2a1eb04c0217441c7b66d8` corrects the source-order assertion; `2e80077c41b64f1ce0775be90756d92ffb946996` preserves first errno across per-disk hook/unmount work and the outer safe-remove range. This slice additionally preserves `umount_ejected_locked()` errno across `file_unlock()` and deferred retry scheduling in the public `umount_ejected()` wrapper.
- WAN IPoE APCLI failure recovery is in `8448cac09fc1e2304a167394cc3e5d3826078fbe`; WAN-route #47637685714, WAN IPv4 #47637685485 and AI handoff #47637685546 passed. The stale `start_wan()` aggregate count was corrected from 56 to 57 in `07ed92287e1036cb1abccb52f73c658e697b1dba`. The next exact XY-C1 run must still prove the production source; host tests alone do not establish L3.
- PPP/L2TP process UNKNOWN and PDNSD status hook fixes are L3 VERIFIED on `9e0898800a92bb920ac9ffa326271b0581752456`, XY-C1 #47636643426 Build/TRX/artifact PASS (artifact #15982138595, 12,953,514 bytes, SHA-256 `7a738f9d87c47d7575efec177ae59ec9b89e3056e5e27653d2ab39e2987a357f`). Whole-file no-legacy-`pids()` source guard passed HTTPD #47636926198 on `963bc8b69fb5b55a724fcebc129d536968c0a7ee`.
- Wireless WDS selector L3 VERIFIED on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, XY-C1 #47632605309 Build/TRX/artifact PASS. MLME display/LED L3 VERIFIED on `7a56680cef167907a6422c32f5e811c8c7427e41`, XY-C1 #47633450798 Build/TRX/artifact PASS. Seven-VIF host/source regression exact-main Wireless #47634299283 PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. Never modify it. No branches, PRs or force-push.

## Active task

1. Verify the current exact-head storage hotplug Actions for all safe-remove / physical-eject errno changes, including the new public-wrapper save → unlock → retry → restore sequence. The source checker and existing C policy regression cover this boundary.
2. Verify the current exact-SHA XY-C1 Build, TRX validation and artifact upload. A host-only pass does not establish firmware L3.
3. After the storage slice is verified, continue with a separate caller-backed P1 service/network reliability defect; avoid repeating completed audits unless new evidence identifies a regression.

## Verification boundary

- Storage baseline 1ab8: USB storage hotplug #47638261620 PASS and process lifecycle #47638261771 PASS. XY-C1 #47638261798 was IN_PROGRESS at Build on last inspection; TRX/artifact were not yet verified.
- Parent 2e800: storage hotplug #47638748383 and XY-C1 #47638748326 were IN_PROGRESS; process lifecycle #47638748459 was IN_PROGRESS. Other exact-head runs observed PASS: Firefly #47638748403, AP/router #47638748291, storage application #47638748303, process lifecycle inventory #47638748339, IPv6 #47638748409, MiniDLNA #47638748378, Samba #47638748343, VSFTPD #47638748466, libdisk #47638748318, NFS #47638748396, HTTPD #47638748446, Firewall #47638748298 and USB modem #47638748404.
- This wrapper-fix SHA exact-head storage hotplug, AI handoff, and XY-C1 runs must be fetched after the commit; current results are PENDING until observed. MIPS/uClibc runtime and router hardware L4 NOT VERIFIED.
- Existing IPoE 8448 CI: WAN-route #47637685714, WAN IPv4 #47637685485 and AI handoff #47637685546 PASS; XY-C1 #47637685527 previously stopped before Build at the stale expected count 56. The checker correction to 57 is in 07ed; confirm with the current exact-SHA XY-C1 run.

## Exact first action for the next GPT

Fetch live main, then fetch push-event Actions for that exact SHA. Inspect the storage hotplug job and confirm the source-order contract plus GNU89 policy regression pass; inspect XY-C1 Build, TRX verification and artifact upload on the same production SHA. Also confirm the corrected 57-site modem-start check passes in the exact CI job. If any relevant run is still PENDING, continue an independent source-backed task rather than waiting. Do not claim L3 until all three XY-C1 stages PASS on one SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

Every logical task must produce one atomic main commit: create one complete Git tree containing all files for that task and create one commit from that tree; update main non-forcibly with the expected previous SHA. Never split one task into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
