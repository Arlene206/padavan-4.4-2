## Current repository state

- Main-only continuous development. Current parent 7b3086a297748173c1d70e5790e1b394f95c8d04; fetch live main and exact-SHA Actions before subsequent writes.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Storage media-link publication is descriptor-pinned and durable: no-follow /mnt directory descriptor, staged-link identity validation, renameat publication, identity-checked unlinkat cleanup and parent-directory fsync. Storage-hotplug #47650328960 PASS on 0b962481; process umbrella #47650026209 PASS on 8c9736b2.
- Ralink IAPP startup closes all opened descriptors if wireless MAC discovery fails after socket creation. Exact 46500bf: IAPP lifecycle #47651174791 PASS, signal-safety #47651174833 PASS, process inventory #47651174767 PASS, AI handoff #47651174775 PASS, NVRAM audit #47651174843 PASS. Docs-only 0485234 did not change firmware inputs.
- Production commit 7b3086a adds a four-retry per-interface bound for EINTR on read-only BusyBox SIOCGIFHWADDR, keeps first-hard-error behavior and adds GNU89/ASan/UBSan host tests. DHCPv6 workflow #47651543782 FAILED only in its final source contract: the checker searched a wrapped C call as an unwrapped literal; host policy build/test had passed. This follow-up compacts whitespace before matching without weakening arguments or errno checks.
- Exact-source XY-C1 #47651543775 is IN_PROGRESS on production source 7b3086a; cache action was running at last poll, Build/TRX/artifact pending.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Rerun DHCPv6 publication regression after compacting the wrapped source-contract assertion; confirm all policy tests, retry bounds and source errno contracts pass.
2. Poll XY-C1 #47651543775. This checker-only follow-up does not alter firmware inputs, so the 7b3086a exact-source run remains relevant. Claim L3 only if Build, TRX verification and artifact upload all PASS on that exact production source.
3. Continue a separate source-backed reliability task while independent Actions remain pending. Never modify the frozen backup.

## Verification boundary

- Exact production SHA 7b3086a: DHCPv6 regression #47651543782 FAILED at step 7, Check DHCPv6 production publication contract. Earlier GNU89/ASan/UBSan policy compile and DUID regression completed successfully. The job log identified a formatting-only matcher mismatch: the C call is wrapped after the function's opening parenthesis. This follow-up joins extracted source whitespace before comparing the same function and arguments.
- Exact production SHA 7b3086a: AI handoff #47651543805 PASS. NVRAM #47651543850, process inventory #47651543803, MiniUPnP select #47651543792, UDP #47651543811, 802.1x #47651543901, AP/router #47651543873, MiniUPnP NFQUEUE #47651543795, HTTPD #47651543933 and storage #47651543862 were IN_PROGRESS at last poll.
- Exact production SHA 7b3086a XY-C1 #47651543775 IN_PROGRESS at cache step; firmware Build, TRX verification and artifact upload not yet started.
- Parent 0485234 had AI handoff #47651333731 PASS, MiniUPnP select #47651333757 PASS, UDP #47651333732 PASS, NFQUEUE #47651333794 PASS and 802.1x #47651333684 PASS.
- Storage L3 was verified on exact source f55e739 by XY-C1 #47649516572 (Build, TRX verification and artifact upload PASS). Ralink and current DUID production changes require their own exact-source firmware gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Confirm DHCP6 host regression and the whitespace-normalized production source contract pass; diagnose any new failure using its job log. Poll XY-C1 #47651543775 and require Build, TRX output verification and artifact upload all PASS on the same production-source SHA before claiming L3. Then continue an independent source-backed fix. Keep backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document edits are conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING to PASS/FAIL only when it changes the active task or first action; if all facts are accurate, make no file change.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split a logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.