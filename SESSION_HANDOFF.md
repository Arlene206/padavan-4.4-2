## Current repository state

- Main-only continuous development. This production-source slice is parented to `0485234e646573c826f50f8cfd83faa7548c15e0`; fetch live main and its exact-SHA Actions before every later write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage media-link publication is already descriptor-pinned and durable: validated `/mnt` dirfd, staged-link inode validation, `renameat`, identity-checked `unlinkat`, and bounded parent fsync. Storage-hotplug #47650328960 passed on exact source `0b9624817004ca40940b32badf73f6eb663474dd`; process umbrella #47650026209 passed on `8c9736b2fd3ac265187986e3a0201615c3ab5538`.
- Ralink IAPP startup now closes sockets and the raw-driver pipe if wireless MAC discovery fails after socket creation. Exact `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: IAPP lifecycle #47651174791 PASS, signal-safety #47651174833 PASS, process inventory #47651174767 PASS, AI handoff #47651174775 PASS, NVRAM audit #47651174843 PASS. The docs-only descendant `0485234e646573c826f50f8cfd83faa7548c15e0` did not change firmware inputs.
- Exact-source XY-C1 #47651174784 is IN_PROGRESS on firmware source `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`; Build was running, TRX verification and artifact upload were pending at last poll. This is the Ralink source gate only; it does not include the current DHCPv6 DUID change.
- New DHCPv6 reliability finding: BusyBox `gethwid()` performed one read-only `SIOCGIFHWADDR` ioctl per interface and treated a transient `EINTR` as a hard DUID-generation failure. This commit adds up to four retries per interface, never retries other errors, retains existing first-hard-error semantics, and adds GNU89/ASan/UBSan policy tests plus the production source contract. New exact-head DHCP6 and XY-C1 runs are pending.
- Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the bounded `EINTR` retry policy in `dhcp6c_duid_hwid_policy.c` under GNU89/ASan/UBSan and the BusyBox `gethwid()` source-contract in the DHCPv6 publication workflow on this exact commit.
2. Poll the new exact-SHA XY-C1 run; claim firmware L3 only if Build XY-C1, TRX output verification and artifact upload all PASS on this same production-source SHA. The in-progress parent run #47651174784 does not cover this DUID change.
3. Continue another source-backed reliability slice while independent Actions are pending. Never modify the frozen backup.

## Verification boundary

- Exact parent `0485234e646573c826f50f8cfd83faa7548c15e0`: AI handoff #47651333731 PASS; MiniUPnP select #47651333757 PASS, UDP #47651333732 PASS and NFQUEUE #47651333794 PASS; 802.1x #47651333684 PASS. These checks cover the docs-only descendant and unchanged production tree.
- Exact production source `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`: Ralink IAPP lifecycle #47651174791 PASS; signal-safety #47651174833 PASS; process inventory #47651174767 PASS; AI handoff #47651174775 PASS; NVRAM audit #47651174843 PASS; HTTPD #47651174809 PASS; MiniUPnP select #47651174763 PASS, UDP #47651174888 PASS and NFQUEUE #47651174770 PASS; 802.1x #47651174786 PASS. XY-C1 #47651174784 was IN_PROGRESS with Build running and TRX/artifact pending at last poll.
- Exact parent `0485234e646573c826f50f8cfd83faa7548c15e0` did not modify firmware source; no parent CI result can validate the new DUID change. This commit's DHCPv6 host regression and XY-C1 are pending.
- Storage source L3 was established by XY-C1 #47649516572 on exact source `f55e73922639bfce7ad9c268ef621e0c5a7d9366` (Build, TRX verification and artifact upload PASS). The Ralink production change at `46500bf` and this new DUID production change require their own exact-source firmware gate; do not extend the earlier L3 record by assumption.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Verify the DHCPv6 DUID policy test and the inline BusyBox source contract; diagnose any failed step from logs rather than weakening assertions. Poll the XY-C1 run for this exact production SHA and require Build, TRX verification and artifact upload all PASS before recording L3. Then continue one separate source-backed reliability task while independent CI is pending. Keep the backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
