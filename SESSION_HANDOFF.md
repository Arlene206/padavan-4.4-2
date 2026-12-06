## Current repository state

- Main-only continuous development. Current parent ea849288f88f1bdb3b056d4d6548c3fb6c0501c1; inspect exact-head Actions before the next write.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Storage media-link publication is descriptor-pinned and durable: no-follow /mnt directory descriptor, staged-link inode validation, renameat publication, identity-checked unlinkat cleanup and parent-directory fsync. Storage-hotplug #47650328960 PASS on 0b962481; process umbrella #47650026209 PASS on 8c9736b2.
- Ralink IAPP startup closes opened sockets and raw-driver pipe if wireless MAC discovery fails. Exact 46500bf: IAPP lifecycle #47651174791 PASS, signal safety #47651174833 PASS, process inventory #47651174767 PASS, AI handoff #47651174775 PASS and NVRAM audit #47651174843 PASS.
- Production commit 7b3086a adds bounded per-interface EINTR retries for the read-only SIOCGIFHWADDR DUID probe, preserves first hard errors and adds GNU89/ASan/UBSan regression tests. DHCPv6 publication #47651719420 PASS on docs-only child ea849288; the host tests and inline source-contract pass.
- Exact production-source XY-C1 #47651543775 FAILED before Build, at step 11 (Verify DHCPv6 DUID staged-header contract): scripts/check_dhcp6c_duid_header_staging.py still required the removed old probe_errno(probe_errno, errno) call and did not inspect the new retry policy. This checker update compacts source whitespace, validates the bounded retry sequence and confirms the new regression test names and header policy. AI handoff #47651719435 also FAILED on ea849288 because this handoff lacked the exact required sentence for the end-of-session accuracy checkpoint; this handoff restores it.
- A fresh XY-C1 run is expected from this checker-script path change. It must pass the DUID staged-header contract before Build XY-C1, TRX verification and artifact upload can begin. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the updated XY-C1 DUID staged-header checker parses the bounded EINTR retry sequence and policy tests; confirm AI handoff validation passes with the explicit checkpoint requirement.
2. Poll the new exact-head XY-C1 workflow. Production C inputs remain the 7b3086a source; claim L3 only if Build, TRX verification and artifact upload all PASS on that same production source SHA.
3. Continue a separate source-backed reliability slice while independent Actions are pending. Never modify the frozen backup.

## Verification boundary

- Exact production SHA 7b3086a DHCPv6 regression #47651543782 initially failed at a wrapped-line matcher; after whitespace-normalization in ea849288, DHCPv6 publication regression #47651719420 PASS, including all GNU89/ASan/UBSan DUID hardware-identity tests and the production source contract.
- Exact production SHA 7b3086a XY-C1 #47651543775 FAILED at step 11, Verify DHCPv6 DUID staged-header contract, before firmware Build. The checker still expected the previous single-shot errno call; this follow-up updates it to assert retry-counter reset, errno clear, SIOCGIFHWADDR, bounded EINTR helper, and final probe-errno recording, and includes both new host test names.
- Exact docs/checker SHA ea849288 AI handoff #47651719435 FAILED because the current handoff did not include the required literal 'The checkpoint is mandatory; a document edit is conditional.' This update includes the exact rule. AI #47651719435 needs fresh exact-head validation.
- Exact SHA ea849288 other completed workflows: HTTPD #47651719411 PASS, MiniUPnP select #47651719393 PASS, UDP #47651719487 PASS, NFQUEUE #47651719434 PASS, 802.1x #47651719437 PASS and workflow size guard #47651719528 PASS.
- Storage L3 remains validated on exact source f55e739 by XY-C1 #47649516572 (Build, TRX and artifact PASS); the newer Ralink and DUID source changes each require their own current same-source gate.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Verify scripts/check_dhcp6c_duid_header_staging.py accepts the new bounded EINTR retry source while checking errno/order/test-name invariants; verify the AI handoff doc check passes. Poll the new XY-C1 run and require Build, TRX output verification and artifact upload all PASS on production source 7b3086a before claiming L3. Then continue a separate source-backed reliability fix. Keep backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.