## Current repository state

- Main-only continuous development. Current main is `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`, parented to `0b9624817004ca40940b32badf73f6eb663474dd`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- The storage media-link publisher is descriptor-pinned and durable. Exact parent `0b9624817004ca40940b32badf73f6eb663474dd` storage-hotplug workflow #47650328960 PASS; companion process, HTTPD, 802.1X, MiniUPnP and AI handoff checks passed on that head.
- Ralink IAPP startup now closes all descriptors after `IAPP_SocketOpen()` if `mt_iapp_get_wifi_iface_mac()` fails. Regression in `scripts/check_ralinkiappd_signal_safety.py` requires cleanup before that early return.
- Exact `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: IAPP signal-safety #47651174833 PASS; IAPP lifecycle #47651174791 PASS (including optional XY-C1 MIPS event-log compile); process inventory #47651174767 PASS; AI handoff #47651174775 PASS. The new source change has host/L2 validation.
- Exact-head XY-C1 #47651174784 is still IN_PROGRESS. Build XY-C1, TRX verification and artifact upload were pending at the last poll. Do not claim L3 until all three pass on this exact source.

## Active task

1. Poll XY-C1 #47651174784 for Build, TRX verification and artifact upload; record L3 only if all pass on `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`.
2. While the firmware build is pending, continue an independent caller-backed P1/P2 reliability fix. Do not repeat closed storage or IAPP work without a new defect.
3. Keep the frozen backup read-only and use expected-SHA, non-forced main updates.
## Verification boundary

- Exact `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: Ralink IAPP signal-safety #47651174833 PASS; Ralink IAPP firewall/lifecycle #47651174791 PASS (including optional XY-C1 MIPS event-log compile); process inventory #47651174767 PASS; AI handoff #47651174775 PASS. XY-C1 #47651174784 was IN_PROGRESS; Build, TRX verification and artifact upload were still pending. The startup-cleanup fix is host/L2 validated; firmware L3 remains pending until all three exact-head stages pass.

- Exact `aa297c4c98af777cf3daece9863ba339917f7915`: storage-hotplug #47648987010 originally failed only at nondeterministic inode-reuse testing; process #47648986882 failed at the old checker selector. The inode regression was corrected by retaining the original symlink inode in `bccb4101`.
- Exact `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`: process inventory #47649324470 PASS; AI handoff #47649324509 PASS. Storage-hotplug #47649324474 passed the deterministic media-link race test but later failed at stale `check_storage_safe_remove.py` function selection.
- Exact `f55e73922639bfce7ad9c268ef621e0c5a7d9366`: process inventory #47649516692 PASS; NVRAM #47649516566 PASS; HTTPD #47649516653 PASS; Samba #47649516652 PASS; NFS #47649516752 PASS; MiniDLNA #47649516610 PASS; Firefly #47649516896 PASS; Firewall #47649516639 PASS; AP/router #47649516799 PASS; 802.1x #47649516579 PASS; MiniUPnP select #47649516599, UDP #47649516716 and NFQUEUE #47649516724 PASS; AI #47649516617 PASS. Process umbrella #47649516620 FAILED only on its over-escaped source selector. XY-C1 #47649516572 remained IN_PROGRESS with Build running.
- Exact `4622e6b8afc5b8fe0701b05e481a67eefaa76935`: storage-hotplug #47649700115 failed at its source selector; XY-C1 #47649700046 HOST-ONLY PASS, Build/TRX/artifact skipped. AI #47649700048, HTTPD #47649700080, 802.1x #47649700034, MiniUPnP UDP #47649700044, NFQUEUE #47649700107 and select #47649700007 PASS.
- Exact `8c9736b2fd3ac265187986e3a0201615c3ab5538`: storage-hotplug #47650026296 FAILED only at the obsolete path-based media-publisher assertion in `check_storage_safe_remove.py`; the preceding 57 job steps succeeded. Process umbrella #47650026209 was IN_PROGRESS at step 86 with no failed steps. XY-C1 #47650026248 HOST-ONLY PASS, Build/TRX/artifact skipped because this checker/docs-only commit changed no firmware inputs.
- Exact production-source XY-C1 #47649516572: firmware input detector and preceding preparation steps PASS; Build was IN_PROGRESS, TRX verification and artifact upload pending at last poll. No new L3 claimed. Historical L3 remains only for exact source `50a42fe36957c60317ef6f0649f3819c1b385f08` (#47645108979 Build/TRX/artifact PASS). Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Start with commit `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: check XY-C1 workflow #47651174784 and require Build XY-C1, Verify TRX output and artifact upload to all PASS before marking firmware L3 complete. IAPP signal-safety #47651174833, IAPP lifecycle #47651174791 (including optional event-log MIPS compile), process inventory #47651174767 and AI handoff #47651174775 already PASS on this exact commit. If XY-C1 remains pending, continue an independent caller-backed reliability fix rather than waiting. Frozen backup remains untouched; physical-router roaming L4 is NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
